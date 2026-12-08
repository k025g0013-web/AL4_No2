#pragma once
#include "KamataEngine.h"

// ボスの見た目・演出用Transform情報
struct BossAppearance {
    // 身体
    KamataEngine::Vector3 bodyOffset{};
    KamataEngine::Vector3 bodyRotation{};
    KamataEngine::Vector3 bodyScale{ 1.0f, 1.0f, 1.0f };

    // 頭部
    KamataEngine::Vector3 coreOffset{};
    KamataEngine::Vector3 coreRotation{};
    KamataEngine::Vector3 coreScale{ 1.0f, 1.0f, 1.0f };

    // 左手
    KamataEngine::Vector3 leftHandOffset{};
    KamataEngine::Vector3 leftHandRotation{};
    KamataEngine::Vector3 leftHandScale{ 1.0f, 1.0f, 1.0f };

    // 右手
    KamataEngine::Vector3 rightHandOffset{};
    KamataEngine::Vector3 rightHandRotation{};
    KamataEngine::Vector3 rightHandScale{ 1.0f, 1.0f, 1.0f };

    // 登場前・チュートリアル中にボス全体を隠す状態
    inline static BossAppearance Hidden() {
        BossAppearance appearance{};
        appearance.bodyOffset = { 0.0f, -9.0f, 0.0f };
        appearance.bodyScale = { 0.0f, 0.0f, 0.0f };

        appearance.coreOffset = { 0.0f, -9.0f, 0.0f };
        appearance.coreScale = { 0.0f, 0.0f, 0.0f };

        appearance.leftHandOffset = { 0.0f, -9.0f, 0.0f };
        appearance.leftHandScale = { 0.0f, 0.0f, 0.0f };

        appearance.rightHandOffset = { 0.0f, -9.0f, 0.0f };
        appearance.rightHandScale = { 0.0f, 0.0f, 0.0f };
        return appearance;
    }
};
