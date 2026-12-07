#include "Stage.h"
#include "Math/Matrix.h"

#include <cassert>
#include <cmath>
#include <numbers>

using namespace KamataEngine;

namespace {
	// ランタンの数
	constexpr int kLanternCount = 32;

	// ランタンの大きさ
	constexpr float kLanternScale = 1.5f;
}

void Stage::Initialize(
	KamataEngine::Model *model, KamataEngine::Model *lanternModel
) {
	assert(model);
	assert(lanternModel);

	model_ = model;
	lanternModel_ = lanternModel;

	// ステージ
	if (model_) {
		worldTransform_.Initialize();
		worldTransform_.translation_ = { center_.x, -0.05f, center_.z };
		worldTransform_.scale_ = { radius_, 1.0f, radius_ };
		worldTransform_.matWorld_ = MakeAffineMatrix(
			worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
		worldTransform_.TransferMatrix();
	}

	// ランタン
	worldTransformLanterns_.clear();
	for (int i = 0; i < kLanternCount; ++i) {
		const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(kLanternCount);

		auto lantern = std::make_unique<WorldTransform>();
		lantern->Initialize();
		lantern->scale_ = { kLanternScale, kLanternScale, kLanternScale };
		lantern->translation_ = {
			center_.x + std::cos(angle) * radius_,
			0.0f,
			center_.z + std::sin(angle) * radius_
		};

		lantern->matWorld_ = MakeAffineMatrix(
			lantern->scale_, lantern->rotation_, lantern->translation_);
		lantern->TransferMatrix();

		worldTransformLanterns_.push_back(std::move(lantern));
	}
}

void Stage::Draw(const Camera &camera) {
	if (model_) {
		model_->Draw(worldTransform_, camera);
	}

	for (const auto &marker : worldTransformLanterns_) {
		lanternModel_->Draw(*marker, camera);
	}
}
