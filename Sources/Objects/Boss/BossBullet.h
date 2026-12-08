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

	// 発射位置(手・コアの中心)から、frames フレームかけて高さ targetY まで降りる。
	// 当たり判定は XZ 平面だけなので、降り終わった後は targetY(プレイヤーの高さ)を飛ぶ。
	void SetDescendTo(float targetY, int frames) {
		targetY_ = targetY;
		const float diff = targetY - worldTransform_.translation_.y;
		descendStep_ = (frames > 0) ? diff / static_cast<float>(frames) : diff;
		hasDescend_ = true;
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
	static constexpr float kRadius = 0.1f;
	static constexpr float kScale = 0.5f;

	// 降下(発射位置の高さ → プレイヤーの高さ)
	bool hasDescend_ = false;
	float targetY_ = 0.0f;
	float descendStep_ = 0.0f; // 1フレームの Y の変化量(符号つき)

	// 寿命(範囲外に出なかった場合の保険)
	static constexpr int kLifeTime = 600;
	int lifeTimer_ = kLifeTime;

	bool isDead_ = false;
};
