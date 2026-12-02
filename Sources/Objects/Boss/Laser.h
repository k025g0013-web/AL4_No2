#pragma once
#include "KamataEngine.h"

#include <optional>
#include <vector>

// レーザーの動作設定(Danmakufu の SetLaserDataA に相当)
// 実体化してから frame フレーム目に、この設定へ切り替わる。
// 角度は度で指定し、0度が +X(画面の右)、90度が +Z(画面の上)、180度が左。
struct LaserKeyframe {
	int frame = 0;                    // 実体化してからの経過フレーム
	std::optional<float> angleDeg;    // 角度(度)。std::nullopt なら現在の値を引き継ぐ
	float angularVelocityDeg = 0.0f;  // 角速度(度/フレーム)
	float lengthVelocity = 0.0f;      // 長さの変化速度(1フレームあたり)
	float speed = 0.0f;               // 設置点の移動速度(1フレームあたり)
	float moveAngleDeg = 0.0f;        // 設置点の移動方向(度)
};

// レーザーの基本設定(Danmakufu の CreateLaserA に相当)
struct LaserParams {
	KamataEngine::Vector3 position{ 0.0f, 0.0f, 0.0f }; // 設置位置(XZ)
	float initialLength = 0.0f;  // レーザーの初期長
	float width = 2.0f;          // レーザーの幅
	int delay = 0;               // 実体化までの遅延フレーム(この間は予告線だけ表示)
	int lifeFrames = 60;         // 実体化してから消えるまでのフレーム数
	float warningLength = 0.0f;  // 予告線の長さ
};

// 設置型レーザー(モデルは仮置き。モデルの半径が1の想定で引き伸ばして描画する)
class Laser {
public:
	Laser() = default;
	~Laser() = default;

	// 設定を渡して発射する(FireShot に相当)
	void Initialize(
		KamataEngine::Model *model,
		const LaserParams &params,
		std::vector<LaserKeyframe> keyframes
	);

	void Update();                                 // 更新
	void Draw(const KamataEngine::Camera &camera); // 描画

	// 消えたか(true なら削除してよい)
	bool IsDead() const {
		return phase_ == Phase::kDead;
	}

	// 実体化していて、当たり判定があるか(予告線の間は false)
	bool IsHarmful() const {
		return phase_ == Phase::kActive;
	}

	// 円(XZ平面)との当たり判定
	bool HitsCircle(const KamataEngine::Vector3 &center, float radius) const;

private:
	// 現在の状態からワールド行列を作って転送する
	void UpdateTransform();

	// 現在の経過フレームに対応する設定を反映する
	void ApplyKeyframes();

private:
	enum class Phase {
		kWarning, // 予告線
		kActive,  // 実体化(当たり判定あり)
		kDead,
	};

	KamataEngine::WorldTransform worldTransform_{};
	KamataEngine::Model *model_ = nullptr;

	LaserParams params_{};
	std::vector<LaserKeyframe> keyframes_;

	Phase phase_ = Phase::kWarning;
	int delayTimer_ = 0; // 予告線の残りフレーム
	int time_ = 0;       // 実体化してからの経過フレーム

	// 現在の状態
	KamataEngine::Vector3 position_{ 0.0f, 0.0f, 0.0f };
	float length_ = 0.0f;
	float width_ = 2.0f;
	float angleDeg_ = 0.0f;
	float angularVelocityDeg_ = 0.0f;
	float lengthVelocity_ = 0.0f;
	float speed_ = 0.0f;
	float moveAngleDeg_ = 0.0f;
};