#include "SceneManager.h"

#include "TitleScene.h"
#include "GameScene.h"
#include "GameOverScene.h"
#include "ClearScene.h"
#include "Audio/BgmManager.h"

void SceneManager::Initialize(IScene::SceneType initialScene) {
    isQuit_ = false;
    transitionPhase_ = TransitionState::kNone;

    // Wipe初期化
    wipeManager_ = std::make_unique<WipeManager>();
    wipeManager_->Initialize();

    // 最初のシーン
    ChangeScene(initialScene);
}

void SceneManager::Update() {
    if (isQuit_) {
        return;
    }

    // BGM のフェードを進める(画面を切り替えるワイプの最中も、止めない)
    BgmManager::Update();

    // 通常時
    if (transitionPhase_ == TransitionState::kNone) {
        scene_->Update();
        if (scene_->IsQuitRequested()) {
            Quit();
            return;
        }
        CheckSceneChange();
        return;
    }

    // ワイプ更新
    wipeManager_->Update();

    // フェード完了時
    if (wipeManager_->IsFinished()) {

        if (transitionPhase_ == TransitionState::kFadeOut) {
            // シーン切り替え
            ChangeScene(nextScene_);

            // フェードイン開始
            wipeManager_->StartFadeIn();
            transitionPhase_ = TransitionState::kFadeIn;

        } else if (transitionPhase_ == TransitionState::kFadeIn) {
            // 通常状態へ戻る
            transitionPhase_ = TransitionState::kNone;
        }
    }
}

void SceneManager::Draw() {
    if (scene_) {
        scene_->Draw();
    }

    // ワイプを最前面に描画
    if (wipeManager_) {
        wipeManager_->Draw();
    }
}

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

void SceneManager::ChangeScene(IScene::SceneType type) {
    std::unique_ptr<IScene> newScene = CreateScene(type);

    if (!newScene) {
        return;
    }

    scene_ = std::move(newScene);
    scene_->Initialize();
}

void SceneManager::CheckSceneChange() {
    if (!scene_->IsSceneChangeRequested()) {
        return;
    }

    // 遷移先を保存
    nextScene_ = scene_->GetNextScene();

    // フェードアウト開始
    wipeManager_->StartFadeOut();
    transitionPhase_ = TransitionState::kFadeOut;
}