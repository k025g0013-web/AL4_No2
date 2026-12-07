#include "BossRings.h"
#include "Math/Matrix.h"

#include <cassert>

using namespace KamataEngine;

namespace {
constexpr float kHalfPi = 1.57079633f;

// 輪1本分の設定(行の数は BossRings::kRingCount と合わせる)
//
//   scale : 本体の大きさに対する倍率。輪どうし、立方体と重ならない値にしてある
//   base  : 輪全体の最初の向き(ラジアン)
//   tilt  : 輪全体の向きを、1フレームあたりに回す量(回転は X → Y → Z の順に合成される)
//   spin  : 輪の軸まわりの自転(1フレームあたり。パーツが輪に沿って回る)
struct RingSpec {
	float scale;
	Vector3 base;
	Vector3 tilt;
	float spin;
};

const RingSpec kRingSpecs[] = {
	// 外側 : 画面に向かって立ち、垂直軸のまわりでゆっくり回る
	{ 1.00f, { kHalfPi, 0.0f, 0.0f }, { 0.0f, 0.010f, 0.0f }, 0.015f },
	// 中間 : 縦向きの輪が、垂直軸のまわりで回る(自転は逆向き)
	{ 0.72f, { -kHalfPi, kHalfPi, 0.0f }, { 0.0f, 0.018f, 0.0f }, -0.020f },
	// 内側 : 少し傾いた輪が、逆向きに速く回る
	{ 0.52f, { 0.35f, 0.0f, 0.25f }, { 0.0f, -0.025f, 0.0f }, 0.030f },
};
static_assert(sizeof(kRingSpecs) / sizeof(kRingSpecs[0]) == BossRings::kRingCount, "kRingSpecs の行数が BossRings::kRingCount と合っていません");
} // namespace

void BossRings::Initialize(const std::array<Model *, kRingCount> &ringModels) {
	for (int i = 0; i < kRingCount; ++i) {
		assert(ringModels[i]);
		rings_[i].model = ringModels[i];
		rings_[i].worldTransform.Initialize();
		rings_[i].isVisible = true;
	}
	time_ = 0.0f;
}

void BossRings::Update(
	const Vector3 &center,
	float bodyScale,
	const std::array<float, kRingCount> &ringScale,
	float speedScale
) {
	time_ += speedScale;
	const float t = time_;

	for (int i = 0; i < kRingCount; ++i) {
		const RingSpec &spec = kRingSpecs[i];
		WorldTransform &wt = rings_[i].worldTransform;

		// 大きさがほぼ 0 のあいだは描画しない(登場前)
		rings_[i].isVisible = ringScale[i] > 0.01f;

		const float s = bodyScale * spec.scale * ringScale[i];

		// ① 輪の軸(モデルの Y 軸)まわりに自転させる(大きさもここで掛ける)
		const Matrix4x4 spinMatrix = MakeAffineMatrix(
			Vector3{ s, s, s },
			Vector3{ 0.0f, spec.spin * t, 0.0f },
			Vector3{ 0.0f, 0.0f, 0.0f }
		);

		// ② 輪全体の向きを決めて、本体の位置へ置く
		const Matrix4x4 poseMatrix = MakeAffineMatrix(
			Vector3{ 1.0f, 1.0f, 1.0f },
			Vector3{
				spec.base.x + spec.tilt.x * t,
				spec.base.y + spec.tilt.y * t,
				spec.base.z + spec.tilt.z * t },
			center
		);

		// 先に自転、そのあとで向きと位置(行ベクトルの掛け算なので、左から順に適用される)
		wt.matWorld_ = Multiply(spinMatrix, poseMatrix);
		wt.TransferMatrix();
	}
}

void BossRings::Draw(const Camera &camera) {
	for (Ring &ring : rings_) {
		if (!ring.isVisible) {
			continue;
		}
		ring.model->Draw(ring.worldTransform, camera);
	}
}
