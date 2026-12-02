#pragma once
#include "AI/BehaviorTree.h"
#include "KamataEngine.h"
#include "BossBullet.h"
#include "BossPart.h"
#include "Laser.h"

#include <array>
#include <list>
#include <memory>
#include <vector>

// ボス(モデルは仮置きでプレイヤーのものを流用)
//
// ・「本体」と「コア1」「コア2」の3つのパーツでできている
// ・コアが2つとも壊れるまで、本体にはダメージが通らない
// ・円形ステージの中で、プレイヤーの方を向きながら一定の距離を保って動く
// ・攻撃は本体から、ビヘイビアツリーで切り替える(本体の体力が半分を切ると行動が変わる)
class Boss {
public:
	Boss() = default;
	~Boss() = default;

	// ツリーのラムダが this を持つので、コピーは禁止する
	Boss(const Boss &) = delete;
	Boss &operator=(const Boss &) = delete;

	// 初期化(position は最初の位置)
	void Initialize(
		KamataEngine::Model *model,
		KamataEngine::Model *laserModel,
		KamataEngine::Model *bulletModel,
		const KamataEngine::Vector3 &position
	);

	// 動ける範囲(円形ステージ)を設定する
	void SetArena(const KamataEngine::Vector3 &center, float radius) {
		arenaCenter_ = center;
		arenaRadius_ = radius;
	}

	// 更新(targetPosition は狙う相手=プレイヤーの位置)
	void Update(const KamataEngine::Vector3 &targetPosition);
	void Draw(const KamataEngine::Camera &camera);

	// 撃破されたか(本体の体力が尽きたら撃破)
	bool IsDead() const {
		return body_.IsDead();
	}

	// 本体の体力
	int GetHP() const {
		return body_.GetHP();
	}

	int GetMaxHP() const {
		return body_.GetMaxHP();
	}

	// 生き残っているコアの数。0 になると、本体にダメージが通るようになる
	int GetAliveCoreCount() const;

	bool AreCoresDestroyed() const {
		return GetAliveCoreCount() == 0;
	}

	// 弾の当たり判定の対象(本体・コア1・コア2のうち、撃破されていないもの。この順に並ぶ)
	// ダメージを与えるときは、各パーツの OnHit を呼ぶ(本体は無敵の間はダメージを受けない)
	std::vector<BossPart *> GetTargets();

	// ボス全体の位置(=本体の位置)
	const KamataEngine::Vector3 &GetPosition() const {
		return position_;
	}

	// 攻撃(プレイヤーとの当たり判定で使用)
	const std::list<std::unique_ptr<Laser>> &GetLasers() const {
		return lasers_;
	}

	std::list<std::unique_ptr<BossBullet>> &GetBullets() {
		return bullets_;
	}

private:
	// 本体の体力が半分以下か(行動が変わる)
	bool IsEnraged() const {
		return body_.GetHP() * 2 <= body_.GetMaxHP();
	}

	// 行動の木を組み立てる
	void BuildBehaviorTree();

	// 移動(プレイヤーとの距離を保つ)
	void UpdateMovement();

	// 本体とコアの位置・無敵状態を更新する
	void UpdateParts();

	// 円形ステージの内側に収める
	KamataEngine::Vector3 ClampToArena(const KamataEngine::Vector3 &position) const;

	// 攻撃
	void FireSlash();                                          // レーザーの横薙ぎ
	void FireAimedFan(int wayCount, float spreadDeg, float speed); // 自機狙いの n-way 弾
	void FireRing(int count, float speed);                     // 全方位の円形弾

private:
	// ボス全体の位置と向き(本体の位置)。コアはここから相対的に配置する
	KamataEngine::Vector3 position_{ 0.0f, 0.0f, 0.0f };
	float yaw_ = 0.0f;

	// パーツ(本体・コア1・コア2)
	BossPart body_;
	std::array<BossPart, 2> cores_;

	// モデル(攻撃用)
	KamataEngine::Model *laserModel_ = nullptr;
	KamataEngine::Model *bulletModel_ = nullptr;

	// 狙う相手(毎フレーム Update で更新される)
	KamataEngine::Vector3 targetPosition_{ 0.0f, 0.0f, 0.0f };

	// 円形ステージ
	KamataEngine::Vector3 arenaCenter_{ 0.0f, 0.0f, 0.0f };
	float arenaRadius_ = 45.0f;

	// 本体:体力、見た目の大きさ、当たり判定の半径(仮モデルを kBodyScale 倍にしている)
	static constexpr int kBodyMaxHP = 100;
	static constexpr float kBodyScale = 3.0f;
	static constexpr float kBodyRadius = 3.0f;

	// コア:体力、見た目の大きさ、当たり判定の半径、本体の左右への離れ具合
	static constexpr int kCoreMaxHP = 20;
	static constexpr float kCoreScale = 1.5f;
	static constexpr float kCoreRadius = 1.5f;
	static constexpr float kCoreOffset = 7.0f;

	// 移動:プレイヤーとの距離と、1フレームあたりの最大速度
	float keepDistance_ = 18.0f;
	float moveSpeed_ = 0.25f;

	// 戦闘開始から攻撃を始めるまでの待ち時間
	static constexpr int kStartDelayFrames = 90;
	int startDelay_ = kStartDelayFrames;

	// 横薙ぎレーザーの設定
	static constexpr float kSlashWidth = 2.0f;     // レーザーの幅
	static constexpr int kSlashWarningFrames = 40; // 予告線の長さ(フレーム)
	static constexpr int kSlashExtendFrames = 10;  // 端から端まで伸びるフレーム数
	static constexpr int kSlashStayFrames = 60;    // 伸びきった後に跡が残るフレーム数
	bool slashFromRight_ = true;                   // 撃つたびに右→左、左→右を交互にする

	// 円形弾の角度のずらし(撃つたびに少し回して、隙間を変える)
	float ringOffsetDeg_ = 0.0f;

	// 発射した攻撃
	std::list<std::unique_ptr<Laser>> lasers_;
	std::list<std::unique_ptr<BossBullet>> bullets_;

	// 行動の木
	BT::NodePtr behaviorTree_;
};
