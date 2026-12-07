#include "BattleState.h"
#include "../GameScene.h"

void BattleState::Initialize(GameScene &scene) {
    scene.BeginBattle();
}

void BattleState::Update(GameScene &scene) {
    scene.UpdateBattle();
}

void BattleState::Draw(GameScene &scene) {
    if (scene.battleBannerTimer_ > 0) {
        scene.DrawBattleBanner();
    }
}
