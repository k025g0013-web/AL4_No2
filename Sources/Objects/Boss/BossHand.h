#pragma once

#include "BossPart.h"

class BossBody;

class BossHand : public BossPart {
public:
    BossHand() = default;
    ~BossHand() = default;

    void Initialize(
        KamataEngine::Model *model,
        float scale, float radius, int maxHP
    );

    // 身体からの相対位置を設定
    void SetLocalOffset(const KamataEngine::Vector3 &offset) {
        localOffset_ = offset;
    }

    const KamataEngine::Vector3 &GetLocalOffset() const {
        return localOffset_;
    }

    // 身体のTransformを基準に更新
    void UpdateFromBody(
        const BossBody &body,
        const KamataEngine::Vector3 &targetPosition
    );

    // ---- プレイヤー追従(追いかける) ----
    // プレイヤーから distance だけ離れた「目標地点」を追いかけて、一定の速さで近づく。
    // 目標地点は、「プレイヤーから見たボスの方向」から左右へ sideAngle だけ開いた所なので、
    // 左右の手が重ならず、プレイヤーが動けば手も遅れて追ってくる(目標地点に着いたら止まる)。
    struct FollowSetting {
        float side = 1.0f;       // 左右どちらに寄るか(-1 = 左、+1 = 右。プレイヤーがボスを向いたときの向き)
        float distance = 16.0f;  // プレイヤーとの距離(この距離で止まる)
        float sideAngle = 0.5f;  // ボスの方向から左右へ開く角度(ラジアン。0.5 ≒ 29°)
        float maxSpeed = 0.2f;   // 追いかける速さ(1フレームの移動量)。プレイヤーより遅くすると振り切れる
        float slowRadius = 6.0f; // 目標地点にこの距離まで近づいたら、だんだん減速して止まる
        KamataEngine::Vector3 areaCenter{}; // 動ける範囲の中心
        float areaRadius = 0.0f;            // 動ける範囲の半径(0 以下なら制限しない)
    };

    void SetFollowSetting(const FollowSetting &setting) {
        followSetting_ = setting;
    }

    // true の間、プレイヤーに追従する。false にすると、身体の定位置へ戻る(次に true にしたとき定位置から動き出す)
    void SetFollowPlayer(bool enabled) {
        followEnabled_ = enabled;
        if (!enabled) {
            hasFollowPosition_ = false;
        }
    }

private:
    KamataEngine::Vector3 CalcFollowPosition(
        const KamataEngine::Vector3 &homePosition,
        const KamataEngine::Vector3 &targetPosition);

    // 身体からの相対位置
    KamataEngine::Vector3 localOffset_{};

    // プレイヤー追従
    FollowSetting followSetting_{};
    bool followEnabled_ = false;
    bool hasFollowPosition_ = false;
    KamataEngine::Vector3 followPosition_{}; // 追いかけている現在位置
};