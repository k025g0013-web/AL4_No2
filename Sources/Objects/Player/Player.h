#pragma once

#include "KamataEngine.h"
#include "PlayerBullet.h"
#include "Input/InputManager.h"

#include <list>
#include <memory>

class Player {
private:
    // Command
    friend class MoveCommand;
    friend class FireCommand;
    friend class LockFacingCommand;
    friend class SwitchTargetCommand;

public:
    Player() = default;
    ~Player() = default;

    void Initialize(KamataEngine::Model *model, KamataEngine::Model *bulletModel);
    void Update();
    void Draw(const KamataEngine::Camera &camera);

    // 入力受付の切替え
    void SetInputEnabled(bool enabled) {
        inputEnabled_ = enabled;
    }

    // カメラの向きに合わせた移動方向の決定
    void SetCameraDirection(const KamataEngine::Camera &camera);

#pragma region プレイヤー情報

    // 被弾状態
    void OnHit();

    // 体力が尽きたか
    bool IsDead() const {
        return hp_ <= 0;
    }

    // 現在の体力
    int GetHP() const {
        return hp_;
    }

    // 最大の体力(体力バーの割合の計算に使う)
    int GetMaxHP() const {
        return kMaxHP;
    }

    // 位置
    const KamataEngine::Vector3 &GetPosition() const {
        return worldTransform_.translation_;
    }

    // 当たり判定の半径
    float GetHitRadius() const {
        return kHitRadius;
    }

    // ワールド変換（カメラの追従などで使用）
    const KamataEngine::WorldTransform &GetWorldTransform() const {
        return worldTransform_;
    }

    // 1フレームあたりの移動量（カメラの先読みなどで使用）
    const KamataEngine::Vector3 &GetVelocity() const {
        return velocity_;
    }

#pragma endregion

#pragma region 弾関連

    // 弾のリスト（当たり判定で使用）
    std::list<std::unique_ptr<PlayerBullet>> &GetBullets() {
        return bullets_;
    }

    // チュートリアルで発射した弾を戦闘開始前に消す
    void ClearBullets() {
        bullets_.clear();
    }

#pragma endregion

#pragma region 移動範囲設定

    // 円形の移動可能範囲を設定する
    void SetMovableCircle(float centerX, float centerZ, float radius) {
        useCircle_ = true;
        circleCenterX_ = centerX;
        circleCenterZ_ = centerZ;
        circleRadius_ = radius;
    }

    // 矩形の移動可能範囲を設定する
    void SetMovableArea(float left, float right, float bottom, float top) {
        areaLeft_ = left;
        areaRight_ = right;
        areaBottom_ = bottom;
        areaTop_ = top;
    }

#pragma endregion
    
#pragma region 視点固定対象

    // Commandからの対象切り替え要求を取得する
    int ConsumeTargetSwitchDirection() {
        const int direction = targetSwitchDirection_;
        targetSwitchDirection_ = 0;
        return direction;
    }

#pragma endregion

private:
    // 移動
    void Move(float dirX, float dirZ);

    // 弾発射
    void Fire();

    // 弾の更新・削除
    void UpdateBullets();

    // 対象切り替え要求
    void RequestTargetSwitch(int direction);

private:
    // ワールド変換データ
    KamataEngine::WorldTransform worldTransform_{};

    // モデル
    KamataEngine::Model *model_ = nullptr;
    KamataEngine::Model *bulletModel_ = nullptr;

#pragma region 移動関連

    // 移動量
    KamataEngine::Vector3 velocity_{ 0.0f, 0.0f, 0.0f };

    // 移動速度
    float speed_ = 0.3f;

    // 画面の右方向・上方向
    KamataEngine::Vector3 moveRight_{ 1.0f, 0.0f, 0.0f };
    KamataEngine::Vector3 moveUp_{ 0.0f, 0.0f, 1.0f };

#pragma endregion

#pragma region 向き関連

    // 現在向いている方向
    KamataEngine::Vector3 facingDir_{ 0.0f, 0.0f, 1.0f };

    // Shiftによる向き固定
    bool isFacingLocked_ = false;

    // モデルの正面方向の補正
    float modelYawOffset_ = 0.0f;

#pragma endregion

#pragma region 弾関連

    // 弾のリスト
    std::list<std::unique_ptr<PlayerBullet>> bullets_;

    // 弾の設定
    float bulletSpeed_ = 0.8f;        // 弾の速さ
    float bulletSpawnOffset_ = 1.0f;  // プレイヤーの前方どれだけ離して出すか
    int fireInterval_ = 8;            // 連射間隔
    int fireTimer_ = 0;               // 次に撃てるまでの残りフレーム

#pragma endregion

#pragma region 体力・無敵時間関連

    // 体力・無敵時間の設定
    static constexpr int kMaxHP = 10;
    static constexpr int kInvincibleFrames = 120;
    static constexpr float kHitRadius = 0.5f;

    // 現在の状態
    int hp_ = kMaxHP;
    int invincibleTimer_ = 0;

#pragma endregion

#pragma region 移動可能範囲関連

    // 矩形の移動可能範囲
    float areaLeft_ = -100.0f;
    float areaRight_ = 100.0f;
    float areaBottom_ = -100.0f;
    float areaTop_ = 100.0f;

    // 円形の移動可能範囲
    bool useCircle_ = false;
    float circleCenterX_ = 0.0f;
    float circleCenterZ_ = 0.0f;
    float circleRadius_ = 0.0f;

#pragma endregion

#pragma region 入力関連

    // 入力を受け付けるか
    bool inputEnabled_ = true;

    // 入力管理
    InputManager inputManager_;

#pragma endregion

#pragma region 視点固定関連

    // 対象切り替え方向
    int targetSwitchDirection_ = 0;

#pragma endregion
};