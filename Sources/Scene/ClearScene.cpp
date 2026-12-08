
#include "ClearScene.h"

#include "Asset/AssetManager.h"
#include "Input/InputManager.h"
#include "Audio/SeManager.h"
#include "Audio/BgmManager.h"

#include <cmath>
#include <numbers>

using namespace KamataEngine;

// 初期化
void ClearScene::Initialize() {
    BgmManager::Play(Bgm::kClear);
    InitializeObjects();
    InitializeSprites();
}

// オブジェクト初期化
void ClearScene::InitializeObjects() {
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
void ClearScene::InitializeSprites() {
    AssetManager *assetManager = AssetManager::GetInstance();

    // クリアテキスト
    uint32_t textureHandle =
        assetManager->GetTextureHandle("images/GameClear.png");

    clearText_ = std::unique_ptr<Sprite>(
        Sprite::Create(textureHandle, { 500.0f, kTextBaseY })
    );

    clearText_->SetSize({ 280.0f, 178.0f });
}

// 更新
void ClearScene::Update() {
    InputManager::GetInstance().UpdateFrame();
    // スペースキーでタイトルへ
    if (InputManager::GetInstance().IsConfirmTriggered()) {
        SeManager::Play(Se::kMenuDecide);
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
void ClearScene::UpdateText() {
    animationTime_ += 1.0f / 60.0f;

    // 上下移動
    float offsetY = std::sin(
        animationTime_ *
        (2.0f * std::numbers::pi_v<float> / kTextPeriod)
    ) * kTextAmplitude;

    // 位置更新
    clearText_->SetPosition({
        500.0f,
        kTextBaseY + offsetY
        });
}

// 描画
void ClearScene::Draw() {
    // 3D描画
    Model::PreDraw();
    skydome_->Draw(cameraManager_->GetCamera());
    Model::PostDraw();

    // 2D描画
    Sprite::PreDraw();

    clearText_->Draw();

    Sprite::PostDraw();
}
