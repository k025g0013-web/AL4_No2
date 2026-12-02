
#pragma once

#include "KamataEngine.h"

#include <memory>

class WipeManager {
public:
    void Initialize();
    void Update();
    void Draw();

    // フェード開始
    void StartFadeOut();
    void StartFadeIn();

    // 完了判定
    bool IsFinished() const { return isFinished_; }

private:
    // スプライトの位置を更新
    void UpdatePosition();

private:
    std::unique_ptr<KamataEngine::Sprite> sprite_;

    // 画面サイズ
    static constexpr float kScreenWidth = 1280.0f;
    static constexpr float kScreenHeight = 720.0f;

    // 演出時間（秒ではなく30フレーム）
    static constexpr float kDuration = 30.0f;

    // 経過時間
    float timer_ = 0.0f;

    // スプライトのX座標
    float positionX_ = -kScreenWidth;

    // フェード方向
    bool isFadeIn_ = false;

    // 完了フラグ
    bool isFinished_ = true;
};