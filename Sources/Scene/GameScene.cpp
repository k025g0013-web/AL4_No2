#include "GameScene.h"

#include "Asset/AssetManager.h"
#include "Camera/GameCameraManager.h"
#include "Objects/Stage/Stage.h"
#include "Objects/Boss/Boss.h"
#include "Objects/Boss/Laser.h"
#include "Objects/Player/LockOn.h"
#include "Objects/Player/Player.h"
#include "Objects/Skydome/Skydome.h"

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <cmath>
#include <vector>
#include <imgui.h>

using namespace KamataEngine;

namespace {
// ---- 進行 ----
// true なら、チュートリアルを一度終えたあとのプレイでは、チュートリアルを飛ばして登場演出から始める
// (ゲームオーバー → タイトル → 再挑戦のたびに、同じチュートリアルをやらされないように)
constexpr bool kSkipTutorialOnRetry = true;
bool g_hasCompletedTutorial = false;

// ---- 画面 ----
constexpr float kScreenWidth = 1280.0f;
constexpr float kScreenHeight = 720.0f;
constexpr float kLetterboxHeight = 84.0f; // 上下の黒帯の高さ

// ---- ボスの名前(登場演出で表示する。ImGui の標準フォントで表示できる英数字のみ)----
constexpr const char *kBossName = "ETERNAL CUBE";
constexpr const char *kBossSubtitle = "- The Endless Guardian -";

// ---- チュートリアルの練習用の的 ----
struct TargetSpec {
    float x;
    float z;
};
constexpr TargetSpec kTargetSpecs[] = {
    { -12.0f, 16.0f }, // 自機の前方、左寄り
    { 13.0f, 21.0f },  // 自機の前方、右寄り(少し遠い)
};
constexpr float kTargetScale = 4.5f;  // boss_cube は小さいので、大きく拡大する
constexpr float kTargetRadius = 1.6f; // 弾が当たる半径
constexpr float kTargetHover = 1.6f;  // 浮かせる高さ

// ---- 戦闘開始の表示 ----
constexpr int kBattleBannerFrames = 100;

// ---- 文字の表示(ImGui)の補助 ----
float Saturate(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

ImU32 Rgba(int r, int g, int b, float alpha) {
    return IM_COL32(r, g, b, static_cast<int>(255.0f * Saturate(alpha)));
}

// 画面の横方向の中心を centerX として、文字を中央寄せで描く(影つき)
void DrawTextCentered(
    ImDrawList *draw, const char *text, float centerX, float y, float size,
    ImU32 color, ImU32 shadow
) {
    ImFont *font = ImGui::GetFont();
    const ImVec2 textSize = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
    const ImVec2 position(centerX - textSize.x * 0.5f, y);
    const float offset = (std::max)(2.0f, size * 0.04f);
    draw->AddText(font, size, ImVec2(position.x + offset, position.y + offset), shadow, text);
    draw->AddText(font, size, position, color, text);
}
} // namespace

GameScene::GameScene() = default;
GameScene::~GameScene() = default;

void GameScene::Initialize() {
    InitializeObjects();
    InitializeSprites();
    InitializeTrainingTargets();

    // ボスはまだ登場していない(登場演出まで、見えない状態にしておく)
    boss_->UpdatePresentation(player_->GetPosition(), BossAppearance::Hidden());

    tutorial_.Initialize();
    phase_ = GamePhase::kTutorial;

    // 2回目以降のプレイは、チュートリアルを飛ばして登場演出から始める
    if (kSkipTutorialOnRetry && g_hasCompletedTutorial) {
        BeginBossIntroduction();
    }
}

void GameScene::Update() {
    switch (phase_) {
    case GamePhase::kTutorial:
        UpdateTutorial();
        break;
    case GamePhase::kBossIntroduction:
        UpdateBossIntroduction();
        break;
    case GamePhase::kBattle:
        UpdateBattle();
        break;
    }
}

void GameScene::Draw() {
    // 有効なカメラを毎フレーム渡す(切り替えに追従するため)
    const KamataEngine::Camera &camera = cameraManager_->GetCamera();

    Model::PreDraw();

    skydome_->Draw(camera);
    arena_->Draw(camera);
    boss_->Draw(camera);
    for (BossPart &target : trainingTargets_) {
        target.Draw(camera); // 大きさがほぼ 0 のあいだ(登場演出の後)は何も描かれない
    }
    player_->Draw(camera);

    Model::PostDraw();

    Sprite::PreDraw();
    if (flashAlpha_ > 0.001f) {
        flashOverlay_->Draw();
    }
    if (letterboxRatio_ > 0.001f) {
        letterboxTop_->Draw();
        letterboxBottom_->Draw();
    }

    Sprite::PostDraw();
}

void GameScene::InitializeObjects() {
    AssetManager *assets = AssetManager::GetInstance();

    // スカイドーム
    Model *modelSkydome = assets->GetModel("skydome");              // スカイドーム

    // ステージ
    Model *modelStage = assets->GetModel("stage");                  // ステージ
    Model *modelLantern = assets->GetModel("lantern");              // ランタン

    // プレイヤー
    Model *modelPlayer = assets->GetModel("player");                // プレイヤー
    Model *modelBulletPlayer = assets->GetModel("bulletPlayer");    // プレイヤー　弾

    // ボス
    Model *modelBossCube = assets->GetModel("boss_cube");           // ボス　コア
    Model *modelBossRingTri = assets->GetModel("boss_ring_tri");    // ボス　輪　三角錐
    Model *modelBossRingQuad = assets->GetModel("boss_ring_quad");  // ボス　輪　立方体
    
    Model *modelBossHand = assets->GetModel("boss_hand");           // ボス　右手
    Model *modelBossHandMir = assets->GetModel("boss_hand_mirror"); // ボス　左手

    Model *modelBulletBoss = assets->GetModel("bulletBoss");        // ボス　弾
    Model *modelLaser = assets->GetModel("laser");                  // レーザー


    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize(modelSkydome);

    arena_ = std::make_unique<Stage>();
    arena_->Initialize(modelStage, modelLantern);
    // プレイヤー用定数
    float stageRadius =    arena_->GetRadius();
    Vector3 stageCenter =   arena_->GetCenter();

    player_ = std::make_unique<Player>();
    player_->Initialize(modelPlayer, modelBulletPlayer);
    // ステージの範囲内でプレイヤーを移動させる
    player_->SetMovableArea(-stageRadius, stageRadius, -stageRadius, stageRadius);
    player_->SetMovableCircle(stageCenter.x, stageCenter.z, stageRadius - 1.0f);
    // ロックオン
    lockOn_ = std::make_unique<LockOn>();

    // ボス
    boss_ = std::make_unique<Boss>();
    boss_->Initialize(modelBossCube, 
        { modelBossRingTri, modelBossRingQuad, modelBossRingTri },  // 輪(外側 → 内側)
        { modelBossHandMir, modelBossHand },                        // 分身体(コア1・コア2)
        modelLaser, modelBulletBoss, arena_->GetCenter(), arena_->GetRadius());

    // カメラ
    cameraManager_ = std::make_unique<GameCameraManager>();
    cameraManager_->Initialize();
    cameraManager_->SetMovableArea({ -stageRadius, stageRadius, -stageRadius, stageRadius });
    cameraManager_->SetTarget(player_.get());
    cameraManager_->Reset();
}

void GameScene::InitializeSprites() {
    // 画面の演出に使う、白い1ピクセルのテクスチャ(WipeManager と同じもの)
    const uint32_t handle = AssetManager::GetInstance()->GetTextureHandle("white1x1.png");

    letterboxTop_.reset(Sprite::Create(handle, { 0.0f, -kLetterboxHeight }));
    letterboxTop_->SetSize({ kScreenWidth, kLetterboxHeight });
    letterboxTop_->SetColor({ 0.0f, 0.0f, 0.0f, 1.0f });

    letterboxBottom_.reset(Sprite::Create(handle, { 0.0f, kScreenHeight }));
    letterboxBottom_->SetSize({ kScreenWidth, kLetterboxHeight });
    letterboxBottom_->SetColor({ 0.0f, 0.0f, 0.0f, 1.0f });

    flashOverlay_.reset(Sprite::Create(handle, { 0.0f, 0.0f }));
    flashOverlay_->SetSize({ kScreenWidth, kScreenHeight });
    flashOverlay_->SetColor({ 1.0f, 0.05f, 0.05f, 0.0f });

    letterboxRatio_ = 0.0f;
    flashAlpha_ = 0.0f;
}

void GameScene::InitializeTrainingTargets() {
    Model *modelTarget = AssetManager::GetInstance()->GetModel("boss_cube");

    for (int i = 0; i < kTrainingTargetCount; ++i) {
        BossPart &target = trainingTargets_[i];
        target.Initialize(modelTarget, kTargetScale, kTargetRadius, 1);
        target.SetPose({ kTargetSpecs[i].x, 0.0f, kTargetSpecs[i].z }, 0.0f);
        target.SetHoverHeight(kTargetHover);
        target.SetSpin({ 0.02f, 0.03f, 0.012f });
        target.Update();
    }
}

void GameScene::UpdateLockOn() {
    Input *input = Input::GetInstance();

    // デバッグカメラの操作中は、ロックオンのキーを受け付けない
    const bool canOperate = !cameraManager_->IsDebugCamera();

    GameNormalCamera &camera = cameraManager_->GetNormalCamera();

    // 切り替えは、画面の左(Q)・右(E)の隣の対象へ
    int cycleDirection = 0;
    if (canOperate) {
        if (input->TriggerKey(DIK_E)) {
            cycleDirection += 1;
        }
        if (input->TriggerKey(DIK_Q)) {
            cycleDirection -= 1;
        }
    }

    // 狙える対象から選ぶ
    //   チュートリアル中:練習用の的
    //   戦闘中        :ダメージを与えられるコア(コアが全滅したら本体)
    std::vector<BossPart *> candidates;
    if (phase_ == GamePhase::kTutorial) {
        for (BossPart &target : trainingTargets_) {
            candidates.push_back(&target);
        }
    } else {
        candidates = boss_->GetLockOnTargets();
    }

    lockOn_->Update(
        candidates,
        player_->GetPosition(),
        camera.GetYaw(),
        canOperate && input->TriggerKey(DIK_TAB), // 入。連打で次の対象へ。一周すると切
        cycleDirection
    );

    // 対象の位置をカメラへ伝える(ロックしていなければ解除)。
    // プレイヤーの向きには影響しない(向きは常に入力で自由に決められる)
    if (const BossPart *target = lockOn_->GetTarget()) {
        camera.SetLockOnTarget(target->GetPosition());
    } else {
        camera.ClearLockOn();
    }
}

void GameScene::UpdateSkydome() {
    const Vector3 &cameraPos = cameraManager_->GetCamera().translation_;
    skydome_->SetTranslation({ cameraPos.x, 0.0f, cameraPos.z });
    skydome_->Update();
}

// ---------------------------------------------------------------------------------------------
// チュートリアル
// ---------------------------------------------------------------------------------------------

void GameScene::UpdateTutorial() {
    Input *input = Input::GetInstance();

    // ロックオンの入力と対象の更新(練習用の的を狙う)
    UpdateLockOn();

    // デバッグカメラ操作中はプレイヤーを動かさない
    player_->SetInputEnabled(!cameraManager_->IsDebugCamera());

    // 上下左右キーを、通常カメラの画面の向きに合わせて移動方向へ変換する
    player_->SetCameraDirection(cameraManager_->GetNormalCamera().GetCamera());
    player_->Update();

    // 練習用の的と、(まだ見えない)ボスの更新。デモのレーザーもここで動く
    UpdateTrainingTargets(1.0f);
    boss_->UpdatePresentation(player_->GetPosition(), BossAppearance::Hidden());

    // 達成の判定(「いま起きたこと」を集めて、TutorialSequence へ渡す)
    TutorialSequence::Observation observation;
    observation.playerPosition = player_->GetPosition();
    observation.isFacingLocked = input->PushKey(DIK_LSHIFT) || input->PushKey(DIK_RSHIFT);
    observation.targetHits = CheckTutorialHits();
    observation.isLockedOn = lockOn_->IsLockedOn();
    observation.lockTarget = lockOn_->GetTarget();
    observation.dodgeResult = UpdateDemoLaser();
    tutorial_.Update(observation);

    // 回避の段階:レーザーを撃つ(自機のいまの位置を通る直線。予告線のあいだに避ける)
    if (tutorial_.WantsDemoLaser()) {
        demoLaser_ = boss_->FireDemoLaser();
        isDemoLaserHit_ = false;
        tutorial_.OnDemoLaserFired();
    }

    // プレイヤーの更新後にカメラを更新(F1 でデバッグカメラ切り替え)
    cameraManager_->Update();
    UpdateSkydome();

    // ENTER でスキップ / すべて達成して少し待ったら、ボス登場演出へ
    if (input->TriggerKey(DIK_RETURN) || tutorial_.IsReadyToProceed()) {
        BeginBossIntroduction();
        return;
    }

    DrawTutorialUI();
}

void GameScene::UpdateTrainingTargets(float visualScale) {
    for (BossPart &target : trainingTargets_) {
        target.SetVisualScale(visualScale);
        target.Update();
    }
}

int GameScene::CheckTutorialHits() {
    // プレイヤーの弾 → 練習用の的(XZ平面の円同士)。的は壊れず、光るだけ
    int hitCount = 0;

    for (auto &bullet : player_->GetBullets()) {
        if (bullet->IsDead()) {
            continue;
        }

        const Vector3 &bulletPos = bullet->GetPosition();

        for (BossPart &target : trainingTargets_) {
            const Vector3 &targetPos = target.GetPosition();
            const float dx = bulletPos.x - targetPos.x;
            const float dz = bulletPos.z - targetPos.z;
            const float radius = bullet->GetRadius() + target.GetRadius();

            if (dx * dx + dz * dz <= radius * radius) {
                target.PlayHitFlash();
                bullet->OnHit();
                ++hitCount;
                break;
            }
        }
    }

    return hitCount;
}

TutorialSequence::DodgeResult GameScene::UpdateDemoLaser() {
    if (demoLaser_ == nullptr) {
        return TutorialSequence::DodgeResult::kNone;
    }

    // デモのレーザーがまだ残っているか(ポインタを比べるだけで、中身には触れない)
    bool isAlive = false;
    for (const auto &laser : boss_->GetLasers()) {
        if (laser.get() == demoLaser_) {
            isAlive = true;
            break;
        }
    }

    if (isAlive) {
        // 当たったかを覚えておく(チュートリアルなので、プレイヤーのHPは減らない)
        if (demoLaser_->IsHarmful() &&
            demoLaser_->HitsCircle(player_->GetPosition(), player_->GetHitRadius())) {
            isDemoLaserHit_ = true;
        }
        return TutorialSequence::DodgeResult::kNone;
    }

    // レーザーが消えた:当たらずに終わったか、当たったか
    demoLaser_ = nullptr;
    return isDemoLaserHit_ ? TutorialSequence::DodgeResult::kFailed
                           : TutorialSequence::DodgeResult::kSuccess;
}

// ---------------------------------------------------------------------------------------------
// ボス登場演出
// ---------------------------------------------------------------------------------------------

void GameScene::BeginBossIntroduction() {
    phase_ = GamePhase::kBossIntroduction;
    g_hasCompletedTutorial = true;

    // ロックオンとデモのレーザーを片づける(的は、演出の最初に小さくなって消える)
    lockOn_->Reset();
    demoLaser_ = nullptr;
    boss_->ClearAttacks();

    GameNormalCamera &camera = cameraManager_->GetNormalCamera();
    camera.ClearLockOn();
    cameraManager_->SetType(GameCameraManager::Type::kNormal);

    // 演出の開始のカメラ:いまの自機追従カメラ
    BossIntroduction::CameraPose startPose;
    startPose.position = camera.GetTranslation();
    startPose.rotation = camera.GetCamera().rotation_;

    // 演出の終了のカメラ:戦闘開始時の自機追従カメラ(BeginBattle で Reset したときと同じ位置)。
    // 一度 Reset して位置を読み取る。プレイヤーは演出中に動かないので、同じ位置になる
    camera.SetTarget(player_.get());
    cameraManager_->Reset();
    BossIntroduction::CameraPose endPose;
    endPose.position = camera.GetTranslation();
    endPose.rotation = camera.GetCamera().rotation_;

    // 演出中は、カメラを演出専用にする(ターゲットを外すと、Update で上書きされない)
    camera.SetTarget(nullptr);
    camera.SetPose(startPose.position, startPose.rotation);

    introduction_.Begin(boss_->GetPosition(), startPose, endPose);
}

void GameScene::UpdateBossIntroduction() {
    Input *input = Input::GetInstance();

    // プレイヤーの操作は止める(飛んでいる弾と、無敵時間だけ進める)
    player_->SetInputEnabled(false);
    player_->Update();

    // ENTER でスキップ
    if (input->TriggerKey(DIK_RETURN)) {
        BeginBattle();
        return;
    }

    introduction_.Update();
    const BossIntroduction::State &state = introduction_.GetState();

    // カメラ・ボス・的を、タイムラインの状態に合わせる
    cameraManager_->GetNormalCamera().SetPose(state.camera.position, state.camera.rotation);
    UpdateTrainingTargets(state.targetScale);
    boss_->UpdatePresentation(player_->GetPosition(), state.boss);
    UpdateSkydome();

    // 画面の演出(上下の黒帯・赤い点滅)
    letterboxRatio_ = state.letterbox;
    flashAlpha_ = state.warningFlash;
    UpdateOverlaySprites();

    // 演出が終わったら戦闘開始(カメラ・ボスの見た目は、戦闘開始時の状態にちょうど一致している)
    if (introduction_.IsFinished()) {
        BeginBattle();
        return;
    }

    DrawIntroductionUI();
}

// ---------------------------------------------------------------------------------------------
// 戦闘
// ---------------------------------------------------------------------------------------------

void GameScene::BeginBattle() {
    phase_ = GamePhase::kBattle;

    // チュートリアル・演出中に発射した弾やレーザーが、戦闘開始直後に当たらないようにする
    player_->ClearBullets();
    boss_->ClearAttacks();
    lockOn_->Reset();

    // 練習用の的は、もう使わない(スキップした場合のために、確実に見えなくする)
    for (BossPart &target : trainingTargets_) {
        target.SetVisualScale(0.0f);
    }

    // 画面の演出を消す
    letterboxRatio_ = 0.0f;
    flashAlpha_ = 0.0f;
    UpdateOverlaySprites();

    // プレイヤー追従カメラへ戻す(演出の終了位置と同じなので、見た目は途切れない)
    cameraManager_->SetType(GameCameraManager::Type::kNormal);
    cameraManager_->GetNormalCamera().SetTarget(player_.get());
    cameraManager_->GetNormalCamera().ClearLockOn();
    cameraManager_->Reset();

    // ボスの Update() が見た目を戦闘中の状態にし、ここから攻撃待機を進める
    player_->SetInputEnabled(true);

    battleBannerTimer_ = kBattleBannerFrames;
}

void GameScene::UpdateBattle() {
    // ロックオンの入力と対象の更新(カメラとプレイヤーへ反映する)
    UpdateLockOn();

    // デバッグカメラ操作中はプレイヤーを動かさない
    player_->SetInputEnabled(!cameraManager_->IsDebugCamera());

    // 上下左右キーを、通常カメラの画面の向きに合わせて移動方向へ変換する
    player_->SetCameraDirection(cameraManager_->GetNormalCamera().GetCamera());
    player_->Update();

    // ボスの更新(プレイヤーの方を向き、距離を保つ)と、当たり判定
    boss_->Update(player_->GetPosition());
    CheckCollisions();

    // プレイヤーの更新後にカメラを更新(F1 でデバッグカメラ切り替え)
    cameraManager_->Update();
    UpdateSkydome();

    // 戦闘開始の表示
    if (battleBannerTimer_ > 0) {
        --battleBannerTimer_;
        DrawBattleBanner();
    }

    CheckGameResult();
}

// ---------------------------------------------------------------------------------------------
// 画面の演出
// ---------------------------------------------------------------------------------------------

void GameScene::UpdateOverlaySprites() {
    // 上の帯は上から、下の帯は下から、画面の内側へ滑り込む
    letterboxTop_->SetPosition({ 0.0f, -kLetterboxHeight * (1.0f - letterboxRatio_) });
    letterboxBottom_->SetPosition({ 0.0f, kScreenHeight - kLetterboxHeight * letterboxRatio_ });
    flashOverlay_->SetColor({ 1.0f, 0.05f, 0.05f, flashAlpha_ });
}

void GameScene::DrawTutorialUI() {
    // 画面左上に小さなチェックリストを表示する。ゲーム画面を大きく隠さない。
    const ImGuiIO &io = ImGui::GetIO();
    ImDrawList *draw = ImGui::GetForegroundDrawList();
    ImFont *font = ImGui::GetFont();

    constexpr float panelX = 22.0f;
    constexpr float panelY = 22.0f;
    constexpr float panelW = 310.0f;
    constexpr float headerH = 42.0f;
    constexpr float rowH = 29.0f;
    constexpr float panelH = headerH + rowH * TutorialSequence::kStepCount + 58.0f;

    const ImU32 panel = Rgba(7, 12, 22, 0.78f);
    const ImU32 edge = Rgba(100, 175, 210, 0.65f);
    const ImU32 white = Rgba(240, 245, 250, 1.0f);
    const ImU32 muted = Rgba(165, 180, 195, 0.9f);
    const ImU32 cyan = Rgba(80, 205, 240, 1.0f);
    const ImU32 green = Rgba(105, 225, 155, 1.0f);
    const ImU32 gold = Rgba(255, 215, 110, 1.0f);

    // Windows.h の min / max マクロとの衝突を避けるため、変数名を変更する。
    const ImVec2 panelMin(panelX, panelY);
    const ImVec2 panelMax(panelX + panelW, panelY + panelH);
    draw->AddRectFilled(panelMin, panelMax, panel, 8.0f);
    draw->AddRect(panelMin, panelMax, edge, 8.0f, 0, 1.2f);

    draw->AddText(font, 18.0f, ImVec2(panelX + 14.0f, panelY + 11.0f), cyan, "TUTORIAL");
    char count[24]{};
    std::snprintf(count, sizeof(count), "%02d / %02d",
        (std::min)(tutorial_.GetStepNumber(), TutorialSequence::kStepCount),
        TutorialSequence::kStepCount);
    const ImVec2 countSize = font->CalcTextSizeA(15.0f, FLT_MAX, 0.0f, count);
    draw->AddText(font, 15.0f,
        ImVec2(panelX + panelW - countSize.x - 14.0f, panelY + 13.0f), muted, count);

    for (int i = 0; i < TutorialSequence::kStepCount; ++i) {
        const float y = panelY + headerH + rowH * static_cast<float>(i);
        const bool done = tutorial_.IsStepDone(i);
        const bool current = !tutorial_.IsFinished() && i == tutorial_.GetStepNumber() - 1;
        const ImU32 rowColor = current ? Rgba(50, 105, 135, 0.42f) : Rgba(0, 0, 0, 0.0f);
        if (current) {
            draw->AddRectFilled(ImVec2(panelX + 8.0f, y + 1.0f),
                ImVec2(panelX + panelW - 8.0f, y + rowH - 1.0f), rowColor, 5.0f);
        }

        const ImVec2 checkCenter(panelX + 25.0f, y + rowH * 0.5f);
        const ImU32 checkColor = done ? green : (current ? gold : muted);
        draw->AddCircle(checkCenter, 8.0f, checkColor, 16, 1.6f);
        if (done) {
            draw->AddLine(ImVec2(checkCenter.x - 4.0f, checkCenter.y),
                ImVec2(checkCenter.x - 1.0f, checkCenter.y + 3.0f), green, 2.0f);
            draw->AddLine(ImVec2(checkCenter.x - 1.0f, checkCenter.y + 3.0f),
                ImVec2(checkCenter.x + 5.0f, checkCenter.y - 4.0f), green, 2.0f);
        } else if (current) {
            draw->AddCircleFilled(checkCenter, 3.0f, gold, 12);
        }

        const char *name = TutorialSequence::GetStepName(i);
        draw->AddText(font, 16.0f, ImVec2(panelX + 45.0f, y + 6.0f),
            done ? green : (current ? white : muted), name);
    }

    // 現在の操作説明と進行度
    const float infoY = panelY + headerH + rowH * TutorialSequence::kStepCount + 7.0f;
    if (!tutorial_.IsFinished()) {
        const int index = tutorial_.GetStepNumber() - 1;
        draw->AddText(font, 14.0f, ImVec2(panelX + 14.0f, infoY), cyan,
            TutorialSequence::GetStepInstruction(index));
        const float barX = panelX + 14.0f;
        const float barY = infoY + 23.0f;
        const float barW = panelW - 28.0f;
        draw->AddRectFilled(ImVec2(barX, barY), ImVec2(barX + barW, barY + 4.0f),
            Rgba(70, 85, 100, 0.9f), 2.0f);
        draw->AddRectFilled(ImVec2(barX, barY),
            ImVec2(barX + barW * Saturate(tutorial_.GetProgress()), barY + 4.0f), cyan, 2.0f);
    } else {
        draw->AddText(font, 14.0f, ImVec2(panelX + 14.0f, infoY), green, "TRAINING COMPLETE");
    }

    // スキップ案内はパネルの外、右下に小さく表示
    const char *skipText = "ENTER : SKIP";
    const ImVec2 skipSize = font->CalcTextSizeA(14.0f, FLT_MAX, 0.0f, skipText);
    const float skipX = io.DisplaySize.x - skipSize.x - 24.0f;
    const float skipY = io.DisplaySize.y - 27.0f;
    draw->AddText(font, 14.0f, ImVec2(skipX, skipY), muted, skipText);
}

void GameScene::DrawIntroductionUI() {
    // 仮UI(ImGui)。最終的にスプライトのUIへ置き換える場合は、この関数だけ差し替える。
    const BossIntroduction::State &state = introduction_.GetState();
    const ImGuiIO &io = ImGui::GetIO();
    const float centerX = io.DisplaySize.x * 0.5f;
    ImDrawList *draw = ImGui::GetForegroundDrawList();

    // ---- WARNING ----
    if (state.warningText > 0.01f) {
        const float y = io.DisplaySize.y * 0.24f;
        DrawTextCentered(
            draw, "WARNING", centerX, y, 112.0f,
            Rgba(255, 50, 50, state.warningText), Rgba(0, 0, 0, state.warningText * 0.8f));
        DrawTextCentered(
            draw, "A POWERFUL ENEMY APPROACHES", centerX, y + 128.0f, 30.0f,
            Rgba(255, 255, 255, state.warningText), Rgba(0, 0, 0, state.warningText * 0.8f));
    }

    // ---- ボスの名前:左から滑り込んで現れる帯 ----
    if (state.nameAlpha > 0.01f) {
        const float bandTop = io.DisplaySize.y * 0.60f;
        const float bandHeight = 150.0f;
        const float a = state.nameAlpha;

        // 帯と、上下の細い金色の線
        draw->AddRectFilled(
            ImVec2(0.0f, bandTop), ImVec2(io.DisplaySize.x, bandTop + bandHeight),
            Rgba(0, 0, 0, 0.6f * a));
        draw->AddRectFilled(
            ImVec2(0.0f, bandTop), ImVec2(io.DisplaySize.x, bandTop + 3.0f),
            Rgba(230, 180, 70, a));
        draw->AddRectFilled(
            ImVec2(0.0f, bandTop + bandHeight - 3.0f), ImVec2(io.DisplaySize.x, bandTop + bandHeight),
            Rgba(230, 180, 70, a));

        // 名前と二つ名(左から滑り込む)
        const float slide = (1.0f - state.nameSlide) * -260.0f;
        DrawTextCentered(
            draw, kBossName, centerX + slide, bandTop + 22.0f, 76.0f,
            Rgba(255, 255, 255, a), Rgba(0, 0, 0, a * 0.8f));
        DrawTextCentered(
            draw, kBossSubtitle, centerX + slide * 1.4f, bandTop + 108.0f, 28.0f,
            Rgba(230, 190, 100, a), Rgba(0, 0, 0, a * 0.8f));
    }

    // ---- スキップの案内(下の黒帯の中) ----
    if (state.skipHint > 0.01f) {
        const char *skipText = "ENTER : Skip";
        const ImVec2 skipSize = ImGui::GetFont()->CalcTextSizeA(20.0f, FLT_MAX, 0.0f, skipText);
        draw->AddText(
            ImGui::GetFont(), 20.0f,
            ImVec2(io.DisplaySize.x - skipSize.x - 28.0f, io.DisplaySize.y - kLetterboxHeight * 0.5f - skipSize.y * 0.5f),
            Rgba(255, 255, 255, 0.8f * state.skipHint), skipText);
    }
}

void GameScene::DrawBattleBanner() {
    const ImGuiIO &io = ImGui::GetIO();
    ImDrawList *draw = ImGui::GetForegroundDrawList();

    // 出た直後に素早く現れ、後半でゆっくり消える
    const float remain = static_cast<float>(battleBannerTimer_) / static_cast<float>(kBattleBannerFrames);
    const float elapsed = 1.0f - remain;
    const float alpha = Saturate(elapsed / 0.1f) * Saturate(remain / 0.35f);
    const float pop = 1.0f + 0.25f * (1.0f - Saturate(elapsed / 0.15f));

    DrawTextCentered(
        draw, "BATTLE START", io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.28f, 80.0f * pop,
        Rgba(255, 235, 90, alpha), Rgba(0, 0, 0, alpha * 0.8f));
}

void GameScene::CheckCollisions() {
    // ---- プレイヤーの弾 → ボスの各パーツ(XZ平面の円同士) ----
    // 本体と各コアのうち、撃破されていないものが対象。
    // コアが残っている間、本体はダメージを受けない(弾は当たって消える)
    if (!boss_->IsDead()) {
        const std::vector<BossPart *> parts = boss_->GetTargets();

        for (auto &bullet : player_->GetBullets()) {
            if (bullet->IsDead()) {
                continue;
            }

            const Vector3 &bulletPos = bullet->GetPosition();

            for (BossPart *part : parts) {
                // このフレームの途中で撃破されたパーツは飛ばす
                if (part->IsDead()) {
                    continue;
                }

                const Vector3 &partPos = part->GetPosition();
                const float dx = bulletPos.x - partPos.x;
                const float dz = bulletPos.z - partPos.z;
                const float radius = bullet->GetRadius() + part->GetRadius();

                if (dx * dx + dz * dz <= radius * radius) {
                    part->OnHit(1);
                    bullet->OnHit();
                    break;
                }
            }

            // 撃破したら、残りの弾は判定しない
            if (boss_->IsDead()) {
                break;
            }
        }
    }

    // ---- ボスのレーザー → プレイヤー ----
    // 予告線の間は IsHarmful() が false なので、当たらない
    for (const auto &laser : boss_->GetLasers()) {
        if (laser->IsHarmful() &&
            laser->HitsCircle(player_->GetPosition(), player_->GetHitRadius())) {
            player_->OnHit();
            break;
        }
    }

    // ---- ボスの弾 → プレイヤー ----
    const Vector3 &playerPos = player_->GetPosition();

    for (auto &bullet : boss_->GetBullets()) {
        if (bullet->IsDead()) {
            continue;
        }

        const Vector3 &bulletPos = bullet->GetPosition();
        const float dx = bulletPos.x - playerPos.x;
        const float dz = bulletPos.z - playerPos.z;
        const float radius = bullet->GetRadius() + player_->GetHitRadius();

        if (dx * dx + dz * dz <= radius * radius) {
            // 無敵中は OnHit が無視される。弾は当たった時点で消す
            player_->OnHit();
            bullet->OnHit();
        }
    }
}

void GameScene::CheckGameResult() {
    // 勝敗の判定(同時の場合はプレイヤーの敗北を優先)
    if (player_->IsDead()) {
        isGameOver_ = true;
    } else if (boss_->IsDead()) {
        isClear_ = true;
    }

    // プレイヤーが敗北した場合
    if (isGameOver_) {
        RequestSceneChange(SceneType::kGameOver);
        return;
    }

    // ボスを撃破した場合
    if (isClear_) {
        RequestSceneChange(SceneType::kClear);
    }
}
