
#pragma once

#include "IScene.h"

#include <memory>

class SceneManager {
public:
    SceneManager() = default;
    ~SceneManager() = default;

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

private:
    // 現在のシーン
    std::unique_ptr<IScene> scene_;

    // ゲーム終了フラグ
    bool isQuit_ = false;
};
