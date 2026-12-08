#include "TitleScene.h"

#include "Asset/AssetManager.h"
#include "Math/Easing.h"
#include "Audio/SeManager.h"
#include "Audio/BgmManager.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

TitleScene::~TitleScene() = default;

// 初期化
void TitleScene::Initialize() {
    // タイトルの BGM(ゲームへ進んでも、チュートリアルの間は途切れず続く)
    BgmManager::Play(Bgm::kTitle);

    InitializeObjects();
    InitializeSprites();
}

// オブジェクト初期化
void TitleScene::InitializeObjects() {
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

void TitleScene::InitializeSprites() {
    AssetManager *assetManager = AssetManager::GetInstance();

    // テクスチャ
    uint32_t logoHandle = assetManager->GetTextureHandle("images/titleLogo.png");
    uint32_t menuHandle = assetManager->GetTextureHandle("images/titleMenu.png");
    uint32_t cursorHandle = assetManager->GetTextureHandle("images/cursor.png");

    // タイトルロゴ
    titleLogo_ = std::unique_ptr<Sprite>(Sprite::Create(logoHandle, { 405.0f, kLogoBaseY }));
    titleLogo_->SetSize({ 1002.0f, 178.0f });

    // メニュー
    titleMenu_ = std::unique_ptr<Sprite>(Sprite::Create(menuHandle, { kMenuX, kMenuY }));
    titleMenu_->SetSize({ 162.0f, 181.0f });

    // カーソル
    cursor_ = std::unique_ptr<Sprite>(Sprite::Create(cursorHandle, { kCursorX, kStartCursorY }));
    cursor_->SetSize({ 66.0f, 76.0f });

    // カーソルの初期状態
    cursorY_ = kStartCursorY;
    cursorStartY_ = kStartCursorY;
    cursorEndY_ = kStartCursorY;
}

// 更新
void TitleScene::Update() {
    // カメラ更新
    cameraManager_->Update();

    // スカイドーム更新
    skydome_->Update();

    // メニュー操作
    HandleInput();

    // タイトルロゴ・カーソル
    UpdateTitleLogo();
    UpdateCursor();
}

// メニュー操作
void TitleScene::HandleInput() {
    Input *input = Input::GetInstance();

    // 上下キーで選択
    if (input->TriggerKey(DIK_UP) || input->TriggerKey(DIK_DOWN) ||
        input->TriggerKey(DIK_W) || input->TriggerKey(DIK_S)) {

        selectedItem_ =
            selectedItem_ == MenuItem::kStart ? MenuItem::kExit : MenuItem::kStart;

        SeManager::Play(Se::kMenuSelect);

        // カーソル移動開始
        StartCursorMove();
    }

    // 決定
    if (input->TriggerKey(DIK_RETURN) ||
        input->TriggerKey(DIK_SPACE)) {

        SeManager::Play(Se::kMenuDecide);

        switch (selectedItem_) {
        case MenuItem::kStart:
            RequestSceneChange(SceneType::kGame);
            break;

        case MenuItem::kExit:
            RequestQuit();
            break;
        }
    }
}

// タイトルロゴ更新
void TitleScene::UpdateTitleLogo() {
    animationTime_ += 1.0f / 60.0f;

    // 上下移動
    float offsetY = std::sin(animationTime_
        * (2.0f * std::numbers::pi_v<float> / kLogoPeriod)
    ) * kLogoAmplitude;

    // 位置更新
    titleLogo_->SetPosition({ 139.0f, kLogoBaseY + offsetY });
}

// カーソルの動き初期化
void TitleScene::StartCursorMove() {
    // 現在位置を開始地点にする
    cursorStartY_ = cursorY_;

    // 選択項目から移動先を決定
    if (selectedItem_ == MenuItem::kStart) {
        cursorEndY_ = kStartCursorY;
    } else {
        cursorEndY_ = kExitCursorY;
    }

    // 移動時間をリセット
    cursorMoveTime_ = 0.0f;
}

// カーソル更新
void TitleScene::UpdateCursor() {
    cursorMoveTime_ += 1.0f / 60.0f;

    // 補間
    float t = cursorMoveTime_ / kCursorMoveDuration;
    t = std::clamp(t, 0.0f, 1.0f);

    // Easing
    cursorY_ = Easing::Interpolate<float>(
        EasingMode::EaseOutCubic, t, cursorStartY_, cursorEndY_);

    // 位置更新
    cursor_->SetPosition({ kCursorX, cursorY_ });
}

// 描画
void TitleScene::Draw() {
    // 3D描画
    Model::PreDraw();
    skydome_->Draw(cameraManager_->GetCamera());
    Model::PostDraw();

    // 2D描画
    Sprite::PreDraw();

    titleLogo_->Draw();
    titleMenu_->Draw();
    cursor_->Draw();

    Sprite::PostDraw();
}