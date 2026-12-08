#pragma once
#include "KamataEngine.h"

#include "Asset/AssetManager.h"
#include "Audio/SeManager.h"
#include "Math/Easing.h"

#include <algorithm>
#include <memory>

// ポーズ画面(再開 / リトライ / タイトル)
//
// GameScene の上に重ねて表示する。開いている間は GameScene が自分の更新を止めるので、
// ゲームの時間(演出・弾・タイマー)はそのまま止まる。
// 操作は TitleScene と同じ:W/S・↑↓ で選び、Enter/Space で決定。ESC か P でも、開閉できる。
//
// 使い方:
//   Initialize()         … GameScene::Initialize で一度
//   Open()               … ポーズキーが押されたとき
//   Update()             … 開いている間、毎フレーム
//   TakeResult()         … 決定された項目を一度だけ受け取る(None なら何も決まっていない)
//   Draw()               … 最前面で毎フレーム(閉じていれば何も描かない)
class PauseMenu {
public:
    enum class Result {
        kNone,
        kResume, // 再開
        kRetry,  // リトライ
        kTitle,  // タイトルへ
    };

    void Initialize() {
        AssetManager *assets = AssetManager::GetInstance();

        auto create = [&](const char *file, const KamataEngine::Vector2 &pos, const KamataEngine::Vector2 &size) {
            std::unique_ptr<KamataEngine::Sprite> sprite(
                KamataEngine::Sprite::Create(assets->GetTextureHandle(file), pos));
            sprite->SetSize(size);
            return sprite;
        };

        // 画面を暗くする(白い1ピクセルを黒に塗って、全画面に伸ばす)
        overlay_ = create("white1x1.png", { 0.0f, 0.0f }, { kScreenWidth, kScreenHeight });
        overlay_->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });

        // 「PAUSE」の文字(544x178)
        title_ = create("images/Pause.png", { kTitleX, kTitleY }, { kTitleWidth, kTitleHeight });

        // 項目(181x261 に、再開 / リトライ / タイトル の3行)
        menu_ = create("images/pauseMenu.png", { kMenuX, kMenuY }, { kMenuWidth, kMenuHeight });

        // カーソル(TitleScene と同じ画像・大きさ)
        cursor_ = create("images/cursor.png", { kCursorX, CursorTargetY(0) }, { 66.0f, 76.0f });

        Close();
    }

    void Open() {
        isOpen_ = true;
        selected_ = 0;
        result_ = Result::kNone;
        openTime_ = 0.0f;
        cursorY_ = cursorStartY_ = cursorEndY_ = CursorTargetY(0);
        cursorMoveTime_ = kCursorMoveDuration;
        Apply();
    }

    void Close() {
        isOpen_ = false;
        result_ = Result::kNone;
    }

    bool IsOpen() const {
        return isOpen_;
    }

    // 決定された項目を返す(一度受け取ると None に戻る)
    Result TakeResult() {
        const Result result = result_;
        result_ = Result::kNone;
        return result;
    }

    void Update() {
        if (!isOpen_) {
            return;
        }

        KamataEngine::Input *input = KamataEngine::Input::GetInstance();

        // ESC / P:ポーズを閉じて再開
        if (input->TriggerKey(DIK_ESCAPE) || input->TriggerKey(DIK_P)) {
            Decide(Result::kResume);
            return;
        }

        // 上下で選択(端では反対側へ回る)
        int move = 0;
        if (input->TriggerKey(DIK_UP) || input->TriggerKey(DIK_W)) {
            move = -1;
        } else if (input->TriggerKey(DIK_DOWN) || input->TriggerKey(DIK_S)) {
            move = 1;
        }
        if (move != 0) {
            selected_ = (selected_ + move + kItemCount) % kItemCount;
            SeManager::Play(Se::kMenuSelect);

            // カーソルは、いまの位置から滑らかに動く
            cursorStartY_ = cursorY_;
            cursorEndY_ = CursorTargetY(selected_);
            cursorMoveTime_ = 0.0f;
        }

        // 決定
        if (input->TriggerKey(DIK_RETURN) || input->TriggerKey(DIK_SPACE)) {
            switch (selected_) {
            case 0:
                Decide(Result::kResume);
                break;
            case 1:
                Decide(Result::kRetry);
                break;
            default:
                Decide(Result::kTitle);
                break;
            }
            return;
        }

        openTime_ += 1.0f / 60.0f;
        cursorMoveTime_ += 1.0f / 60.0f;
        Apply();
    }

    void Draw() {
        if (!isOpen_) {
            return;
        }

        KamataEngine::Sprite::PreDraw();
        overlay_->Draw();
        title_->Draw();
        menu_->Draw();
        cursor_->Draw();
        KamataEngine::Sprite::PostDraw();
    }

private:
    void Decide(Result result) {
        SeManager::Play(Se::kMenuDecide);
        result_ = result;
        // 再開のときは、その場で閉じる。リトライ・タイトルは、シーンが切り替わるまで開いたままにする
        if (result == Result::kResume) {
            isOpen_ = false;
        }
    }

    // 項目 index のカーソルのY(項目の行の中心に合わせる)
    static float CursorTargetY(int index) {
        return kMenuY + kRowCenterY[index] * kMenuScale - kCursorCenterOffset;
    }

    void Apply() {
        // 開くとき、暗幕を少しずつ濃くする
        const float t = std::clamp(openTime_ / kOverlayFadeTime, 0.0f, 1.0f);
        const float alpha = kOverlayAlpha * Easing::Interpolate<float>(EasingMode::EaseOutCubic, t, 0.0f, 1.0f);
        overlay_->SetColor({ 0.0f, 0.0f, 0.0f, alpha });

        // カーソルの移動(TitleScene と同じ EaseOutCubic)
        const float moveT = std::clamp(cursorMoveTime_ / kCursorMoveDuration, 0.0f, 1.0f);
        cursorY_ = Easing::Interpolate<float>(EasingMode::EaseOutCubic, moveT, cursorStartY_, cursorEndY_);
        cursor_->SetPosition({ kCursorX, cursorY_ });
    }

    // ---- レイアウト(画面 1280x720)----
    static constexpr float kScreenWidth = 1280.0f;
    static constexpr float kScreenHeight = 720.0f;

    // 「PAUSE」の文字:元画像 544x178 を 0.6 倍、画面の中央上寄り
    static constexpr float kTitleWidth = 544.0f * 0.6f;
    static constexpr float kTitleHeight = 178.0f * 0.6f;
    static constexpr float kTitleX = (kScreenWidth - kTitleWidth) * 0.5f;
    static constexpr float kTitleY = 70.0f;

    // 項目:元画像 181x261(等倍)、画面の中央
    static constexpr float kMenuScale = 1.0f;
    static constexpr float kMenuWidth = 181.0f * kMenuScale;
    static constexpr float kMenuHeight = 261.0f * kMenuScale;
    static constexpr float kMenuX = (kScreenWidth - kMenuWidth) * 0.5f;
    static constexpr float kMenuY = 290.0f;

    // 元画像での、各行(再開 / リトライ / タイトル)の中心のY
    static constexpr int kItemCount = 3;
    static constexpr float kRowCenterY[kItemCount] = { 45.5f, 136.5f, 217.0f };

    // カーソル:項目の文字の左隣。画像の中の矢印の中心が行の中心に来るよう、上へずらす量
    static constexpr float kCursorX = kMenuX - 59.0f;
    static constexpr float kCursorCenterOffset = 36.0f;

    static constexpr float kOverlayAlpha = 0.6f;     // 暗幕の濃さ
    static constexpr float kOverlayFadeTime = 0.15f; // 暗幕が濃くなる時間(秒)
    static constexpr float kCursorMoveDuration = 0.2f;

    bool isOpen_ = false;
    Result result_ = Result::kNone;
    int selected_ = 0;
    float openTime_ = 0.0f;

    float cursorY_ = 0.0f;
    float cursorStartY_ = 0.0f;
    float cursorEndY_ = 0.0f;
    float cursorMoveTime_ = 0.0f;

    std::unique_ptr<KamataEngine::Sprite> overlay_;
    std::unique_ptr<KamataEngine::Sprite> title_;
    std::unique_ptr<KamataEngine::Sprite> menu_;
    std::unique_ptr<KamataEngine::Sprite> cursor_;
};
