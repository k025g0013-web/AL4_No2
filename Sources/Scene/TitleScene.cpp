#include "TitleScene.h"

#include "Asset/AssetManager.h"

using namespace KamataEngine;

TitleScene::~TitleScene() = default;

// 初期化
void TitleScene::Initialize() {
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

// スプライト初期化
void TitleScene::InitializeSprites() {
    AssetManager *assetManager = AssetManager::GetInstance();

    // テクスチャ取得
    uint32_t logoHandle =
        assetManager->GetTextureHandle("images/titleLogo.png");

    uint32_t menuHandle =
        assetManager->GetTextureHandle("images/titleMenu.png");

    uint32_t cursorHandle =
        assetManager->GetTextureHandle("images/cursor.png");

    // タイトルロゴ
    titleLogo_ = std::unique_ptr<Sprite>(
        Sprite::Create(logoHandle, { 405.0f, 150.0f })
    );

    titleLogo_->SetSize({ 470.0f, 93.0f });

    // メニュー
    titleMenu_ = std::unique_ptr<Sprite>(
        Sprite::Create(menuHandle, { kMenuX, kMenuY })
    );

    titleMenu_->SetSize({ 162.0f, 181.0f });

    // カーソル
    cursor_ = std::unique_ptr<Sprite>(
        Sprite::Create(cursorHandle, { kCursorX, kStartCursorY })
    );

    cursor_->SetSize({ 33.0f, 38.0f });
}

// 更新
void TitleScene::Update() {
    // カメラ更新
    cameraManager_->Update();

    // スカイドーム更新
    skydome_->Update();

    // メニュー操作
    HandleInput();

    // カーソル位置更新
    UpdateCursor();
}

// メニュー操作
void TitleScene::HandleInput() {
    Input *input = Input::GetInstance();

    // 上下キーで選択
    if (input->TriggerKey(DIK_UP) ||
        input->TriggerKey(DIK_DOWN) ||
        input->TriggerKey(DIK_W) ||
        input->TriggerKey(DIK_S)) {

        selectedItem_ =
            selectedItem_ == MenuItem::kStart
            ? MenuItem::kExit
            : MenuItem::kStart;
    }

    // 決定
    if (input->TriggerKey(DIK_RETURN) ||
        input->TriggerKey(DIK_SPACE)) {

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

// カーソル位置更新
void TitleScene::UpdateCursor() {
    float cursorY = kStartCursorY;

    if (selectedItem_ == MenuItem::kExit) {
        cursorY = kExitCursorY;
    }

    cursor_->SetPosition({ kCursorX, cursorY });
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