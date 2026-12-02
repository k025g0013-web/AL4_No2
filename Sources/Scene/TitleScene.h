#pragma once
#include "IScene.h"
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
    // カメラ
    std::unique_ptr<GameCameraManager> cameraManager_;

    // スカイドーム
    std::unique_ptr<Skydome> skydome_;
};