#include "LockOn.h"
#include "Objects/Boss/BossPart.h"

#include <algorithm>

using namespace KamataEngine;

void LockOn::Update(
	const std::vector<BossPart *> &candidates,
	const Vector3 &origin,
	bool toggle,
	bool cycle
) {
	// 狙える対象がなければ解除
	if (candidates.empty()) {
		target_ = nullptr;
		return;
	}

	// ロックオンの入/切
	if (toggle) {
		target_ = (target_ != nullptr) ? nullptr : FindNearest(candidates, origin);
		return;
	}

	// ロック中の対象が撃破されていたら(候補から消えていたら)、最も近い次の対象へ移る
	if (target_ != nullptr &&
		std::find(candidates.begin(), candidates.end(), target_) == candidates.end()) {
		target_ = FindNearest(candidates, origin);
	}

	// 次の対象へ切り替え
	if (cycle && target_ != nullptr) {
		target_ = FindNext(candidates, target_);
	}
}

const BossPart *LockOn::FindNearest(
	const std::vector<BossPart *> &candidates,
	const Vector3 &origin
) {
	const BossPart *nearest = nullptr;
	float nearestDistanceSq = 0.0f;

	for (const BossPart *part : candidates) {
		const float dx = part->GetPosition().x - origin.x;
		const float dz = part->GetPosition().z - origin.z;
		const float distanceSq = dx * dx + dz * dz;

		if (nearest == nullptr || distanceSq < nearestDistanceSq) {
			nearest = part;
			nearestDistanceSq = distanceSq;
		}
	}

	return nearest;
}

const BossPart *LockOn::FindNext(
	const std::vector<BossPart *> &candidates,
	const BossPart *current
) {
	const auto it = std::find(candidates.begin(), candidates.end(), current);
	if (it == candidates.end()) {
		return candidates.front();
	}

	// 候補の並び順で次へ(最後の次は先頭に戻る)
	const auto next = it + 1;
	return (next == candidates.end()) ? candidates.front() : *next;
}
