#pragma once
#include "KamataEngine.h"

#include "BossRings.h"

#include <array>

// ボスの見た目の状態(登場演出・チュートリアル用)
//
// 位置と当たり判定は変わらず、見た目の「浮かせる高さ」「大きさの倍率」「回る速さ」だけを変える。
// 初期値が「戦闘中の状態」。登場演出では、この値を少しずつ変えて、最後に初期値へ戻す。
struct BossAppearance {
	// 戦闘中の値(Boss.h の kBodyHoverHeight・kCoreHoverHeight はこの値を使う)
	static constexpr int kCoreCount = 2; // Boss::kCoreCount と合わせる(Boss.cpp で確認している)
	static constexpr float kBodyHover = 3.0f;
	static constexpr float kCoreHover = 1.6f;

	// 本体(中央の立方体と、それを囲む輪)
	float bodyHover = kBodyHover;                                      // 浮かせる高さ
	float bodyScale = 1.0f;                                            // 立方体の大きさの倍率(0 で見えない)
	KamataEngine::Vector3 bodySpin{ 0.011f, 0.017f, 0.007f };          // 立方体の自転(ラジアン/フレーム)
	std::array<float, BossRings::kRingCount> ringScale{ 1.0f, 1.0f, 1.0f }; // 輪ごとの大きさの倍率(0 で見えない)
	float ringSpeed = 1.0f;                                            // 輪が回る速さの倍率

	// 分身体(コア)。Boss の kCoreSpecs と同じ並び
	std::array<float, kCoreCount> coreHover{ kCoreHover, kCoreHover }; // 浮かせる高さ
	std::array<float, kCoreCount> coreScale{ 1.0f, 1.0f };             // 大きさの倍率(0 で見えない)

	// ボスがまだ登場していない状態(すべて見えない。チュートリアル中に使う)
	static BossAppearance Hidden() {
		BossAppearance appearance;
		appearance.bodyScale = 0.0f;
		appearance.ringScale = { 0.0f, 0.0f, 0.0f };
		appearance.coreScale = { 0.0f, 0.0f };
		return appearance;
	}
};
