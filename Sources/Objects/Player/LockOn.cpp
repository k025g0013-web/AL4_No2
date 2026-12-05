#include "LockOn.h"
#include "Objects/Boss/BossPart.h"

#include <algorithm>
#include <cmath>
#include <utility>

using namespace KamataEngine;

namespace {
// 角度が「同じくらい」とみなす差(ラジアン)
constexpr float kAngleTolerance = 1e-3f;

// カメラ(向き viewYaw)から見たときの、origin から part への角度
// 0 = 正面、正 = 右、負 = 左(-π〜π)
float AngleFromView(const BossPart *part, const Vector3 &origin, float viewYaw) {
	const float dx = part->GetPosition().x - origin.x;
	const float dz = part->GetPosition().z - origin.z;

	// カメラの向きの水平方向は (sin yaw, cos yaw)、右方向は (cos yaw, -sin yaw)
	const float forward = dx * std::sin(viewYaw) + dz * std::cos(viewYaw);
	const float right = dx * std::cos(viewYaw) - dz * std::sin(viewYaw);

	return std::atan2(right, forward);
}

float DistanceSq(const BossPart *part, const Vector3 &origin) {
	const float dx = part->GetPosition().x - origin.x;
	const float dz = part->GetPosition().z - origin.z;
	return dx * dx + dz * dz;
}
} // namespace

void LockOn::Update(
	const std::vector<BossPart *> &candidates,
	const Vector3 &origin,
	float viewYaw,
	bool tab,
	int cycleDirection
) {
	// 狙える対象がなければ解除
	if (candidates.empty()) {
		target_ = nullptr;
		lapStart_ = nullptr;
		return;
	}

	// ロック中の対象が撃破されていたら(候補から消えていたら)、正面に最も近い次の対象へ移る
	if (target_ != nullptr &&
		std::find(candidates.begin(), candidates.end(), target_) == candidates.end()) {
		target_ = FindMostCentral(candidates, origin, viewYaw);
	}

	// 一周の起点が撃破されていたら、いまの対象を起点にし直す
	// (起点が無いままだと、一周の終わりが来なくなるため)
	if (target_ != nullptr &&
		(lapStart_ == nullptr ||
		 std::find(candidates.begin(), candidates.end(), lapStart_) == candidates.end())) {
		lapStart_ = target_;
	}

	// Tab
	if (tab) {
		if (target_ == nullptr) {
			// ロックしていなければ、画面の正面に最も近い対象をロックする(ここが一周の起点)
			target_ = FindMostCentral(candidates, origin, viewYaw);
			lapStart_ = target_;
		} else {
			// ロック中は、画面の右の隣へ。起点へ戻る(=一周した)ときは、ロックを解除する。
			// 対象が1つしかないときは、隣が自分自身なので、押すたびに入/切になる
			const BossPart *next = FindNeighbor(candidates, target_, origin, viewYaw, +1);
			if (next == lapStart_ || next == target_) {
				target_ = nullptr;
				lapStart_ = nullptr;
			} else {
				target_ = next;
			}
		}
		return;
	}

	// 隣の対象へ切り替え
	if (cycleDirection != 0 && target_ != nullptr) {
		target_ = FindNeighbor(candidates, target_, origin, viewYaw, cycleDirection);
	}
}

const BossPart *LockOn::FindMostCentral(
	const std::vector<BossPart *> &candidates,
	const Vector3 &origin,
	float viewYaw
) {
	const BossPart *best = nullptr;
	float bestAngle = 0.0f;
	float bestDistanceSq = 0.0f;

	for (const BossPart *part : candidates) {
		const float angle = std::fabs(AngleFromView(part, origin, viewYaw));
		const float distanceSq = DistanceSq(part, origin);

		const bool isBetter =
			best == nullptr ||
			angle < bestAngle - kAngleTolerance ||
			(std::fabs(angle - bestAngle) <= kAngleTolerance && distanceSq < bestDistanceSq);

		if (isBetter) {
			best = part;
			bestAngle = angle;
			bestDistanceSq = distanceSq;
		}
	}

	return best;
}

const BossPart *LockOn::FindNeighbor(
	const std::vector<BossPart *> &candidates,
	const BossPart *current,
	const Vector3 &origin,
	float viewYaw,
	int direction
) {
	// 画面の左から右へ(角度の小さい順に)並べる
	std::vector<std::pair<float, const BossPart *>> sorted;
	sorted.reserve(candidates.size());
	for (const BossPart *part : candidates) {
		sorted.emplace_back(AngleFromView(part, origin, viewYaw), part);
	}
	std::stable_sort(sorted.begin(), sorted.end(),
		[](const auto &a, const auto &b) { return a.first < b.first; });

	const auto it = std::find_if(sorted.begin(), sorted.end(),
		[current](const auto &entry) { return entry.second == current; });
	if (it == sorted.end()) {
		return sorted.front().second;
	}

	// 右(+1)・左(-1)の隣へ。端は反対側へつながる
	const int count = static_cast<int>(sorted.size());
	const int index = static_cast<int>(it - sorted.begin());
	const int step = (direction > 0) ? 1 : -1;
	return sorted[(index + step + count) % count].second;
}
