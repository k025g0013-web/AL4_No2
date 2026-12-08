#pragma once
#include "KamataEngine.h"

class BossBody {
public:
    BossBody() = default;
    ~BossBody() = default;

    void Initialize(
        KamataEngine::Model *model, 
        const KamataEngine::Vector3 &position, 
        const KamataEngine::Vector3 &scale
    );
    void Update();
    void Draw(const KamataEngine::Camera &camera);

    // Transform設定
    void SetPose(const KamataEngine::Vector3 &position, const KamataEngine::Vector3 &rotation);
    void SetScale(const KamataEngine::Vector3 &scale) { worldTransform_.scale_ = scale; }


    const KamataEngine::Vector3 &GetPosition() const {
        return worldTransform_.translation_;
    }

    const KamataEngine::Vector3 &GetRotation() const {
        return worldTransform_.rotation_;
    }

    const KamataEngine::Vector3 &GetScale() const {
        return worldTransform_.scale_;
    }

private:
    // ワールド変換データ
    KamataEngine::WorldTransform worldTransform_{};
    // モデル
    KamataEngine::Model *model_ = nullptr;
};