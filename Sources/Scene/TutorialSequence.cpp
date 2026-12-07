#include "TutorialSequence.h"

#include <algorithm>
#include <cmath>

namespace {
// 段階ごとの名前と説明(順番は TutorialSequence::Step と同じ)
const char *const kStepNames[TutorialSequence::kStepCount] = {
	"MOVE",
	"SHOOT",
	"LOCK ON",
	"SWITCH TARGET",
	"STRAFE",
	"DODGE",
};

const char *const kStepInstructions[TutorialSequence::kStepCount] = {
	"Move with W A S D or the arrow keys.",
	"Hold SPACE to shoot. Bullets fly the way you last moved. Hit the targets 5 times.",
	"Press TAB to lock on to a target. The camera turns to face it.",
	"Press Q or E to switch to the target on your left or right.",
	"Hold SHIFT while moving to keep facing the same way. Use it to shoot while dodging.",
	"The boss fires lasers. A thin line shows where. Leave the line before the beam fires!",
};
} // namespace

void TutorialSequence::Initialize() {
	step_ = Step::kMove;
	amount_ = 0.0f;
	goal_ = kMoveGoal;
	clearTimer_ = 0;
	finishedTimer_ = 0;
	hasLastPosition_ = false;
	switchBaseTarget_ = nullptr;
	isLockedNow_ = false;
	dodgeDelay_ = 0;
	wantsDemoLaser_ = false;
	isLaserInFlight_ = false;
	failMessageTimer_ = 0;
}

void TutorialSequence::Update(const Observation &observation) {
	// このフレームの移動量(XZ平面)
	float moved = 0.0f;
	if (hasLastPosition_) {
		const float dx = observation.playerPosition.x - lastPosition_.x;
		const float dz = observation.playerPosition.z - lastPosition_.z;
		moved = std::sqrt(dx * dx + dz * dz);
	}
	lastPosition_ = observation.playerPosition;
	hasLastPosition_ = true;

	isLockedNow_ = observation.isLockedOn;

	if (failMessageTimer_ > 0) {
		--failMessageTimer_;
	}

	// すべて達成したあとは、待ち時間を数えるだけ
	if (step_ == Step::kFinished) {
		if (finishedTimer_ < kFinishedHoldFrames) {
			++finishedTimer_;
		}
		return;
	}

	// 「達成」の表示中は、表示が終わるまで次へ進まない
	if (clearTimer_ > 0) {
		if (--clearTimer_ == 0) {
			AdvanceStep(observation);
		}
		return;
	}

	switch (step_) {
	case Step::kMove:
		amount_ += moved;
		break;

	case Step::kShoot:
		amount_ += static_cast<float>(observation.targetHits);
		break;

	case Step::kLockOn:
		if (observation.isLockedOn) {
			amount_ = goal_;
		}
		break;

	case Step::kSwitchTarget:
		if (!observation.isLockedOn) {
			// ロックが外れたら、もう一度ロックしてもらう
			switchBaseTarget_ = nullptr;
		} else if (switchBaseTarget_ == nullptr) {
			switchBaseTarget_ = observation.lockTarget;
		} else if (observation.lockTarget != switchBaseTarget_) {
			amount_ = goal_;
		}
		break;

	case Step::kStrafe:
		if (observation.isFacingLocked) {
			amount_ += moved;
		}
		break;

	case Step::kDodge:
		if (isLaserInFlight_) {
			if (observation.dodgeResult == DodgeResult::kSuccess) {
				amount_ = goal_;
			} else if (observation.dodgeResult == DodgeResult::kFailed) {
				// 当たった。少し待って、もう一度撃つ
				isLaserInFlight_ = false;
				failMessageTimer_ = kFailMessageFrames;
				dodgeDelay_ = kDodgeRetryDelay;
			}
		} else if (dodgeDelay_ > 0) {
			--dodgeDelay_;
		} else {
			wantsDemoLaser_ = true;
		}
		break;

	case Step::kFinished:
		break;
	}

	if (amount_ >= goal_) {
		amount_ = goal_;
		StartClear();
	}
}

void TutorialSequence::StartClear() {
	clearTimer_ = kClearFrames;
	wantsDemoLaser_ = false;
}

void TutorialSequence::AdvanceStep(const Observation &observation) {
	amount_ = 0.0f;
	failMessageTimer_ = 0;

	switch (step_) {
	case Step::kMove:
		step_ = Step::kShoot;
		goal_ = kShootGoal;
		break;

	case Step::kShoot:
		step_ = Step::kLockOn;
		goal_ = 1.0f;
		break;

	case Step::kLockOn:
		step_ = Step::kSwitchTarget;
		goal_ = 1.0f;
		// ロックしたまま次へ来たなら、いま狙っている対象を「切り替える前の対象」にする
		switchBaseTarget_ = observation.isLockedOn ? observation.lockTarget : nullptr;
		break;

	case Step::kSwitchTarget:
		step_ = Step::kStrafe;
		goal_ = kStrafeGoal;
		break;

	case Step::kStrafe:
		step_ = Step::kDodge;
		goal_ = 1.0f;
		dodgeDelay_ = kDodgeFirstDelay;
		wantsDemoLaser_ = false;
		isLaserInFlight_ = false;
		break;

	case Step::kDodge:
		step_ = Step::kFinished;
		finishedTimer_ = 0;
		break;

	case Step::kFinished:
		break;
	}
}

void TutorialSequence::OnDemoLaserFired() {
	wantsDemoLaser_ = false;
	isLaserInFlight_ = true;
}

int TutorialSequence::GetStepNumber() const {
	if (step_ == Step::kFinished) {
		return kStepCount;
	}
	return static_cast<int>(step_) + 1;
}

bool TutorialSequence::IsStepDone(int index) const {
	if (step_ == Step::kFinished) {
		return true;
	}
	// いまの段階の「達成」の表示中は、いまの段階も達成済みとして扱う
	const int current = static_cast<int>(step_);
	return index < current || (index == current && clearTimer_ > 0);
}

float TutorialSequence::GetProgress() const {
	if (step_ == Step::kFinished) {
		return 1.0f;
	}
	if (goal_ <= 0.0f) {
		return 1.0f;
	}
	return std::clamp(amount_ / goal_, 0.0f, 1.0f);
}

float TutorialSequence::GetClearRatio() const {
	if (clearTimer_ <= 0) {
		return 0.0f;
	}
	// 表示を始めた瞬間が 0、終わる瞬間が 1
	return 1.0f - static_cast<float>(clearTimer_) / static_cast<float>(kClearFrames);
}

bool TutorialSequence::IsReadyToProceed() const {
	return step_ == Step::kFinished && finishedTimer_ >= kFinishedHoldFrames;
}

const char *TutorialSequence::GetStepName(int index) {
	index = std::clamp(index, 0, kStepCount - 1);
	return kStepNames[index];
}

const char *TutorialSequence::GetStepInstruction(int index) {
	index = std::clamp(index, 0, kStepCount - 1);
	return kStepInstructions[index];
}

const char *TutorialSequence::GetHint() const {
	switch (step_) {
	case Step::kSwitchTarget:
		return isLockedNow_ ? "Now press Q or E." : "Lock on first with TAB.";

	case Step::kStrafe:
		return "Hold SHIFT and move at the same time.";

	case Step::kDodge:
		if (failMessageTimer_ > 0) {
			return "Hit! (No damage in the tutorial.) Try again.";
		}
		if (isLaserInFlight_) {
			return "Get off the line!";
		}
		return "A laser is about to fire at you...";

	default:
		return "";
	}
}
