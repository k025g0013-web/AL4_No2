#include "BossPart.h"
#include "Math/Matrix.h"

#include <algorithm>
#include <cassert>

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

	worldTransform_.Initialize();
}

void BossPart::SetPose(const Vector3 &position, float yaw) {
	worldTransform_.translation_ = position;
	worldTransform_.rotation_.y = yaw;
}

void BossPart::Update() {
	// 被弾演出(一瞬だけ膨らむ)
	float scale = baseScale_;
	if (hitTimer_ > 0) {
		scale *= 1.0f + 0.1f * static_cast<float>(hitTimer_) / static_cast<float>(kHitFlashFrames);
		--hitTimer_;
	}
	worldTransform_.scale_ = { scale, scale, scale };

	worldTransform_.matWorld_ = MakeAffineMatrix(
		worldTransform_.scale_,
		worldTransform_.rotation_,
		worldTransform_.translation_
	);
	worldTransform_.TransferMatrix();
}

void BossPart::Draw(const Camera &camera) {
	if (IsDead()) {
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
