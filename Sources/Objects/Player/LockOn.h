#pragma once
#include "KamataEngine.h"

#include <vector>

class BossPart;

// ロックオン(狙う対象の選択)
//
// 対象の選び方だけを担当する。カメラやプレイヤーへの反映は呼び出し側で行う。
//   ・toggle : ロックオンの入/切。入にすると、最も近い対象を選ぶ
//   ・cycle  : ロック中に、次の対象へ切り替える
//   ・ロック中の対象が撃破されたら、最も近い次の対象へ自動で移る。対象が無くなれば解除する
class LockOn {
public:
	// candidates : 狙える対象(撃破されていないもの)
	// origin     : 「近い」を決める基準の位置(プレイヤー)
	void Update(
		const std::vector<BossPart *> &candidates,
		const KamataEngine::Vector3 &origin,
		bool toggle,
		bool cycle
	);

	bool IsLockedOn() const {
		return target_ != nullptr;
	}

	// ロック中の対象(していなければ nullptr)
	const BossPart *GetTarget() const {
		return target_;
	}

	void Reset() {
		target_ = nullptr;
	}

private:
	static const BossPart *FindNearest(
		const std::vector<BossPart *> &candidates,
		const KamataEngine::Vector3 &origin
	);

	static const BossPart *FindNext(
		const std::vector<BossPart *> &candidates,
		const BossPart *current
	);

private:
	const BossPart *target_ = nullptr;
};
