#pragma once
#include "KamataEngine.h"

#include "AI/BehaviorTree.h"

#include "BossAppearance.h"
#include "BossBody.h"
#include "BossCore.h"
#include "BossHand.h"
#include "BossBullet.h"
#include "Laser.h"

#include <list>
#include <memory>
#include <random>
#include <vector>

// ボス本体(頭部兼コア)の攻撃パターン
class Boss {
public:
    Boss() = default;
    ~Boss() = default;
    Boss(const Boss &) = delete;
    Boss &operator=(const Boss &) = delete;

    void Initialize(
        KamataEngine::Model *bodyModel,
        KamataEngine::Model *coreModel,
        KamataEngine::Model *leftHandModel,
        KamataEngine::Model *rightHandModel,
        KamataEngine::Model *laserModel,
        KamataEngine::Model *bulletModel,
        const KamataEngine::Vector3 &arenaCenter,
        float arenaRadius);

    void Update(const KamataEngine::Vector3 &targetPosition);
    void Draw(const KamataEngine::Camera &camera);

    // 登場演出用。攻撃AIと弾の移動は進めず、パーツの見た目とレーザーだけ更新する。
    void UpdatePresentation(
        const KamataEngine::Vector3 &targetPosition,
        const BossAppearance &appearance);
    void EndPresentation(const KamataEngine::Vector3 &targetPosition);

    const Laser *FireDemoLaser();
    void ClearAttacks();

    bool IsDead() const { return core_.IsDead(); }
    int GetHP() const { return core_.GetHP(); }
    int GetMaxHP() const { return core_.GetMaxHP(); }

    int GetAliveHandCount() const;

    // 体力バー用。手の体力(破壊済みは 0)。手が復活するときは、満タンに戻る。
    int GetLeftHandHP() const { return leftHand_.GetHP(); }
    int GetRightHandHP() const { return rightHand_.GetHP(); }
    int GetHandMaxHP() const { return leftHand_.GetMaxHP(); }
    bool AreHandsDestroyed() const { return GetAliveHandCount() == 0; }

    // 旧Scene側との一時的な互換用。意味は「生きている手の数」。
    int GetAliveCoreCount() const { return GetAliveHandCount(); }
    bool AreCoresDestroyed() const { return AreHandsDestroyed(); }

    // 現在ダメージを与えられるパーツのみ返す。
    std::vector<BossPart *> GetTargets();
    std::vector<BossPart *> GetLockOnTargets();

    // ボスの基準位置(塔の根元の中心・地面)。アリーナの円の内側、+Z側の縁寄りにある。
    // 登場演出で身体が上空/地下にあっても変わらない。
    const KamataEngine::Vector3 &GetPosition() const { return bossBase_; }

    const std::list<std::unique_ptr<Laser>> &GetLasers() const { return lasers_; }
    std::list<std::unique_ptr<BossBullet>> &GetBullets() { return bullets_; }

private:
    enum class Phase {
        kHands,       // 手がコアを守っている
        kCore,        // コア露出中
        kSecondHands, // HP半分以下で手が復活
        kDead,
    };

    void BuildBehaviorTree();
    void UpdatePhase();
    void BeginSecondHandPhase();
    void InitializeHands();
    void ConfigureHandFollow();
    void UpdateBob();
    void UpdateHitShake();
    void UpdateParts();
    void UpdateHandAttacks();
    void UpdateLasers();
    void UpdateBullets();

    // ---- 身体の向きと、パーツ配置の座標変換 ----
    // 身体の向き(Y軸回転)。基準の向き + 演出で加える回転。
    float BodyYaw() const { return kBodyYaw + appearance_.bodyRotation.y; }
    // 身体を回したとき、塔の根元の中心が動かないよう、身体の原点を補正するずれ(ワールド座標)。
    KamataEngine::Vector3 BodyOriginShift() const;
    // 「塔の根元の中心」基準のワールド向きの配置を、身体の原点基準のローカル座標へ変換する。
    // (BossCore / BossHand は、ローカル座標を身体のYaw分だけ回してから足すため、その逆回転を掛ける)
    KamataEngine::Vector3 ToBodyLocal(const KamataEngine::Vector3 &fromBase) const;

    bool IsEnraged() const { return core_.GetHP() * 2 <= core_.GetMaxHP(); }

    void FireSlash();
    float NextSlashAngleDeg();
    void FireAimedFan(const KamataEngine::Vector3 &origin, int wayCount, float spreadDeg, float speed);
    void FireRadial(const KamataEngine::Vector3 &origin, int count, float speed, float offsetDeg);
    void FireRing(const KamataEngine::Vector3 &origin, int count, float speed, float &offsetDeg);
    void FireSpiral(const KamataEngine::Vector3 &origin, int arms, float speed, float stepDeg, float &offsetDeg);

private:
    // モデルポインタ(手の復活時にも再利用する)
    KamataEngine::Model *bodyModel_ = nullptr;
    KamataEngine::Model *coreModel_ = nullptr;
    KamataEngine::Model *leftHandModel_ = nullptr;
    KamataEngine::Model *rightHandModel_ = nullptr;
    KamataEngine::Model *laserModel_ = nullptr;
    KamataEngine::Model *bulletModel_ = nullptr;

    BossBody body_;
    BossCore core_;
    BossHand leftHand_;
    BossHand rightHand_;

    BossAppearance appearance_{};
    KamataEngine::Vector3 arenaCenter_{};
    KamataEngine::Vector3 bossBase_{}; // 塔の根元の中心(アリーナの外側)
    float arenaRadius_ = 0.0f;
    KamataEngine::Vector3 targetPosition_{};
    Phase phase_ = Phase::kHands;
    bool hasEnteredSecondHandPhase_ = false;
    bool isPresentation_ = false;

    // ---- モデルのサイズ感 ----
    // 各OBJは「同じ縮尺」で作られている(Blender上の実寸)。
    //   bossBody : 高さ約12(Y -1.3〜10.5)、根元は約2x2.4、上部のバンドで幅約5.7
    //   bossCore : 直径約1.2(正二十面体)
    //   bossHand : 幅約1.0
    // 縮尺が揃っていないと大きさの比が崩れるため、3パーツとも同じ倍率を掛ける。
    static constexpr float kModelScale = 3.0f;
    static constexpr float kBodyScale = kModelScale;
    static constexpr float kCoreScale = kModelScale;
    static constexpr float kHandScale = 5.0f;

    // 当たり判定の半径(モデル半径 × 倍率)
    static constexpr float kCoreRadius = 1.9f; // コア半径 約0.62 × 3
    static constexpr float kHandRadius = 1.5f; // 手の半径 約0.5 × 3
    static constexpr int kCoreMaxHP = 100;
    static constexpr int kHandMaxHP = 30;

    // ---- 身体の向き ----
    // bossBody.obj は幅の広い方向が X、狭い方向が Z。そのままだと向きが 90° ずれて見えるため、
    // Y軸まわりに kBodyYaw だけ回して正面を自機側(-Z)へ向ける。
    // 逆向きに見える場合は、符号を反転(-π/2)してください。
    static constexpr float kBodyYaw = -1.57079633f;

    // bossBody.obj は、根元の中心が原点から X = -0.73 ずれている(上へ行くほど -X へ傾く)。
    // 回転後も根元の中心が基準位置に来るよう、BodyOriginShift() で身体の原点を補正する。
    static constexpr float kBodyModelPivotX = -1.5f;

    // ---- ボスの置き場所 ----
    // 塔はアリーナの円の内側、+Z 側の縁寄りに立たせる。コアは塔の手前(円の中心側)に浮かぶので、
    // 自機は円の内側からコアを真正面に見て攻撃できる。
    //   コアの位置      = 円周から kCoreRingInset だけ内側(円周 40 なら半径 27)
    //   塔の根元の背面  = コアよりさらに奥 約9.7(= 6.5 + 根元の奥行き約3.2) → 半径 約36.7
    // ステージ縁のランタン(円周上、幅約3・奥行約1.7 → 内縁は円周 -0.9 ほど)に塔の根元が
    // かからないよう、kCoreRingInset は 11 以上にしておく。
    static constexpr float kCoreRingInset = 15.0f;

    // コア・手の配置(「塔の根元の中心」を原点とするローカル座標。-Z が自機側 = 正面)
    // 塔の根元は半径 約3.6 なので、その手前にコア、左右に手が浮かぶ。
    static constexpr float kCoreOffsetX = 0.0f;
    static constexpr float kCoreOffsetY = -0.8f;
    static constexpr float kCoreOffsetZ = -1.0f;
    static constexpr float kCoreYaw = 1.5707963f;        // コアの初期Y軸回転(ラジアン)。

    static constexpr float kHandOffsetX = 5.5f;
    static constexpr float kHandOffsetY = 1.6f;
    static constexpr float kHandOffsetZ = -10.0f;

    // ---- 上下のゆらぎ(Sin波)----
    // コア露出中(Phase::kCore)以外は、身体と両手が縦にゆっくり揺れる。
    // 手は身体に付いているので、身体の揺れに合わせて動く。そこへ手ごとの揺れを足して、位相をずらす。
    static constexpr float kBobPeriodSeconds = 3.0f;  // 1往復の長さ(秒)
    static constexpr float kBodyBobAmplitude = 0.6f;  // 身体の振れ幅(ワールド距離)
    static constexpr float kHandBobAmplitude = 0.4f;  // 手の振れ幅(身体の揺れに足す)
    static constexpr float kLeftHandBobPhase = 1.0f;  // 左手の位相のずれ(ラジアン)
    static constexpr float kRightHandBobPhase = 2.0f; // 右手の位相のずれ(ラジアン)
    static constexpr float kBobBlendPerFrame = 0.03f; // 揺れの入り・切りの滑らかさ(大きいほど素早い)

    // ---- コア被弾時の小刻みな揺れ ----
    // コアがダメージを受けるたびに、身体(に付いているコア)が横方向に小刻みに震える。
    // 当たり続けている間は、震えが続く。
    static constexpr int kHitShakeFrames = 12;        // 1回の被弾で震える長さ(フレーム)
    static constexpr float kHitShakeAmplitude = 0.25f; // 震えの大きさ(ワールド距離)
    static constexpr float kHitShakeSpeedX = 2.4f;     // 震えの速さ(ラジアン/フレーム。大きいほど細かい)
    static constexpr float kHitShakeSpeedZ = 1.7f;

    // ---- 手のプレイヤー追従 ----
    static constexpr float kHandFollowDistance = 16.0f;  // プレイヤーとの距離(この距離で止まる)
    static constexpr float kHandFollowSideAngle = 0.5f;  // ボス方向から左右へ開く角度(ラジアン)
    static constexpr float kHandFollowSpeed = 0.15f;     // 追う速さ(プレイヤーの speed_ 0.3 より遅くする)
    static constexpr float kHandFollowSlowRadius = 6.0f; // 目標に近づいたら減速を始める距離

    static constexpr float kLeftHandYaw = 2.25f;
    static constexpr float kRightHandYaw = 1.0f;

    static constexpr int kStartDelayFrames = 90;
    static constexpr int kCoreAttackDelayFrames = 60;
    static constexpr int kSecondHandHPThreshold = kCoreMaxHP / 2;
    int lastCoreHP_ = 0;     // 前のフレームのコアHP(減ったら被弾)
    int hitShakeTimer_ = 0;  // 被弾の震えの残りフレーム
    float bobTimer_ = 0.0f;  // Sin波の進み(ラジアン)
    float bobWeight_ = 0.0f; // 揺れの強さ(0 = 止まる、1 = 揺れる)
    int startDelay_ = kStartDelayFrames;
    int coreAttackDelay_ = kCoreAttackDelayFrames;

    // 手の自機狙い弾幕。左右で発射タイミングをずらす。
    static constexpr int kHandAttackInterval = 100;
    int leftHandAttackTimer_ = 20;
    int rightHandAttackTimer_ = 70;

    static constexpr float kSlashWidth = 2.0f;
    static constexpr int kSlashWarningFrames = 40;
    static constexpr int kSlashExtendFrames = 10;
    static constexpr int kSlashStayFrames = 60;
    static constexpr float kSlashMargin = 10.0f;
    static constexpr float kSlashMinAngleDiffDeg = 35.0f;
    float lastSlashAngleDeg_ = 0.0f;
    std::mt19937 rng_{ std::random_device{}() };

    float ringOffsetDeg_ = 0.0f;
    float spiralOffsetDeg_ = 0.0f;
    std::list<std::unique_ptr<Laser>> lasers_;
    std::list<std::unique_ptr<BossBullet>> bullets_;
    BT::NodePtr behaviorTree_;
};
