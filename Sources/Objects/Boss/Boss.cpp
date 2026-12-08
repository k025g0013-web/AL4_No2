#include "Boss.h"
#include "Math/Matrix.h"
#include "Audio/SeManager.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <numbers>
#include <utility>

using namespace KamataEngine;

namespace {
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kDegToRad = kPi / 180.0f;
}

void Boss::Initialize(
    Model *bodyModel,
    Model *coreModel,
    Model *leftHandModel,
    Model *rightHandModel,
    Model *laserModel,
    Model *bulletModel,
    const Vector3 &arenaCenter,
    float arenaRadius) {
    assert(bodyModel);
    assert(coreModel);
    assert(leftHandModel);
    assert(rightHandModel);
    assert(laserModel);
    assert(bulletModel);
    assert(arenaRadius > 0.0f);

    bodyModel_ = bodyModel;
    coreModel_ = coreModel;
    leftHandModel_ = leftHandModel;
    rightHandModel_ = rightHandModel;
    laserModel_ = laserModel;
    bulletModel_ = bulletModel;
    arenaCenter_ = arenaCenter;
    arenaRadius_ = arenaRadius;

    // 塔はアリーナの円の内側、+Z 側の縁寄りに置く。
    // コア(根元から -Z 側 kCoreOffsetZ)が、円周から kCoreRingInset だけ内側に来る。
    bossBase_ = {
        arenaCenter_.x,
        arenaCenter_.y + 5.0f,
        arenaCenter_.z + arenaRadius_ - kCoreRingInset - kCoreOffsetZ - 7.0f };

    lasers_.clear();
    bullets_.clear();
    appearance_ = BossAppearance{};
    targetPosition_ = arenaCenter_;
    phase_ = Phase::kHands;
    hasEnteredSecondHandPhase_ = false;
    isPresentation_ = false;
    startDelay_ = kStartDelayFrames;
    coreAttackDelay_ = kCoreAttackDelayFrames;
    leftHandAttackTimer_ = 20;
    rightHandAttackTimer_ = 70;
    bobTimer_ = 0.0f;
    bobWeight_ = 0.0f;
    hitShakeTimer_ = 0;
    lastSlashAngleDeg_ = 0.0f;
    ringOffsetDeg_ = 0.0f;
    spiralOffsetDeg_ = 0.0f;

    const Vector3 shift = BodyOriginShift();
    const Vector3 bodyOrigin = { bossBase_.x + shift.x, bossBase_.y, bossBase_.z + shift.z };
    body_.Initialize(bodyModel_, bodyOrigin, { kBodyScale, kBodyScale, kBodyScale });
    body_.SetPose(bodyOrigin, { 0.0f, kBodyYaw, 0.0f });

    core_.Initialize(coreModel_, kCoreScale, kCoreRadius, kCoreMaxHP);
    core_.SetLocalOffset(ToBodyLocal({ kCoreOffsetX, kCoreOffsetY, kCoreOffsetZ }));
    core_.SetInvulnerable(true);
    core_.SetVisualScale(0.0f);
    lastCoreHP_ = core_.GetHP();

    InitializeHands();
    BuildBehaviorTree();
    UpdateParts();
}

void Boss::InitializeHands() {
    leftHand_.Initialize(leftHandModel_, kHandScale, kHandRadius, kHandMaxHP);
    leftHand_.SetLocalOffset(ToBodyLocal({ -kHandOffsetX, kHandOffsetY, kHandOffsetZ }));
    leftHand_.SetInvulnerable(false);

    rightHand_.Initialize(rightHandModel_, kHandScale, kHandRadius, kHandMaxHP);
    rightHand_.SetLocalOffset(ToBodyLocal({ kHandOffsetX, kHandOffsetY, kHandOffsetZ }));
    rightHand_.SetInvulnerable(false);

    ConfigureHandFollow();

    leftHandAttackTimer_ = 20;
    rightHandAttackTimer_ = 70;
}

void Boss::ConfigureHandFollow() {
    BossHand::FollowSetting setting;
    setting.distance = kHandFollowDistance;
    setting.sideAngle = kHandFollowSideAngle;
    setting.maxSpeed = kHandFollowSpeed;
    setting.slowRadius = kHandFollowSlowRadius;
    setting.areaCenter = arenaCenter_;
    setting.areaRadius = arenaRadius_;

    setting.side = -1.0f; // 左手:プレイヤーから見て左(-X側)
    leftHand_.SetFollowSetting(setting);

    setting.side = 1.0f;  // 右手:プレイヤーから見て右(+X側)
    rightHand_.SetFollowSetting(setting);
}

void Boss::BuildBehaviorTree() {
    using namespace BT;

    // 露出したコアの攻撃。従来の本体攻撃パターンを維持する。
    auto aimed5Way = [this]() { FireAimedFan(core_.GetPosition(), 5, 12.0f, 0.60f); };
    auto aimed7Way = [this]() { FireAimedFan(core_.GetPosition(), 7, 10.0f, 0.60f); };
    auto ring16 = [this]() { FireRing(core_.GetPosition(), 16, 0.45f, ringOffsetDeg_); };
    auto ring20 = [this]() { FireRing(core_.GetPosition(), 20, 0.45f, ringOffsetDeg_); };
    auto spiral = [this]() { FireSpiral(core_.GetPosition(), 3, 0.42f, 13.0f, spiralOffsetDeg_); };
    auto slash = [this]() { FireSlash(); };

    const int slashWait = kSlashWarningFrames + 20;

    NodePtr normalPhase = MakeSequence(
        MakeRepeat(3, MakeSequence(MakeDo(aimed5Way), MakeWait(20))),
        MakeWait(20),
        MakeDo(slash),
        MakeWait(slashWait),
        MakeRepeat(2, MakeSequence(MakeDo(ring16), MakeWait(30))),
        MakeWait(20));

    NodePtr enragedPhase = MakeSequence(
        MakeCondition([this]() { return IsEnraged(); }),
        MakeDo(slash),
        MakeWait(25),
        MakeDo(slash),
        MakeWait(slashWait),
        MakeRepeat(3, MakeSequence(MakeDo(ring20), MakeWait(20))),
        MakeRepeat(4, MakeSequence(MakeDo(aimed7Way), MakeWait(12))),
        MakeRepeat(8, MakeSequence(MakeDo(spiral), MakeWait(6))),
        MakeWait(30));

    behaviorTree_ = MakeSelector(std::move(enragedPhase), std::move(normalPhase));
}

void Boss::Update(const Vector3 &targetPosition) {
    isPresentation_ = false;
    appearance_ = BossAppearance{};
    targetPosition_ = targetPosition;

    if (IsDead()) {
        phase_ = Phase::kDead;
        ClearAttacks();
        return;
    }

    UpdatePhase();

    // 手がコアを守っている間だけ、プレイヤーを追いかける(コア露出中は定位置へ戻る)
    const bool handsFollow = (phase_ == Phase::kHands || phase_ == Phase::kSecondHands);
    leftHand_.SetFollowPlayer(handsFollow);
    rightHand_.SetFollowPlayer(handsFollow);

    UpdateBob();
    UpdateHitShake();
    UpdateParts();

    if (startDelay_ > 0) {
        --startDelay_;
    } else if (phase_ == Phase::kHands || phase_ == Phase::kSecondHands) {
        UpdateHandAttacks();
    } else if (phase_ == Phase::kCore) {
        if (coreAttackDelay_ > 0) {
            --coreAttackDelay_;
        } else if (behaviorTree_) {
            const BT::Status status = behaviorTree_->Tick();
            if (status != BT::Status::kRunning) {
                behaviorTree_->Reset();
            }
        }
    }

    UpdateLasers();
    UpdateBullets();
}

void Boss::UpdateBob() {
    // コア露出中以外は揺らす。切り替わりで急に飛ばないよう、強さを少しずつ変える。
    const float targetWeight = (phase_ == Phase::kCore) ? 0.0f : 1.0f;
    if (bobWeight_ < targetWeight) {
        bobWeight_ = (std::min)(bobWeight_ + kBobBlendPerFrame, targetWeight);
    } else if (bobWeight_ > targetWeight) {
        bobWeight_ = (std::max)(bobWeight_ - kBobBlendPerFrame, targetWeight);
    }

    // 揺れが完全に止まっている間は、Sin波も止めておく(戻ってきたとき、基準から始まる)
    if (bobWeight_ <= 0.0f) {
        bobTimer_ = 0.0f;
        return;
    }

    bobTimer_ += 2.0f * kPi / (kBobPeriodSeconds * 60.0f);
    if (bobTimer_ > 2.0f * kPi) {
        bobTimer_ -= 2.0f * kPi;
    }

    // 身体は動かすと、身体に付いている手も一緒に動く。手には、位相をずらした揺れをさらに足す。
    const float bodyBob = std::sin(bobTimer_) * kBodyBobAmplitude * bobWeight_;
    appearance_.bodyOffset.y += bodyBob;
    appearance_.leftHandOffset.y += std::sin(bobTimer_ + kLeftHandBobPhase) * kHandBobAmplitude * bobWeight_;
    appearance_.rightHandOffset.y += std::sin(bobTimer_ + kRightHandBobPhase) * kHandBobAmplitude * bobWeight_;
}

void Boss::UpdateHitShake() {
    // コアのHPが減ったら被弾。震えを最初から始める(当たり続けている間は、震えが続く)
    const int coreHP = core_.GetHP();
    if (coreHP < lastCoreHP_) {
        hitShakeTimer_ = kHitShakeFrames;
    }
    lastCoreHP_ = coreHP;

    if (hitShakeTimer_ <= 0) {
        return;
    }

    // 時間とともに弱まる。残りフレームを位相に使うので、フレームごとに向きが細かく変わる
    const float strength = static_cast<float>(hitShakeTimer_) / static_cast<float>(kHitShakeFrames);
    const float t = static_cast<float>(hitShakeTimer_);
    appearance_.bodyOffset.x += std::sin(t * kHitShakeSpeedX) * kHitShakeAmplitude * strength;
    appearance_.bodyOffset.z += std::sin(t * kHitShakeSpeedZ + 1.0f) * kHitShakeAmplitude * strength;

    --hitShakeTimer_;
}

void Boss::UpdatePhase() {
    if (phase_ == Phase::kHands && AreHandsDestroyed()) {
        phase_ = Phase::kCore;
        coreAttackDelay_ = kCoreAttackDelayFrames;
    } else if (phase_ == Phase::kCore && !hasEnteredSecondHandPhase_ && core_.GetHP() <= kSecondHandHPThreshold) {
        BeginSecondHandPhase();
    } else if (phase_ == Phase::kSecondHands && AreHandsDestroyed()) {
        phase_ = Phase::kCore;
        coreAttackDelay_ = kCoreAttackDelayFrames;
        if (behaviorTree_) {
            behaviorTree_->Reset();
        }
    }
}

void Boss::BeginSecondHandPhase() {
    phase_ = Phase::kSecondHands;
    hasEnteredSecondHandPhase_ = true;
    InitializeHands();
    if (behaviorTree_) {
        behaviorTree_->Reset();
    }
}

void Boss::UpdateParts() {
    // 各パーツの追加回転
    core_.SetRotationOffset({
    appearance_.coreRotation.x,
    kCoreYaw + appearance_.coreRotation.y,
    appearance_.coreRotation.z });

    leftHand_.SetRotationOffset({
    appearance_.leftHandRotation.x,
    kLeftHandYaw + appearance_.leftHandRotation.y,
    appearance_.leftHandRotation.z });

    rightHand_.SetRotationOffset({
        appearance_.rightHandRotation.x,
        kRightHandYaw + appearance_.rightHandRotation.y,
        appearance_.rightHandRotation.z });

    // 演出値は基準位置・配置に加算する。
    // 身体モデルは根元の中心が原点からずれているうえ、Y軸に回して使うので、
    // 身体の原点を BodyOriginShift() だけ補正して、塔の根元の中心を基準位置に合わせる。
    const Vector3 shift = BodyOriginShift();
    const Vector3 bodyPosition = {
        bossBase_.x + shift.x + appearance_.bodyOffset.x,
        bossBase_.y + appearance_.bodyOffset.y,
        bossBase_.z + shift.z + appearance_.bodyOffset.z };
    body_.SetPose(bodyPosition, {
        appearance_.bodyRotation.x,
        BodyYaw(),
        appearance_.bodyRotation.z });
    body_.SetScale({
        kBodyScale * appearance_.bodyScale.x,
        kBodyScale * appearance_.bodyScale.y,
        kBodyScale * appearance_.bodyScale.z });
    body_.Update();

    const bool handsProtecting = (phase_ == Phase::kHands || phase_ == Phase::kSecondHands);
    // 登場演出中は、戦闘フェーズに関係なく頭部兼コアを見せる。
    // 戦闘中は両手が生きている間、コアを隠す。
    const bool hideCore = handsProtecting && !isPresentation_;
    core_.SetInvulnerable(handsProtecting || isPresentation_);
    core_.SetVisualScale(hideCore ? Vector3{ 0.0f, 0.0f, 0.0f } : appearance_.coreScale);

    core_.SetLocalOffset(ToBodyLocal({
        kCoreOffsetX + appearance_.coreOffset.x,
        kCoreOffsetY + appearance_.coreOffset.y,
        kCoreOffsetZ + appearance_.coreOffset.z }));
    core_.UpdateFromBody(body_, targetPosition_);

    leftHand_.SetLocalOffset(ToBodyLocal({
        -kHandOffsetX + appearance_.leftHandOffset.x,
        kHandOffsetY + appearance_.leftHandOffset.y,
        kHandOffsetZ + appearance_.leftHandOffset.z }));
    rightHand_.SetLocalOffset(ToBodyLocal({
        kHandOffsetX + appearance_.rightHandOffset.x,
        kHandOffsetY + appearance_.rightHandOffset.y,
        kHandOffsetZ + appearance_.rightHandOffset.z }));

    // 手が破壊されていても UpdateFromBody は安全に呼べる。描画と対象取得は IsDead で除外する。
    leftHand_.SetVisualScale(appearance_.leftHandScale);
    rightHand_.SetVisualScale(appearance_.rightHandScale);
    leftHand_.UpdateFromBody(body_, targetPosition_);
    rightHand_.UpdateFromBody(body_, targetPosition_);
}

Vector3 Boss::BodyOriginShift() const {
    // モデル上の根元の中心 (pivotX, 0, 0) × 倍率 を Y軸回転した位置が、身体の原点からのずれ。
    // 原点をその逆向きにずらすと、根元の中心が基準位置に重なる。
    const float yaw = BodyYaw();
    const float px = kBodyModelPivotX * kModelScale;
    return { -px * std::cos(yaw), 0.0f, px * std::sin(yaw) };
}

Vector3 Boss::ToBodyLocal(const Vector3 &fromBase) const {
    const float yaw = BodyYaw();
    const float c = std::cos(yaw);
    const float s = std::sin(yaw);
    const Vector3 shift = BodyOriginShift();

    // 身体の原点から見たワールド向きのずれ
    const float wx = fromBase.x - shift.x;
    const float wz = fromBase.z - shift.z;

    // Parts側の「yaw 回転」(x' = x*c + z*s, z' = -x*s + z*c)の逆回転
    return { wx * c - wz * s, fromBase.y, wx * s + wz * c };
}

void Boss::UpdateHandAttacks() {
    if (!leftHand_.IsDead()) {
        if (leftHandAttackTimer_ > 0) {
            --leftHandAttackTimer_;
        } else {
            FireAimedFan(leftHand_.GetPosition(), 3, 14.0f, 0.48f);
            leftHandAttackTimer_ = kHandAttackInterval;
        }
    }

    if (!rightHand_.IsDead()) {
        if (rightHandAttackTimer_ > 0) {
            --rightHandAttackTimer_;
        } else {
            FireAimedFan(rightHand_.GetPosition(), 3, 14.0f, 0.48f);
            rightHandAttackTimer_ = kHandAttackInterval;
        }
    }
}

void Boss::UpdateLasers() {
    for (auto &laser : lasers_) {
        laser->Update();
    }
    lasers_.remove_if([](const std::unique_ptr<Laser> &laser) {
        return laser->IsDead();
        });
}

void Boss::UpdateBullets() {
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

void Boss::UpdatePresentation(const Vector3 &targetPosition, const BossAppearance &appearance) {
    isPresentation_ = true;
    targetPosition_ = targetPosition;
    appearance_ = appearance;
    leftHand_.SetFollowPlayer(false);
    rightHand_.SetFollowPlayer(false);
    // 登場演出中は揺らさない(演出が終わって戦闘が始まったら、ゆらぎが静かに入る)
    bobTimer_ = 0.0f;
    bobWeight_ = 0.0f;
    hitShakeTimer_ = 0;
    lastCoreHP_ = core_.GetHP();
    UpdateParts();
    UpdateLasers();
}

void Boss::EndPresentation(const Vector3 &targetPosition) {
    isPresentation_ = false;
    targetPosition_ = targetPosition;
    appearance_ = BossAppearance{};
    UpdateParts();
}

const Laser *Boss::FireDemoLaser() {
    FireSlash();
    return lasers_.empty() ? nullptr : lasers_.back().get();
}

void Boss::ClearAttacks() {
    lasers_.clear();
    bullets_.clear();
}

int Boss::GetAliveHandCount() const {
    int count = 0;
    if (!leftHand_.IsDead()) {
        ++count;
    }
    if (!rightHand_.IsDead()) {
        ++count;
    }
    return count;
}

std::vector<BossPart *> Boss::GetTargets() {
    std::vector<BossPart *> targets;
    if (phase_ == Phase::kHands || phase_ == Phase::kSecondHands) {
        if (!leftHand_.IsDead()) targets.push_back(&leftHand_);
        if (!rightHand_.IsDead()) targets.push_back(&rightHand_);
    } else if (phase_ == Phase::kCore && !core_.IsDead()) {
        targets.push_back(&core_);
    }
    return targets;
}

std::vector<BossPart *> Boss::GetLockOnTargets() {
    // ロックオン対象も、実際にダメージを与えられるパーツに限定する。
    return GetTargets();
}

void Boss::Draw(const Camera &camera) {
    for (const auto &laser : lasers_) {
        laser->Draw(camera);
    }
    for (const auto &bullet : bullets_) {
        bullet->Draw(camera);
    }

    if (IsDead()) {
        return;
    }

    body_.Draw(camera);
    core_.Draw(camera);
    leftHand_.Draw(camera);
    rightHand_.Draw(camera);
}

float Boss::NextSlashAngleDeg() {
    std::uniform_real_distribution<float> dist(0.0f, 360.0f);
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
    const float angleDeg = NextSlashAngleDeg();
    const float rad = angleDeg * kDegToRad;
    const float dirX = std::cos(rad);
    const float dirZ = std::sin(rad);

    const float outerRadius = arenaRadius_ + kSlashMargin;
    const float relX = targetPosition_.x - arenaCenter_.x;
    const float relZ = targetPosition_.z - arenaCenter_.z;
    const float b = relX * dirX + relZ * dirZ;
    const float c = relX * relX + relZ * relZ - outerRadius * outerRadius;
    const float half = std::sqrt((std::max)(b * b - c, 0.0f));
    const float beginDistance = -b - half;
    const float totalLength = half * 2.0f;
    const Vector3 begin = {
        targetPosition_.x + dirX * beginDistance,
        arenaCenter_.y,
        targetPosition_.z + dirZ * beginDistance };

    LaserParams params;
    params.position = begin;
    params.initialLength = 0.0f;
    params.width = kSlashWidth;
    params.delay = kSlashWarningFrames;
    params.lifeFrames = kSlashExtendFrames + kSlashStayFrames;
    params.warningLength = totalLength;

    std::vector<LaserKeyframe> keyframes;
    LaserKeyframe extend;
    extend.frame = 0;
    extend.angleDeg = angleDeg;
    extend.lengthVelocity = totalLength / static_cast<float>(kSlashExtendFrames);
    keyframes.push_back(extend);

    LaserKeyframe stop;
    stop.frame = kSlashExtendFrames;
    stop.angleDeg = std::nullopt;
    keyframes.push_back(stop);

    auto laser = std::make_unique<Laser>();
    laser->Initialize(laserModel_, params, std::move(keyframes));
    lasers_.push_back(std::move(laser));
}

void Boss::FireAimedFan(const Vector3 &origin, int wayCount, float spreadDeg, float speed) {
    if (wayCount <= 0) return;
    SeManager::Play(Se::kBossShot);
    // 発射位置は、origin(手・コアの中心)の XZ に、プレイヤーと同じ高さ(Y)を合わせる。
    // 弾は常にプレイヤーの高さを水平に飛ぶ(空中を降りてくる弾がなく、当たり判定の見た目とそろう)
    const Vector3 spawn = { origin.x, targetPosition_.y, origin.z };
    const float aimAngle = std::atan2(targetPosition_.z - origin.z, targetPosition_.x - origin.x);
    for (int i = 0; i < wayCount; ++i) {
        const float offset = (static_cast<float>(i) - static_cast<float>(wayCount - 1) * 0.5f) * spreadDeg * kDegToRad;
        const float angle = aimAngle + offset;
        auto bullet = std::make_unique<BossBullet>();
        bullet->Initialize(bulletModel_, spawn, { std::cos(angle) * speed, 0.0f, std::sin(angle) * speed });
        bullets_.push_back(std::move(bullet));
    }
}

void Boss::FireRadial(const Vector3 &origin, int count, float speed, float offsetDeg) {
    if (count <= 0) return;
    SeManager::Play(Se::kBossShot);
    // 発射位置の高さは、プレイヤーと同じ(FireAimedFan と同じ)
    const Vector3 spawn = { origin.x, targetPosition_.y, origin.z };
    for (int i = 0; i < count; ++i) {
        const float angle = (offsetDeg + 360.0f * static_cast<float>(i) / static_cast<float>(count)) * kDegToRad;
        auto bullet = std::make_unique<BossBullet>();
        bullet->Initialize(bulletModel_, spawn, { std::cos(angle) * speed, 0.0f, std::sin(angle) * speed });
        bullets_.push_back(std::move(bullet));
    }
}

void Boss::FireRing(const Vector3 &origin, int count, float speed, float &offsetDeg) {
    FireRadial(origin, count, speed, offsetDeg);
    if (count > 0) offsetDeg += 180.0f / static_cast<float>(count);
}

void Boss::FireSpiral(const Vector3 &origin, int arms, float speed, float stepDeg, float &offsetDeg) {
    FireRadial(origin, arms, speed, offsetDeg);
    offsetDeg += stepDeg;
}