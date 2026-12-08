#pragma once

#include "IScene.h"
#include "KamataEngine.h"

#include <memory>

#include "Camera/GameCameraManager.h"
#include "Objects/Skydome/Skydome.h"

class GameOverScene : public IScene {
public:
    GameOverScene() = default;
    ~GameOverScene() override = default;

    void Initialize() override;
    void Update() override;
    void Draw() override;

private:
    // 初期化
    void InitializeObjects();
    void InitializeSprites();

    // メニュー操作(リトライ / タイトル)
    void HandleInput();

    // テキストアニメーション
    void UpdateText();

    // カーソル
    void StartCursorMove();
    void UpdateCursor();

private:
    // メニュー項目
    enum class MenuItem {
        kRetry,
        kTitle,
    };

    // カメラ
    std::unique_ptr<GameCameraManager> cameraManager_;

    // スカイドーム
    std::unique_ptr<Skydome> skydome_;

    // スプライト
    std::unique_ptr<KamataEngine::Sprite> gameOverText_;
    std::unique_ptr<KamataEngine::Sprite> menu_;
    std::unique_ptr<KamataEngine::Sprite> cursor_;

    // 選択中のメニュー
    MenuItem selectedItem_ = MenuItem::kRetry;

    // 画面が出てから、決定を受け付けるまでの時間(フレーム)。
    // 死んだ瞬間に押していたキー(Space で射撃など)で、すぐ決定されないようにする
    static constexpr int kInputLockFrames = 30;
    int inputLockTimer_ = kInputLockFrames;

    // メニュー画像(133x175、リトライ / タイトル の2行)を kMenuScale 倍で、画面の中央に置く
    static constexpr float kMenuScale = 0.85f;
    static constexpr float kMenuWidth = 133.0f * kMenuScale;
    static constexpr float kMenuHeight = 175.0f * kMenuScale;
    static constexpr float kMenuX = (1280.0f - kMenuWidth) * 0.5f;
    static constexpr float kMenuY = 420.0f;

    // 元画像での、各行の中心のY(リトライ、タイトル)
    static constexpr float kRowCenterY[2] = { 50.5f, 131.0f };

    // カーソル(TitleScene と同じ画像・大きさ)。文字の左隣、行の中心に合わせる
    static constexpr float kCursorX = kMenuX - 59.0f;
    static constexpr float kCursorCenterOffset = 36.0f;
    static float CursorTargetY(MenuItem item) {
        return kMenuY + kRowCenterY[static_cast<int>(item)] * kMenuScale - kCursorCenterOffset;
    }

    // カーソルアニメーション
    float cursorY_ = 0.0f;
    float cursorStartY_ = 0.0f;
    float cursorEndY_ = 0.0f;
    float cursorMoveTime_ = 0.0f;
    static constexpr float kCursorMoveDuration = 0.2f;

    // テキストアニメーション
    float animationTime_ = 0.0f;

    static constexpr float kTextBaseY = 150.0f;
    static constexpr float kTextAmplitude = 8.0f;
    static constexpr float kTextPeriod = 2.0f;
};