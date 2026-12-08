#include "TutorialState.h"

#include "../GameScene.h"
#include "Asset/AssetManager.h"
#include "Camera/GameCameraManager.h"
#include "Objects/Boss/Boss.h"
#include "Objects/Player/LockOn.h"
#include "Objects/Player/Player.h"
#include "Audio/SeManager.h"
#include "Input/InputManager.h"

#include <algorithm>
#include <cmath>

using namespace KamataEngine;

namespace {
    // ---- チュートリアル表示のレイアウト(画面 1280x720、左上基準)----
    // 元のデザイン(説明画像 620x246、チェックマーク 34px・行間 49.2px)を、そのままの比率で
    // kScale 倍に縮め、画面の左上の隅に寄せる。位置・大きさはここだけで調整できる。
    constexpr float kScale = 0.55f;
    constexpr Vector2 kOrigin{ 20.0f, 20.0f }; // チェックマークの左上(ブロック全体の左上)

    // 元のデザインでの、ブロックの左上(チェックマークの左端)からの相対位置
    constexpr float kTextOffsetX = 46.0f; // 説明画像の左端
    constexpr float kTextOffsetY = -8.0f; // 説明画像の上端(1行目のチェックマークより少し上)
    constexpr Vector2 kTextSize{ 620.0f, 246.0f };
    constexpr float kMarkSize = 34.0f;
    constexpr float kRowGap = 49.2f;

// ---- スキップの案内(画面の右下)----
// 表示するスプライトは GameScene の skipHint_(登場演出と同じもの。画像は 136x37)
constexpr float kScreenWidth = 1280.0f;
constexpr float kScreenHeight = 720.0f;
constexpr Vector2 kSkipHintSize{ 136.0f, 37.0f }; // キーボード用
constexpr Vector2 kSkipHintGamePadSize{ 88.0f, 37.0f }; // Xbox用画像の実寸
constexpr float kSkipHintMargin = 28.0f; // 画面の右端・下端からの余白
constexpr float kSkipHintAlpha = 0.8f;
} // namespace

void TutorialState::Initialize(GameScene &scene) {
    step_ = Step::kMove;
    amount_ = 0.0f;
    goal_ = kMoveGoal;
    clearTimer_ = 0;
    finishedTimer_ = 0;
    hasLastPosition_ = false;
    switchBaseTarget_ = nullptr;

    AssetManager *assets = AssetManager::GetInstance();

    const uint32_t textHandle = assets->GetTextureHandle("images/TutorialText.png");
    const uint32_t gamePadTextHandle = assets->GetTextureHandle("images/TutorialTextPad.png");
    const uint32_t checkHandle = assets->GetTextureHandle("images/CheckMark.png");

    // チュートリアル説明画像
    tutorialText_.reset(
        Sprite::Create(textHandle, {
            kOrigin.x + kTextOffsetX * kScale,
            kOrigin.y + kTextOffsetY * kScale })
            );

    tutorialText_->SetSize({ kTextSize.x * kScale, kTextSize.y * kScale });
    tutorialTextGamePad_.reset(Sprite::Create(gamePadTextHandle, {
        kOrigin.x + kTextOffsetX * kScale,
        kOrigin.y + kTextOffsetY * kScale }));
    tutorialTextGamePad_->SetSize({ kTextSize.x * kScale, kTextSize.y * kScale });

    // チェックマーク
    const float markSize = kMarkSize * kScale;
    const float firstY = kOrigin.y;
    const float rowGap = kRowGap * kScale;

    constexpr Vector2 textureSize{ 128.0f, 128.0f };

    for (int i = 0; i < kStepCount; ++i) {
        const float y = firstY + rowGap * static_cast<float>(i);

        for (int state = 0; state < 3; ++state) {
            // テクスチャの切り出し位置
            const Vector2 textureLeftTop{ 128.0f * static_cast<float>(state), 0.0f };

            // スプライト生成
            checkMarks_[i][state].reset(Sprite::Create(checkHandle, { kOrigin.x, y }));

            // テクスチャ範囲設定
            checkMarks_[i][state]->SetTextureRect(textureLeftTop, textureSize);

            // 表示サイズ
            checkMarks_[i][state]->SetSize({ markSize, markSize });
        }
    }

    scene.lockOn_->Reset();
}

void TutorialState::Update(GameScene &scene) {
    Input *input = Input::GetInstance();

    scene.player_->SetInputEnabled(!scene.cameraManager_->IsDebugCamera());
    scene.player_->SetCameraDirection(scene.cameraManager_->GetNormalCamera().GetCamera());
    scene.player_->Update();
    scene.UpdateLockOn(scene.player_->ConsumeTargetSwitchDirection(), true);

    scene.UpdateTrainingTargets(1.0f);
    scene.boss_->UpdatePresentation(scene.player_->GetPosition(), BossAppearance::Hidden());

    const Vector3 &position = scene.player_->GetPosition();
    float moved = 0.0f;
    if (hasLastPosition_) {
        const float dx = position.x - lastPosition_.x;
        const float dz = position.z - lastPosition_.z;
        moved = std::sqrt(dx * dx + dz * dz);
    }
    lastPosition_ = position;
    hasLastPosition_ = true;

    if (step_ == Step::kFinished) {
        if (finishedTimer_ < kFinishedHoldFrames) {
            ++finishedTimer_;
        }
    } else if (clearTimer_ > 0) {
        if (--clearTimer_ == 0) {
            AdvanceStep();
        }
    } else {
        switch (step_) {
        case Step::kMove:
            amount_ += moved;
            break;
        case Step::kShoot:
            amount_ += static_cast<float>(scene.CheckTutorialHits());
            break;
        case Step::kLockOn:
            if (scene.lockOn_->IsLockedOn()) {
                amount_ = goal_;
            }
            break;
        case Step::kSwitchTarget:
            if (!scene.lockOn_->IsLockedOn()) {
                switchBaseTarget_ = nullptr;
            } else if (switchBaseTarget_ == nullptr) {
                switchBaseTarget_ = scene.lockOn_->GetTarget();
            } else if (scene.lockOn_->GetTarget() != switchBaseTarget_) {
                amount_ = goal_;
            }
            break;
        case Step::kStrafe:
            if (input->PushKey(DIK_LSHIFT) || input->PushKey(DIK_RSHIFT) ||
                InputManager::GetInstance().IsRightTriggerPressed()) {
                amount_ += moved;
            }
            break;
        case Step::kFinished:
            break;
        }

        if (amount_ >= goal_) {
            amount_ = goal_;
            clearTimer_ = kClearFrames;
        }
    }

    scene.cameraManager_->Update();
    scene.UpdateSkydome();

    if (InputManager::GetInstance().IsSkipTriggered() ||
        (step_ == Step::kFinished && finishedTimer_ >= kFinishedHoldFrames)) {
        RequestGameStateChange(GameStateType::kBossIntroduction);
    }
}

void TutorialState::Draw(GameScene &scene) {
    Sprite::PreDraw();
    DrawChecklist();

    // スキップの案内。入力デバイスに応じて画像を切り替える。
    if (scene.skipHint_) {
        // 両画像を右下基準でそろえる。幅が異なるため左端のX座標だけ個別に計算する。
        const float hintY = kScreenHeight - kSkipHintSize.y - kSkipHintMargin;
        scene.skipHint_->SetPosition({
            kScreenWidth - kSkipHintSize.x - kSkipHintMargin, hintY });
        scene.skipHint_->SetColor({ 1.0f, 1.0f, 1.0f, kSkipHintAlpha });

        if (scene.skipHintGamePad_) {
            scene.skipHintGamePad_->SetPosition({
                kScreenWidth - kSkipHintGamePadSize.x - kSkipHintMargin, hintY });
            scene.skipHintGamePad_->SetColor({ 1.0f, 1.0f, 1.0f, kSkipHintAlpha });
        }

        const bool gamePad = InputManager::GetInstance().GetLastUsedDevice() ==
            InputManager::Device::GamePad;
        if (gamePad && scene.skipHintGamePad_) scene.skipHintGamePad_->Draw();
        else scene.skipHint_->Draw();
    }

    Sprite::PostDraw();
}

void TutorialState::AdvanceStep() {
    amount_ = 0.0f;
    switch (step_) {
    case Step::kMove:
        step_ = Step::kShoot;
        goal_ = kShootGoal;
        break;
    case Step::kShoot:
        step_ = Step::kLockOn;
        goal_ = 1.0f;
        break;
    case Step::kLockOn:
        step_ = Step::kSwitchTarget;
        goal_ = 1.0f;
        // 既にロックオンしている場合は、その対象から切り替える。
        // 次フレームに GameScene 側で現在の対象を取得する。
        switchBaseTarget_ = nullptr;
        break;
    case Step::kSwitchTarget:
        step_ = Step::kStrafe;
        goal_ = kStrafeGoal;
        break;
    case Step::kStrafe:
        step_ = Step::kFinished;
        finishedTimer_ = 0;
        SeManager::Play(Se::kTutorialClear); // チュートリアルを全部終えた
        goal_ = 1.0f;
        break;
    case Step::kFinished:
        break;
    }
}

int TutorialState::GetStepNumber() const {
    return IsFinished() ? kStepCount : static_cast<int>(step_) + 1;
}

bool TutorialState::IsStepDone(int index) const {
    if (index < 0 || index >= kStepCount) {
        return false;
    }
    if (IsFinished()) {
        return true;
    }
    const int current = static_cast<int>(step_);
    return index < current || (index == current && clearTimer_ > 0);
}

float TutorialState::GetProgress() const {
    if (IsFinished() || goal_ <= 0.0f) {
        return 1.0f;
    }
    return std::clamp(amount_ / goal_, 0.0f, 1.0f);
}

void TutorialState::DrawChecklist() {
    const bool gamePad = InputManager::GetInstance().GetLastUsedDevice() ==
        InputManager::Device::GamePad;
    if (gamePad && tutorialTextGamePad_) tutorialTextGamePad_->Draw();
    else if (tutorialText_) tutorialText_->Draw();

    // チェックマークは、現在の状態に対応する画像を表示する。
    // Sprite のテクスチャ切り出しは Initialize 時に作成する。
    for (int i = 0; i < kStepCount; ++i) {
        const bool done = IsStepDone(i);
        const bool current = !IsFinished() && i == static_cast<int>(step_);
        const int state = current ? 1 : (done ? 2 : 0);
        if (checkMarks_[i][state]) {
            checkMarks_[i][state]->Draw();
        }
    }
}
