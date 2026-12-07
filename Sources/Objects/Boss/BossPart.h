#pragma once
#include "KamataEngine.h"

// ボスを構成する、ダメージを受けるパーツ(本体・コア)
// モデルは仮置きで、大きさだけ変えて使う
class BossPart {
public:
	BossPart() = default;
	~BossPart() = default;

	// model  : 仮モデル(半径1の想定)
	// scale  : 見た目の拡大率
	// radius : 当たり判定の半径(XZ平面)
	// maxHP  : 体力
	void Initialize(KamataEngine::Model *model, float scale, float radius, int maxHP);

	// 位置と向きを設定する
	void SetPose(const KamataEngine::Vector3 &position, float yaw);

	// その場で、target の方を向く(位置は変えない)。重なっているときは向きを変えない
	void FaceToward(const KamataEngine::Vector3 &target);

	void Update();                                 // 被弾演出の更新と行列の転送
	void Draw(const KamataEngine::Camera &camera); // 描画(撃破後は描画しない)

	// ダメージを与える。実際に体力が減ったときだけ true を返す
	// (無敵中・撃破済みは false。無敵中に当たったときは、少しだけ揺れて知らせる)
	bool OnHit(int damage);

	// 見た目だけ浮かせる高さ(当たり判定や GetPosition の位置は変わらない)
	void SetHoverHeight(float height) {
		hoverHeight_ = height;
	}

	// 見た目の大きさの倍率(登場演出用。0 で見えない。当たり判定の半径は変わらない)
	void SetVisualScale(float scale) {
		visualScale_ = scale;
	}

	// 被弾演出だけを再生する(ダメージは与えない。チュートリアルの的に使う)
	void PlayHitFlash() {
		hitTimer_ = kHitFlashFrames;
	}

	// 自転させる(向き FaceToward とは別に、毎フレーム speed ぶんずつ回す。ラジアン)
	// 立方体のように、向きを問わないモデルを回したいときに使う
	void SetSpin(const KamataEngine::Vector3 &speedPerFrame) {
		spinSpeed_ = speedPerFrame;
	}

	// 無敵にする(コアが残っている間の本体に使う)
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

	// 向き(Y軸回転)。0 のとき +Z を向く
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
	float visualScale_ = 1.0f; // 見た目の大きさの倍率(登場演出用)

	// 自転(向きとは別に、見た目だけ回す)
	KamataEngine::Vector3 spinSpeed_{ 0.0f, 0.0f, 0.0f };
	KamataEngine::Vector3 spinAngle_{ 0.0f, 0.0f, 0.0f };

	int maxHP_ = 1;
	int hp_ = 1;
	bool invulnerable_ = false;

	// 被弾演出(一瞬だけ膨らませる)
	static constexpr int kHitFlashFrames = 5;     // ダメージを受けたときの演出
	static constexpr int kBlockedFlashFrames = 2; // 無敵で弾かれたときの演出(小さめ)
	int hitTimer_ = 0;
};
