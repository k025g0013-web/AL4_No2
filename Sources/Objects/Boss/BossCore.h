#pragma once
#include "BossPart.h"

class BossBody;

class BossCore : public BossPart {
public:
    BossCore() = default;
    ~BossCore() = default;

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

    // 身体基準でワールドTransformを更新
    void UpdateFromBody(
        const BossBody &body,
        const KamataEngine::Vector3 &targetPosition
    );

private:
    // 身体からの相対位置
    KamataEngine::Vector3 localOffset_{};
};