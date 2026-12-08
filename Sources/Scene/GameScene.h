#pragma once
#include "KamataEngine.h"
#include "IScene.h"

#include "BossIntroduction.h"
#include "HpBar.h"
#include "PauseMenu.h"
#include "GameState/IGameState.h"
#include "Objects/Boss/BossPart.h"

#include <array>
#include <memory>

class Stage;
class Boss;
class GameCameraManager;
class Laser;
class LockOn;
class Player;
class Skydome;
class TutorialState;
class BossIntroductionState;
class BattleState;

class GameScene : public IScene {
    friend class TutorialState;
    friend class BossIntroductionState;
    friend class BattleState;

public:
    GameScene();
    ~GameScene() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;

private:
    void InitializeObjects();
    void InitializeSprites();
    void InitializeTrainingTargets();

    void ChangeGameState(IGameState::GameStateType nextState);

    void BeginBossIntroduction(BossIntroduction &introduction);
    void BeginBattle();
    void UpdateBattle();

    void UpdateSkydome();
    void UpdateTrainingTargets(float visualScale);
    int CheckTutorialHits();
    void UpdateOverlaySprites();
    void UpdateHpBars();
    void UpdateDamageShake();
    void DrawIntroductionUI(const BossIntroduction::State &state);
    void UpdateLockOn(int cycleDirection, bool useTrainingTargets);
    void CheckCollisions();
    void CheckGameResult();

private:
    std::unique_ptr<IGameState> currentState_;

    static constexpr int kTrainingTargetCount = 2;
    std::array<BossPart, kTrainingTargetCount> trainingTargets_;

    std::unique_ptr<KamataEngine::Sprite> letterboxTop_;
    std::unique_ptr<KamataEngine::Sprite> letterboxBottom_;
    std::unique_ptr<KamataEngine::Sprite> flashOverlay_;

    std::unique_ptr<KamataEngine::Sprite> bossNameText_;
    std::unique_ptr<KamataEngine::Sprite> skipHint_;
    std::unique_ptr<KamataEngine::Sprite> skipHintGamePad_;

    // ポーズ画面(再開 / リトライ / タイトル)
    PauseMenu pauseMenu_;

    // 体力バー(戦闘中だけ表示する)
    HpBar bossHpBar_;   // 画面上部の赤いバー = ボスの体力
    HpBar leftHandHpBar_;  // ボスの体力の下、左半分 = 左手の体力
    HpBar rightHandHpBar_; // ボスの体力の下、右半分 = 右手の体力
    HpBar playerHpBar_; // 画面左下の青いバー = プレイヤーの体力
    bool showHpBars_ = false;
    int lastPlayerHP_ = 0; // 前のフレームのプレイヤーのHP(減ったら被弾)

    float letterboxRatio_ = 0.0f;
    float flashAlpha_ = 0.0f;

    std::unique_ptr<GameCameraManager> cameraManager_;
    std::unique_ptr<Stage> stage_;
    std::unique_ptr<Player> player_;
    std::unique_ptr<LockOn> lockOn_;
    std::unique_ptr<Boss> boss_;
    std::unique_ptr<Skydome> skydome_;

    bool isGameOver_ = false;
    bool isClear_ = false;
};