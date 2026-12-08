#pragma once

#include "IGameState.h"
#include "KamataEngine.h"

#include <array>
#include <memory>

class GameScene;

class TutorialState : public IGameState {
public:
    enum class Step {
        kMove,
        kShoot,
        kLockOn,
        kSwitchTarget,
        kStrafe,
        kFinished,
    };

    static constexpr int kStepCount = 5;

    void Initialize(GameScene &scene) override;
    void Update(GameScene &scene) override;
    void Draw(GameScene &scene) override;

    int GetStepNumber() const;
    bool IsStepDone(int index) const;
    float GetProgress() const;
    bool IsFinished() const { return step_ == Step::kFinished; }

private:
    void AdvanceStep();
    void DrawChecklist();

    Step step_ = Step::kMove;
    float amount_ = 0.0f;
    float goal_ = 15.0f;
    int clearTimer_ = 0;
    int finishedTimer_ = 0;
    KamataEngine::Vector3 lastPosition_{};
    bool hasLastPosition_ = false;
    const void *switchBaseTarget_ = nullptr;

    std::unique_ptr<KamataEngine::Sprite> tutorialText_;
    std::unique_ptr<KamataEngine::Sprite> tutorialTextGamePad_;
    std::array<std::array<std::unique_ptr<KamataEngine::Sprite>, 3>, kStepCount> checkMarks_;

    static constexpr float kMoveGoal = 15.0f;
    static constexpr float kShootGoal = 5.0f;
    static constexpr float kStrafeGoal = 10.0f;
    static constexpr int kClearFrames = 45;
    static constexpr int kFinishedHoldFrames = 90;
};
