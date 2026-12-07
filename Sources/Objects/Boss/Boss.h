#pragma once
#include "AI/BehaviorTree.h"
#include "KamataEngine.h"
#include "BossBullet.h"
#include "BossAppearance.h"
#include "BossPart.h"
#include "BossRings.h"
#include "Laser.h"

#include <array>
#include <random>
#include <list>
#include <memory>
#include <vector>

// コアの攻撃の種類
enum class BossCoreAttack {
	kAimedFan, // 自機狙いの n-way 弾
	kRing,     // 全方位の円形弾
};

// コア1つ分の設定(配置と攻撃)。コアの表は Boss.cpp の kCoreSpecs にある
struct BossCoreSpec {
	// 配置:ステージの中心を囲む円周上の位置を、角度で指定する
	// (0度が +X、90度が +Z、反時計回り)。ボスは動かないので、ここに固定される
	float angleDeg = 0.0f;

	int maxHP = 20;

	// 攻撃(連射:burst 回を burstGap フレーム間隔で撃ち、そのあと interval フレーム休む)
	BossCoreAttack attack = BossCoreAttack::kAimedFan;
	int interval = 120;      // 連射が終わってから、次の連射を始めるまでの休み(フレーム)
	int startDelay = 0;      // 最初の攻撃までの待ち(フレーム)。コアごとにずらして撃たせる
	int count = 3;           // 1回に撃つ弾数(n-way の n、または円形弾の数)
	float spreadDeg = 12.0f; // n-way の弾と弾の間の角度
	float speed = 0.5f;      // 弾の速さ
	int burst = 1;           // 1回の連射で撃つ回数
	int burstGap = 10;       // 連射の中の、撃つ間隔(フレーム)
};

// ボス(モデルは仮置きでプレイヤーのものを流用)
//
// ・「本体」と複数の「コア」が、ステージの中心を囲んで等間隔(三つ巴)に固定されている(動かない)
// ・各パーツは、その場でプレイヤーの方を向く
// ・各コアが、それぞれ自分のパターンで連射する(本体はコアが残っている間は攻撃しない)
// ・コアが1つだけ残ると、そのコアは休みが短くなって攻撃が速まる
// ・コアがすべて壊れるまで、本体にはダメージが通らない。壊れると本体が攻撃を始める
// ・本体の攻撃はビヘイビアツリーで切り替える(本体の体力が半分を切ると行動が変わる)
class Boss {
public:
	// コアの数(Boss.cpp の kCoreSpecs の行数と合わせる)
	static constexpr int kCoreCount = 2;

	Boss() = default;
	~Boss() = default;

	// ツリーのラムダが this を持つので、コピーは禁止する
	Boss(const Boss &) = delete;
	Boss &operator=(const Boss &) = delete;

	// 初期化(arenaCenter・arenaRadius は円形ステージの中心と半径。
	// 本体とコアは、ステージの中心からの決まった位置に置かれる)
	//   bodyModel    : 本体(中央の立方体。自転する)
	//   ringModels   : 本体を囲む輪のモデル(外側 → 内側の順。三角錐の輪・立方体の輪など)
	//   coreModels   : 分身体(コア)ごとのモデル(目玉・手など)。kCoreSpecs と同じ並び
	void Initialize(
		KamataEngine::Model *bodyModel,
		const std::array<KamataEngine::Model *, BossRings::kRingCount> &ringModels,
		const std::array<KamataEngine::Model *, kCoreCount> &coreModels,
		KamataEngine::Model *laserModel,
		KamataEngine::Model *bulletModel,
		const KamataEngine::Vector3 &arenaCenter,
		float arenaRadius
	);

	// 更新(targetPosition は狙う相手=プレイヤーの位置)
	void Update(const KamataEngine::Vector3 &targetPosition);

	// チュートリアル・登場演出用。攻撃は進めず、パーツの向きと見た目(appearance の状態)だけを更新する
	// (発射済みのレーザーの更新は行う。Update() を呼ぶと、見た目は戦闘中の状態へ戻る)
	void UpdatePresentation(
		const KamataEngine::Vector3 &targetPosition,
		const BossAppearance &appearance);

	// チュートリアル用:自機を通るレーザーを1本撃つ。撃ったレーザーを返す
	// (UpdatePresentation で狙う相手の位置を渡してから呼ぶ)
	const Laser *FireDemoLaser();

	// 発射済みのレーザー・弾をすべて消す
	void ClearAttacks();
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

	// 弾の当たり判定の対象(本体とコアのうち、撃破されていないもの。本体、コアの順に並ぶ)
	// ダメージを与えるときは、各パーツの OnHit を呼ぶ(本体は無敵の間はダメージを受けない)
	std::vector<BossPart *> GetTargets();

	// ロックオンで狙える対象(ダメージを与えられるもの)
	// コアが残っている間はコアだけ。コアがすべて壊れると本体が加わる
	std::vector<BossPart *> GetLockOnTargets();

	// 本体の位置(固定)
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

	// 本体とコアを、プレイヤーの方へ向けて、無敵状態と見た目(appearance_)を更新する
	void UpdateParts();

	// レーザーの更新と、消えたレーザーの削除
	void UpdateLasers();

	// 各コアの攻撃(生きているコアが、それぞれ自分の間隔・パターンで撃つ)
	void UpdateCoreAttacks();

	// 攻撃。origin は弾の発射位置
	void FireSlash();                                                              // レーザー(本体)。自機を通る直線を、ランダムな角度で撃つ
	float NextSlashAngleDeg();                                                     // 次に撃つレーザーの角度(度)。前回と十分に違う角度を選ぶ
	void FireAimedFan(const KamataEngine::Vector3 &origin, int wayCount, float spreadDeg, float speed);
	// 全方位に count 発を等間隔で撃つ(offsetDeg は最初の弾の角度)。offsetDeg は変更しない
	void FireRadial(const KamataEngine::Vector3 &origin, int count, float speed, float offsetDeg);
	// 円形弾:撃つたびに、弾と弾の間の半分だけ回して、隙間の位置を変える
	void FireRing(const KamataEngine::Vector3 &origin, int count, float speed, float &offsetDeg);
	// 渦巻き弾:撃つたびに stepDeg ずつ回す。連続して撃つと、渦を巻く
	void FireSpiral(const KamataEngine::Vector3 &origin, int arms, float speed, float stepDeg, float &offsetDeg);

private:
	// 本体の位置(固定)
	KamataEngine::Vector3 position_{ 0.0f, 0.0f, 0.0f };

	// パーツ:本体と、散らばったコア
	struct Core {
		BossPart part;
		BossCoreSpec spec;
		int attackTimer = 0;         // 次に撃つまでの残りフレーム
		int shotsLeft = 1;           // いまの連射で、残り何回撃つか
		float ringOffsetDeg_ = 0.0f; // 円形弾の角度のずらし(コアごとに持つ)
	};

	BossPart body_;
	std::array<Core, kCoreCount> cores_;
	BossRings rings_; // 本体を囲む輪(演出のみ)

	// 見た目の状態(戦闘中は初期値のまま。登場演出のときだけ UpdatePresentation で変わる)
	BossAppearance appearance_;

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

	// コア:見た目の大きさと当たり判定の半径(体力・配置・攻撃はコアごとの表で決める)
	static constexpr float kCoreScale = 1.5f;
	static constexpr float kCoreRadius = 1.5f;

	// 見た目だけ浮かせる高さ(0 にすると地面の高さに置く。当たり判定の位置は変わらない)
	static constexpr float kBodyHoverHeight = BossAppearance::kBodyHover;
	static constexpr float kCoreHoverHeight = BossAppearance::kCoreHover;

	// 戦闘開始から攻撃を始めるまでの待ち時間
	static constexpr int kStartDelayFrames = 90;
	int startDelay_ = kStartDelayFrames;

	// コアがすべて壊れてから、本体が攻撃を始めるまでの待ち時間(一息つける時間)
	static constexpr int kBodyAttackDelayFrames = 60;
	int bodyAttackDelay_ = kBodyAttackDelayFrames;

	// コアが1つだけ残ったとき、連射の休みを何倍にするか(1 より小さいほど攻撃が速まる)
	static constexpr float kLastCoreRestScale = 0.7f;

	// レーザーの設定
	static constexpr float kSlashWidth = 2.0f;     // レーザーの幅
	static constexpr int kSlashWarningFrames = 40; // 予告線の長さ(フレーム)
	static constexpr int kSlashExtendFrames = 10;  // 端から端まで伸びるフレーム数
	static constexpr int kSlashStayFrames = 60;    // 伸びきった後に跡が残るフレーム数
	static constexpr float kSlashMargin = 10.0f;   // レーザーの始点を、ステージの外へどれだけ離すか
	static constexpr float kSlashMinAngleDiffDeg = 35.0f; // 前回のレーザーとの、最低限の角度の差(度)
	float lastSlashAngleDeg_ = 0.0f;               // 前回のレーザーの角度(度)
	std::mt19937 rng_{ std::random_device{}() };   // レーザーの角度を決める乱数

	// 本体の円形弾・渦巻き弾の角度のずらし(撃つたびに回して、隙間を変える)
	float ringOffsetDeg_ = 0.0f;
	float spiralOffsetDeg_ = 0.0f;

	// 発射した攻撃
	std::list<std::unique_ptr<Laser>> lasers_;
	std::list<std::unique_ptr<BossBullet>> bullets_;

	// 行動の木
	BT::NodePtr behaviorTree_;
};
