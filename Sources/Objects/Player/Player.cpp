#include "Player.h"
#include "Input/InputManager.h"
#include "Math/Matrix.h"
#include "Audio/SeManager.h"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace KamataEngine;

namespace {

    // プレイヤーの高さ。モデルは原点が中心(下端が約 -1.0)なので、Y=0 だと地面に埋まる。
    // 下端が地面に来るよう、持ち上げる量。沈んで見えるなら増やし、浮いて見えるなら減らす。
    constexpr float kGroundOffsetY = 1.0f;

    // XZ平面に落として長さ1にする
    bool FlattenAndNormalize(Vector3 &v) {
        v.y = 0.0f;

        const float length = std::sqrt(v.x * v.x + v.z * v.z);

        if (length < kEpsilon) {
            return false;
        }

        v.x /= length;
        v.z /= length;

        return true;
    }

}

#pragma region 基本処理

void Player::Initialize(Model *model, Model *bulletModel) {
    assert(model);
    assert(bulletModel);

    // モデル
    model_ = model;
    bulletModel_ = bulletModel;


    // ワールド変換の初期化
    worldTransform_.Initialize();
    worldTransform_.translation_ = { 0.0f, kGroundOffsetY, 0.0f };

    // 最初の Update() より前に描画されても、正しい高さで出るよう、行列もここで作っておく
    worldTransform_.matWorld_ = MakeAffineMatrix(
        worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_
    );
    worldTransform_.TransferMatrix();
}

void Player::Update() {
    // 無敵時間のカウントダウン
    if (invincibleTimer_ > 0) {
        --invincibleTimer_;
    }

    // 連射間隔のカウントダウン
    if (fireTimer_ > 0) {
        --fireTimer_;
    }

    // Commandによる入力処理
    InputManager::GetInstance().ApplyPlayerInput(*this);

    // 弾の更新
    UpdateBullets();

    worldTransform_.translation_.y = kGroundOffsetY;

    // アフィン変換行列
    worldTransform_.matWorld_ = MakeAffineMatrix(
        worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_
    );
    worldTransform_.TransferMatrix();
}

void Player::Draw(const Camera &camera) {

    // 弾
    for (const auto &bullet : bullets_) {
        bullet->Draw(camera);
    }

    // プレイヤー本体（無敵中は点滅）
    if (invincibleTimer_ > 0 && (invincibleTimer_ / 4) % 2 == 0) {
        return;
    }

    model_->Draw(worldTransform_, camera);
}

#pragma endregion

#pragma region カメラ方向設定

void Player::SetCameraDirection(const Camera &camera) {
    // 画面の右・上・前方向をワールド座標で表したもの
    const Matrix4x4 &view = camera.matView;

    Vector3 right{ view.m[0][0], view.m[1][0], view.m[2][0] };
    Vector3 up{ view.m[0][1], view.m[1][1], view.m[2][1] };
    Vector3 forward{ view.m[0][2], view.m[1][2], view.m[2][2] };

    // 右方向を正規化
    if (!FlattenAndNormalize(right)) {
        right = { 1.0f, 0.0f, 0.0f };
    }

    // 真下を向くカメラでは「上」が水平方向に残る
    // 水平に前を向くカメラでは「上」がYに潰れるので、前方向で代用する
    if (!FlattenAndNormalize(up)) {
        up = forward;

        if (!FlattenAndNormalize(up)) {
            up = { 0.0f, 0.0f, 1.0f };
        }
    }

    moveRight_ = right;
    moveUp_ = up;
}

#pragma endregion

#pragma region プレイヤー状態

void Player::OnHit() {
    // 無敵時間中・撃破後は無視する
    if (invincibleTimer_ > 0 || IsDead()) {
        return;
    }

    --hp_;
    invincibleTimer_ = kInvincibleFrames;

    SeManager::Play(Se::kPlayerDamage);
}

#pragma endregion

#pragma region 移動処理

void Player::Move(float dirX, float dirZ) {
    velocity_ = {};

    if (!inputEnabled_) {
        return;
    }

    // 入力がなければ移動しない
    const float length = std::sqrt(dirX * dirX + dirZ * dirZ);
    if (length < kEpsilon) {
        return;
    }

    // ワールド座標変換
    const float worldX = moveRight_.x * dirX + moveUp_.x * dirZ;
    const float worldZ = moveRight_.z * dirX + moveUp_.z * dirZ;

    const float worldLength = std::sqrt(worldX * worldX + worldZ * worldZ);
    if (worldLength < kEpsilon) {
        return;
    }

    // 正規化
    velocity_.x = worldX / worldLength * speed_;
    velocity_.z = worldZ / worldLength * speed_;

    // 向き固定されていなければ、移動方向へ向く
    if (!isFacingLocked_) {
        worldTransform_.rotation_.y = std::atan2(worldX, worldZ) + modelYawOffset_;

        facingDir_ = { worldX / worldLength, 0.0f, worldZ / worldLength };
    }

    // 移動
    worldTransform_.translation_.x += velocity_.x;
    worldTransform_.translation_.z += velocity_.z;

    // 矩形範囲内に収める
    worldTransform_.translation_.x =
        std::clamp(worldTransform_.translation_.x, areaLeft_, areaRight_);

    worldTransform_.translation_.z =
        std::clamp(worldTransform_.translation_.z, areaBottom_, areaTop_);

    // 円形の移動可能範囲
    if (useCircle_) {
        const float dx = worldTransform_.translation_.x - circleCenterX_;
        const float dz = worldTransform_.translation_.z - circleCenterZ_;

        const float distance = std::sqrt(dx * dx + dz * dz);

        if (distance > circleRadius_ && distance > kEpsilon) {

            const float scale = circleRadius_ / distance;

            worldTransform_.translation_.x = circleCenterX_ + dx * scale;
            worldTransform_.translation_.z = circleCenterZ_ + dz * scale;
        }
    }
}

#pragma endregion

#pragma region 弾処理

void Player::Fire() {
    if (!inputEnabled_) return;
    if (fireTimer_ > 0) return;

    fireTimer_ = fireInterval_;

    SeManager::Play(Se::kPlayerShot);

    // 初期座標
    const Vector3 position{
        worldTransform_.translation_.x + facingDir_.x * bulletSpawnOffset_,
        worldTransform_.translation_.y,
        worldTransform_.translation_.z + facingDir_.z * bulletSpawnOffset_
    };

    // 発射方向
    const Vector3 velocity{
        facingDir_.x * bulletSpeed_, 0.0f, facingDir_.z * bulletSpeed_
    };

    auto bullet = std::make_unique<PlayerBullet>();

    bullet->Initialize(bulletModel_, position, velocity, worldTransform_.rotation_.y);

    bullets_.push_back(std::move(bullet));
}

void Player::UpdateBullets() {
    // 弾の更新
    for (auto &bullet : bullets_) {
        bullet->Update();
    }

    // 寿命が尽きた弾を削除
    bullets_.remove_if([](const std::unique_ptr<PlayerBullet> &bullet) {
        return bullet->IsDead();
        });
}

#pragma endregion

#pragma region 視点固定対象

// 対象切り替え要求
void Player::RequestTargetSwitch(int direction) {
    if (!inputEnabled_) {
        return;
    }

    targetSwitchDirection_ = direction;
}

#pragma endregion