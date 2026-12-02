#include "Boss.h"
#include "Math/Matrix.h"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace KamataEngine;

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kDegToRad = kPi / 180.0f;
} // namespace

void Boss::Initialize(
	Model *model,
	Model *laserModel,
	Model *bulletModel,
	const Vector3 &position
) {
	assert(model);
	assert(laserModel);
	assert(bulletModel);
	laserModel_ = laserModel;
	bulletModel_ = bulletModel;

	startDelay_ = kStartDelayFrames;
	slashFromRight_ = true;
	ringOffsetDeg_ = 0.0f;
	lasers_.clear();
	bullets_.clear();

	// 本体とコア(モデルは仮置きで同じものを使い、大きさだけ変える)
	body_.Initialize(model, kBodyScale, kBodyRadius, kBodyMaxHP);
	for (BossPart &core : cores_) {
		core.Initialize(model, kCoreScale, kCoreRadius, kCoreMaxHP);
	}

	position_ = position;
	yaw_ = 0.0f;
	targetPosition_ = position;

	BuildBehaviorTree();
	UpdateParts();
}

void Boss::BuildBehaviorTree() {
	using namespace BT;

	// ---- 行動(葉ノード)----
	auto aimed3Way = [this]() { FireAimedFan(3, 15.0f, 0.5f); };
	auto aimed5Way = [this]() { FireAimedFan(5, 12.0f, 0.55f); };
	auto ring = [this]() { FireRing(16, 0.4f); };
	auto slash = [this]() { FireSlash(); };

	// 横薙ぎを撃った後、跡が残っている間に次の攻撃へ移る待ち時間
	const int slashWait = kSlashWarningFrames + 20;

	// ---- 通常時 ----
	//   自機狙い3-way を3連射 → 少し待つ → 横薙ぎ → 待つ
	NodePtr normalPhase = MakeSequence(
		MakeRepeat(3, MakeSequence(MakeDo(aimed3Way), MakeWait(30))),
		MakeWait(30),
		MakeDo(slash),
		MakeWait(slashWait),
		MakeWait(30)
	);

	// ---- 体力が半分以下 ----
	//   横薙ぎ → 円形弾を2回 → 自機狙い5-way を3連射 → 待つ
	NodePtr enragedPhase = MakeSequence(
		MakeCondition([this]() { return IsEnraged(); }),
		MakeDo(slash),
		MakeWait(slashWait),
		MakeRepeat(2, MakeSequence(MakeDo(ring), MakeWait(30))),
		MakeRepeat(3, MakeSequence(MakeDo(aimed5Way), MakeWait(15))),
		MakeWait(45)
	);

	// 上にあるものほど優先。体力が半分を切ると enragedPhase が成立し、
	// 実行中だった通常時の行動を中断して切り替わる
	behaviorTree_ = MakeSelector(std::move(enragedPhase), std::move(normalPhase));
}

void Boss::Update(const Vector3 &targetPosition) {
	targetPosition_ = targetPosition;

	// 撃破後は、残っている攻撃も消して何もしない
	if (IsDead()) {
		lasers_.clear();
		bullets_.clear();
		return;
	}

	// 動き(常にプレイヤーの方を向き、距離を保つ)
	UpdateMovement();
	UpdateParts();

	// 行動の木(戦闘開始から少し待ってから動かす)
	if (startDelay_ > 0) {
		--startDelay_;
	} else {
		const BT::Status status = behaviorTree_->Tick();

		// 木が最後まで終わったら、最初からやり直す
		if (status != BT::Status::kRunning) {
			behaviorTree_->Reset();
		}
	}

	// レーザーの更新と、消えたレーザーの削除
	for (auto &laser : lasers_) {
		laser->Update();
	}
	lasers_.remove_if([](const std::unique_ptr<Laser> &laser) {
		return laser->IsDead();
	});

	// 弾の更新と、ステージの外へ出た弾・消えた弾の削除
	const float limit = arenaRadius_ + 10.0f;
	for (auto &bullet : bullets_) {
		bullet->Update();

		const float dx = bullet->GetPosition().x - arenaCenter_.x;
		const float dz = bullet->GetPosition().z - arenaCenter_.z;
		if (dx * dx + dz * dz > limit * limit) {
			bullet->OnHit();
		}
	}
	bullets_.remove_if([](const std::unique_ptr<BossBullet> &bullet) {
		return bullet->IsDead();
	});
}

void Boss::UpdateMovement() {
	Vector3 &position = position_;

	// プレイヤーから見たボスの方向(角度)
	float dx = position.x - targetPosition_.x;
	float dz = position.z - targetPosition_.z;
	if (dx * dx + dz * dz < 1e-6f) {
		dx = 0.0f;
		dz = 1.0f;
	}
	const float baseAngle = std::atan2(dz, dx);

	// 「プレイヤーから keepDistance_ 離れていて、かつステージ内に収まる」位置のうち、
	// 現在の角度に最も近いものを探す(右回り・左回りに10度ずつずらして試す)
	const float limit = (std::max)(arenaRadius_ - kBodyRadius, 0.0f);
	constexpr int kSteps = 18;
	constexpr float kStepAngle = kPi / static_cast<float>(kSteps);

	Vector3 desired = position;
	bool found = false;

	for (int i = 0; i <= kSteps && !found; ++i) {
		for (int sign = 1; sign >= -1; sign -= 2) {
			// 角度のずれが0のときは、右回り・左回りを区別しない
			if (i == 0 && sign == -1) {
				break;
			}

			const float angle = baseAngle + static_cast<float>(sign * i) * kStepAngle;
			const Vector3 candidate{
				targetPosition_.x + std::cos(angle) * keepDistance_,
				0.0f,
				targetPosition_.z + std::sin(angle) * keepDistance_
			};

			const float ox = candidate.x - arenaCenter_.x;
			const float oz = candidate.z - arenaCenter_.z;
			if (ox * ox + oz * oz <= limit * limit) {
				desired = candidate;
				found = true;
				break;
			}
		}
	}

	// どの角度でも収まらないとき(距離がステージに対して大きすぎる場合)は、
	// ステージの内側に寄せるだけにする
	if (!found) {
		desired = ClampToArena(position);
	}

	// 目標の位置へ、最大速度までで近づく
	const float mx = desired.x - position.x;
	const float mz = desired.z - position.z;
	const float distance = std::sqrt(mx * mx + mz * mz);
	if (distance > 1e-4f) {
		const float step = (std::min)(distance, moveSpeed_);
		position.x += mx / distance * step;
		position.z += mz / distance * step;
	}

	// 念のため、ステージの内側に収める
	position = ClampToArena(position);

	// プレイヤーの方を向く(Y軸回転 0 が +Z 向きのモデルを想定)
	yaw_ = std::atan2(targetPosition_.x - position.x, targetPosition_.z - position.z);
}

void Boss::UpdateParts() {
	// コアが残っている間、本体はダメージを受けない
	body_.SetInvulnerable(!AreCoresDestroyed());
	body_.SetPose(position_, yaw_);

	// コアは本体の左右に付き、本体の向きに合わせて回る
	// (向き yaw のとき、本体から見た右方向は (cos yaw, 0, -sin yaw))
	const float rightX = std::cos(yaw_);
	const float rightZ = -std::sin(yaw_);
	const float side[2] = { 1.0f, -1.0f };

	for (int i = 0; i < 2; ++i) {
		cores_[i].SetPose(
			Vector3{
				position_.x + rightX * kCoreOffset * side[i],
				position_.y,
				position_.z + rightZ * kCoreOffset * side[i]
			},
			yaw_
		);
	}

	body_.Update();
	for (BossPart &core : cores_) {
		core.Update();
	}
}

int Boss::GetAliveCoreCount() const {
	int count = 0;
	for (const BossPart &core : cores_) {
		if (!core.IsDead()) {
			++count;
		}
	}
	return count;
}

std::vector<BossPart *> Boss::GetTargets() {
	std::vector<BossPart *> targets;

	if (!body_.IsDead()) {
		targets.push_back(&body_);
	}
	for (BossPart &core : cores_) {
		if (!core.IsDead()) {
			targets.push_back(&core);
		}
	}

	return targets;
}

Vector3 Boss::ClampToArena(const Vector3 &position) const {
	const float limit = (std::max)(arenaRadius_ - kBodyRadius, 0.0f);

	const float dx = position.x - arenaCenter_.x;
	const float dz = position.z - arenaCenter_.z;
	const float distance = std::sqrt(dx * dx + dz * dz);

	if (distance <= limit || distance < 1e-6f) {
		return position;
	}

	// 中心から見た同じ方向のまま、縁の内側へ戻す
	const float scale = limit / distance;
	return Vector3{
		arenaCenter_.x + dx * scale,
		position.y,
		arenaCenter_.z + dz * scale
	};
}

void Boss::Draw(const Camera &camera) {
	for (const auto &laser : lasers_) {
		laser->Draw(camera);
	}
	for (const auto &bullet : bullets_) {
		bullet->Draw(camera);
	}

	// 撃破後は何も描画しない(撃破済みのパーツは Draw の中で飛ばされる)
	if (IsDead()) {
		return;
	}

	for (BossPart &core : cores_) {
		core.Draw(camera);
	}
	body_.Draw(camera);
}

void Boss::FireSlash() {
	// ステージの外側の、右端から左端へ、または左端から右端へ(交互)
	const float edge = arenaRadius_ + 10.0f;
	const float beginX = arenaCenter_.x + (slashFromRight_ ? edge : -edge);
	const float angleDeg = slashFromRight_ ? 180.0f : 0.0f;
	slashFromRight_ = !slashFromRight_;

	// 端から端までの距離を、伸びるフレーム数で割った「1フレームあたりの伸び」
	const float totalLength = edge * 2.0f;
	const float span = totalLength / static_cast<float>(kSlashExtendFrames);

	// プレイヤーのZ座標の高さへ撃つ
	LaserParams params;
	params.position = { beginX, 0.0f, targetPosition_.z };
	params.initialLength = 0.0f;
	params.width = kSlashWidth;
	params.delay = kSlashWarningFrames;
	params.lifeFrames = kSlashExtendFrames + kSlashStayFrames;
	params.warningLength = totalLength;

	std::vector<LaserKeyframe> keyframes;

	// 実体化してすぐ、角度 angleDeg の向きに毎フレーム span ずつ伸ばす
	LaserKeyframe extend;
	extend.frame = 0;
	extend.angleDeg = angleDeg;
	extend.lengthVelocity = span;
	keyframes.push_back(extend);

	// 伸びきったら、長さの変化を止める(角度は引き継ぐ)
	LaserKeyframe stop;
	stop.frame = kSlashExtendFrames;
	stop.angleDeg = std::nullopt;
	keyframes.push_back(stop);

	auto laser = std::make_unique<Laser>();
	laser->Initialize(laserModel_, params, std::move(keyframes));
	lasers_.push_back(std::move(laser));
}

void Boss::FireAimedFan(int wayCount, float spreadDeg, float speed) {
	const Vector3 &position = position_;

	// プレイヤーへの角度(0度が +X、90度が +Z)
	const float aimAngle = std::atan2(
		targetPosition_.z - position.z,
		targetPosition_.x - position.x
	);

	// 狙いを中心に、左右へ spreadDeg ずつ広げて並べる
	for (int i = 0; i < wayCount; ++i) {
		const float offset =
			(static_cast<float>(i) - static_cast<float>(wayCount - 1) * 0.5f) * spreadDeg * kDegToRad;
		const float angle = aimAngle + offset;

		auto bullet = std::make_unique<BossBullet>();
		bullet->Initialize(
			bulletModel_,
			position,
			{ std::cos(angle) * speed, 0.0f, std::sin(angle) * speed }
		);
		bullets_.push_back(std::move(bullet));
	}
}

void Boss::FireRing(int count, float speed) {
	const Vector3 &position = position_;

	for (int i = 0; i < count; ++i) {
		const float angle =
			(ringOffsetDeg_ + 360.0f * static_cast<float>(i) / static_cast<float>(count)) * kDegToRad;

		auto bullet = std::make_unique<BossBullet>();
		bullet->Initialize(
			bulletModel_,
			position,
			{ std::cos(angle) * speed, 0.0f, std::sin(angle) * speed }
		);
		bullets_.push_back(std::move(bullet));
	}

	// 次に撃つときは、弾と弾の間の半分だけ回して、隙間の位置を変える
	ringOffsetDeg_ += 180.0f / static_cast<float>(count);
}
