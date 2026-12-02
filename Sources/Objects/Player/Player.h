#pragma once
#include "KamataEngine.h"
#include "PlayerBullet.h"

#include <list>
#include <memory>

class Player {
public:
	Player() = default;
	~Player() = default;

	void Initialize(KamataEngine::Model *model);   // 初期化
	void Update();                                 // 更新
	void Draw(const KamataEngine::Camera &camera); // 描画

	// 入力の受付を切り替える(デバッグカメラ操作中は false にする)
	void SetInputEnabled(bool enabled) {
		inputEnabled_ = enabled;
	}

	// 被弾する(無敵時間中は無視する)
	void OnHit();

	// 体力が尽きたか
	bool IsDead() const {
		return hp_ <= 0;
	}

	int GetHP() const {
		return hp_;
	}

	// 位置・当たり判定の半径(被弾判定で使用)
	const KamataEngine::Vector3 &GetPosition() const {
		return worldTransform_.translation_;
	}

	float GetHitRadius() const {
		return kHitRadius;
	}

	// 弾のリスト(当たり判定で使用)
	std::list<std::unique_ptr<PlayerBullet>> &GetBullets() {
		return bullets_;
	}

	// ワールド変換(カメラの追従などで使用)
	const KamataEngine::WorldTransform &GetWorldTransform() const {
		return worldTransform_;
	}

	// 1フレームあたりの移動量(カメラの先読みなどで使用)
	const KamataEngine::Vector3 &GetVelocity() const {
		return velocity_;
	}

	// カメラの向きに合わせて、上下左右キーの移動方向を決める
	// (ビュー行列から「画面の右・上」をXZ平面に落として取り出す)
	// Update() の前に毎フレーム呼ぶ
	void SetCameraDirection(const KamataEngine::Camera &camera);

	// ロックオン中の対象の位置を渡す(ロック中は、毎フレーム渡し直す)
	// ロック中は、入力や Shift にかかわらず常に対象の方を向き、弾も対象へ飛ぶ。
	// 移動は通常どおりできる(対象の周りを回りながら撃てる)
	void SetLockOnTarget(const KamataEngine::Vector3 &targetPosition) {
		isLockedOn_ = true;
		lockOnTarget_ = targetPosition;
	}

	// ロックオンを解除する
	void ClearLockOnTarget() {
		isLockedOn_ = false;
	}

	// 円形の移動可能範囲を設定する(矩形の範囲に加えて、この円の内側にも収める)
	void SetMovableCircle(float centerX, float centerZ, float radius) {
		useCircle_ = true;
		circleCenterX_ = centerX;
		circleCenterZ_ = centerZ;
		circleRadius_ = radius;
	}

	void SetMovableArea(float left, float right, float bottom, float top) {
		areaLeft_ = left;
		areaRight_ = right;
		areaBottom_ = bottom;
		areaTop_ = top;
	}

private:
	// 入力から移動量を計算して座標へ反映する
	void Move();

	// スペースキーで弾を発射する(押しっぱなしで連射)
	void Fire();

	// ロックオン中は、対象の方へ向きと発射方向を合わせる
	void FaceLockOnTarget();

	// 弾の更新と、寿命が尽きた弾の削除
	void UpdateBullets();

private:
	// ワールド変換データ
	KamataEngine::WorldTransform worldTransform_{};

	// モデル
	KamataEngine::Model *model_ = nullptr;

	// 1フレームあたりの移動量
	KamataEngine::Vector3 velocity_{ 0.0f, 0.0f, 0.0f };

	// 画面の右方向・上方向(XZ平面、長さ1)
	KamataEngine::Vector3 moveRight_{ 1.0f, 0.0f, 0.0f };
	KamataEngine::Vector3 moveUp_{ 0.0f, 0.0f, 1.0f };

	// 弾
	std::list<std::unique_ptr<PlayerBullet>> bullets_;

	// 現在向いている方向(XZ平面、長さ1)。弾はこの方向へ飛ぶ
	KamataEngine::Vector3 facingDir_{ 0.0f, 0.0f, 1.0f };

	// 弾の設定
	float bulletSpeed_ = 0.8f;        // 弾の速さ(1フレームあたり)
	float bulletSpawnOffset_ = 1.0f;  // プレイヤーの前方どれだけ離して出すか
	int fireInterval_ = 8;            // 連射間隔(フレーム)
	int fireTimer_ = 0;               // 次に撃てるまでの残りフレーム

	// モデルの正面方向の補正(ラジアン)
	// Y軸回転 0 で +Z を向くモデルなら 0。-Z を向くモデルなら π にする
	float modelYawOffset_ = 0.0f;

	// 移動速度(1フレームあたり)
	float speed_ = 0.3f;

	// 移動可能範囲(XZ平面)
	float areaLeft_ = -100.0f;
	float areaRight_ = 100.0f;
	float areaBottom_ = -100.0f;
	float areaTop_ = 100.0f;

	// 体力と無敵時間
	static constexpr int kMaxHP = 3;
	static constexpr int kInvincibleFrames = 120; // 被弾後の無敵フレーム数
	static constexpr float kHitRadius = 0.5f;     // 被弾判定の半径
	int hp_ = kMaxHP;
	int invincibleTimer_ = 0;

	// 円形の移動可能範囲(XZ平面)
	bool useCircle_ = false;
	float circleCenterX_ = 0.0f;
	float circleCenterZ_ = 0.0f;
	float circleRadius_ = 0.0f;

	// ロックオン
	bool isLockedOn_ = false;
	KamataEngine::Vector3 lockOnTarget_{ 0.0f, 0.0f, 0.0f };

	// 入力を受け付けるか
	bool inputEnabled_ = true;
};