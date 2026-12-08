#pragma once
#include "KamataEngine.h"

class BossPart {
public:
	BossPart() = default;
	~BossPart() = default;

	void Initialize(KamataEngine::Model *model, float scale, float radius, int maxHP);
	void Update();
	void Draw(const KamataEngine::Camera &camera);

	void SetPose(const KamataEngine::Vector3 &position, const KamataEngine::Vector3 &rotation);

	void FaceToward(const KamataEngine::Vector3 &target);

	bool OnHit(int damage);

	void SetRotationOffset(const KamataEngine::Vector3 &rotation) {
		rotationOffset_ = rotation;
	}

	void SetHoverHeight(float height) {
		hoverHeight_ = height;
	}

	void SetVisualScale(float scale) {
		visualScale_ = { scale, scale, scale };
	}

	void SetVisualScale(const KamataEngine::Vector3 &scale) {
		visualScale_ = scale;
	}

	void PlayHitFlash() {
		hitTimer_ = kHitFlashFrames;
	}

	void SetSpin(const KamataEngine::Vector3 &speedPerFrame) {
		spinSpeed_ = speedPerFrame;
	}

	// 無敵にする
	void SetInvulnerable(bool invulnerable) {
		invulnerable_ = invulnerable;
	}

	bool IsInvulnerable() const {
		return invulnerable_;
	}

	bool IsDead() const {
		return hp_ <= 0;
	}

	int GetHP() const {
		return hp_;
	}

	int GetMaxHP() const {
		return maxHP_;
	}

	const KamataEngine::Vector3 &GetPosition() const {
		return worldTransform_.translation_;
	}

	float GetYaw() const {
		return worldTransform_.rotation_.y;
	}

	float GetRadius() const {
		return radius_;
	}

private:
	KamataEngine::WorldTransform worldTransform_{};
	KamataEngine::Model *model_ = nullptr;

	float baseScale_ = 1.0f;
	float radius_ = 1.0f;
	float hoverHeight_ = 0.0f; // 見た目だけ浮かせる高さ
	KamataEngine::Vector3 visualScale_{ 1.0f, 1.0f, 1.0f }; // 見た目の大きさの倍率(登場演出用)

	// 自転(向きとは別に、見た目だけ回す)
	KamataEngine::Vector3 spinSpeed_{ 0.0f, 0.0f, 0.0f };
	KamataEngine::Vector3 spinAngle_{ 0.0f, 0.0f, 0.0f };

	// FaceToward() の回転に加算する調整用回転
	KamataEngine::Vector3 rotationOffset_{};

	int maxHP_ = 1;
	int hp_ = 1;
	bool invulnerable_ = false;

	// 被弾演出(一瞬だけ膨らませる)
	static constexpr int kHitFlashFrames = 5;     // ダメージを受けたときの演出
	static constexpr int kBlockedFlashFrames = 2; // 無敵で弾かれたときの演出(小さめ)
	int hitTimer_ = 0;
};