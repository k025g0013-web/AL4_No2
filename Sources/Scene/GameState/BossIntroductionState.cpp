#include "BossIntroductionState.h"
#include "../GameScene.h"

void BossIntroductionState::Initialize(GameScene &scene) {
    scene.BeginBossIntroduction();
}

void BossIntroductionState::Update(GameScene &scene) {
    if (scene.UpdateBossIntroduction()) {
        RequestGameStateChange(GameStateType::kBattle);
    }
}

void BossIntroductionState::Draw(GameScene &scene) {
    scene.DrawIntroductionUI();
}
