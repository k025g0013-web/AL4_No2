#include "GameOverScene.h"

#include "Asset/AssetManager.h"

#include <cmath>
#include <numbers>

using namespace KamataEngine;

// 初期化
void GameOverScene::Initialize() {
    InitializeObjects();
    InitializeSprites();
}

// オブジェクト初期化
void GameOverScene::InitializeObjects() {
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

// スプライト初期化
void GameOverScene::InitializeSprites() {
    AssetManager *assetManager = AssetManager::GetInstance();

    // ゲームオーバーテキスト
    uint32_t textureHandle =
        assetManager->GetTextureHandle("images/GameOver.png");

    gameOverText_ = std::unique_ptr<Sprite>(
        Sprite::Create(textureHandle, { 500.0f, kTextBaseY })
    );

    gameOverText_->SetSize({ 280.0f, 178.0f });
}

// 更新
void GameOverScene::Update() {
    // スペースキーでタイトルへ
    if (Input::GetInstance()->TriggerKey(DIK_SPACE)) {
        RequestSceneChange(SceneType::kTitle);
    }

    // カメラ更新
    cameraManager_->Update();

    // スカイドーム更新
    skydome_->Update();

    // テキスト更新
    UpdateText();
}

// テキストアニメーション
void GameOverScene::UpdateText() {
    animationTime_ += 1.0f / 60.0f;

    // 上下移動
    float offsetY = std::sin(
        animationTime_ *
        (2.0f * std::numbers::pi_v<float> / kTextPeriod)
    ) * kTextAmplitude;

    // 位置更新
    gameOverText_->SetPosition({
        500.0f,
        kTextBaseY + offsetY
        });
}

// 描画
void GameOverScene::Draw() {
    // 3D描画
    Model::PreDraw();
    skydome_->Draw(cameraManager_->GetCamera());
    Model::PostDraw();

    // 2D描画
    Sprite::PreDraw();

    gameOverText_->Draw();

    Sprite::PostDraw();
}