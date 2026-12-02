#pragma once
#include "KamataEngine.h"

// ボスの弾(モデルは仮置き)
class BossBullet {
public:
	BossBullet() = default;
	~BossBullet() = default;

	void Initialize(
		KamataEngine::Model *model,
		const KamataEngine::Vector3 &position,
		const KamataEngine::Vector3 &velocity
	);
	void Update();
	void Draw(const KamataEngine::Camera &camera);

	bool IsDead() const {
		return isDead_;
	}

	// 何かに当たった/範囲外に出た(弾を消す)
	void OnHit() {
		isDead_ = true;
	}

	const KamataEngine::Vector3 &GetPosition() const {
		return worldTransform_.translation_;
	}

	float GetRadius() const {
		return kRadius;
	}

private:
	KamataEngine::WorldTransform worldTransform_{};
	KamataEngine::Model *model_ = nullptr;
	KamataEngine::Vector3 velocity_{ 0.0f, 0.0f, 0.0f };

	// 当たり判定の半径と、見た目の大きさ
	static constexpr float kRadius = 0.5f;
	static constexpr float kScale = 0.5f;

	// 寿命(範囲外に出なかった場合の保険)
	static constexpr int kLifeTime = 600;
	int lifeTimer_ = kLifeTime;

	bool isDead_ = false;
};
