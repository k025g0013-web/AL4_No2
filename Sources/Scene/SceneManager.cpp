#include "SceneManager.h"

#include "TitleScene.h"
#include "GameScene.h"
#include "GameOverScene.h"
#include "ClearScene.h"

// 初期化
void SceneManager::Initialize(IScene::SceneType initialScene) {
    isQuit_ = false;
    ChangeScene(initialScene);
}

// 更新
void SceneManager::Update() {
    if (isQuit_ || !scene_) {
        return;
    }

    // 現在のシーンを更新
    scene_->Update();

    // シーン遷移要求を確認
    if (scene_->IsSceneChangeRequested()) {
        ChangeScene(scene_->GetNextScene());
    }
}

// 描画
void SceneManager::Draw() {
    if (scene_) {
        scene_->Draw();
    }
}

// シーン生成
std::unique_ptr<IScene> SceneManager::CreateScene(IScene::SceneType type) {
    switch (type) {
    case IScene::SceneType::kTitle:
        return std::make_unique<TitleScene>();

    case IScene::SceneType::kGame:
        return std::make_unique<GameScene>();

    case IScene::SceneType::kGameOver:
        return std::make_unique<GameOverScene>();

    case IScene::SceneType::kClear:
        return std::make_unique<ClearScene>();
    }

    return nullptr;
}

// シーン切り替え
void SceneManager::ChangeScene(IScene::SceneType type) {
    scene_ = CreateScene(type);

    if (scene_) {
        scene_->Initialize();
    }
}