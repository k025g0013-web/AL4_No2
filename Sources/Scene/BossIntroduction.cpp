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
	constexpr float kOverviewArrive = 2.4f;
	constexpr float kOverviewHoldEnd = 3.0f;
	constexpr float kCloseUpArrive = 4.8f;
	constexpr float kCloseUpHoldEnd = 6.1f;

	// ボスの登場
	constexpr float kBodyStart = 0.9f;
	constexpr float kBodyFallTime = 0.9f;

	constexpr float kCoreStart = 1.6f;
	constexpr float kCoreRiseTime = 0.7f;

	constexpr float kLeftHandStart = 1.8f;
	constexpr float kRightHandStart = 2.1f;
	constexpr float kHandFallTime = 0.9f;

	// 登場前の位置・落下開始位置
	// 身体は高さ約36(モデル12 x 3倍)あるので、根元が画面の遥か上から落ちてくるようにする。
	constexpr float kHiddenHover = -9.0f;
	constexpr float kBodyFallHeight = 45.0f;
	constexpr float kHandFallHeight = 30.0f;

	// 画面の演出
	constexpr float kLetterboxIn = 0.7f;
	constexpr float kLetterboxOutStart = 7.2f;

	constexpr float kWarningStart = 0.2f;
	constexpr float kWarningEnd = 2.8f;

	// ボスの名前は、カメラが寄りきって咆哮(シェイク)が始まる瞬間に出し、咆哮が収まるころに消す
	constexpr float kNameStart = kCloseUpArrive;
	constexpr float kNameFadeIn = 0.25f;
	constexpr float kNameSlideTime = 0.5f;
	constexpr float kNameFadeOutStart = kCloseUpHoldEnd - 0.2f;
	constexpr float kNameFadeOutTime = 0.5f;

	constexpr float kTargetShrinkTime = 0.7f;

	// カメラシェイク(着地の瞬間に揺らす)
	//   positionAmplitude : カメラ位置のずれ(ワールド距離)
	//   rotationAmplitude : カメラ向きのずれ(ラジアン)。距離に関係なく「画面が揺れた」と分かるので、主役はこちら。
	//   attack            : 揺れが最大になるまでの時間(秒)。0 なら最初から最大
	//   decayPower        : 弱まり方。大きいほど最初に強く、すぐ収まる(3 = 着地の衝撃)。
	//                       1 に近いほど、長く強いまま続く(1 = 咆哮の震え)
	//   speedScale        : 揺れの速さの倍率(kShakeSpeed に掛ける)
	struct Impact {
		float start;
		float duration;
		float positionAmplitude;
		float rotationAmplitude;
		float attack;
		float decayPower;
		float speedScale;
	};
	constexpr Impact kImpacts[] = {
		{ kBodyStart + kBodyFallTime, 1.4f, 0.6f, 0.035f, 0.0f, 3.0f, 1.0f },      // 身体の着地(大きく)
		{ kLeftHandStart + kHandFallTime, 0.6f, 0.25f, 0.015f, 0.0f, 3.0f, 1.0f },  // 左手の着地
		{ kRightHandStart + kHandFallTime, 0.6f, 0.25f, 0.015f, 0.0f, 3.0f, 1.0f }, // 右手の着地
		// 咆哮:カメラが寄りきった瞬間から、寄りの静止が終わる(kCloseUpHoldEnd)直前まで、激しく震え続ける
		{ kCloseUpArrive, kCloseUpHoldEnd - kCloseUpArrive - 0.1f, 0.5f, 0.05f, 0.08f, 1.2f, 1.6f },
	};
	// 揺れの速さ(rad/秒)。60fps で 1フレームに回る角度が大きすぎると、揺れでなくガタつきに見える。
	constexpr float kShakeSpeed = 38.0f;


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

	// その時刻のカメラの揺れ。強さは時間とともに弱まる
	struct CameraShake {
		Vector3 position{};
		Vector3 rotation{};
	};

	CameraShake ShakeOffset(float time, float positionScale) {
		CameraShake total;
		for (const Impact &impact : kImpacts) {
			if (time < impact.start || time >= impact.start + impact.duration) {
				continue;
			}
			const float elapsed = time - impact.start;
			const float u = elapsed / impact.duration;

			// 着地の瞬間に最大で、すばやく弱まる(前半で大きく減衰)
			// attack があれば、最大になるまで立ち上げる
			const float rise = (impact.attack > 0.0f) ? Saturate(elapsed / impact.attack) : 1.0f;
			const float envelope = std::pow(1.0f - u, impact.decayPower) * rise;

			// 各軸で周波数と位相をずらす(同じ周期だと、斜めに往復するだけに見える)
			const float speed = kShakeSpeed * impact.speedScale;
			const float x = std::sin(elapsed * speed * 1.00f + 0.0f);
			const float y = std::sin(elapsed * speed * 1.31f + 1.7f);
			const float z = std::sin(elapsed * speed * 0.83f + 3.1f);

			const float pos = impact.positionAmplitude * envelope * positionScale;
			total.position.x += pos * x;
			total.position.y += pos * 0.8f * y;
			total.position.z += pos * z;

			const float rot = impact.rotationAmplitude * envelope;
			total.rotation.x += rot * y;        // 上下
			total.rotation.y += rot * x;        // 左右
			total.rotation.z += rot * 0.5f * z; // 傾き
		}
		return total;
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

	overview_ = LookAt(
		{ b.x, b.y + 5.0f, b.z - 30.0f },
		{ b.x, b.y + 1.0f, b.z });

	closeUp_ = LookAt(
		{ b.x + 3.0f, b.y + 3.0f, b.z - 21.0f },   // カメラ位置
		{ b.x, b.y + 2.2f, b.z - 5.0f });           // 狙い = コアの位置

	time_ = 0.0f;
	state_ = Evaluate(0.0f);
}

void BossIntroduction::Update() {
	const float previousTime = time_;
	time_ = (std::min)(time_ + kFrameSeconds, kDuration);
	state_ = Evaluate(time_);

	// 咆哮・着地の瞬間(カメラシェイクが始まる瞬間と同じ)を、そのフレームだけ知らせる
	const auto crossed = [&](float eventTime) {
		return previousTime < eventTime && time_ >= eventTime;
	};
	state_.roarStarted = crossed(kCloseUpArrive);
	state_.bodyLanded = crossed(kBodyStart + kBodyFallTime);
	state_.handLanded =
		crossed(kLeftHandStart + kHandFallTime) ||
		crossed(kRightHandStart + kHandFallTime);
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

	// カメラがボスから遠いほど揺れを大きくする
	const float dx = camera.position.x - bossPosition_.x;
	const float dy = camera.position.y - bossPosition_.y;
	const float dz = camera.position.z - bossPosition_.z;
	const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
	const CameraShake shake = ShakeOffset(t, std::clamp(distance / 30.0f, 0.5f, 2.0f));
	camera.position = {
		camera.position.x + shake.position.x,
		camera.position.y + shake.position.y,
		camera.position.z + shake.position.z
	};
	camera.rotation = {
		camera.rotation.x + shake.rotation.x,
		camera.rotation.y + shake.rotation.y,
		camera.rotation.z + shake.rotation.z
	};
	s.camera = camera;

	// ---------------- ボスの見た目 ----------------
	BossAppearance &boss = s.boss;

	boss = BossAppearance::Hidden();

	const BossAppearance battle{};

	// ---------------- Body ----------------

	// 上空から落下
	const float bodyProgress = Ease(
		EasingMode::EaseInCubic,
		Progress(t, kBodyStart, kBodyFallTime));

	boss.bodyOffset.y = Lerp(
		kBodyFallHeight,
		battle.bodyOffset.y,
		bodyProgress);

	// 落下が始まるまでは見せない(上空に止まって見えないように)
	const float bodyVisible = (t >= kBodyStart) ? 1.0f : 0.0f;
	boss.bodyScale = { bodyVisible, bodyVisible, bodyVisible };

	// 回転は戦闘時の角度に合わせる
	boss.bodyRotation = battle.bodyRotation;


	// ---------------- Core ----------------

	// Bodyの後に登場
	const float coreProgress = Ease(
		EasingMode::EaseOutCubic,
		Progress(t, kCoreStart, kCoreRiseTime));

	boss.coreOffset.y = Lerp(
		kHiddenHover,
		battle.coreOffset.y,
		coreProgress);

	boss.coreScale = {
		coreProgress,
		coreProgress,
		coreProgress
	};


	// ---------------- Left Hand ----------------

	// Bodyの後を追って落下
	const float leftProgress = Ease(
		EasingMode::EaseInCubic,
		Progress(t, kLeftHandStart, kHandFallTime));

	boss.leftHandOffset.y = Lerp(
		battle.leftHandOffset.y + kHandFallHeight,
		battle.leftHandOffset.y,
		leftProgress);

	const float leftVisible = (t >= kLeftHandStart) ? 1.0f : 0.0f;
	boss.leftHandScale = { leftVisible, leftVisible, leftVisible };


	// ---------------- Right Hand ----------------

	// 左手より少し遅れて落下
	const float rightProgress = Ease(
		EasingMode::EaseInCubic,
		Progress(t, kRightHandStart, kHandFallTime));

	boss.rightHandOffset.y = Lerp(
		battle.rightHandOffset.y + kHandFallHeight,
		battle.rightHandOffset.y,
		rightProgress);

	const float rightVisible = (t >= kRightHandStart) ? 1.0f : 0.0f;
	boss.rightHandScale = { rightVisible, rightVisible, rightVisible };

	// ---------------- 画面の演出 ----------------
	// チュートリアルの的は、演出の最初に小さくなって消える。
	s.targetScale = 1.0f - Ease(
		EasingMode::EaseInCubic,
		Progress(t, 0.0f, kTargetShrinkTime));

	// 上下の黒帯:最初に出て、最後に消える。
	const float letterboxIn = Ease(EasingMode::EaseOutCubic, Progress(t, 0.0f, kLetterboxIn));
	const float letterboxOut = Ease(
		EasingMode::EaseInCubic,
		Progress(t, kLetterboxOutStart, kDuration - kLetterboxOutStart));
	s.letterbox = letterboxIn * (1.0f - letterboxOut);

	// 画面の赤い点滅(文字は出さない)。
	if (t >= kWarningStart && t <= kWarningEnd) {
		const float envelope = (std::min)(
			Progress(t, kWarningStart, 0.4f),
			1.0f - Progress(t, kWarningEnd - 0.5f, 0.5f));
		const float pulse = 0.5f + 0.5f * std::sin(
			kTwoPi * 1.5f * (t - kWarningStart) - kPi * 0.5f);
		s.warningFlash = 0.22f * pulse * envelope;
	}

	// ボスの名前:左から滑り込んで現れ、少しして消える。
	s.nameSlide = Ease(EasingMode::EaseOutCubic, Progress(t, kNameStart, kNameSlideTime));
	s.nameAlpha = Progress(t, kNameStart, kNameFadeIn) *
		(1.0f - Progress(t, kNameFadeOutStart, kNameFadeOutTime));

	// スキップの案内。
	s.skipHint = Progress(t, 0.6f, 0.4f) *
		(1.0f - Progress(t, kLetterboxOutStart - 0.2f, 0.3f));

	return s;
}