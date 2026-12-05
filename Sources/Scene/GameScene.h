#pragma once
#include "KamataEngine.h"
#include "IScene.h"

#include <memory>

class Arena;
class Boss;
class GameCameraManager;
class LockOn;
class Player;
class Skydome;

class GameScene : public IScene {
public:
    GameScene();
    ~GameScene() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;

private:
    // ゲームオブジェクトの初期化
    void InitializeObjects();

    // ロックオン(Tab で入。連打で次の対象へ、一周すると切。Q/E で画面の左右の隣の対象へ)。
    // 対象をカメラへ伝える(プレイヤーの向きには影響しない)
    void UpdateLockOn();

    // 当たり判定
    //   プレイヤーの弾 → ボスの各パーツ(本体・各コア)
    //   ボスのレーザー・弾 → プレイヤー
    void CheckCollisions();

    // ゲームの終了判定
    void CheckGameResult();

private:
    // カメラ
    std::unique_ptr<GameCameraManager> cameraManager_;

    // 円形のステージ
    std::unique_ptr<Arena> arena_;

    // プレイヤー
    std::unique_ptr<Player> player_;
    KamataEngine::Model *modelPlayer_ = nullptr;

    // ロックオン(狙う対象の選択)
    std::unique_ptr<LockOn> lockOn_;

    // ボス(モデルは仮置きでプレイヤーのものを流用)
    std::unique_ptr<Boss> boss_;

    // スカイドーム
    std::unique_ptr<Skydome> skydome_;
    KamataEngine::Model *modelSkydome_ = nullptr;

    // ゲーム終了判定
    bool isGameOver_ = false;
    bool isClear_ = false;
};
