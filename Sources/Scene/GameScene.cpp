#include "GameScene.h"

#include "GameState/TutorialState.h"
#include "GameState/BossIntroductionState.h"
#include "GameState/BattleState.h"

#include "Asset/AssetManager.h"
#include "Input/InputManager.h"
#include "Input/InputManager.h"
#include "Audio/SeManager.h"
#include "Audio/BgmManager.h"
#include "Camera/GameCameraManager.h"
#include "Objects/Stage/Stage.h"
#include "Objects/Boss/Boss.h"
#include "Objects/Player/LockOn.h"
#include "Objects/Player/Player.h"
#include "Objects/Skydome/Skydome.h"

#include <algorithm>
#include <cmath>
#include <vector>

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

    // ---- 登場演出・戦闘開始の文字(Resources/images のテクスチャ。表示サイズは画像の実寸)----
    const Vector2 kSkipHintSize = { 136.0f, 37.0f };   // キーボード用
    const Vector2 kSkipHintGamePadSize = { 88.0f, 37.0f }; // skipHintPad.webp の実寸
    const Vector2 kBossNameSize = { 847.0f, 178.0f };  // bossName.png
    constexpr float kBossNameScale = 0.7f;                 // 名前の表示倍率(帯の高さに収める)

    // ボスの名前の帯(画面の下寄りに、左から滑り込む)
    constexpr float kNameBandTop = kScreenHeight * 0.60f;
    constexpr float kNameBandHeight = 150.0f;
    constexpr float kNameLineHeight = 3.0f;

    // ---- 被弾したときのカメラシェイク(小さめ)----
    constexpr float kDamageShakePosition = 0.35f; // 位置の揺れ(ワールド距離)
    constexpr float kDamageShakeRotation = 0.008f; // 見下ろし角・傾きの揺れ(ラジアン。約0.5度)
    constexpr int kDamageShakeFrames = 18;         // 揺れる長さ(フレーム)

    // ---- 体力バー(white1x1 のスプライト)----
    // ボス:画面上部の中央に、長めの赤いバー
    const Vector2 kBossHpBarSize = { 780.0f, 24.0f };
    const Vector2 kBossHpBarPosition = { (kScreenWidth - 780.0f) * 0.5f, 32.0f };
    const Vector4 kBossHpColor = { 0.85f, 0.10f, 0.12f, 1.0f };
    // 両手:ボスの体力バーの下に、左右に並べる(合わせた幅がボスのバーと同じ)
    constexpr float kHandHpBarGap = 20.0f;   // 左右のバーの間隔
    constexpr float kHandHpBarHeight = 12.0f;
    constexpr float kHandHpBarTopMargin = 14.0f; // ボスのバーとの間隔(枠の分を含む)
    const float kHandHpBarWidth = (780.0f - kHandHpBarGap) * 0.5f;
    const Vector2 kHandHpBarSize = { kHandHpBarWidth, kHandHpBarHeight };
    const Vector2 kLeftHandHpBarPosition = { (kScreenWidth - 780.0f) * 0.5f, 32.0f + 24.0f + kHandHpBarTopMargin };
    const Vector2 kRightHandHpBarPosition = { kLeftHandHpBarPosition.x + kHandHpBarWidth + kHandHpBarGap, kLeftHandHpBarPosition.y };
    const Vector4 kHandHpColor = { 0.95f, 0.55f, 0.12f, 1.0f };
    const Vector4 kHandHpTrailColor = { 1.0f, 0.85f, 0.55f, 1.0f };
    // プレイヤー:画面の左下に、青いバー
    const Vector2 kPlayerHpBarSize = { 320.0f, 22.0f };
    const Vector2 kPlayerHpBarPosition = { 48.0f, kScreenHeight - 48.0f - 22.0f };
    const Vector4 kPlayerHpColor = { 0.15f, 0.45f, 0.95f, 1.0f };

    // ---- チュートリアルの練習用の的 ----
    struct TargetSpec {
        float x;
        float z;
    };
    constexpr TargetSpec kTargetSpecs[] = {
        { -12.0f, 16.0f }, // 自機の前方、左寄り
        { 12.0f,  16.0f },  // 自機の前方、右寄り(少し遠い)
    };
    constexpr float kTargetScale = 2.0f;  // boss_cube は小さいので、大きく拡大する
    constexpr float kTargetRadius = 1.6f; // 弾が当たる半径
    constexpr float kTargetHover = 1.6f;  // 浮かせる高さ

    // ---- 補助 ----
    float Saturate(float value) {
        return std::clamp(value, 0.0f, 1.0f);
    }
} // namespace

GameScene::GameScene() = default;
GameScene::~GameScene() {
    // 咆哮の途中でリトライ・タイトルへ戻っても、次の画面に鳴り残らないようにする
    SeManager::Stop(Se::kBossRoar);
    SeManager::Stop(Se::kImpact);
}

void GameScene::Initialize() {
    isGameOver_ = false;
    isClear_ = false;
    showHpBars_ = false;
    letterboxRatio_ = 0.0f;
    flashAlpha_ = 0.0f;

    InitializeObjects();
    InitializeSprites();
    pauseMenu_.Initialize();
    InitializeTrainingTargets();

    // ボスはまだ登場していない(登場演出まで、見えない状態にしておく)
    boss_->UpdatePresentation(player_->GetPosition(), BossAppearance::Hidden());

    // 2回目以降のプレイは、チュートリアルを飛ばして登場演出から始める。
    if (kSkipTutorialOnRetry && g_hasCompletedTutorial) {
        ChangeGameState(IGameState::GameStateType::kBossIntroduction);
    } else {
        ChangeGameState(IGameState::GameStateType::kTutorial);
    }
}

void GameScene::Update() {
    InputManager::GetInstance().UpdateFrame();
    if (!currentState_) {
        return;
    }

    // ---- ポーズ ----
    // 開いている間は、ゲームの更新を止める(演出・弾・タイマーもそのまま止まる)
    if (pauseMenu_.IsOpen()) {
        pauseMenu_.Update();

        switch (pauseMenu_.TakeResult()) {
        case PauseMenu::Result::kRetry:
            RequestSceneChange(SceneType::kGame); // GameScene を作り直す
            break;
        case PauseMenu::Result::kTitle:
            RequestSceneChange(SceneType::kTitle);
            break;
        default:
            break; // kResume は PauseMenu が自分で閉じる。次のフレームからゲームが進む
        }
        return;
    }

    // ESC / P でポーズ(勝敗が決まって、画面を切り替える最中は開かない)
    if (!IsSceneChangeRequested()) {
        Input *input = Input::GetInstance();
        if (input->TriggerKey(DIK_ESCAPE) || input->TriggerKey(DIK_P) ||
            InputManager::GetInstance().IsMenuTriggered()) {
            pauseMenu_.Open();
            return;
        }
    }

    currentState_->Update(*this);

    // Update() が戻ってから State を交換する。
    // State 自身の Update 中に自分自身を破棄しないため。
    if (currentState_->HasGameStateChangeRequested()) {
        const IGameState::GameStateType nextState = currentState_->TakeNextGameState();
        ChangeGameState(nextState);
    }
}

void GameScene::ChangeGameState(IGameState::GameStateType nextState) {
    switch (nextState) {
    case IGameState::GameStateType::kTutorial:
        currentState_ = std::make_unique<TutorialState>();
        break;
    case IGameState::GameStateType::kBossIntroduction:
        currentState_ = std::make_unique<BossIntroductionState>();
        break;
    case IGameState::GameStateType::kBattle:
        currentState_ = std::make_unique<BattleState>();
        break;
    }

    if (currentState_) {
        currentState_->Initialize(*this);
    }
}

void GameScene::Draw() {
    // 有効なカメラを毎フレーム渡す(切り替えに追従するため)
    const KamataEngine::Camera &camera = cameraManager_->GetCamera();

    Model::PreDraw();

    skydome_->Draw(camera);
    stage_->Draw(camera);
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
    if (showHpBars_) {
        bossHpBar_.Draw();
        leftHandHpBar_.Draw();
        rightHandHpBar_.Draw();
        playerHpBar_.Draw();
    }
    if (letterboxRatio_ > 0.001f) {
        letterboxTop_->Draw();
        letterboxBottom_->Draw();
    }

    Sprite::PostDraw();

    if (currentState_) {
        currentState_->Draw(*this);
    }

    // ポーズ画面は最前面(閉じているときは何も描かない)
    pauseMenu_.Draw();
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

    // ボス(身体・頭部兼コア・左右の手)
    Model *modelBossBody = assets->GetModel("bossBody");
    Model *modelBossHead = assets->GetModel("bossHead");
    Model *modelBossLeftHand = assets->GetModel("bossLeftHand");
    Model *modelBossRightHand = assets->GetModel("bossRightHand");

    Model *modelBulletBoss = assets->GetModel("bulletBoss");
    Model *modelLaser = assets->GetModel("laser");


    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize(modelSkydome);

    stage_ = std::make_unique<Stage>();
    stage_->Initialize(modelStage, modelLantern);

    player_ = std::make_unique<Player>();
    player_->Initialize(modelPlayer, modelBulletPlayer);
    // ステージの範囲内でプレイヤーを移動させる
    const float stageRadius = stage_->GetRadius();
    player_->SetMovableArea(-stageRadius, stageRadius, -stageRadius, stageRadius);
    player_->SetMovableCircle(
        stage_->GetCenter().x,
        stage_->GetCenter().z,
        stageRadius - 1.0f);
    // ロックオン
    lockOn_ = std::make_unique<LockOn>();

    // ボス
    boss_ = std::make_unique<Boss>();
    boss_->Initialize(
        modelBossBody,
        modelBossHead,
        modelBossLeftHand,
        modelBossRightHand,
        modelLaser,
        modelBulletBoss,
        stage_->GetCenter(),
        stageRadius);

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

    // 体力バー
    bossHpBar_.Initialize(handle, kBossHpBarPosition, kBossHpBarSize, kBossHpColor);
    leftHandHpBar_.Initialize(handle, kLeftHandHpBarPosition, kHandHpBarSize, kHandHpColor, kHandHpTrailColor);
    rightHandHpBar_.Initialize(handle, kRightHandHpBarPosition, kHandHpBarSize, kHandHpColor, kHandHpTrailColor);
    playerHpBar_.Initialize(handle, kPlayerHpBarPosition, kPlayerHpBarSize, kPlayerHpColor,
        { 0.65f, 0.85f, 1.0f, 1.0f });

    // 文字・帯のスプライト(位置と色は、表示するときに毎フレーム設定する)
    AssetManager *assets = AssetManager::GetInstance();
    auto createSprite = [assets](const char *file, const Vector2 &size) {
        std::unique_ptr<Sprite> sprite(Sprite::Create(assets->GetTextureHandle(file), { 0.0f, 0.0f }));
        sprite->SetSize(size);
        return sprite;
        };

    skipHint_ = createSprite("images/skipHint.png", kSkipHintSize);
    skipHintGamePad_ = createSprite("images/skipHintPad.png", kSkipHintGamePadSize);

    bossNameText_ = createSprite(
        "images/bossName.png",
        { kBossNameSize.x * kBossNameScale, kBossNameSize.y * kBossNameScale });

    letterboxRatio_ = 0.0f;
    flashAlpha_ = 0.0f;
}

void GameScene::InitializeTrainingTargets() {
    Model *modelTarget = AssetManager::GetInstance()->GetModel("tutorialObject");

    for (int i = 0; i < kTrainingTargetCount; ++i) {
        BossPart &target = trainingTargets_[i];
        target.Initialize(modelTarget, kTargetScale, kTargetRadius, 1);
        target.SetPose({ kTargetSpecs[i].x, 0.0f, kTargetSpecs[i].z }, {});
        target.SetHoverHeight(kTargetHover);
        target.SetSpin({ 0.02f, 0.03f, 0.012f });
        target.Update();
    }
}

void GameScene::UpdateLockOn(int cycleDirection, bool useTrainingTargets) {
    Input *input = Input::GetInstance();

    // デバッグカメラの操作中はロックオン操作を受け付けない
    const bool canOperate = !cameraManager_->IsDebugCamera();

    GameNormalCamera &camera = cameraManager_->GetNormalCamera();

    // 狙える対象を取得
    std::vector<BossPart *> candidates;

    if (useTrainingTargets) {
        for (BossPart &target : trainingTargets_) {
            candidates.push_back(&target);
        }
    } else {
        candidates = boss_->GetLockOnTargets();
    }

    // ロックオン対象の選択・切り替え
    const BossPart *previousTarget = lockOn_->GetTarget();
    lockOn_->Update(
        candidates,
        player_->GetPosition(),
        camera.GetYaw(),
        canOperate && (input->TriggerKey(DIK_TAB) ||
            InputManager::GetInstance().IsLeftTriggerTriggered()),
        canOperate ? cycleDirection : 0
    );

    // 新しく対象をロックした・対象が切り替わったときに鳴らす(ロック解除では鳴らさない)
    if (lockOn_->GetTarget() != nullptr && lockOn_->GetTarget() != previousTarget) {
        SeManager::Play(Se::kTargetLock);
    }

    // 選択した対象をカメラへ反映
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
                SeManager::Play(Se::kBossDamage); // 的に当たった手ごたえ
                bullet->OnHit();
                ++hitCount;
                break;
            }
        }
    }

    return hitCount;
}

// ---------------------------------------------------------------------------------------------
// ボス登場演出
// ---------------------------------------------------------------------------------------------

void GameScene::BeginBossIntroduction(BossIntroduction &introduction) {
    g_hasCompletedTutorial = true;

    lockOn_->Reset();
    boss_->ClearAttacks();

    GameNormalCamera &camera = cameraManager_->GetNormalCamera();
    camera.ClearLockOn();
    cameraManager_->SetType(GameCameraManager::Type::kNormal);

    // 演出開始時のカメラ
    BossIntroduction::CameraPose startPose;
    startPose.position = camera.GetTranslation();
    startPose.rotation = camera.GetCamera().rotation_;

    // 演出終了時のカメラ
    camera.SetTarget(player_.get());
    cameraManager_->Reset();

    BossIntroduction::CameraPose endPose;
    endPose.position = camera.GetTranslation();
    endPose.rotation = camera.GetCamera().rotation_;

    // 演出中はカメラを固定
    camera.SetTarget(nullptr);
    camera.SetPose(startPose.position, startPose.rotation);

    // Stateが所有するBossIntroductionを初期化
    introduction.Begin(boss_->GetPosition(), startPose, endPose);
}

// ---------------------------------------------------------------------------------------------
// 戦闘
// ---------------------------------------------------------------------------------------------

void GameScene::BeginBattle() {
    // 戦闘の BGM
    BgmManager::Play(Bgm::kBattle, 0.5f);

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

    // 被弾の検出は、戦闘開始時のHPを基準にする
    lastPlayerHP_ = player_->GetHP();

    // 体力バーを表示する(満タンの状態から始める)
    showHpBars_ = true;
    bossHpBar_.Reset(1.0f);
    leftHandHpBar_.Reset(1.0f);
    rightHandHpBar_.Reset(1.0f);
    playerHpBar_.Reset(1.0f);

    // 演出終了・スキップのどちらでも、ボスの見た目を戦闘開始状態へ確定する。
    boss_->EndPresentation(player_->GetPosition());

    // プレイヤー追従カメラへ戻す(演出の終了位置と同じなので、見た目は途切れない)
    cameraManager_->SetType(GameCameraManager::Type::kNormal);
    cameraManager_->GetNormalCamera().SetTarget(player_.get());
    cameraManager_->GetNormalCamera().ClearLockOn();
    cameraManager_->Reset();

    // ボスの見た目を戦闘開始状態へ戻したうえで、操作を解禁する。
    player_->SetInputEnabled(true);
}

void GameScene::UpdateBattle() {
    // デバッグカメラ操作中はプレイヤーを動かさない
    player_->SetInputEnabled(!cameraManager_->IsDebugCamera());

    // カメラの向きに合わせて移動方向を設定
    player_->SetCameraDirection(cameraManager_->GetNormalCamera().GetCamera());

    // プレイヤーの更新（Commandによる入力処理）
    player_->Update();

    // ロックオン対象の更新
    UpdateLockOn(player_->ConsumeTargetSwitchDirection(), false);

    // ボスの更新(プレイヤーの方を向き、距離を保つ)と、当たり判定
    boss_->Update(player_->GetPosition());
    CheckCollisions();
    UpdateDamageShake();
    UpdateHpBars();

    // プレイヤーの更新後にカメラを更新(F1 でデバッグカメラ切り替え)
    cameraManager_->Update();
    UpdateSkydome();

    CheckGameResult();
}

// ---------------------------------------------------------------------------------------------
// 画面の演出
// ---------------------------------------------------------------------------------------------

void GameScene::UpdateDamageShake() {
    // プレイヤーのHPが減ったら、被弾として小さくカメラを揺らす。
    // (無敵時間中の被弾はHPが減らないので、揺れない)
    const int hp = player_->GetHP();
    if (hp < lastPlayerHP_) {
        cameraManager_->GetNormalCamera().Shake(
            kDamageShakePosition, kDamageShakeRotation, kDamageShakeFrames);
    }
    lastPlayerHP_ = hp;
}

void GameScene::UpdateHpBars() {
    const int bossMax = (std::max)(boss_->GetMaxHP(), 1);
    const int playerMax = (std::max)(player_->GetMaxHP(), 1);

    const int handMax = (std::max)(boss_->GetHandMaxHP(), 1);

    bossHpBar_.Update(static_cast<float>(boss_->GetHP()) / static_cast<float>(bossMax));
    leftHandHpBar_.Update(static_cast<float>(boss_->GetLeftHandHP()) / static_cast<float>(handMax));
    rightHandHpBar_.Update(static_cast<float>(boss_->GetRightHandHP()) / static_cast<float>(handMax));
    playerHpBar_.Update(static_cast<float>(player_->GetHP()) / static_cast<float>(playerMax));
}

void GameScene::UpdateOverlaySprites() {
    // 上の帯は上から、下の帯は下から、画面の内側へ滑り込む
    letterboxTop_->SetPosition({ 0.0f, -kLetterboxHeight * (1.0f - letterboxRatio_) });
    letterboxBottom_->SetPosition({ 0.0f, kScreenHeight - kLetterboxHeight * letterboxRatio_ });
    flashOverlay_->SetColor({ 1.0f, 0.05f, 0.05f, flashAlpha_ });
}

void GameScene::DrawIntroductionUI(const BossIntroduction::State &state) {
    const float centerX = kScreenWidth * 0.5f;

    Sprite::PreDraw();

    // ---- ボスの名前(咆哮のシェイク中):黒い帯と金色の線の上に、名前のテクスチャを左から滑り込ませる ----
    if (state.nameAlpha > 0.01f) {
        const float a = Saturate(state.nameAlpha);

        const float nameWidth = kBossNameSize.x * kBossNameScale;
        const float nameHeight = kBossNameSize.y * kBossNameScale;
        const float slide = (1.0f - state.nameSlide) * -260.0f;
        bossNameText_->SetPosition({
            centerX + slide - nameWidth * 0.5f,
            kNameBandTop + (kNameBandHeight - nameHeight) * 0.5f });
        bossNameText_->SetColor({ 1.0f, 1.0f, 1.0f, a });
        bossNameText_->Draw();
    }

    // ---- スキップの案内(下の黒帯の中) ----
    if (state.skipHint > 0.01f) {
        // どちらの画像も画面右端・黒帯中央を基準に配置する。
        // 画像幅が異なるため左上座標は異なるが、右端と垂直中心は一致する。
        const float hintY =
            kScreenHeight - kLetterboxHeight * 0.5f - kSkipHintSize.y * 0.5f;
        skipHint_->SetPosition({
            kScreenWidth - kSkipHintSize.x - 28.0f, hintY });
        skipHint_->SetColor({ 1.0f, 1.0f, 1.0f, 0.8f * Saturate(state.skipHint) });

        if (skipHintGamePad_) {
            skipHintGamePad_->SetPosition({
                kScreenWidth - kSkipHintGamePadSize.x - 28.0f, hintY });
            skipHintGamePad_->SetColor({ 1.0f, 1.0f, 1.0f, 0.8f * Saturate(state.skipHint) });
        }

        const bool gamePad = InputManager::GetInstance().GetLastUsedDevice() ==
            InputManager::Device::GamePad;
        if (gamePad && skipHintGamePad_) skipHintGamePad_->Draw();
        else skipHint_->Draw();
    }

    Sprite::PostDraw();
}

void GameScene::CheckCollisions() {
    // ---- プレイヤーの弾 → ボスの攻撃可能パーツ(XZ平面の円同士) ----
    // 両手との戦闘中は手、コア露出中は頭部兼コアだけが対象になる。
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
                    // ダメージが入ったときだけ鳴らす(無敵で弾かれたときは鳴らさない)
                    if (part->OnHit(1)) {
                        SeManager::Play(Se::kBossDamage);
                    }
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