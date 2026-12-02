#include "GameOverScene.h"

#include "Asset/AssetManager.h"

using namespace KamataEngine;

void GameOverScene::Initialize() {
    // カメラ
    cameraManager_ = std::make_unique<GameCameraManager>();
    cameraManager_->Initialize();

    cameraManager_->GetNormalCamera().SetPose(
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }
    );

    // スカイドーム
    Model *model = AssetManager::GetInstance()->GetModel("skydome");

    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize(model);
}

void GameOverScene::Update() {
    // スペースキーでタイトル
    if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
        RequestSceneChange(SceneType::kTitle);
    }

    // カメラ更新
    cameraManager_->Update();

    // スカイドーム更新
    skydome_->Update();
}

void GameOverScene::Draw() {
    Model::PreDraw();
    skydome_->Draw(cameraManager_->GetCamera());
    Model::PostDraw();
}