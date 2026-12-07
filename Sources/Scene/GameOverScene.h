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

    // テキストアニメーション
    void UpdateText();

private:
    // カメラ
    std::unique_ptr<GameCameraManager> cameraManager_;

    // スカイドーム
    std::unique_ptr<Skydome> skydome_;

    // スプライト
    std::unique_ptr<KamataEngine::Sprite> gameOverText_;

    // テキストアニメーション
    float animationTime_ = 0.0f;

    static constexpr float kTextBaseY = 250.0f;
    static constexpr float kTextAmplitude = 8.0f;
    static constexpr float kTextPeriod = 2.0f;
};