#include "BossIntroduction.h"
#include "Math/Easing.h"

#include <algorithm>
#include <cmath>

using namespace KamataEngine;

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = kPi * 2.0f;
constexpr float kFrameSeconds = 1.0f / 60.0f;

// ---- 時間割(秒)----
// カメラ
constexpr float kOverviewArrive = 2.4f;  // 俯瞰に着く
constexpr float kOverviewHoldEnd = 4.4f; // 俯瞰を見せ終わる(分身体の登場を見せる)
constexpr float kCloseUpArrive = 5.9f;   // ボスの正面に寄り終わる
constexpr float kCloseUpHoldEnd = 6.3f;  // 寄ったまま見せ終わる(この後、通常のカメラへ戻る)

// ボスの登場
constexpr float kBodyStart = 0.9f;       // 本体がせり上がり始める
constexpr float kBodyRiseTime = 1.8f;    // せり上がる時間
constexpr float kBodyScaleTime = 1.2f;   // 大きくなる時間
constexpr float kBodyLandTime = 2.2f;    // 着地(カメラを揺らす)
constexpr float kRingStart = 1.6f;       // 最初の輪が開き始める
constexpr float kRingInterval = 0.4f;    // 輪が開く間隔
constexpr float kRingOpenTime = 0.9f;    // 輪が開く時間
constexpr float kCoreStart = 2.5f;       // 最初の分身体がせり上がり始める
constexpr float kCoreInterval = 0.5f;    // 分身体の間隔
constexpr float kCoreRiseTime = 0.9f;    // せり上がる時間
constexpr float kHiddenHover = -9.0f;    // 登場前の位置(地面の下)

// 勢いの減衰(登場の直後は速く回り、だんだん通常の速さへ戻る)
constexpr float kRingSpinBoost = 5.0f;   // 輪の回転が、最初は何倍速いか
constexpr float kBodySpinBoost = 3.0f;   // 立方体の自転が、最初は何倍速いか
constexpr float kSpinDecayEnd = 5.0f;    // 通常の速さへ戻り終わる

// 画面の演出
constexpr float kLetterboxIn = 0.7f;     // 黒帯が出る時間
constexpr float kLetterboxOutStart = 7.2f; // 黒帯が消え始める
constexpr float kWarningStart = 0.2f;
constexpr float kWarningEnd = 2.8f;
constexpr float kNameStart = 4.9f;
constexpr float kNameFadeIn = 0.6f;
constexpr float kNameFadeOutStart = 6.7f;
constexpr float kNameFadeOutTime = 0.5f;
constexpr float kTargetShrinkTime = 0.7f; // 的が消える時間

// カメラの揺れ(時刻、強さ、長さ)
struct ShakeEvent {
	float time;
	float amplitude;
	float duration;
};
constexpr ShakeEvent kShakes[] = {
	{ kBodyLandTime, 0.55f, 0.7f }, // 本体が着地
	{ kCoreStart + 0.3f, 0.25f, 0.5f }, // 分身体1
	{ kCoreStart + kCoreInterval + 0.3f, 0.25f, 0.5f }, // 分身体2
	{ kNameStart, 0.3f, 0.5f }, // 名前の表示
};

// ---- 計算の補助 ----
float Saturate(float value) {
	return std::clamp(value, 0.0f, 1.0f);
}

// time が start から duration かけて 0 → 1 になる値
float Progress(float time, float start, float duration) {
	return Saturate((time - start) / duration);
}

float Ease(EasingMode mode, float t) {
	return Easing::Interpolate<float>(mode, t, 0.0f, 1.0f);
}

float Lerp(float a, float b, float t) {
	return a + (b - a) * t;
}

// 角度を -π〜π に収める
float WrapPi(float angle) {
	angle = std::fmod(angle + kPi, kTwoPi);
	if (angle < 0.0f) {
		angle += kTwoPi;
	}
	return angle - kPi;
}

// position から target を見るカメラ(X = 見下ろし角、Y = 向き)
BossIntroduction::CameraPose LookAt(const Vector3 &position, const Vector3 &target) {
	const float dx = target.x - position.x;
	const float dz = target.z - position.z;
	const float horizontal = std::sqrt(dx * dx + dz * dz);

	BossIntroduction::CameraPose pose;
	pose.position = position;
	pose.rotation = {
		std::atan2(position.y - target.y, horizontal),
		std::atan2(dx, dz),
		0.0f
	};
	return pose;
}

// 2つのカメラの間を、イージングつきで動く(向きは、最短の回り方で補間する)
BossIntroduction::CameraPose Blend(
	const BossIntroduction::CameraPose &a,
	const BossIntroduction::CameraPose &b,
	float t,
	EasingMode mode
) {
	const float rate = Ease(mode, t);

	BossIntroduction::CameraPose pose;
	pose.position = {
		Lerp(a.position.x, b.position.x, rate),
		Lerp(a.position.y, b.position.y, rate),
		Lerp(a.position.z, b.position.z, rate)
	};
	pose.rotation = {
		Lerp(a.rotation.x, b.rotation.x, rate),
		a.rotation.y + WrapPi(b.rotation.y - a.rotation.y) * rate,
		Lerp(a.rotation.z, b.rotation.z, rate)
	};
	return pose;
}

// その時刻のカメラの揺れ(位置のずれ)。強さは時間とともに弱まる
Vector3 ShakeOffset(float time, float scale) {
	float amplitude = 0.0f;
	for (const ShakeEvent &shake : kShakes) {
		if (time >= shake.time && time < shake.time + shake.duration) {
			const float u = (time - shake.time) / shake.duration;
			amplitude += shake.amplitude * (1.0f - u) * (1.0f - u);
		}
	}
	amplitude *= scale;
	return {
		amplitude * std::sin(time * 83.0f),
		amplitude * 0.6f * std::sin(time * 61.0f + 1.0f),
		amplitude * std::cos(time * 47.0f)
	};
}
} // namespace

void BossIntroduction::Begin(
	const Vector3 &bossPosition,
	const CameraPose &start,
	const CameraPose &end
) {
	bossPosition_ = bossPosition;
	start_ = start;
	end_ = end;

	const Vector3 &b = bossPosition_;

	// 俯瞰:自機の後ろの、やや引いた位置から、ステージの中央を見る
	// (本体は奥、分身体は左後ろ・右後ろにいるので、三つ巴の全体が映る)
	overview_ = LookAt(
		{ b.x, b.y + 26.0f, b.z - 78.0f },
		{ b.x, b.y, b.z - 24.0f });

	// 寄り:ボスの正面(自機側)の、少し高い位置から、本体を見る(輪を含めて画面の半分ほどを占める距離)
	closeUp_ = LookAt(
		{ b.x + 2.5f, b.y + 6.5f, b.z - 17.0f },
		{ b.x, b.y + 3.2f, b.z });

	time_ = 0.0f;
	state_ = Evaluate(0.0f);
}

void BossIntroduction::Update() {
	time_ = (std::min)(time_ + kFrameSeconds, kDuration);
	state_ = Evaluate(time_);
}

BossIntroduction::State BossIntroduction::Evaluate(float time) const {
	const float t = std::clamp(time, 0.0f, kDuration);
	State s;

	// ---------------- カメラ ----------------
	CameraPose camera;
	if (t < kOverviewArrive) {
		camera = Blend(start_, overview_, Progress(t, 0.0f, kOverviewArrive), EasingMode::EaseInOutCubic);
	} else if (t < kOverviewHoldEnd) {
		camera = overview_;
	} else if (t < kCloseUpArrive) {
		camera = Blend(overview_, closeUp_, Progress(t, kOverviewHoldEnd, kCloseUpArrive - kOverviewHoldEnd), EasingMode::EaseInOutCubic);
	} else if (t < kCloseUpHoldEnd) {
		camera = closeUp_;
	} else {
		camera = Blend(closeUp_, end_, Progress(t, kCloseUpHoldEnd, kDuration - kCloseUpHoldEnd), EasingMode::EaseInOutCubic);
	}

	// 揺れ(カメラがボスから遠いほど大きく動かさないと、揺れて見えない)
	const float dx = camera.position.x - bossPosition_.x;
	const float dy = camera.position.y - bossPosition_.y;
	const float dz = camera.position.z - bossPosition_.z;
	const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
	const Vector3 shake = ShakeOffset(t, std::clamp(distance / 30.0f, 0.5f, 2.0f));
	camera.position = {
		camera.position.x + shake.x,
		camera.position.y + shake.y,
		camera.position.z + shake.z
	};
	s.camera = camera;

	// ---------------- ボスの見た目 ----------------
	BossAppearance &boss = s.boss;
	const BossAppearance battle{}; // 戦闘中の状態(演出の最後は、必ずここへ戻る)

	// 本体:地面の下から、少し行き過ぎてから戻るようにせり上がり、同時に大きくなる
	const float rise = Progress(t, kBodyStart, kBodyRiseTime);
	boss.bodyHover = Lerp(kHiddenHover, battle.bodyHover, Ease(EasingMode::EaseOutBack, rise));
	boss.bodyScale = Ease(EasingMode::EaseOutCubic, Progress(t, kBodyStart, kBodyScaleTime));

	// 立方体の自転:登場の直後は速く、だんだん通常の速さへ
	const float spinDecay = Ease(EasingMode::EaseOutCubic, Progress(t, kBodyStart, kSpinDecayEnd - kBodyStart));
	const float bodySpinBoost = 1.0f + (kBodySpinBoost - 1.0f) * (1.0f - spinDecay);
	boss.bodySpin = {
		battle.bodySpin.x * bodySpinBoost,
		battle.bodySpin.y * bodySpinBoost,
		battle.bodySpin.z * bodySpinBoost
	};

	// 輪:外側から1本ずつ、少し行き過ぎてから戻るように開く
	for (int i = 0; i < BossRings::kRingCount; ++i) {
		const float open = Progress(t, kRingStart + kRingInterval * static_cast<float>(i), kRingOpenTime);
		boss.ringScale[i] = Ease(EasingMode::EaseOutBack, open);
	}
	const float ringDecay = Ease(EasingMode::EaseOutCubic, Progress(t, kRingStart, kSpinDecayEnd - kRingStart));
	boss.ringSpeed = 1.0f + (kRingSpinBoost - 1.0f) * (1.0f - ringDecay);

	// 分身体(手):1体ずつ、地面の下からせり上がる
	for (int i = 0; i < BossAppearance::kCoreCount; ++i) {
		const float start = kCoreStart + kCoreInterval * static_cast<float>(i);
		boss.coreHover[i] = Lerp(kHiddenHover, battle.coreHover[i], Ease(EasingMode::EaseOutCubic, Progress(t, start, kCoreRiseTime)));
		boss.coreScale[i] = Ease(EasingMode::EaseOutBack, Progress(t, start, kCoreRiseTime));
	}

	// ---------------- 画面の演出 ----------------
	// チュートリアルの的は、演出の最初に小さくなって消える
	s.targetScale = 1.0f - Ease(EasingMode::EaseInCubic, Progress(t, 0.0f, kTargetShrinkTime));

	// 上下の黒帯:最初に出て、最後に消える
	const float letterboxIn = Ease(EasingMode::EaseOutCubic, Progress(t, 0.0f, kLetterboxIn));
	const float letterboxOut = Ease(EasingMode::EaseInCubic, Progress(t, kLetterboxOutStart, kDuration - kLetterboxOutStart));
	s.letterbox = letterboxIn * (1.0f - letterboxOut);

	// 警告:画面が赤く点滅し、WARNING の文字が点滅する(出入りはなめらかに)
	if (t >= kWarningStart && t <= kWarningEnd) {
		const float envelope = (std::min)(Progress(t, kWarningStart, 0.4f), 1.0f - Progress(t, kWarningEnd - 0.5f, 0.5f));
		const float pulse = 0.5f + 0.5f * std::sin(kTwoPi * 1.5f * (t - kWarningStart) - kPi * 0.5f);
		s.warningFlash = 0.22f * pulse * envelope;
		s.warningText = envelope * (0.35f + 0.65f * pulse);
	}

	// ボスの名前:左から滑り込んで現れ、少しして消える
	s.nameSlide = Ease(EasingMode::EaseOutCubic, Progress(t, kNameStart, 0.7f));
	s.nameAlpha = Progress(t, kNameStart, kNameFadeIn) * (1.0f - Progress(t, kNameFadeOutStart, kNameFadeOutTime));

	// スキップの案内
	s.skipHint = Progress(t, 0.6f, 0.4f) * (1.0f - Progress(t, kLetterboxOutStart - 0.2f, 0.3f));

	return s;
}
