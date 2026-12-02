#pragma once
#include "KamataEngine.h"

#include <memory>
#include <vector>

// 円形のボス戦ステージ
// 縁に目印(仮モデル)を並べて範囲を見せる。
// 床のモデル(半径1の円盤)を渡すと、ステージの半径に拡大して床も描画する。
class Arena {
public:
	Arena() = default;
	~Arena() = default;

	// markerModel : 縁に並べる目印の仮モデル
	// center      : ステージの中心(XZ)
	// radius      : ステージの半径
	// groundModel : 床のモデル(半径1の円盤)。nullptr なら床は描画しない
	void Initialize(
		KamataEngine::Model *markerModel,
		const KamataEngine::Vector3 &center,
		float radius,
		int markerCount = 48,
		KamataEngine::Model *groundModel = nullptr
	);

	void Draw(const KamataEngine::Camera &camera);

	const KamataEngine::Vector3 &GetCenter() const {
		return center_;
	}

	float GetRadius() const {
		return radius_;
	}

private:
	// 床
	KamataEngine::Model *groundModel_ = nullptr;
	KamataEngine::WorldTransform ground_{};

	KamataEngine::Model *markerModel_ = nullptr;
	std::vector<std::unique_ptr<KamataEngine::WorldTransform>> markers_;

	KamataEngine::Vector3 center_{ 0.0f, 0.0f, 0.0f };
	float radius_ = 40.0f;
};
