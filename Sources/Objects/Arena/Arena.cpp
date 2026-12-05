#include "Arena.h"
#include "Math/Matrix.h"

#include <cassert>
#include <cmath>

using namespace KamataEngine;

void Arena::Initialize(
	Model *markerModel,
	const Vector3 &center,
	float radius,
	int markerCount,
	Model *groundModel
) {
	assert(markerModel);
	markerModel_ = markerModel;
	groundModel_ = groundModel;
	center_ = center;
	radius_ = radius;

	// 床:半径1の円盤をステージの半径に拡大する(位置は動かないので一度だけ計算する)
	// キャラクターの足元と重なってちらつかないよう、わずかに下げる
	if (groundModel_) {
		ground_.Initialize();
		ground_.translation_ = { center_.x, -0.05f, center_.z };
		ground_.scale_ = { radius_, 1.0f, radius_ };
		ground_.matWorld_ = MakeAffineMatrix(
			ground_.scale_, ground_.rotation_, ground_.translation_);
		ground_.TransferMatrix();
	}

	constexpr float kPi = 3.14159265f;
	constexpr float kMarkerScale = 1.5f;

	// 縁に沿って目印を等間隔に並べる(位置は動かないので一度だけ計算する)
	markers_.clear();
	for (int i = 0; i < markerCount; ++i) {
		const float angle = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(markerCount);

		auto marker = std::make_unique<WorldTransform>();
		marker->Initialize();
		marker->scale_ = { kMarkerScale, kMarkerScale, kMarkerScale };
		marker->translation_ = {
			center_.x + std::cos(angle) * radius_,
			0.0f,
			center_.z + std::sin(angle) * radius_
		};

		marker->matWorld_ = MakeAffineMatrix(
			marker->scale_, marker->rotation_, marker->translation_);
		marker->TransferMatrix();

		markers_.push_back(std::move(marker));
	}
}

void Arena::Draw(const Camera &camera) {
	if (groundModel_) {
		groundModel_->Draw(ground_, camera);
	}

	for (const auto &marker : markers_) {
		markerModel_->Draw(*marker, camera);
	}
}
