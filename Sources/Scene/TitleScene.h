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

    // カーソル位置更新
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
    static constexpr float kCursorX = 515.0f;
    static constexpr float kStartCursorY = 409.0f;
    static constexpr float kExitCursorY = 530.0f;
};