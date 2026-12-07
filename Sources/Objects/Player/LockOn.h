#pragma once
#include "KamataEngine.h"

#include <vector>

class BossPart;

class LockOn {
public:
	void Update(
		const std::vector<BossPart *> &candidates, const KamataEngine::Vector3 &origin,
		float viewYaw, bool tab, int cycleDirection
	);

	bool IsLockedOn() const {
		return target_ != nullptr;
	}

	// ロック中の対象
	const BossPart *GetTarget() const {
		return target_;
	}

	void Reset() {
		target_ = nullptr;
		cycleStartTarget_ = nullptr;
	}

private:
	// 正面に最も近い対象を探す
	static const BossPart *FindMostCentral(
		const std::vector<BossPart *> &candidates,
		const KamataEngine::Vector3 &origin, float viewYaw
	);

	// 左右の隣の対象を探す
	static const BossPart *FindNeighbor(
		const std::vector<BossPart *> &candidates, const BossPart *current,
		const KamataEngine::Vector3 &origin, float viewYaw, int direction
	);

private:
	// 現在のロック対象
	const BossPart *target_ = nullptr;

	// Tabで一周するときの開始対象
	const BossPart *cycleStartTarget_ = nullptr;
};
