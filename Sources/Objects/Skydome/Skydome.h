#pragma once
#include "KamataEngine.h"
#include <3d\Model.h>

class Skydome {
public:
	Skydome() = default; // コンストラクタ
	~Skydome() = default; // デストラクタ

	void Initialize(KamataEngine::Model *model);       // 初期化
	void Update();                                     // 更新
	void Draw(const KamataEngine::Camera &camera);     // 描画

	void SetTranslation(const KamataEngine::Vector3 &translation) {
		worldTransform_.translation_ = translation;
	}

private:
	// ワールド変換データ
	KamataEngine::WorldTransform worldTransform_;

	// モデル
	KamataEngine::Model *model_ = nullptr;
};