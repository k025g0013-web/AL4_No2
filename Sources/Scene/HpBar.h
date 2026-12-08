#pragma once
#include "KamataEngine.h"
#include "Math/Easing.h"

#include <algorithm>
#include <memory>

// 画面に出す体力バー(white1x1 のスプライトを重ねて作る)
//   外枠(暗い色) → 背景 → ダメージの残像(明るい色) → 現在の体力(fillColor)
// 使い方:Initialize で作り、戦闘開始時に Reset、毎フレーム Update、Sprite::PreDraw 〜 PostDraw の間で Draw。
class HpBar {
public:
    void Initialize(
        uint32_t whiteTextureHandle,
        const KamataEngine::Vector2 &position, // バー本体(枠の内側)の左上
        const KamataEngine::Vector2 &size,     // バー本体の大きさ
        const KamataEngine::Vector4 &fillColor,
        const KamataEngine::Vector4 &trailColor = { 1.0f, 0.85f, 0.35f, 1.0f }) {

        position_ = position;
        size_ = size;

        auto create = [&](const KamataEngine::Vector2 &pos, const KamataEngine::Vector2 &sz, const KamataEngine::Vector4 &color) {
            std::unique_ptr<KamataEngine::Sprite> sprite(KamataEngine::Sprite::Create(whiteTextureHandle, pos));
            sprite->SetSize(sz);
            sprite->SetColor(color);
            return sprite;
        };

        back_ = create(position, size, { 0.18f, 0.18f, 0.18f, 1.0f });
        trail_ = create(position, size, trailColor);
        fill_ = create(position, size, fillColor);

        Reset(1.0f);
    }

    // 残像も含めて、その割合(0〜1)にそろえる(戦闘開始・再開時に使う)
    void Reset(float ratio) {
        ratio_ = std::clamp(ratio, 0.0f, 1.0f);
        trailRatio_ = ratio_;
        trailFrom_ = ratio_;
        trailTimer_ = 0;
        Apply();
    }

    // 毎フレーム呼ぶ。ratio = 現在の体力 / 最大体力
    void Update(float ratio) {
        ratio = std::clamp(ratio, 0.0f, 1.0f);

        if (ratio < ratio_) {
            // ダメージを受けた:いまの残像の位置から、新しい体力まで、少し待ってからイージングで縮める。
            // (縮んでいる途中で再び被弾しても、いまの位置から滑らかにつなぐ)
            trailFrom_ = trailRatio_;
            trailTimer_ = 0;
        }
        ratio_ = ratio;

        if (trailRatio_ <= ratio_) {
            // 回復したとき・縮みきったときは、体力にそろえる
            trailRatio_ = ratio_;
            trailFrom_ = ratio_;
        } else {
            ++trailTimer_;
            const float elapsed = static_cast<float>(trailTimer_ - kTrailDelayFrames);
            const float t = std::clamp(elapsed / static_cast<float>(kTrailDurationFrames), 0.0f, 1.0f);
            const float eased = Easing::Interpolate<float>(kTrailEasing, t, 0.0f, 1.0f);
            trailRatio_ = trailFrom_ + (ratio_ - trailFrom_) * eased;
        }

        Apply();
    }

    void Draw() {
        back_->Draw();
        if (trailRatio_ > 0.0f) {
            trail_->Draw();
        }
        if (ratio_ > 0.0f) {
            fill_->Draw();
        }
    }

private:
    void Apply() {
        trail_->SetSize({ size_.x * trailRatio_, size_.y });
        fill_->SetSize({ size_.x * ratio_, size_.y });
    }

    static constexpr float kBorder = 3.0f;       // 枠の太さ
    static constexpr int kTrailDelayFrames = 24;    // 被弾してから、残像が縮み始めるまでの時間(フレーム)
    static constexpr int kTrailDurationFrames = 40; // 縮むのにかける時間(フレーム)
    static constexpr EasingMode kTrailEasing = EasingMode::EaseInOutCubic; // 縮み方

    KamataEngine::Vector2 position_{};
    KamataEngine::Vector2 size_{};
    float ratio_ = 1.0f;
    float trailRatio_ = 1.0f; // いま表示している残像の割合
    float trailFrom_ = 1.0f;  // 縮み始めたときの残像の割合
    int trailTimer_ = 0;      // 被弾してからの経過フレーム

    std::unique_ptr<KamataEngine::Sprite> back_;
    std::unique_ptr<KamataEngine::Sprite> trail_;
    std::unique_ptr<KamataEngine::Sprite> fill_;
};
