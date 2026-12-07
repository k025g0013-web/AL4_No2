#pragma once
#include "KamataEngine.h"

#include <memory>
#include <vector>

class Stage {
public:
	Stage() = default;
	~Stage() = default;

	void Initialize(
		KamataEngine::Model *model, KamataEngine::Model *lanternModel
	);

	void Draw(const KamataEngine::Camera &camera);

	const KamataEngine::Vector3 &GetCenter() const {
		return center_;
	}

	float GetRadius() const {
		return radius_;
	}

private:
	// ワールド変換データ
	KamataEngine::WorldTransform worldTransform_{};
	std::vector<std::unique_ptr<KamataEngine::WorldTransform>> worldTransformLanterns_;

	// モデル
	KamataEngine::Model *model_ = nullptr;
	KamataEngine::Model *lanternModel_ = nullptr;

	// 中心座標
	KamataEngine::Vector3 center_{ 0.0f, 0.0f, 0.0f };

	// 半径
	float radius_ = 40.0f;
};
