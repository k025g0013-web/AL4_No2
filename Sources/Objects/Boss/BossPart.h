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

	// 位置と向きを設定する(毎フレーム、ボスの位置から計算した値を渡す)
	void SetPose(const KamataEngine::Vector3 &position, float yaw);

	void Update();                                 // 被弾演出の更新と行列の転送
	void Draw(const KamataEngine::Camera &camera); // 描画(撃破後は描画しない)

	// ダメージを与える。実際に体力が減ったときだけ true を返す
	// (無敵中・撃破済みは false。無敵中に当たったときは、少しだけ揺れて知らせる)
	bool OnHit(int damage);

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

	float GetRadius() const {
		return radius_;
	}

private:
	KamataEngine::WorldTransform worldTransform_{};
	KamataEngine::Model *model_ = nullptr;

	float baseScale_ = 1.0f;
	float radius_ = 1.0f;

	int maxHP_ = 1;
	int hp_ = 1;
	bool invulnerable_ = false;

	// 被弾演出(一瞬だけ膨らませる)
	static constexpr int kHitFlashFrames = 5;     // ダメージを受けたときの演出
	static constexpr int kBlockedFlashFrames = 2; // 無敵で弾かれたときの演出(小さめ)
	int hitTimer_ = 0;
};
