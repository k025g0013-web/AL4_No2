#include "Player.h"
#include "Math/Matrix.h"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace KamataEngine;

namespace {
	// XZ平面に落として長さ1にする。長さがほぼ0なら false を返す
	bool FlattenAndNormalize(Vector3 &v) {
		v.y = 0.0f;
		const float length = std::sqrt(v.x * v.x + v.z * v.z);
		if (length < kEpsilon) {
			return false;
		}
		v.x /= length;
		v.z /= length;
		return true;
	}
} // namespace

void Player::SetCameraDirection(const Camera &camera) {
	// ビュー行列の列ベクトルが、画面の右・上・前方向をワールド座標で表したもの
	const Matrix4x4 &view = camera.matView;
	Vector3 right{ view.m[0][0], view.m[1][0], view.m[2][0] };
	Vector3 up{ view.m[0][1], view.m[1][1], view.m[2][1] };
	Vector3 forward{ view.m[0][2], view.m[1][2], view.m[2][2] };

	if (!FlattenAndNormalize(right)) {
		right = { 1.0f, 0.0f, 0.0f };
	}

	// 真下を向くカメラでは「上」が水平方向に残る。
	// 水平に前を向くカメラでは「上」がYに潰れるので、前方向で代用する
	if (!FlattenAndNormalize(up)) {
		up = forward;
		if (!FlattenAndNormalize(up)) {
			up = { 0.0f, 0.0f, 1.0f };
		}
	}

	moveRight_ = right;
	moveUp_ = up;
}

void Player::Initialize(Model *model) {
	assert(model);
	model_ = model;

	// ワールド変換の初期化(Y座標は0のまま使う)
	worldTransform_.Initialize();
	worldTransform_.translation_ = { 0.0f, 0.0f, 0.0f };
}

void Player::Update() {
	// 無敵時間のカウントダウン
	if (invincibleTimer_ > 0) {
		--invincibleTimer_;
	}

	Move();

	// ロックオン中は、移動後の位置から対象の方を向く
	FaceLockOnTarget();

	// 弾の発射と更新(入力が無効でも、飛んでいる弾は更新し続ける)
	Fire();
	UpdateBullets();

	// Y座標は常に0
	worldTransform_.translation_.y = 0.0f;

	// アフィン変換行列を計算して転送
	worldTransform_.matWorld_ = MakeAffineMatrix(
		worldTransform_.scale_,
		worldTransform_.rotation_,
		worldTransform_.translation_
	);
	worldTransform_.TransferMatrix();
}

void Player::Draw(const Camera &camera) {
	// 弾
	for (const auto &bullet : bullets_) {
		bullet->Draw(camera);
	}

	// プレイヤー本体(無敵中は点滅させる)
	if (invincibleTimer_ > 0 && (invincibleTimer_ / 4) % 2 == 0) {
		return;
	}
	model_->Draw(worldTransform_, camera);
}

void Player::OnHit() {
	// 無敵時間中・撃破後は無視する
	if (invincibleTimer_ > 0 || IsDead()) {
		return;
	}

	--hp_;
	invincibleTimer_ = kInvincibleFrames;
}

void Player::Fire() {
	// 連射間隔のカウントダウン
	if (fireTimer_ > 0) {
		--fireTimer_;
	}

	if (!inputEnabled_) {
		return;
	}

	// スペースキーが押されていて、撃てる状態なら発射
	if (!Input::GetInstance()->PushKey(DIK_SPACE) || fireTimer_ > 0) {
		return;
	}
	fireTimer_ = fireInterval_;

	// プレイヤーの少し前方から、向いている方向へ飛ばす
	const Vector3 position{
		worldTransform_.translation_.x + facingDir_.x * bulletSpawnOffset_,
		worldTransform_.translation_.y,
		worldTransform_.translation_.z + facingDir_.z * bulletSpawnOffset_
	};
	const Vector3 velocity{
		facingDir_.x * bulletSpeed_,
		0.0f,
		facingDir_.z * bulletSpeed_
	};

	auto bullet = std::make_unique<PlayerBullet>();
	bullet->Initialize(model_, position, velocity, worldTransform_.rotation_.y);
	bullets_.push_back(std::move(bullet));
}

void Player::FaceLockOnTarget() {
	if (!isLockedOn_) {
		return;
	}

	const float dx = lockOnTarget_.x - worldTransform_.translation_.x;
	const float dz = lockOnTarget_.z - worldTransform_.translation_.z;
	const float length = std::sqrt(dx * dx + dz * dz);

	// 対象と重なっているときは、向きを変えない
	if (length < kEpsilon) {
		return;
	}

	facingDir_ = { dx / length, 0.0f, dz / length };
	worldTransform_.rotation_.y = std::atan2(dx, dz) + modelYawOffset_;
}

void Player::UpdateBullets() {
	for (auto &bullet : bullets_) {
		bullet->Update();
	}

	// 寿命が尽きた弾を削除
	bullets_.remove_if([](const std::unique_ptr<PlayerBullet> &bullet) {
		return bullet->IsDead();
		});
}

void Player::Move() {
	velocity_ = { 0.0f, 0.0f, 0.0f };

	if (!inputEnabled_) {
		return;
	}

	Input *input = Input::GetInstance();

	// 入力方向(-1, 0, 1)
	// dirX: 画面の右が +、dirZ: 画面の上が +(ワールド方向への変換は下で行う)
	float dirX = 0.0f;
	float dirZ = 0.0f;

	if (input->PushKey(DIK_W) || input->PushKey(DIK_UP)) {
		dirZ += 1.0f;
	}
	if (input->PushKey(DIK_S) || input->PushKey(DIK_DOWN)) {
		dirZ -= 1.0f;
	}
	if (input->PushKey(DIK_D) || input->PushKey(DIK_RIGHT)) {
		dirX += 1.0f;
	}
	if (input->PushKey(DIK_A) || input->PushKey(DIK_LEFT)) {
		dirX -= 1.0f;
	}

	// 入力がなければ移動しない
	const float length = std::sqrt(dirX * dirX + dirZ * dirZ);
	if (length < kEpsilon) {
		return;
	}

	// 画面基準の入力方向を、ワールド座標(XZ)の方向へ変換する
	const float worldX = moveRight_.x * dirX + moveUp_.x * dirZ;
	const float worldZ = moveRight_.z * dirX + moveUp_.z * dirZ;

	const float worldLength = std::sqrt(worldX * worldX + worldZ * worldZ);
	if (worldLength < kEpsilon) {
		return;
	}

	// 正規化して、斜めでも上下左右と同じ速度にする
	velocity_.x = worldX / worldLength * speed_;
	velocity_.z = worldZ / worldLength * speed_;

	// Shift を押している間は向きと発射方向を固定する(移動は通常どおり行う)
	const bool isFacingLocked =
		input->PushKey(DIK_LSHIFT) || input->PushKey(DIK_RSHIFT);

	// (ロックオン中は FaceLockOnTarget が向きを決めるので、ここでは変えない)
	if (!isFacingLocked && !isLockedOn_) {
		// 最後に入力した方向へ向きを合わせる
		// (Y軸回転 0 が +Z 向きのモデルを想定。入力がない間は直前の向きを保つ)
		worldTransform_.rotation_.y = std::atan2(worldX, worldZ) + modelYawOffset_;

		// 弾の発射方向として保存(モデルの向き補正とは独立)
		facingDir_ = { worldX / worldLength, 0.0f, worldZ / worldLength };
	}

	worldTransform_.translation_.x += velocity_.x;
	worldTransform_.translation_.z += velocity_.z;

	// 移動可能範囲内に収める(カメラの範囲と合わせて画面外へ出さない)
	worldTransform_.translation_.x =
		std::clamp(worldTransform_.translation_.x, areaLeft_, areaRight_);
	worldTransform_.translation_.z =
		std::clamp(worldTransform_.translation_.z, areaBottom_, areaTop_);

	// 円形の範囲にも収める(縁を越えたら、中心から見た同じ方向のまま縁まで戻す)
	if (useCircle_) {
		const float dx = worldTransform_.translation_.x - circleCenterX_;
		const float dz = worldTransform_.translation_.z - circleCenterZ_;
		const float distance = std::sqrt(dx * dx + dz * dz);

		if (distance > circleRadius_ && distance > kEpsilon) {
			const float scale = circleRadius_ / distance;
			worldTransform_.translation_.x = circleCenterX_ + dx * scale;
			worldTransform_.translation_.z = circleCenterZ_ + dz * scale;
		}
	}
}