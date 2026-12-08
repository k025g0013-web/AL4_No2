#include "Laser.h"
#include "Math/Matrix.h"
#include "Audio/SeManager.h"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace KamataEngine;

namespace {
	constexpr float kDegToRad = 3.14159265f / 180.0f;
	constexpr float kWarningWidth = 0.2f;     // 予告線の幅
	constexpr float kLaserThickness = 0.3f;   // 高さ方向(Y)の厚み
} // namespace

void Laser::Initialize(
	Model *model,
	const LaserParams &params,
	std::vector<LaserKeyframe> keyframes
) {
	assert(model);
	model_ = model;
	params_ = params;
	keyframes_ = std::move(keyframes);

	position_ = params_.position;
	length_ = params_.initialLength;
	width_ = params_.width;

	// frame 0 の設定に角度があれば、予告線にもその角度を使う
	angleDeg_ = 0.0f;
	for (const LaserKeyframe &keyframe : keyframes_) {
		if (keyframe.frame == 0 && keyframe.angleDeg) {
			angleDeg_ = *keyframe.angleDeg;
		}
	}

	delayTimer_ = params_.delay;
	time_ = 0;
	phase_ = (delayTimer_ > 0) ? Phase::kWarning : Phase::kActive;
	if (phase_ == Phase::kActive) {
		SeManager::Play(Se::kBossLaser); // 予告線なしで、すぐ実体化する場合
	}

	worldTransform_.Initialize();
	UpdateTransform();
}

void Laser::Update() {
	if (phase_ == Phase::kDead) {
		return;
	}

	// 予告線の間は、遅延が終わるまで待つ
	if (phase_ == Phase::kWarning) {
		if (--delayTimer_ > 0) {
			UpdateTransform();
			return;
		}
		phase_ = Phase::kActive;
		SeManager::Play(Se::kBossLaser); // 予告線が終わり、当たり判定が出る瞬間
	}

	// 実体化後:設定の切り替え → 角度・長さ・設置点の更新
	ApplyKeyframes();

	angleDeg_ += angularVelocityDeg_;
	length_ = (std::max)(length_ + lengthVelocity_, 0.0f);

	const float moveRad = moveAngleDeg_ * kDegToRad;
	position_.x += std::cos(moveRad) * speed_;
	position_.z += std::sin(moveRad) * speed_;

	// 寿命が尽きたら消える
	if (++time_ >= params_.lifeFrames) {
		phase_ = Phase::kDead;
		return;
	}

	UpdateTransform();
}

void Laser::Draw(const Camera &camera) {
	if (phase_ == Phase::kDead) {
		return;
	}

	// 長さがほぼ0のときは描画しない
	if (worldTransform_.scale_.z < 0.01f) {
		return;
	}

	model_->Draw(worldTransform_, camera);
}

bool Laser::HitsCircle(const Vector3 &center, float radius) const {
	// レーザーを「設置点から角度方向へ length だけ伸びる線分」とみなし、
	// 円の中心から線分までの最短距離で判定する
	const float rad = angleDeg_ * kDegToRad;
	const float dirX = std::cos(rad);
	const float dirZ = std::sin(rad);

	const float toCenterX = center.x - position_.x;
	const float toCenterZ = center.z - position_.z;

	// 線分上で円の中心に最も近い点(設置点からの距離 t)
	const float t = std::clamp(toCenterX * dirX + toCenterZ * dirZ, 0.0f, length_);

	const float closestX = position_.x + dirX * t;
	const float closestZ = position_.z + dirZ * t;

	const float dx = center.x - closestX;
	const float dz = center.z - closestZ;
	const float reach = width_ * 0.5f + radius;

	return dx * dx + dz * dz <= reach * reach;
}

void Laser::ApplyKeyframes() {
	for (const LaserKeyframe &keyframe : keyframes_) {
		if (keyframe.frame != time_) {
			continue;
		}

		// 角度は nullopt なら現在の値を引き継ぐ
		if (keyframe.angleDeg) {
			angleDeg_ = *keyframe.angleDeg;
		}
		angularVelocityDeg_ = keyframe.angularVelocityDeg;
		lengthVelocity_ = keyframe.lengthVelocity;
		speed_ = keyframe.speed;
		moveAngleDeg_ = keyframe.moveAngleDeg;
	}
}

void Laser::UpdateTransform() {
	// 予告線の間は、細い線で最終的な長さを見せる
	const bool isWarning = (phase_ == Phase::kWarning);
	const float length = isWarning ? params_.warningLength : length_;
	const float width = isWarning ? kWarningWidth : width_;

	const float rad = angleDeg_ * kDegToRad;
	const float dirX = std::cos(rad);
	const float dirZ = std::sin(rad);

	// モデルは中心が原点なので、設置点と先端の中間に置く
	worldTransform_.translation_ = {
		position_.x + dirX * length * 0.5f,
		position_.y,
		position_.z + dirZ * length * 0.5f
	};

	// モデルの +Z を進行方向へ向ける
	worldTransform_.rotation_ = { 0.0f, std::atan2(dirX, dirZ), 0.0f };

	// モデルの半径を1とみなして、長さと幅に合わせて引き伸ばす
	worldTransform_.scale_ = { width * 0.5f, kLaserThickness, length * 0.5f };

	worldTransform_.matWorld_ = MakeAffineMatrix(
		worldTransform_.scale_,
		worldTransform_.rotation_,
		worldTransform_.translation_
	);
	worldTransform_.TransferMatrix();
}