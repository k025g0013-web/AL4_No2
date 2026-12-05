#pragma once
#include "KamataEngine.h"

#include <vector>

class BossPart;

// ロックオン(狙う対象の選択)
//
// 対象の選び方だけを担当する。カメラへの反映は呼び出し側で行う。
//   ・tab            : Tab キー。ロックしていなければ、画面の正面に最も近い対象をロックする。
//                      ロック中に連打すると、画面の右の隣の対象へ次々に移り、
//                      最初にロックした対象へ戻るところまで一周すると、ロックを解除する
//   ・cycleDirection : ロック中に、画面の右(+1)・左(-1)の隣の対象へ切り替える(一周で解除はしない)
//   ・ロック中の対象が撃破されたら、正面に最も近い次の対象へ自動で移る。対象が無くなれば解除する
//
// 「右」「左」は、カメラから見たプレイヤー周りの角度で決める(viewYaw はカメラの向き)。
// 対象が複数散らばっていても、見えている並びの順に切り替えられる。
class LockOn {
public:
	// candidates     : 狙える対象(撃破されていないもの)
	// origin         : 角度の基準の位置(プレイヤー)
	// viewYaw        : カメラの向き(Y軸回転)。0 のとき +Z が画面の上
	// tab            : このフレームに Tab が押されたか
	// cycleDirection : 0 = なし、正 = 右の隣へ、負 = 左の隣へ
	void Update(
		const std::vector<BossPart *> &candidates,
		const KamataEngine::Vector3 &origin,
		float viewYaw,
		bool tab,
		int cycleDirection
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
		lapStart_ = nullptr;
	}

private:
	// 画面の正面に最も近い対象(同じくらいなら、より近いほう)
	static const BossPart *FindMostCentral(
		const std::vector<BossPart *> &candidates,
		const KamataEngine::Vector3 &origin,
		float viewYaw
	);

	// 画面の左から右へ並べたとき、current の隣(direction > 0 なら右、< 0 なら左)。端は反対側へつながる
	static const BossPart *FindNeighbor(
		const std::vector<BossPart *> &candidates,
		const BossPart *current,
		const KamataEngine::Vector3 &origin,
		float viewYaw,
		int direction
	);

private:
	const BossPart *target_ = nullptr;

	// Tab の連打で一周するときの、最初にロックした対象(ここへ戻ったらロックを解除する)
	const BossPart *lapStart_ = nullptr;
};
