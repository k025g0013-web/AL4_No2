#include "WipeManager.h"

#include "Asset/AssetManager.h"
#include "Math/Easing.h"

using namespace KamataEngine;

void WipeManager::Initialize() {
    // テクスチャ取得
    uint32_t textureHandle = AssetManager::GetInstance()->GetTextureHandle("white1x1.png");

    // スプライト生成
    sprite_ = std::unique_ptr<Sprite>(Sprite::Create(textureHandle, { -kScreenWidth, 0.0f }));

    sprite_->SetSize({ kScreenWidth, kScreenHeight });
    sprite_->SetColor({ 0.0f, 0.0f, 0.0f, 1.0f });
}

void WipeManager::Update() {
    if (isFinished_) {
        return;
    }

    timer_ += 1.0f;

    // 位置を更新
    UpdatePosition();

    // 終了判定
    if (timer_ >= kDuration) {
        timer_ = kDuration;
        isFinished_ = true;
    }
}

void WipeManager::Draw() {
    Sprite::PreDraw();
    sprite_->Draw();
    Sprite::PostDraw();
}

// フェードアウト開始
void WipeManager::StartFadeOut() {
    timer_ = 0.0f;
    positionX_ = kScreenWidth;

    isFadeIn_ = false;
    isFinished_ = false;

    UpdatePosition();
}

// フェードイン開始
void WipeManager::StartFadeIn() {
    timer_ = 0.0f;
    positionX_ = 0.0f;

    isFadeIn_ = true;
    isFinished_ = false;

    UpdatePosition();
}

// イージングによる位置更新
void WipeManager::UpdatePosition() {
    float t = timer_ / kDuration;

    if (isFadeIn_) {
        positionX_ = Easing::Interpolate<float>(
            EasingMode::EaseInOutCubic, t, 0.0f, -kScreenWidth);
    } else {
        positionX_ = Easing::Interpolate<float>(
            EasingMode::EaseInOutCubic, t, kScreenWidth, 0.0f);
    }

    sprite_->SetPosition({ positionX_, 0.0f });
}