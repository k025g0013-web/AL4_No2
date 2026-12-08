#include "GameOverScene.h"

#include "Asset/AssetManager.h"
#include "Math/Easing.h"
#include "Audio/SeManager.h"
#include "Audio/BgmManager.h"

#include <algorithm>

#include <cmath>
#include <numbers>

using namespace KamataEngine;

// 初期化
void GameOverScene::Initialize() {
    BgmManager::Play(Bgm::kGameOver);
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

    // メニュー(リトライ / タイトル)
    uint32_t menuHandle = assetManager->GetTextureHandle("images/gameOverMenu.png");
    menu_ = std::unique_ptr<Sprite>(Sprite::Create(menuHandle, { kMenuX, kMenuY }));
    menu_->SetSize({ kMenuWidth, kMenuHeight });

    // カーソル
    uint32_t cursorHandle = assetManager->GetTextureHandle("images/cursor.png");
    cursor_ = std::unique_ptr<Sprite>(Sprite::Create(cursorHandle, { kCursorX, CursorTargetY(MenuItem::kRetry) }));
    cursor_->SetSize({ 66.0f, 76.0f });

    // 初期状態:リトライを選んでいる
    selectedItem_ = MenuItem::kRetry;
    inputLockTimer_ = kInputLockFrames;
    cursorY_ = cursorStartY_ = cursorEndY_ = CursorTargetY(MenuItem::kRetry);
    cursorMoveTime_ = kCursorMoveDuration;
}

// 更新
void GameOverScene::Update() {
    // メニュー操作
    HandleInput();

    // カメラ更新
    cameraManager_->Update();

    // スカイドーム更新
    skydome_->Update();

    // テキスト・カーソル更新
    UpdateText();
    UpdateCursor();
}

// メニュー操作
void GameOverScene::HandleInput() {
    if (inputLockTimer_ > 0) {
        --inputLockTimer_;
        return;
    }

    Input *input = Input::GetInstance();

    // 上下キーで選択(項目は2つなので、切り替え)
    if (input->TriggerKey(DIK_UP) || input->TriggerKey(DIK_DOWN) ||
        input->TriggerKey(DIK_W) || input->TriggerKey(DIK_S)) {

        selectedItem_ =
            selectedItem_ == MenuItem::kRetry ? MenuItem::kTitle : MenuItem::kRetry;

        SeManager::Play(Se::kMenuSelect);
        StartCursorMove();
    }

    // 決定
    if (input->TriggerKey(DIK_RETURN) || input->TriggerKey(DIK_SPACE)) {
        SeManager::Play(Se::kMenuDecide);

        switch (selectedItem_) {
        case MenuItem::kRetry:
            RequestSceneChange(SceneType::kGame);
            break;

        case MenuItem::kTitle:
            RequestSceneChange(SceneType::kTitle);
            break;
        }
    }
}

// カーソルの動き初期化
void GameOverScene::StartCursorMove() {
    cursorStartY_ = cursorY_;
    cursorEndY_ = CursorTargetY(selectedItem_);
    cursorMoveTime_ = 0.0f;
}

// カーソル更新
void GameOverScene::UpdateCursor() {
    cursorMoveTime_ += 1.0f / 60.0f;

    float t = std::clamp(cursorMoveTime_ / kCursorMoveDuration, 0.0f, 1.0f);

    cursorY_ = Easing::Interpolate<float>(
        EasingMode::EaseOutCubic, t, cursorStartY_, cursorEndY_);

    cursor_->SetPosition({ kCursorX, cursorY_ });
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
    menu_->Draw();
    cursor_->Draw();

    Sprite::PostDraw();
}