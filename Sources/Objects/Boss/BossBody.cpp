#include "BossBody.h"
#include "Math/Matrix.h"

#include <cassert>

using namespace KamataEngine;

void BossBody::Initialize(Model *model, const Vector3 &position, const Vector3 &scale) {
    assert(model);

    model_ = model;

    worldTransform_.Initialize();
    worldTransform_.translation_ = position;
    worldTransform_.rotation_ = {};
    worldTransform_.scale_ = scale;

    Update();
}

void BossBody::SetPose(
    const Vector3 &position, const Vector3 &rotation) {
    worldTransform_.translation_ = position;
    worldTransform_.rotation_ = rotation;
}

void BossBody::Update() {
    worldTransform_.matWorld_ = MakeAffineMatrix(
        worldTransform_.scale_,
        worldTransform_.rotation_,
        worldTransform_.translation_
    );

    worldTransform_.TransferMatrix();
}

void BossBody::Draw(const Camera &camera) {
    if (!model_) {
        return;
    }

    model_->Draw(worldTransform_, camera);
}