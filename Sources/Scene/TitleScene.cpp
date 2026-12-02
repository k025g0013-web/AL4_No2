#include "TitleScene.h"

#include "Asset/AssetManager.h"

using namespace KamataEngine;

// デストラクタ
TitleScene::~TitleScene() = default;

// 初期化
void TitleScene::Initialize() {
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

// 更新
void TitleScene::Update() {
    // スペースキーでゲーム開始
    if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
        RequestSceneChange(SceneType::kGame);
    }

    // カメラ更新
    cameraManager_->Update();

    // スカイドーム更新
    skydome_->Update();
}

// 描画
void TitleScene::Draw() {
    Model::PreDraw();
    skydome_->Draw(cameraManager_->GetCamera());
    Model::PostDraw();
}