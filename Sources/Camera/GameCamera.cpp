#include "GameCamera.h"
#include "Math/Easing.h"

#include "Objects/Player/Player.h"

#include <algorithm>
#include <cmath>

using namespace KamataEngine;

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = kPi * 2.0f;

// 対象がプレイヤーとほぼ重なっているときは、向きを変えない
constexpr float kMinLockOnDistance = 0.5f;
} // namespace

void GameNormalCamera::Initialize() {
    camera_.farZ = 2000.0f;
    camera_.Initialize();

    // 斜め下を向く(ヨーが 0 のとき、+Z が画面の上方向になる)
    yaw_ = 0.0f;
    isLockedOn_ = false;
    lockOnBlend_ = 0.0f;
    camera_.rotation_ = { pitch_, yaw_, 0.0f };

    focus_ = { 0.0f, 0.0f, 0.0f };
    ApplyFocus();
}

void GameNormalCamera::SetPose(
    const Vector3 &translation,
    const Vector3 &rotation
) {
    camera_.translation_ = translation;
    camera_.rotation_ = rotation;
    camera_.UpdateMatrix();
}

void GameNormalCamera::Update() {
    if (target_ == nullptr) {
        return;
    }

    const WorldTransform &targetWorldTransform =
        target_->GetWorldTransform();

    // ロックオン中は対象が正面に来る向きへ、解除中は元の向きへ回る
    UpdateYaw(false);

    // ロックオンの度合いをなめらかに変える
    lockOnBlend_ += ((isLockedOn_ ? 1.0f : 0.0f) - lockOnBlend_) * kLockOnBlendRate;

    // 目標の注視点へなめらかに追従
    focus_ = Easing::Interpolate<Vector3>(
        EasingMode::Linear, interpolationRate_,
        focus_, CalcTargetFocus());

    // プレイヤーを画面内に収める(XZ平面)
    // ロック中は焦点を対象の方へずらすので、その分だけ余裕を広げる
    const float extra = kLockOnMaxShift * lockOnBlend_;

    focus_.x = std::clamp(
        focus_.x,
        targetWorldTransform.translation_.x + margin_.left - extra,
        targetWorldTransform.translation_.x + margin_.right + extra
    );

    focus_.z = std::clamp(
        focus_.z,
        targetWorldTransform.translation_.z + margin_.bottom - extra,
        targetWorldTransform.translation_.z + margin_.top + extra
    );

    // 注視点の移動範囲を制限(XZ平面)
    focus_.x = std::clamp(focus_.x, movableArea_.left, movableArea_.right);
    focus_.z = std::clamp(focus_.z, movableArea_.bottom, movableArea_.top);

    ApplyFocus();
}

void GameNormalCamera::Reset() {
    if (target_ == nullptr) {
        return;
    }

    const WorldTransform &targetWorldTransform =
        target_->GetWorldTransform();

    // 補間せずプレイヤーを見る位置へ即座に移動
    focus_ = {
        targetWorldTransform.translation_.x,
        0.0f,
        targetWorldTransform.translation_.z
    };

    focus_.x = std::clamp(focus_.x, movableArea_.left, movableArea_.right);
    focus_.z = std::clamp(focus_.z, movableArea_.bottom, movableArea_.top);

    // 向きも、ロックオンの度合いも、補間せずに合わせる
    yaw_ = 0.0f;
    UpdateYaw(true);
    lockOnBlend_ = isLockedOn_ ? 1.0f : 0.0f;
    ApplyFocus();
}

void GameNormalCamera::UpdateYaw(bool instant) {
    // 目標の向き:ロックオン中は「プレイヤーから対象への方向」が正面になる向き、
    // 解除中は 0(+Z が画面の上)
    float desiredYaw = 0.0f;

    if (isLockedOn_ && target_ != nullptr) {
        const Vector3 &playerPos = target_->GetWorldTransform().translation_;
        const float dx = lockOnTarget_.x - playerPos.x;
        const float dz = lockOnTarget_.z - playerPos.z;

        if (dx * dx + dz * dz > kMinLockOnDistance * kMinLockOnDistance) {
            desiredYaw = std::atan2(dx, dz);
        } else {
            desiredYaw = yaw_;
        }
    }

    if (instant) {
        yaw_ = desiredYaw;
        return;
    }

    // 最短の回り方で近づく(角度の差を -π〜π に収める)
    float diff = std::fmod(desiredYaw - yaw_ + kPi, kTwoPi);
    if (diff < 0.0f) {
        diff += kTwoPi;
    }
    diff -= kPi;

    // 近づく速さには上限を付ける(大きく回るときも、急に振られないようにする)
    yaw_ += std::clamp(diff * yawRate_, -kMaxYawStep, kMaxYawStep);

    // yaw_ も -π〜π に収めておく
    if (yaw_ > kPi) {
        yaw_ -= kTwoPi;
    } else if (yaw_ < -kPi) {
        yaw_ += kTwoPi;
    }
}

Vector3 GameNormalCamera::CalcTargetFocus() const {
    const Vector3 &playerPos = target_->GetWorldTransform().translation_;
    const Vector3 &velocity = target_->GetVelocity();

    // 移動方向に少し先行して映す
    Vector3 focus{
        playerPos.x + velocity.x * velocityBias_,
        0.0f,
        playerPos.z + velocity.z * velocityBias_
    };

    // ロック中は、プレイヤーと対象の両方が映るように、焦点を対象の方へずらす
    if (lockOnBlend_ > 0.0f) {
        float shiftX = (lockOnTarget_.x - playerPos.x) * kLockOnFocusBias;
        float shiftZ = (lockOnTarget_.z - playerPos.z) * kLockOnFocusBias;

        const float length = std::sqrt(shiftX * shiftX + shiftZ * shiftZ);
        if (length > kLockOnMaxShift) {
            shiftX *= kLockOnMaxShift / length;
            shiftZ *= kLockOnMaxShift / length;
        }

        focus.x += shiftX * lockOnBlend_;
        focus.z += shiftZ * lockOnBlend_;
    }

    return focus;
}

float GameNormalCamera::CalcBackDistance() const {
    // 真下(90度)なら離さない。それ以外は、注視点を見るために
    // 高さ / tan(見下ろし角) だけ、向いている方向の後ろへ離す
    constexpr float kHalfPi = kPi / 2.0f;
    if (pitch_ >= kHalfPi - 0.001f) {
        return 0.0f;
    }
    return height_ / std::tan(pitch_);
}

void GameNormalCamera::ApplyFocus() {
    // 向いている水平方向は (sin yaw, 0, cos yaw)。カメラはその後ろ側の上空に置く
    const float back = CalcBackDistance();

    camera_.rotation_ = { pitch_, yaw_, 0.0f };
    camera_.translation_ = {
        focus_.x - std::sin(yaw_) * back,
        height_,
        focus_.z - std::cos(yaw_) * back
    };

    camera_.UpdateMatrix();
}