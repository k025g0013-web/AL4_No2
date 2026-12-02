#include "TitleScene.h"
#include "Asset/AssetManager.h"
#include "Camera/GameCameraManager.h"
#include "Objects/Skydome/Skydome.h"

using namespace KamataEngine;

TitleScene::TitleScene() = default;
TitleScene::~TitleScene() = default;

void TitleScene::Initialize() {
    InitializeObjects();
}

void TitleScene::Update() {
    HandleInput();

    // カメラ(F1 でデバッグカメラ切り替え)
    cameraManager_->Update();

    skydome_->Update();
}

void TitleScene::Draw() {
    Model::PreDraw();
    // 有効なカメラを毎フレーム渡す(切り替えに追従するため)
    skydome_->Draw(cameraManager_->GetCamera());
    Model::PostDraw();
}

// タイトル画面の初期化
void TitleScene::InitializeObjects() {
    // カメラ
    cameraManager_ = std::make_unique<GameCameraManager>();
    cameraManager_->Initialize();

    cameraManager_->GetNormalCamera().SetPose(
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }
    );

    // スカイドーム
    modelSkydome_ = AssetManager::GetInstance()->GetModel("skydome");
    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize(modelSkydome_);
}

// 入力処理
void TitleScene::HandleInput() {
    // スタートボタンが押されたら
    if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {

        // ゲームシーンへの遷移を要求
        RequestSceneChange(SceneType::kGame);
    }
}