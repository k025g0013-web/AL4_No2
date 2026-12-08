#include "BossHand.h"
#include "BossBody.h"

#include "Math/Vector.h"
#include "Math/Matrix.h"

#include <algorithm>
#include <cmath>

using namespace KamataEngine;

void BossHand::Initialize(
    Model *model, float scale, float radius, int maxHP) {
    BossPart::Initialize(model, scale, radius, maxHP);

    localOffset_ = {};
    followEnabled_ = false;
    hasFollowPosition_ = false;
}

void BossHand::UpdateFromBody(
    const BossBody &body, const Vector3 &targetPosition
) {
    const Vector3 &bodyPosition = body.GetPosition();
    const Vector3 &bodyRotation = body.GetRotation();

    // 身体の回転・スケール行列を作成
    const Matrix4x4 rotationMatrix = MakeRotateMatrix(bodyRotation);

    const Vector3 scaledOffset = localOffset_;

    // 相対位置を回転
    const Vector3 worldOffset = TransformNormal(
        scaledOffset,
        rotationMatrix
    );

    // 身体から見た定位置
    Vector3 worldPosition = {
        bodyPosition.x + worldOffset.x,
        bodyPosition.y + worldOffset.y,
        bodyPosition.z + worldOffset.z
    };

    // プレイヤー追従中は、定位置ではなくプレイヤーの動きに合わせた位置へ(高さは定位置のまま)
    if (followEnabled_) {
        worldPosition = CalcFollowPosition(worldPosition, targetPosition);
    }

    // 回転は身体に合わせる
    SetPose(worldPosition, bodyRotation);

    // プレイヤーの方向を向く
    FaceToward(targetPosition);

    // 被弾演出・行列更新
    BossPart::Update();
}
Vector3 BossHand::CalcFollowPosition(
    const Vector3 &homePosition, const Vector3 &targetPosition
) {
    const FollowSetting &s = followSetting_;

    // 追従を始めるときは、定位置から動き出す
    if (!hasFollowPosition_) {
        followPosition_ = homePosition;
        hasFollowPosition_ = true;
    }

    // 目標地点:プレイヤーから見たボス(定位置)の方向から、左右へ sideAngle 開いた向きに、distance 離れた所。
    // 角度は X軸から Z軸へ向かって増えるので、プレイヤーがボスを向いたとき +side(右)は角度を減らす側。
    const float bossAngle = std::atan2(
        homePosition.z - targetPosition.z,
        homePosition.x - targetPosition.x);
    const float angle = bossAngle - s.side * s.sideAngle;

    Vector3 goal = {
        targetPosition.x + std::cos(angle) * s.distance,
        homePosition.y,
        targetPosition.z + std::sin(angle) * s.distance
    };

    // 動ける範囲(ステージの円の内側)に収める
    if (s.areaRadius > 0.0f) {
        const float rx = goal.x - s.areaCenter.x;
        const float rz = goal.z - s.areaCenter.z;
        const float r = std::sqrt(rx * rx + rz * rz);
        if (r > s.areaRadius) {
            const float k = s.areaRadius / r;
            goal.x = s.areaCenter.x + rx * k;
            goal.z = s.areaCenter.z + rz * k;
        }
    }

    // 目標地点へ向かって一定の速さで進む。近づいたら減速して、ぴったり止まる
    const float dx = goal.x - followPosition_.x;
    const float dz = goal.z - followPosition_.z;
    const float remaining = std::sqrt(dx * dx + dz * dz);
    if (remaining > 1e-4f) {
        const float slow = (s.slowRadius > 0.0f) ? (std::min)(1.0f, remaining / s.slowRadius) : 1.0f;
        const float step = (std::min)(s.maxSpeed * slow, remaining);
        followPosition_.x += dx / remaining * step;
        followPosition_.z += dz / remaining * step;
    }
    followPosition_.y = homePosition.y;

    return followPosition_;
}
