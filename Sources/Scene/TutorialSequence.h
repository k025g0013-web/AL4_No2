#pragma once
#include "KamataEngine.h"

// チュートリアルの進行管理(段階ごとの達成判定だけを担当する。描画や入力の取得は GameScene が行う)
//
// 段階:移動 → 射撃 → ロックオン → ターゲット切り替え → 向きの固定(Shift) → レーザー回避
// 毎フレーム、GameScene が「いま起きたこと」を Observation で渡すと、達成したかを判定して次の段階へ進む。
// 段階を達成すると、少しの間「達成」の表示をしてから、次の段階へ進む。
class TutorialSequence {
public:
	enum class Step {
		kMove,          // 移動する
		kShoot,         // 的を撃つ
		kLockOn,        // ロックオンする
		kSwitchTarget,  // ターゲットを切り替える
		kStrafe,        // 向きを固定して移動する
		kDodge,         // レーザーを避ける
		kFinished,      // すべて達成
	};

	// 段階の数(kFinished は含めない)
	static constexpr int kStepCount = 6;

	// デモのレーザーの結果
	enum class DodgeResult {
		kNone,     // まだ終わっていない(または撃っていない)
		kSuccess,  // 当たらずに終わった
		kFailed,   // 当たった(チュートリアルではダメージなし)
	};

	// 毎フレームの観測結果
	struct Observation {
		KamataEngine::Vector3 playerPosition{ 0.0f, 0.0f, 0.0f };
		bool isFacingLocked = false;                 // Shift を押しているか
		int targetHits = 0;                          // このフレームに、弾が的へ当たった回数
		bool isLockedOn = false;                     // ロックオン中か
		const void *lockTarget = nullptr;            // ロック中の対象(区別するためだけに使う。していなければ nullptr)
		DodgeResult dodgeResult = DodgeResult::kNone; // デモのレーザーの結果
	};

	void Initialize();
	void Update(const Observation &observation);

	// ---- 進み具合(UI 用)----
	Step GetStep() const {
		return step_;
	}

	// 何番目の段階か(1〜kStepCount。すべて達成したら kStepCount)
	int GetStepNumber() const;

	// 段階 index(0 始まり)を達成済みか
	bool IsStepDone(int index) const;

	// いまの段階の達成度(0〜1)
	float GetProgress() const;

	// 達成の表示中か。GetClearRatio は表示の経過(0 → 1)
	bool IsStepCleared() const {
		return clearTimer_ > 0;
	}
	float GetClearRatio() const;

	// すべて達成したか / 達成して少し待ったか(待ったら次の演出へ進んでよい)
	bool IsFinished() const {
		return step_ == Step::kFinished;
	}
	bool IsReadyToProceed() const;

	// ---- デモのレーザー(kDodge の段階)----
	// true の間に、GameScene がレーザーを撃って OnDemoLaserFired を呼ぶ
	bool WantsDemoLaser() const {
		return wantsDemoLaser_;
	}
	void OnDemoLaserFired();

	// 直前のデモのレーザーに当たったか(メッセージの表示用。一定時間 true)
	bool HasJustFailedDodge() const {
		return failMessageTimer_ > 0;
	}

	// ---- 表示する文章(英語。ImGui の標準フォントで表示できる文字だけ)----
	static const char *GetStepName(int index);
	static const char *GetStepInstruction(int index);

	// 状況に応じた補足(不要なら空の文字列)
	const char *GetHint() const;

private:
	// 達成した。「達成」の表示を始める
	void StartClear();

	// 次の段階へ進む
	void AdvanceStep(const Observation &observation);

private:
	Step step_ = Step::kMove;

	// いまの段階の進み具合(段階ごとに、移動距離・命中数などを入れる)
	float amount_ = 0.0f;
	float goal_ = 1.0f;

	// 達成の表示の残りフレーム / すべて達成してからの経過フレーム
	int clearTimer_ = 0;
	int finishedTimer_ = 0;

	// 移動量の計算用
	KamataEngine::Vector3 lastPosition_{ 0.0f, 0.0f, 0.0f };
	bool hasLastPosition_ = false;

	// kSwitchTarget:切り替える前に狙っていた対象
	const void *switchBaseTarget_ = nullptr;
	bool isLockedNow_ = false;

	// kDodge
	int dodgeDelay_ = 0;           // レーザーを撃つまでの待ち
	bool wantsDemoLaser_ = false;  // 撃ってほしい
	bool isLaserInFlight_ = false; // 撃ったレーザーが飛んでいる
	int failMessageTimer_ = 0;

	// 段階ごとの目標
	static constexpr float kMoveGoal = 15.0f;   // 移動距離
	static constexpr float kShootGoal = 5.0f;   // 的への命中数
	static constexpr float kStrafeGoal = 10.0f; // 向きを固定したまま移動する距離

	// 時間(フレーム)
	static constexpr int kClearFrames = 55;          // 「達成」を表示する長さ
	static constexpr int kFinishedHoldFrames = 110;  // すべて達成してから、次の演出へ進むまでの待ち
	static constexpr int kDodgeFirstDelay = 90;      // 回避の段階に入ってから、最初のレーザーまでの待ち
	static constexpr int kDodgeRetryDelay = 80;      // 当たったあと、次のレーザーまでの待ち
	static constexpr int kFailMessageFrames = 110;   // 「当たった」の表示を続ける長さ
};
