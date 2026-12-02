#include "PlayerBullet.h"
#include "Math/Matrix.h"

#include <cassert>

using namespace KamataEngine;

void PlayerBullet::Initialize(Model *model, const Vector3 &position, const Vector3 &velocity, float yaw) {
	assert(model);
	model_ = model;
	velocity_ = velocity;

	// ワールド変換の初期化
	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.rotation_.y = yaw;

	worldTransform_.scale_ = { 0.4f, 0.4f, 0.4f };
}

void PlayerBullet::Update() {
	// 寿命
	if (--lifeTimer_ <= 0) {
		isDead_ = true;
		return;
	}

	worldTransform_.translation_.x += velocity_.x;
	worldTransform_.translation_.y += velocity_.y;
	worldTransform_.translation_.z += velocity_.z;

	// worldTransform
	worldTransform_.matWorld_ = MakeAffineMatrix(
		worldTransform_.scale_,
		worldTransform_.rotation_,
		worldTransform_.translation_
	);
	worldTransform_.TransferMatrix();
}

void PlayerBullet::Draw(const Camera &camera) {
	model_->Draw(worldTransform_, camera);
}