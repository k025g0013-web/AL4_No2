#include "BossCore.h"
#include "BossBody.h"

#include <cmath>

using namespace KamataEngine;

void BossCore::Initialize(
    Model *model,
    float scale,
    float radius,
    int maxHP
) {
    BossPart::Initialize(model, scale, radius, maxHP);

    localOffset_ = {};
}

void BossCore::UpdateFromBody(
    const BossBody &body,
    const Vector3 &targetPosition
) {
    const Vector3 &bodyPosition = body.GetPosition();
    const Vector3 &bodyRotation = body.GetRotation();

    const Vector3 scaledOffset = localOffset_;

    const float yaw = bodyRotation.y;
    const float cosYaw = std::cos(yaw);
    const float sinYaw = std::sin(yaw);

    const Vector3 worldOffset = {
        scaledOffset.x * cosYaw + scaledOffset.z * sinYaw,
        scaledOffset.y,
        -scaledOffset.x * sinYaw + scaledOffset.z * cosYaw
    };

    const Vector3 worldPosition = {
        bodyPosition.x + worldOffset.x,
        bodyPosition.y + worldOffset.y,
        bodyPosition.z + worldOffset.z
    };

    // 身体に追従した位置を設定
    SetPose(worldPosition, {0, yaw, 0});

    // プレイヤーの方向を向く
    FaceToward(targetPosition);

    // BossPart側の被弾演出・行列更新
    BossPart::Update();
}