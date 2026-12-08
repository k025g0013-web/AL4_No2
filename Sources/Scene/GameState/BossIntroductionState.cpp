#include "BossIntroductionState.h"

#include "Objects/Player/Player.h"
#include "Objects/Boss/Boss.h"
#include "Camera/GameCameraManager.h"
#include "Audio/SeManager.h"
#include "Audio/BgmManager.h"
#include "Input/InputManager.h"

#include "KamataEngine.h"

using namespace KamataEngine;

void BossIntroductionState::Initialize(GameScene &scene) {
    // 登場演出(咆哮)の間は、BGM を止める。戦闘が始まったら、戦闘の BGM が入る
    BgmManager::Stop();

    scene.BeginBossIntroduction(introduction_);
}


void BossIntroductionState::Update(GameScene &scene) {
    // プレイヤーの操作は止める
    scene.player_->SetInputEnabled(false);
    scene.player_->Update();

    // ENTER でスキップ
    if (InputManager::GetInstance().IsSkipTriggered()) {
        // 咆哮・衝撃音の途中でスキップしたら、止める
        SeManager::Stop(Se::kBossRoar);
        SeManager::Stop(Se::kImpact);
        RequestGameStateChange(GameStateType::kBattle);
        return;
    }

    // 演出時間を進める
    introduction_.Update();

    const BossIntroduction::State &state = introduction_.GetState();

    // 着地の衝撃音(身体は大きく、手は小さめに。カメラシェイクと同じタイミング)
    if (state.bodyLanded) {
        SeManager::Play(Se::kImpact);
    }
    if (state.handLanded) {
        SeManager::Play(Se::kImpact, 0.5f);
    }

    // 咆哮
    if (state.roarStarted) {
        SeManager::Play(Se::kBossRoar);
    }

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