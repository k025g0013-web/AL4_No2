#pragma once

#include "IScene.h"
#include <memory>

#include "Effect/WipeManager.h"

class SceneManager {
public:
    // フェードの状態
    enum class TransitionState {
        kNone,
        kFadeOut,
        kFadeIn,
    };

    void Initialize(IScene::SceneType initialScene = IScene::SceneType::kTitle);
    void Update();
    void Draw();

    // ゲーム終了
    void Quit() { isQuit_ = true; }

    // ゲーム終了判定
    bool IsQuitRequested() const { return isQuit_; }

private:
    // シーン生成
    std::unique_ptr<IScene> CreateScene(IScene::SceneType type);

    // シーン切り替え
    void ChangeScene(IScene::SceneType type);

    // 切り替えたか確認
    void CheckSceneChange();

private:
    // 現在のシーン
    std::unique_ptr<IScene> scene_;

    // フェード
    std::unique_ptr<WipeManager> wipeManager_;

    // 次のシーン
    IScene::SceneType nextScene_ = IScene::SceneType::kTitle;

    // フェードの状態
    TransitionState transitionPhase_ = TransitionState::kNone;

    // ゲーム終了フラグ
    bool isQuit_ = false;
};
