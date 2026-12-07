#include "Boss.h"
#include "Math/Matrix.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iterator>

using namespace KamataEngine;

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kDegToRad = kPi / 180.0f;

// ボスの配置と攻撃の表。ボスは動かないので、ここで決めた位置に固定される。
//
// 【三つ巴の配置】本体とコアを、ステージの中心を囲む円周上に、120度ずつ等間隔に置く。
// 角度は 0度が +X(右)、90度が +Z(ステージの奥=プレイヤーの初期の向き)、反時計回り。
//   本体   : 90度  (奥)
//   コア1  : 210度 (左後ろ)
//   コア2  : 330度 (右後ろ)
// 全体を回したいときは kLayoutRotationDeg を変える。
constexpr float kLayoutRadius = 26.0f;       // 円の半径(ステージの中心から各パーツまでの距離)
constexpr float kLayoutRotationDeg = 0.0f;   // 全体を回す角度
constexpr float kBodyAngleDeg = 90.0f;       // 本体(コアがすべて壊れるまで無敵。それまで攻撃しない)

// コアの配置と攻撃の表(行の数は Boss::kCoreCount と合わせる)
// コアごとに攻撃のタイミングをずらしてあり、同時に撃たれすぎないようにしている。
//
//   角度    HP   攻撃                       休み  待ち  数   角度   速さ  連射 間隔
const BossCoreSpec kCoreSpecs[Boss::kCoreCount] = {
	{ 210.0f, 20, BossCoreAttack::kAimedFan, 100,   0,  5, 10.0f, 0.55f,  2,  16 }, // コア1:自機狙い5-way を2連射
	{ 330.0f, 20, BossCoreAttack::kRing,     120,  40, 14,  0.0f, 0.40f,  2,  30 }, // コア2:円形弾(14発)を、隙間をずらして2連射
};
static_assert(std::size(kCoreSpecs) == Boss::kCoreCount, "kCoreSpecs の行数が Boss::kCoreCount と合っていません");
} // namespace

static_assert(BossAppearance::kCoreCount == Boss::kCoreCount, "BossAppearance::kCoreCount が Boss::kCoreCount と合っていません");

void Boss::Initialize(
	Model *bodyModel,
	const std::array<Model *, BossRings::kRingCount> &ringModels,
	const std::array<Model *, kCoreCount> &coreModels,
	Model *laserModel,
	Model *bulletModel,
	const Vector3 &arenaCenter,
	float arenaRadius
) {
	assert(bodyModel);
	for (Model *ringModel : ringModels) {
		assert(ringModel);
	}
	for (Model *coreModel : coreModels) {
		assert(coreModel);
	}
	assert(laserModel);
	assert(bulletModel);
	laserModel_ = laserModel;
	bulletModel_ = bulletModel;

	arenaCenter_ = arenaCenter;
	arenaRadius_ = arenaRadius;

	appearance_ = BossAppearance{};

	startDelay_ = kStartDelayFrames;
	bodyAttackDelay_ = kBodyAttackDelayFrames;
	lastSlashAngleDeg_ = 0.0f;
	ringOffsetDeg_ = 0.0f;
	spiralOffsetDeg_ = 0.0f;
	lasers_.clear();
	bullets_.clear();

	// ステージの中心を囲む円周上の、角度 angleDeg の位置
	const auto placeOnCircle = [this](float angleDeg) {
		const float angle = (angleDeg + kLayoutRotationDeg) * kDegToRad;
		return Vector3{
			arenaCenter_.x + std::cos(angle) * kLayoutRadius,
			arenaCenter_.y,
			arenaCenter_.z + std::sin(angle) * kLayoutRadius
		};
	};

	// 本体とコア
	// 位置はここで一度だけ決める(以後、動かない)
	position_ = placeOnCircle(kBodyAngleDeg);
	body_.Initialize(bodyModel, kBodyScale, kBodyRadius, kBodyMaxHP);
	body_.SetPose(position_, 0.0f);
	body_.SetHoverHeight(kBodyHoverHeight);
	body_.SetSpin({ 0.011f, 0.017f, 0.007f }); // 立方体を、いろいろな方向に回す(ラジアン/フレーム)
	rings_.Initialize(ringModels);

	for (int i = 0; i < kCoreCount; ++i) {
		Core &core = cores_[i];
		core.spec = kCoreSpecs[i];
		core.part.Initialize(coreModels[i], kCoreScale, kCoreRadius, core.spec.maxHP);
		core.part.SetPose(placeOnCircle(core.spec.angleDeg), 0.0f);
		core.part.SetHoverHeight(kCoreHoverHeight);
		core.attackTimer = core.spec.startDelay;
		core.shotsLeft = core.spec.burst;
		core.ringOffsetDeg_ = 0.0f;
	}

	targetPosition_ = arenaCenter_;

	BuildBehaviorTree();
	UpdateParts();
}

void Boss::BuildBehaviorTree() {
	using namespace BT;

	// ---- 行動(葉ノード)----
	auto aimed5Way = [this]() { FireAimedFan(position_, 5, 12.0f, 0.60f); };
	auto aimed7Way = [this]() { FireAimedFan(position_, 7, 10.0f, 0.60f); };
	auto ring16 = [this]() { FireRing(position_, 16, 0.45f, ringOffsetDeg_); };
	auto ring20 = [this]() { FireRing(position_, 20, 0.45f, ringOffsetDeg_); };
	auto spiral = [this]() { FireSpiral(position_, 3, 0.42f, 13.0f, spiralOffsetDeg_); };
	auto slash = [this]() { FireSlash(); };

	// レーザーを撃った後、跡が残っている間に次の攻撃へ移る待ち時間
	const int slashWait = kSlashWarningFrames + 20;

	// ---- 通常時 ----
	//   自機狙い5-way を3連射 → レーザー → 円形弾を2回 → 一息
	NodePtr normalPhase = MakeSequence(
		MakeRepeat(3, MakeSequence(MakeDo(aimed5Way), MakeWait(20))),
		MakeWait(20),
		MakeDo(slash),
		MakeWait(slashWait),
		MakeRepeat(2, MakeSequence(MakeDo(ring16), MakeWait(30))),
		MakeWait(20)
	);

	// ---- 体力が半分以下 ----
	//   レーザーを2連続(別々の角度から)→ 円形弾(20発)を3回 → 自機狙い7-way を4連射
	//   → 渦巻き弾を連続で8回 → 一息
	NodePtr enragedPhase = MakeSequence(
		MakeCondition([this]() { return IsEnraged(); }),
		MakeDo(slash),
		MakeWait(25),
		MakeDo(slash),
		MakeWait(slashWait),
		MakeRepeat(3, MakeSequence(MakeDo(ring20), MakeWait(20))),
		MakeRepeat(4, MakeSequence(MakeDo(aimed7Way), MakeWait(12))),
		MakeRepeat(8, MakeSequence(MakeDo(spiral), MakeWait(6))),
		MakeWait(30)
	);

	// 上にあるものほど優先。体力が半分を切ると enragedPhase が成立し、
	// 実行中だった通常時の行動を中断して切り替わる
	behaviorTree_ = MakeSelector(std::move(enragedPhase), std::move(normalPhase));
}

void Boss::Update(const Vector3 &targetPosition) {
	// 戦闘中は、見た目を通常の状態(浮遊量・大きさ・自転速度)へ戻す
	appearance_ = BossAppearance{};

	targetPosition_ = targetPosition;

	// 撃破後は、残っている攻撃も消して何もしない
	if (IsDead()) {
		lasers_.clear();
		bullets_.clear();
		return;
	}

	// 各パーツをプレイヤーの方へ向ける(位置は動かない)
	UpdateParts();

	// 攻撃(戦闘開始から少し待ってから)
	if (startDelay_ > 0) {
		--startDelay_;
	} else {
		// コアが残っている間は、各コアがそれぞれ自分のパターンで攻撃する
		UpdateCoreAttacks();

		// 本体は、コアがすべて壊れてから(少し間を置いて)攻撃を始める
		if (AreCoresDestroyed()) {
			if (bodyAttackDelay_ > 0) {
				--bodyAttackDelay_;
			} else {
				const BT::Status status = behaviorTree_->Tick();

				// 木が最後まで終わったら、最初からやり直す
				if (status != BT::Status::kRunning) {
					behaviorTree_->Reset();
				}
			}
		}
	}

	// レーザーの更新と、消えたレーザーの削除
	UpdateLasers();

	// 弾の更新と、ステージの外へ出た弾・消えた弾の削除
	const float limit = arenaRadius_ + 10.0f;
	for (auto &bullet : bullets_) {
		bullet->Update();

		const float dx = bullet->GetPosition().x - arenaCenter_.x;
		const float dz = bullet->GetPosition().z - arenaCenter_.z;
		if (dx * dx + dz * dz > limit * limit) {
			bullet->OnHit();
		}
	}
	bullets_.remove_if([](const std::unique_ptr<BossBullet> &bullet) {
		return bullet->IsDead();
	});
}


void Boss::UpdatePresentation(
	const Vector3 &targetPosition,
	const BossAppearance &appearance
) {
	// チュートリアル・登場演出中は攻撃を進めず、見た目だけ更新する
	targetPosition_ = targetPosition;
	appearance_ = appearance;
	UpdateParts();

	// チュートリアルで撃ったレーザーは、ここで動かす
	UpdateLasers();
}

const Laser *Boss::FireDemoLaser() {
	FireSlash();
	return lasers_.back().get();
}

void Boss::ClearAttacks() {
	lasers_.clear();
	bullets_.clear();
}

void Boss::UpdateLasers() {
	for (auto &laser : lasers_) {
		laser->Update();
	}
	lasers_.remove_if([](const std::unique_ptr<Laser> &laser) {
		return laser->IsDead();
	});
}

void Boss::UpdateParts() {
	// コアが残っている間、本体はダメージを受けない
	body_.SetInvulnerable(!AreCoresDestroyed());

	// 位置は固定のまま、プレイヤーの方を向く
	body_.FaceToward(targetPosition_);
	for (Core &core : cores_) {
		core.part.FaceToward(targetPosition_);
	}

	// 見た目の状態(浮かせる高さ・大きさ・自転)を反映する
	body_.SetHoverHeight(appearance_.bodyHover);
	body_.SetVisualScale(appearance_.bodyScale);
	body_.SetSpin(appearance_.bodySpin);
	for (int i = 0; i < kCoreCount; ++i) {
		cores_[i].part.SetHoverHeight(appearance_.coreHover[i]);
		cores_[i].part.SetVisualScale(appearance_.coreScale[i]);
	}

	body_.Update();
	for (Core &core : cores_) {
		core.part.Update();
	}

	// 輪は、浮かせた本体の中心(立方体の位置)を囲んで回る(高さは本体の見た目と同じ)
	rings_.Update(
		{ position_.x, position_.y + appearance_.bodyHover, position_.z },
		kBodyScale,
		appearance_.ringScale,
		appearance_.ringSpeed);
}

int Boss::GetAliveCoreCount() const {
	int count = 0;
	for (const Core &core : cores_) {
		if (!core.part.IsDead()) {
			++count;
		}
	}
	return count;
}

std::vector<BossPart *> Boss::GetTargets() {
	std::vector<BossPart *> targets;

	if (!body_.IsDead()) {
		targets.push_back(&body_);
	}
	for (Core &core : cores_) {
		if (!core.part.IsDead()) {
			targets.push_back(&core.part);
		}
	}

	return targets;
}

std::vector<BossPart *> Boss::GetLockOnTargets() {
	std::vector<BossPart *> targets;

	// 本体は、コアがすべて壊れてダメージが通るようになってから狙える。
	// (無敵かどうかの印ではなく、コアの数で直接判断する。
	//  最後のコアを壊した直後のフレームでも、ロックが外れないようにするため)
	if (!body_.IsDead() && AreCoresDestroyed()) {
		targets.push_back(&body_);
	}
	for (Core &core : cores_) {
		if (!core.part.IsDead()) {
			targets.push_back(&core.part);
		}
	}

	return targets;
}

void Boss::UpdateCoreAttacks() {
	// 生き残りのコアが1つになったら、連射の休みを短くして、攻撃を速める
	const float restScale = (GetAliveCoreCount() == 1) ? kLastCoreRestScale : 1.0f;

	for (Core &core : cores_) {
		if (core.part.IsDead()) {
			continue;
		}

		// 次に撃つまで待つ
		if (core.attackTimer > 0) {
			--core.attackTimer;
			continue;
		}

		// コアの位置から、それぞれのパターンで撃つ
		const Vector3 &origin = core.part.GetPosition();
		switch (core.spec.attack) {
		case BossCoreAttack::kAimedFan:
			FireAimedFan(origin, core.spec.count, core.spec.spreadDeg, core.spec.speed);
			break;
		case BossCoreAttack::kRing:
			FireRing(origin, core.spec.count, core.spec.speed, core.ringOffsetDeg_);
			break;
		}

		if (core.shotsLeft > 1) {
			// 連射の途中は、短い間隔で次を撃つ
			--core.shotsLeft;
			core.attackTimer = core.spec.burstGap;
		} else {
			// 連射が終わったら、少し休んでから、次の連射を始める
			core.shotsLeft = core.spec.burst;
			core.attackTimer = (std::max)(1, static_cast<int>(static_cast<float>(core.spec.interval) * restScale));
		}
	}
}

void Boss::Draw(const Camera &camera) {
	for (const auto &laser : lasers_) {
		laser->Draw(camera);
	}
	for (const auto &bullet : bullets_) {
		bullet->Draw(camera);
	}

	// 撃破後は何も描画しない(撃破済みのパーツは Draw の中で飛ばされる)
	if (IsDead()) {
		return;
	}

	for (Core &core : cores_) {
		core.part.Draw(camera);
	}
	body_.Draw(camera);
	rings_.Draw(camera);
}

float Boss::NextSlashAngleDeg() {
	std::uniform_real_distribution<float> dist(0.0f, 360.0f);

	// 直線としての向き(180度で同じ線になる)が前回と近すぎたら、引き直す
	float angle = dist(rng_);
	for (int i = 0; i < 16; ++i) {
		float diff = std::fmod(std::fabs(angle - lastSlashAngleDeg_), 180.0f);
		diff = (std::min)(diff, 180.0f - diff);
		if (diff >= kSlashMinAngleDiffDeg) {
			break;
		}
		angle = dist(rng_);
	}

	lastSlashAngleDeg_ = angle;
	return angle;
}

void Boss::FireSlash() {
	// 撃つたびに、前回と十分に違う角度をランダムに選ぶ(角度は度。0度が +X、90度が +Z)
	const float angleDeg = NextSlashAngleDeg();
	const float rad = angleDeg * kDegToRad;
	const float dirX = std::cos(rad);
	const float dirZ = std::sin(rad);

	// 自機の位置を通る直線が、「ステージの外側の円」と交わる2点を求める
	//   始点 = 自機から後ろ向きの交点(ステージの外)
	//   終点 = 自機から前向きの交点(ステージの外)
	// 自機はステージの中にいるので、直線は必ず円と2点で交わる
	const float outerRadius = arenaRadius_ + kSlashMargin;
	const float relX = targetPosition_.x - arenaCenter_.x;
	const float relZ = targetPosition_.z - arenaCenter_.z;
	const float b = relX * dirX + relZ * dirZ;
	const float c = relX * relX + relZ * relZ - outerRadius * outerRadius;
	const float half = std::sqrt((std::max)(b * b - c, 0.0f));

	const float beginDistance = -b - half;       // 自機から始点までの距離(後ろ向きなので負)
	const float totalLength = half * 2.0f;       // 始点から終点までの距離
	const Vector3 begin = {
		targetPosition_.x + dirX * beginDistance,
		0.0f,
		targetPosition_.z + dirZ * beginDistance
	};

	// 始点から終点までの距離を、伸びるフレーム数で割った「1フレームあたりの伸び」
	const float span = totalLength / static_cast<float>(kSlashExtendFrames);

	LaserParams params;
	params.position = begin;
	params.initialLength = 0.0f;
	params.width = kSlashWidth;
	params.delay = kSlashWarningFrames;
	params.lifeFrames = kSlashExtendFrames + kSlashStayFrames;
	params.warningLength = totalLength;

	std::vector<LaserKeyframe> keyframes;

	// 実体化してすぐ、角度 angleDeg の向きに毎フレーム span ずつ伸ばす
	LaserKeyframe extend;
	extend.frame = 0;
	extend.angleDeg = angleDeg;
	extend.lengthVelocity = span;
	keyframes.push_back(extend);

	// 伸びきったら、長さの変化を止める(角度は引き継ぐ)
	LaserKeyframe stop;
	stop.frame = kSlashExtendFrames;
	stop.angleDeg = std::nullopt;
	keyframes.push_back(stop);

	auto laser = std::make_unique<Laser>();
	laser->Initialize(laserModel_, params, std::move(keyframes));
	lasers_.push_back(std::move(laser));
}

void Boss::FireAimedFan(const Vector3 &origin, int wayCount, float spreadDeg, float speed) {
	const Vector3 &position = origin;

	// プレイヤーへの角度(0度が +X、90度が +Z)
	const float aimAngle = std::atan2(
		targetPosition_.z - position.z,
		targetPosition_.x - position.x
	);

	// 狙いを中心に、左右へ spreadDeg ずつ広げて並べる
	for (int i = 0; i < wayCount; ++i) {
		const float offset =
			(static_cast<float>(i) - static_cast<float>(wayCount - 1) * 0.5f) * spreadDeg * kDegToRad;
		const float angle = aimAngle + offset;

		auto bullet = std::make_unique<BossBullet>();
		bullet->Initialize(
			bulletModel_,
			position,
			{ std::cos(angle) * speed, 0.0f, std::sin(angle) * speed }
		);
		bullets_.push_back(std::move(bullet));
	}
}

void Boss::FireRadial(const Vector3 &origin, int count, float speed, float offsetDeg) {
	for (int i = 0; i < count; ++i) {
		const float angle =
			(offsetDeg + 360.0f * static_cast<float>(i) / static_cast<float>(count)) * kDegToRad;

		auto bullet = std::make_unique<BossBullet>();
		bullet->Initialize(
			bulletModel_,
			origin,
			{ std::cos(angle) * speed, 0.0f, std::sin(angle) * speed }
		);
		bullets_.push_back(std::move(bullet));
	}
}

void Boss::FireRing(const Vector3 &origin, int count, float speed, float &offsetDeg) {
	FireRadial(origin, count, speed, offsetDeg);

	// 次に撃つときは、弾と弾の間の半分だけ回して、隙間の位置を変える
	offsetDeg += 180.0f / static_cast<float>(count);
}

void Boss::FireSpiral(const Vector3 &origin, int arms, float speed, float stepDeg, float &offsetDeg) {
	FireRadial(origin, arms, speed, offsetDeg);

	// 撃つたびに stepDeg ずつ回す
	offsetDeg += stepDeg;
}
