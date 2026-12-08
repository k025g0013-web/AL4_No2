#include "BossPart.h"
#include "Math/Matrix.h"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace KamataEngine;

void BossPart::Initialize(Model *model, float scale, float radius, int maxHP) {
	assert(model);
	model_ = model;

	baseScale_ = scale;
	radius_ = radius;
	maxHP_ = maxHP;
	hp_ = maxHP;
	invulnerable_ = false;
	hitTimer_ = 0;
	spinAngle_ = { 0.0f, 0.0f, 0.0f };
	visualScale_ = { 1.0f, 1.0f, 1.0f };
	rotationOffset_ = {};

	worldTransform_.Initialize();
}

void BossPart::SetPose(const Vector3 &position, const Vector3 &rotation) {
	worldTransform_.translation_ = position;
	worldTransform_.rotation_ = rotation;
}

void BossPart::FaceToward(const Vector3 &target) {
	const float dx = target.x - worldTransform_.translation_.x;
	const float dz = target.z - worldTransform_.translation_.z;

	// ほぼ重なっているときは、向きを変えない
	if (dx * dx + dz * dz < 1e-6f) {
		return;
	}

	// (Y軸回転 0 が +Z 向きのモデルを想定)
	worldTransform_.rotation_.y = std::atan2(dx, dz);
}

void BossPart::Update() {
	// 被弾演出(一瞬だけ膨らむ)
	float hitScale = 1.0f;
	if (hitTimer_ > 0) {
		hitScale += 0.1f * static_cast<float>(hitTimer_) / static_cast<float>(kHitFlashFrames);
		--hitTimer_;
	}
	worldTransform_.scale_ = {
		baseScale_ * visualScale_.x * hitScale,
		baseScale_ * visualScale_.y * hitScale,
		baseScale_ * visualScale_.z * hitScale
	};

	// 描画する位置だけ浮かせる(translation_ は変えない)
	Vector3 drawPosition = worldTransform_.translation_;
	drawPosition.y += hoverHeight_;

	// 自転ぶんを、向きに足して描画する(rotation_ 自体は変えない)
	spinAngle_.x += spinSpeed_.x;
	spinAngle_.y += spinSpeed_.y;
	spinAngle_.z += spinSpeed_.z;
	const Vector3 drawRotation = {
		worldTransform_.rotation_.x + rotationOffset_.x + spinAngle_.x,
		worldTransform_.rotation_.y + rotationOffset_.y + spinAngle_.y,
		worldTransform_.rotation_.z + rotationOffset_.z + spinAngle_.z
	};

	worldTransform_.matWorld_ = MakeAffineMatrix(
		worldTransform_.scale_,
		drawRotation,
		drawPosition
	);
	worldTransform_.TransferMatrix();
}

void BossPart::Draw(const Camera &camera) {
	// 撃破後・登場前(大きさがほぼ 0)は描画しない
	if (IsDead() || (visualScale_.x < 0.01f && visualScale_.y < 0.01f && visualScale_.z < 0.01f)) {
		return;
	}

	model_->Draw(worldTransform_, camera);
}

bool BossPart::OnHit(int damage) {
	if (IsDead()) {
		return false;
	}

	// 無敵中は、ダメージを受けずに少しだけ揺れる
	if (invulnerable_) {
		hitTimer_ = (std::max)(hitTimer_, kBlockedFlashFrames);
		return false;
	}

	hp_ = (std::max)(hp_ - damage, 0);
	hitTimer_ = kHitFlashFrames;
	return true;
}