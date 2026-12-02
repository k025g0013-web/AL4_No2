#pragma once
#include "KamataEngine.h"

class PlayerBullet {
public:
	PlayerBullet() = default;
	~PlayerBullet() = default;

	// 初期化・更新・描画
	void Initialize(KamataEngine::Model *model, const KamataEngine::Vector3 &position, const KamataEngine::Vector3 &velocity, float yaw);
	void Update();
	void Draw(const KamataEngine::Camera &camera);

	bool IsDead() const {
		return isDead_;
	}

	// 何かに当たった(弾を消す)
	void OnHit() {
		isDead_ = true;
	}

	// getter
	const KamataEngine::Vector3 &GetPosition() const {
		return worldTransform_.translation_;
	}

	// 当たり判定の半径
	float GetRadius() const {
		return kRadius;
	}

private:
	// ワールド変換データ
	KamataEngine::WorldTransform worldTransform_{};

	// モデル
	KamataEngine::Model *model_ = nullptr;

	// 1フレームあたりの移動量
	KamataEngine::Vector3 velocity_{ 0.0f, 0.0f, 0.0f };

	// 当たり判定の半径
	static constexpr float kRadius = 0.5f;

	// 寿命
	static constexpr int kLifeTime = 120;
	int lifeTimer_ = kLifeTime;

	bool isDead_ = false;
};