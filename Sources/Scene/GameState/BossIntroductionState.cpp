#include "BossIntroductionState.h"

#include "Objects/Player/Player.h"
#include "Objects/Boss/Boss.h"
#include "Camera/GameCameraManager.h"

#include "KamataEngine.h"

using namespace KamataEngine;

void BossIntroductionState::Initialize(GameScene &scene) {
    scene.BeginBossIntroduction(introduction_);
}


void BossIntroductionState::Update(GameScene &scene) {
    Input *input = Input::GetInstance();

    // プレイヤーの操作は止める
    scene.player_->SetInputEnabled(false);
    scene.player_->Update();

    // ENTER でスキップ
    if (input->TriggerKey(DIK_RETURN)) {
        RequestGameStateChange(GameStateType::kBattle);
        return;
    }

    // 演出時間を進める
    introduction_.Update();

    const BossIntroduction::State &state = introduction_.GetState();

    // カメラの更新
    scene.cameraManager_->GetNormalCamera().SetPose(
        state.camera.position,
        state.camera.rotation
    );

    // 練習用の的を縮小
    scene.UpdateTrainingTargets(state.targetScale);

    // ボスの見た目を更新
    scene.boss_->UpdatePresentation(
        scene.player_->GetPosition(),
        state.boss
    );

    scene.UpdateSkydome();

    // 画面演出
    scene.letterboxRatio_ = state.letterbox;
    scene.flashAlpha_ = state.warningFlash;
    scene.UpdateOverlaySprites();

    // 演出終了
    if (introduction_.IsFinished()) {
        RequestGameStateChange(GameStateType::kBattle);
    }
}

void BossIntroductionState::Draw(GameScene &scene) {
    scene.DrawIntroductionUI(introduction_.GetState());
}