#pragma once
#include "KamataEngine.h"
#include <3d\Model.h>

class Skydome {
public:
	Skydome() = default;
	~Skydome() = default;

	void Initialize(KamataEngine::Model *model);
	void Update();
	void Draw(const KamataEngine::Camera &camera);

	void SetTranslation(const KamataEngine::Vector3 &translation) {
		worldTransform_.translation_ = translation;
	}

private:
	// ワールド変換データ
	KamataEngine::WorldTransform worldTransform_;

	// モデル
	KamataEngine::Model *model_ = nullptr;
};