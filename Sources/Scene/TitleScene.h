#pragma once
#include "KamataEngine.h"
#include "IScene.h"

#include <memory>

class GameCameraManager;
class Skydome;

class TitleScene : public IScene {
public:
    TitleScene();
    ~TitleScene() override;

    // 初期化
    void Initialize() override;

    // 更新
    void Update() override;

    // 描画
    void Draw() override;

private:
    // タイトル画面の初期化
    void InitializeObjects();

    // 入力処理
    void HandleInput();

private:
    // カメラ
    std::unique_ptr<GameCameraManager> cameraManager_;

    // スカイドーム
    std::unique_ptr<Skydome> skydome_;
    KamataEngine::Model *modelSkydome_ = nullptr;
};