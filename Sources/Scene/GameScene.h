#pragma once
#include "KamataEngine.h"
#include "IScene.h"

#include "BossIntroduction.h"
#include "TutorialSequence.h"
#include "Objects/Boss/BossPart.h"

#include <array>
#include <memory>

class Stage;
class Boss;
class GameCameraManager;
class Laser;
class LockOn;
class Player;
class Skydome;

class GameScene : public IScene {
public:
    GameScene();
    ~GameScene() override;

    void Initialize() override;
    void Update() override;
    void Draw() override;

private:
    enum class GamePhase {
        kTutorial,          // 操作チュートリアル(練習用の的を使う。ボスはまだ登場していない)
        kBossIntroduction,  // ボス登場演出
        kBattle,            // 通常戦闘
    };

    // ゲームオブジェクトの初期化
    void InitializeObjects();
    void InitializeSprites();
    void DrawTutorialUI();
    void InitializeTrainingTargets();

    // フェーズごとの更新
    void UpdateTutorial();
    void UpdateBossIntroduction();
    void UpdateBattle();

    // フェーズ遷移
    void BeginBossIntroduction();
    void BeginBattle();

    void UpdateSkydome();

    // ---- チュートリアル ----
    // 練習用の的の更新(visualScale は大きさの倍率。0 で見えなくなる)
    void UpdateTrainingTargets(float visualScale);

    // プレイヤーの弾が的に当たった回数(当たった弾は消え、的は光る。ダメージはない)
    int CheckTutorialHits();

    // デモのレーザーの結果(当たらずに終わったか、当たったか)
    TutorialSequence::DodgeResult UpdateDemoLaser();

    // ---- 画面の演出 ----
    // 上下の黒帯・赤い点滅(スプライト)の位置と色を、letterboxRatio_ と flashAlpha_ に合わせる
    void UpdateOverlaySprites();

    // 登場演出・戦闘開始の文字表示(ImGui)
    void DrawIntroductionUI();
    void DrawBattleBanner();

    // ロックオン(Tab で入。連打で次の対象へ、一周すると切。Q/E で画面の左右の隣の対象へ)。
    // 対象をカメラへ伝える(プレイヤーの向きには影響しない)
    // チュートリアル中は練習用の的を、戦闘中はボスのコアなどを狙う
    void UpdateLockOn();

    // 当たり判定
    //   プレイヤーの弾 → ボスの各パーツ(本体・各コア)
    //   ボスのレーザー・弾 → プレイヤー
    void CheckCollisions();

    // ゲームの終了判定
    void CheckGameResult();

private:
    // ゲーム進行
    GamePhase phase_ = GamePhase::kTutorial;

    // チュートリアルの進行と、ボス登場演出のタイムライン
    TutorialSequence tutorial_;
    BossIntroduction introduction_;

    // 練習用の的(チュートリアルのあいだだけ存在する。ロックオンできて、撃つと光るが、壊れない)
    static constexpr int kTrainingTargetCount = 2;
    std::array<BossPart, kTrainingTargetCount> trainingTargets_;

    // チュートリアルで撃ったデモのレーザー(終わったら nullptr)
    const Laser *demoLaser_ = nullptr;
    bool isDemoLaserHit_ = false;

    // 画面の演出(スプライト)
    std::unique_ptr<KamataEngine::Sprite> letterboxTop_;
    std::unique_ptr<KamataEngine::Sprite> letterboxBottom_;
    std::unique_ptr<KamataEngine::Sprite> flashOverlay_;

    float letterboxRatio_ = 0.0f; // 上下の黒帯の出具合(0〜1)
    float flashAlpha_ = 0.0f;     // 画面を赤くする強さ(0〜1)

    // 戦闘開始の表示の残りフレーム
    int battleBannerTimer_ = 0;

    // カメラ
    std::unique_ptr<GameCameraManager> cameraManager_;

    // 円形のステージ
    std::unique_ptr<Stage> arena_;

    // プレイヤー
    std::unique_ptr<Player> player_;

    // ロックオン(狙う対象の選択)
    std::unique_ptr<LockOn> lockOn_;

    // ボス
    std::unique_ptr<Boss> boss_;

    // スカイドーム
    std::unique_ptr<Skydome> skydome_;

    // ゲーム終了判定
    bool isGameOver_ = false;
    bool isClear_ = false;
};
