#include "GameScene.h"

#include "Asset/AssetManager.h"
#include "Camera/GameCameraManager.h"
#include "Objects/Arena/Arena.h"
#include "Objects/Boss/Boss.h"
#include "Objects/Player/LockOn.h"
#include "Objects/Player/Player.h"
#include "Objects/Skydome/Skydome.h"

#include <vector>

using namespace KamataEngine;

GameScene::GameScene() = default;
GameScene::~GameScene() = default;

void GameScene::Initialize() {
    InitializeObjects();
}

void GameScene::Update() {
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

    // スカイドームはカメラのXZ位置に追従させる
    // (高さは地面のまま。ドームの中心をカメラの高さに上げると、
    //  プレイヤーがドームの外側になって隠れることがあるため)
    const Vector3 &cameraPos = cameraManager_->GetCamera().translation_;
    skydome_->SetTranslation({ cameraPos.x, 0.0f, cameraPos.z });
    skydome_->Update();

    CheckGameResult();
}

void GameScene::Draw() {
    // 有効なカメラを毎フレーム渡す(切り替えに追従するため)
    const KamataEngine::Camera &camera = cameraManager_->GetCamera();

    Model::PreDraw();

    skydome_->Draw(camera);
    arena_->Draw(camera);
    boss_->Draw(camera);
    player_->Draw(camera);

    Model::PostDraw();
}

void GameScene::InitializeObjects() {
    AssetManager *assets = AssetManager::GetInstance();

    // ステージ(円形。縁の目印は仮モデル)
    constexpr float kArenaRadius = 45.0f;
    const Vector3 arenaCenter{ 0.0f, 0.0f, 0.0f };

    // スカイドーム
    modelSkydome_ = assets->GetModel("skydome");
    skydome_ = std::make_unique<Skydome>();
    skydome_->Initialize(modelSkydome_);

    // プレイヤー
    modelPlayer_ = assets->GetModel("player");

    arena_ = std::make_unique<Arena>();
    // 床のモデル(Resources/stage/stage.obj)。無ければ nullptr になり、縁の目印だけ描画される
    Model *modelStage = assets->GetModel("stage");
    Model *modelLantern = assets->GetModel("lantern");
    arena_->Initialize(modelLantern, arenaCenter, kArenaRadius, 16, modelStage);

    player_ = std::make_unique<Player>();
    player_->Initialize(modelPlayer_);

    // プレイヤーは、矩形(カメラと同じ範囲)と円形の両方の内側に収める
    player_->SetMovableArea(
        -kArenaRadius, kArenaRadius, -kArenaRadius, kArenaRadius);
    player_->SetMovableCircle(arenaCenter.x, arenaCenter.z, kArenaRadius - 1.0f);

    // ロックオン
    lockOn_ = std::make_unique<LockOn>();

    // ボス(本体とコアが、ステージ上の決まった位置に固定される。モデルはすべて仮置き)
      // ボス(本体=回る立方体、輪、分身体=手)
    boss_ = std::make_unique<Boss>();

    Model *modelBossCube = assets->GetModel("boss_cube");
    Model *modelBossRingTri = assets->GetModel("boss_ring_tri");
    Model *modelBossRingQuad = assets->GetModel("boss_ring_quad");
    Model *modelBossHand = assets->GetModel("boss_hand");
    Model *modelBossHandMir = assets->GetModel("boss_hand_mirror");
    Model *modelLaser = assets->GetModel("laser");
    Model *modelBullet = assets->GetModel("bullet");

    boss_->Initialize(
        modelBossCube,
        { modelBossRingTri, modelBossRingQuad, modelBossRingTri },  // 輪(外側 → 内側)
        { modelBossHandMir, modelBossHand },                        // 分身体(コア1・コア2)
        modelLaser,
        modelBullet,
        arena_->GetCenter(), arena_->GetRadius());

    // カメラ(プレイヤーを追従)
    cameraManager_ = std::make_unique<GameCameraManager>();
    cameraManager_->Initialize();
    cameraManager_->SetMovableArea(
        { -kArenaRadius, kArenaRadius, -kArenaRadius, kArenaRadius });
    cameraManager_->SetTarget(player_.get());
    cameraManager_->Reset();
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

    // 狙える対象(ダメージを与えられるコア。コアが全滅したら本体)から選ぶ
    lockOn_->Update(
        boss_->GetLockOnTargets(),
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
