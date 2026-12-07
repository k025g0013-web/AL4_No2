#pragma once
#include "KamataEngine.h"

#include <array>

// ボス本体(中央の立方体)を囲んで回る、パーツを円周上に並べた輪
//
// ・輪を3本、大きさと向きを変えて重ねる(外側 → 内側)
// ・輪ごとにモデルを選べる(三角錐の輪、立方体の輪、など)
// ・各輪は「輪の軸まわりの自転」と「輪全体の向きの回転」の2つで動く
// ・輪は演出だけで、当たり判定はない(当たり判定は本体の BossPart が持つ)
class BossRings {
public:
	// 輪の本数
	static constexpr int kRingCount = 3;

	BossRings() = default;
	~BossRings() = default;

	// ringModels : 輪ごとのモデル(外側 → 内側の順)
	void Initialize(const std::array<KamataEngine::Model *, kRingCount> &ringModels);

	// center    : 輪の中心(本体の位置)
	// bodyScale : 本体の拡大率。いちばん外の輪の半径がこの値になる
	void Update(const KamataEngine::Vector3 &center, float bodyScale) {
		Update(center, bodyScale, { 1.0f, 1.0f, 1.0f }, 1.0f);
	}

	// 登場演出用
	//   ringScale  : 輪ごとの大きさの倍率(0 のあいだは描画しない)
	//   speedScale : 回る速さの倍率(1 が通常)
	void Update(
		const KamataEngine::Vector3 &center,
		float bodyScale,
		const std::array<float, kRingCount> &ringScale,
		float speedScale);

	void Draw(const KamataEngine::Camera &camera);

private:
	struct Ring {
		KamataEngine::Model *model = nullptr;
		KamataEngine::WorldTransform worldTransform{};
		bool isVisible = true;
	};

	std::array<Ring, kRingCount> rings_;
	float time_ = 0.0f; // 回転の進み具合(フレーム数 × 速さの倍率)
};
