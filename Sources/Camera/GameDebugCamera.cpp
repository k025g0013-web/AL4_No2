#include "GameDebugCamera.h"

#include <algorithm>
#include <numbers>
#include <cmath>

using namespace KamataEngine;

namespace {
    constexpr float kMinPitch = -std::numbers::pi_v<float> / 2.0f;
    constexpr float kMaxPitch = std::numbers::pi_v<float>  / 2.0f;
}

void GameDebugCamera::Initialize() {
    camera_.farZ = 2000.0f;
    camera_.Initialize();

    camera_.translation_ = homeTranslation_;
    camera_.rotation_ = homeRotation_;
    camera_.UpdateMatrix();
}

void GameDebugCamera::SetTransform(
    const Vector3 &translation,
    const Vector3 &rotation
) {
    homeTranslation_ = translation;
    homeRotation_ = rotation;

    camera_.translation_ = translation;
    camera_.rotation_ = rotation;
    camera_.UpdateMatrix();
}

void GameDebugCamera::Update() {
    Input *input = Input::GetInstance();

    if (input->TriggerKey(DIK_R)) {
        camera_.translation_ = homeTranslation_;
        camera_.rotation_ = homeRotation_;
    }

    UpdateRotation();
    UpdateMovement();

    camera_.UpdateMatrix();
}

void GameDebugCamera::UpdateRotation() {
    Input *input = Input::GetInstance();

    if (input->PushKey(DIK_LEFT)) {
        camera_.rotation_.y -= rotateSpeed_;
    }
    if (input->PushKey(DIK_RIGHT)) {
        camera_.rotation_.y += rotateSpeed_;
    }
    if (input->PushKey(DIK_UP)) {
        camera_.rotation_.x -= rotateSpeed_;
    }
    if (input->PushKey(DIK_DOWN)) {
        camera_.rotation_.x += rotateSpeed_;
    }

    camera_.rotation_.x =
        std::clamp(camera_.rotation_.x, kMinPitch, kMaxPitch);
}

void GameDebugCamera::UpdateMovement() {
    Input *input = Input::GetInstance();

    float speed = moveSpeed_;
    if (input->PushKey(DIK_LSHIFT) || input->PushKey(DIK_RSHIFT)) {
        speed *= fastMultiplier_;
    }

    const float yaw = camera_.rotation_.y;
    const Vector3 forward{ std::sin(yaw), 0.0f, std::cos(yaw) };
    const Vector3 right{ std::cos(yaw), 0.0f, -std::sin(yaw) };

    Vector3 move{ 0.0f, 0.0f, 0.0f };

    if (input->PushKey(DIK_W)) {
        move.x += forward.x;
        move.z += forward.z;
    }
    if (input->PushKey(DIK_S)) {
        move.x -= forward.x;
        move.z -= forward.z;
    }
    if (input->PushKey(DIK_D)) {
        move.x += right.x;
        move.z += right.z;
    }
    if (input->PushKey(DIK_A)) {
        move.x -= right.x;
        move.z -= right.z;
    }
    if (input->PushKey(DIK_E)) {
        move.y += 1.0f;
    }
    if (input->PushKey(DIK_Q)) {
        move.y -= 1.0f;
    }

    camera_.translation_.x += move.x * speed;
    camera_.translation_.y += move.y * speed;
    camera_.translation_.z += move.z * speed;
}