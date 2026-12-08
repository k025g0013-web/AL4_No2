#pragma once

#include "IScene.h"
#include "KamataEngine.h"

#include <memory>

#include "Camera/GameCameraManager.h"
#include "Objects/Skydome/Skydome.h"

class TitleScene : public IScene {
public:
    TitleScene() = default;
    ~TitleScene() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;

private:
    // メニュー項目
    enum class MenuItem {
        kStart,
        kExit,
    };

    // 初期化
    void InitializeObjects();
    void InitializeSprites();

    // メニュー操作
    void HandleInput();

    // タイトルロゴ
    void UpdateTitleLogo();
    // カーソル
    void StartCursorMove();
    void UpdateCursor();

private:
    // カメラ
    std::unique_ptr<GameCameraManager> cameraManager_;

    // スカイドーム
    std::unique_ptr<Skydome> skydome_;

    // スプライト
    std::unique_ptr<KamataEngine::Sprite> titleLogo_;
    std::unique_ptr<KamataEngine::Sprite> titleMenu_;
    std::unique_ptr<KamataEngine::Sprite> cursor_;

    // 選択中のメニュー
    MenuItem selectedItem_ = MenuItem::kStart;

    // メニューの座標
    static constexpr float kMenuX = 559.0f;
    static constexpr float kMenuY = 400.0f;

    // カーソルの座標
    static constexpr float kCursorX = 500.0f;
    static constexpr float kStartCursorY = 410.0f;
    static constexpr float kExitCursorY = 500.0f;

    // ロゴアニメーション
    float animationTime_ = 0.0f;
    static constexpr float kLogoAmplitude = 8.0f;
    static constexpr float kLogoPeriod = 2.0f;
    static constexpr float kLogoBaseY = 150.0f;
    static constexpr float kLogoX = 139.0f; // ロゴのX。生成時と毎フレームの更新で、同じ値を使う

    // カーソルアニメーション
    float cursorY_ = kStartCursorY;
    float cursorStartY_ = kStartCursorY;
    float cursorEndY_ = kStartCursorY;

    float cursorMoveTime_ = 0.0f;

    static constexpr float kCursorMoveDuration = 0.2f;
};