#pragma once

#include "KamataEngine.h"

class GameDebugCamera {
public:
    void Initialize();
    void Update();

    void SetTransform(
        const KamataEngine::Vector3 &translation,
        const KamataEngine::Vector3 &rotation
    );

    const KamataEngine::Camera &GetCamera() const {
        return camera_;
    }

private:
    void UpdateRotation();
    void UpdateMovement();

private:
    KamataEngine::Camera camera_{};

    KamataEngine::Vector3 homeTranslation_{ 0.0f, 40.0f, 0.0f };
    KamataEngine::Vector3 homeRotation_{ 3.14159265f / 2.0f, 0.0f, 0.0f };

    float moveSpeed_ = 0.5f;
    float fastMultiplier_ = 3.0f;
    float rotateSpeed_ = 0.02f;
};