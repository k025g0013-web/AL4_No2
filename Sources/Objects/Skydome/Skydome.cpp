#include "Skydome.h"
#include "Math/Matrix.h"
#include <cassert>

using namespace KamataEngine;

void Skydome::Initialize(Model *model) {
	assert(model);
	model_ = model;

	// ワールド変換の初期化
	worldTransform_.Initialize();

	// 初期位置設定
	worldTransform_.translation_ = { 0.0f, 0.0f, 0.0f };
}

void Skydome::Update() {
	// 行列を更新して定数バッファに転送
	worldTransform_.matWorld_ = MakeAffineMatrix(
		worldTransform_.scale_,
		worldTransform_.rotation_,
		worldTransform_.translation_
	);

	// 行列を定数バッファに転送
	worldTransform_.TransferMatrix();
}

void Skydome::Draw(const Camera &camera) {
	// 3Dモデルを描画
	model_->Draw(worldTransform_, camera);
}