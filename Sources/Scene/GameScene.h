#pragma once
#include "KamataEngine.h"
#include "IScene.h"

#include "BossIntroduction.h"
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

    void BeginBossIntroduction();
    bool UpdateBossIntroduction();
    void BeginBattle();
    void UpdateBattle();

    void UpdateSkydome();
    void UpdateTrainingTargets(float visualScale);
    int CheckTutorialHits();
    void UpdateOverlaySprites();
    void DrawIntroductionUI();
    void DrawBattleBanner();
    void UpdateLockOn(int cycleDirection, bool useTrainingTargets);
    void CheckCollisions();
    void CheckGameResult();

private:
    std::unique_ptr<IGameState> currentState_;
    BossIntroduction introduction_;

    static constexpr int kTrainingTargetCount = 2;
    std::array<BossPart, kTrainingTargetCount> trainingTargets_;

    std::unique_ptr<KamataEngine::Sprite> letterboxTop_;
    std::unique_ptr<KamataEngine::Sprite> letterboxBottom_;
    std::unique_ptr<KamataEngine::Sprite> flashOverlay_;

    float letterboxRatio_ = 0.0f;
    float flashAlpha_ = 0.0f;
    int battleBannerTimer_ = 0;

    std::unique_ptr<GameCameraManager> cameraManager_;
    std::unique_ptr<Stage> stage_;
    std::unique_ptr<Player> player_;
    std::unique_ptr<LockOn> lockOn_;
    std::unique_ptr<Boss> boss_;
    std::unique_ptr<Skydome> skydome_;

    bool isGameOver_ = false;
    bool isClear_ = false;
};
