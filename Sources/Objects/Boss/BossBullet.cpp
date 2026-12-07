#include "BossBullet.h"
#include "Math/Matrix.h"

#include <cassert>
#include <cmath>

using namespace KamataEngine;

void BossBullet::Initialize(Model *model, const Vector3 &position, const Vector3 &velocity) {
	assert(model);
	model_ = model;
	velocity_ = velocity;

	// ワールド変換の初期化
	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.scale_ = { kScale, kScale, kScale };

	// 進行方向を向ける
	worldTransform_.rotation_.y = std::atan2(velocity_.x, velocity_.z);
}

void BossBullet::Update() {
	if (--lifeTimer_ <= 0) {
		isDead_ = true;
		return;
	}

	worldTransform_.translation_.x += velocity_.x;
	worldTransform_.translation_.y += velocity_.y;
	worldTransform_.translation_.z += velocity_.z;

	worldTransform_.matWorld_ = MakeAffineMatrix(
		worldTransform_.scale_,
		worldTransform_.rotation_,
		worldTransform_.translation_
	);
	worldTransform_.TransferMatrix();
}

void BossBullet::Draw(const Camera &camera) {
	model_->Draw(worldTransform_, camera);
}
