#include "LockOn.h"
#include "Objects/Boss/BossPart.h"

#include <algorithm>
#include <cmath>
#include <utility>

using namespace KamataEngine;

namespace {
    // 角度の比較に使用する許容誤差
    constexpr float kAngleTolerance = 1e-3f;

    // カメラの向きを基準とした対象の角度を取得
    float AngleFromView(const BossPart *part, const Vector3 &origin, float viewYaw) {
        const float dx = part->GetPosition().x - origin.x;
        const float dz = part->GetPosition().z - origin.z;

        // カメラの前方向と右方向に対する対象の位置
        const float forward = dx * std::sin(viewYaw) + dz * std::cos(viewYaw);
        const float right = dx * std::cos(viewYaw) - dz * std::sin(viewYaw);

        return std::atan2(right, forward);
    }

    // XZ平面上の距離の二乗を取得する
    float DistanceSq(const BossPart *part, const Vector3 &origin) {
        const float dx = part->GetPosition().x - origin.x;
        const float dz = part->GetPosition().z - origin.z;

        return dx * dx + dz * dz;
    }

}

void LockOn::Update(
    const std::vector<BossPart *> &candidates, const Vector3 &origin,
    float viewYaw, bool tab, int cycleDirection) {
    // 対象が存在しない場合はロックを解除
    if (candidates.empty()) {
        Reset();
        return;
    }

    // 現在の対象が撃破されていた場合、別の対象を選択
    if (target_ != nullptr && std::find(candidates.begin(), candidates.end(), target_) == candidates.end()) {
        target_ = FindMostCentral(candidates, origin, viewYaw);
    }

    // 一周の開始対象が撃破されていた場合、現在の対象に更新
    if (target_ != nullptr &&
        (cycleStartTarget_ == nullptr ||
            std::find(candidates.begin(), candidates.end(), cycleStartTarget_) == candidates.end())) {

        cycleStartTarget_ = target_;
    }

    // Tabキーによるロックオン・切り替え
    if (tab) {
        if (target_ == nullptr) {
            // 未ロックの場合は正面に最も近い対象を選択
            target_ = FindMostCentral(candidates, origin, viewYaw);
            cycleStartTarget_ = target_;
        } else {
            // ロック中の場合は右隣の対象へ移動
            const BossPart *next = FindNeighbor(
                candidates,
                target_,
                origin,
                viewYaw,
                +1
            );

            // 一周して開始対象に戻った場合はロックを解除
            if (next == cycleStartTarget_) {
                Reset();
            } else {
                target_ = next;
            }
        }

        return;
    }

    // 左右入力による対象の切り替え
    if (target_ != nullptr && cycleDirection != 0) {
        target_ = FindNeighbor(
            candidates,
            target_,
            origin,
            viewYaw,
            cycleDirection
        );
    }
}

// 正面に最も近い対象を取得する
const BossPart *LockOn::FindMostCentral(
    const std::vector<BossPart *> &candidates, const Vector3 &origin, float viewYaw) {
    const BossPart *best = nullptr;
    float bestAngle = 0.0f;
    float bestDistanceSq = 0.0f;

    for (const BossPart *part : candidates) {
        const float angle = std::fabs(AngleFromView(part, origin, viewYaw));
        const float distanceSq = DistanceSq(part, origin);

        // 角度が小さい対象を優先し、同程度なら近い対象を選択
        const bool isBetter =
            best == nullptr ||
            angle < bestAngle - kAngleTolerance ||
            (std::fabs(angle - bestAngle) <= kAngleTolerance &&
                distanceSq < bestDistanceSq);

        if (isBetter) {
            best = part;
            bestAngle = angle;
            bestDistanceSq = distanceSq;
        }
    }

    return best;
}

// 現在の対象から指定方向の隣にある対象を取得する
const BossPart *LockOn::FindNeighbor(
    const std::vector<BossPart *> &candidates, const BossPart *current,
    const Vector3 &origin, float viewYaw, int direction) {

    // 画面左から右の順に対象を並べる
    std::vector<std::pair<float, const BossPart *>> sorted;
    sorted.reserve(candidates.size());

    for (const BossPart *part : candidates) {
        sorted.emplace_back(AngleFromView(part, origin, viewYaw), part);
    }

    std::stable_sort(
        sorted.begin(),
        sorted.end(),
        [](const auto &a, const auto &b) {
            return a.first < b.first;
        }
    );

    // 現在の対象の位置を取得
    const auto it = std::find_if(
        sorted.begin(),
        sorted.end(),
        [current](const auto &entry) {
            return entry.second == current;
        }
    );

    if (it == sorted.end()) {
        return sorted.front().second;
    }

    // 端まで移動した場合は反対側へ移動する
    const int count = static_cast<int>(sorted.size());
    const int index = static_cast<int>(it - sorted.begin());
    const int step = (direction > 0) ? 1 : -1;

    return sorted[(index + step + count) % count].second;
}