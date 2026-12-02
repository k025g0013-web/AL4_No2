#pragma once
#include "IScene.h"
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
    // カメラ
    std::unique_ptr<GameCameraManager> cameraManager_;

    // スカイドーム
    std::unique_ptr<Skydome> skydome_;
};