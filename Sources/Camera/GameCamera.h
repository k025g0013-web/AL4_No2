#pragma once
#include "KamataEngine.h"

class Player;

// カメラの移動可能範囲(XZ平面上の、カメラが「見ている地点」の範囲)
//   left / right  : X座標の最小 / 最大
//   bottom / top  : Z座標の最小 / 最大
struct CameraRect {
    float left = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
    float top = 0.0f;
};

// 斜め上から見下ろす全方位シューティング用カメラ
//
// カメラはプレイヤーの手前(向いている方向の後ろ)の上空に置かれ、プレイヤーの位置を見る。
// 追従・範囲制限はすべて「注視点(カメラが見ている地面上の点)」に対して行い、
// カメラ位置は注視点から一定のオフセットを足して求める。
//
// ロックオン:対象の位置を渡すと、対象がプレイヤーの真正面(画面の真上方向)に来るように、
// カメラがプレイヤーの周りを回る。対象が遠くても、プレイヤーと対象の両方が映るように、
// 焦点を対象の方へずらす。解除すると、元の向き(+Z が画面の上)へなめらかに戻る。
class GameNormalCamera {
public:
    void Initialize();
    void Update();
    void Reset();

    void SetTarget(Player *target) {
        target_ = target;
    }

    void SetMovableArea(const CameraRect &area) {
        movableArea_ = area;
    }

    // カメラの高さ(大きいほど広範囲が見える)
    void SetHeight(float height) {
        height_ = height;
    }

    // 見下ろし角(ラジアン)。90度で真下、小さいほど水平に近づく
    void SetPitch(float pitchRadian) {
        pitch_ = pitchRadian;
        camera_.rotation_.x = pitch_;
    }

    // 位置と向きを直接設定する(タイトル画面など、追従しない場面用)
    // ターゲット未設定の間は Update() で上書きされない
    void SetPose(
        const KamataEngine::Vector3 &translation,
        const KamataEngine::Vector3 &rotation
    );

    // ---- シェイク ----
    // カメラを揺らす(被弾などの演出用)。追従の計算には影響せず、見た目だけが揺れる。
    //   positionAmplitude : 位置の揺れの大きさ(ワールド距離)
    //   rotationAmplitude : 傾き・見下ろし角の揺れの大きさ(ラジアン)
    //   frames            : 揺れる長さ(フレーム)。時間とともに弱まる
    // 揺れている最中に呼ぶと、強いほうの揺れで、最初からやり直す。
    void Shake(float positionAmplitude, float rotationAmplitude, int frames);

    // ---- ロックオン ----
    // 対象の位置を渡す(ロックオン中は、毎フレーム渡し直す)
    void SetLockOnTarget(const KamataEngine::Vector3 &targetPosition) {
        isLockedOn_ = true;
        lockOnTarget_ = targetPosition;
    }

    // ロックオンを解除する
    void ClearLockOn() {
        isLockedOn_ = false;
    }

    bool IsLockedOn() const {
        return isLockedOn_;
    }

    // カメラの向き(Y軸回転)。0 のとき +Z が画面の上
    float GetYaw() const {
        return yaw_;
    }

    float GetHeight() const {
        return height_;
    }

    float GetPitch() const {
        return pitch_;
    }

    KamataEngine::Vector3 GetTranslation() const {
        return camera_.translation_;
    }

    const KamataEngine::Camera &GetCamera() const {
        return camera_;
    }

private:
    // プレイヤー位置と速度から、目標とする注視点を計算
    KamataEngine::Vector3 CalcTargetFocus() const;

    // 注視点から、カメラの向きの後ろ側へどれだけ離すか(水平距離)
    float CalcBackDistance() const;

    // 向き(ヨー)を更新する。instant が true ならなめらかにせず即座に合わせる
    void UpdateYaw(bool instant);

    // 注視点からカメラ位置を求めて反映する
    void ApplyFocus();

    // 現在のシェイクによる、カメラ位置・向きのずれを求める
    void CalcShake(KamataEngine::Vector3 &position, KamataEngine::Vector3 &rotation) const;

private:
    KamataEngine::Camera camera_{};
    Player *target_ = nullptr;

    // 見下ろし角(30度)。90度で真下、小さいほど水平に近づく
    float pitch_ = 30.0f * 3.14159265f / 180.0f;

    // カメラの高さ(Y座標)。見下ろし角を下げたときは、高さも下げて自機に近づける
    // (30度で高さ40だと、カメラ1が自機の約69も後ろに下がり、自機が小さくなる)
    float height_ = 18.0f;

    // カメラの向き(Y軸回転)と、向きを変える速さ(1フレームあたりの補間率)
    float yaw_ = 0.0f;
    float yawRate_ = 0.08f;

    // 1フレームあたりの最大回転量(ラジアン。約3.4度)。
    // 対象が大きく離れていても、カメラが急に振られないようにする
    static constexpr float kMaxYawStep = 0.06f;

    // ロックオン
    bool isLockedOn_ = false;
    KamataEngine::Vector3 lockOnTarget_{};

    // ロックオンの度合い(0〜1)。入/切のときに、焦点や余裕が急に飛ばないよう、なめらかに変える
    float lockOnBlend_ = 0.0f;
    static constexpr float kLockOnBlendRate = 0.1f;

    // ロック中、焦点をプレイヤーから対象の方へずらす割合と、その最大距離
    static constexpr float kLockOnFocusBias = 0.35f;
    static constexpr float kLockOnMaxShift = 10.0f;

    // シェイク
    float shakePositionAmplitude_ = 0.0f;
    float shakeRotationAmplitude_ = 0.0f;
    int shakeDuration_ = 0;
    int shakeTimer_ = 0; // 残りフレーム

    // 注視点(地面上の点、Yは0)
    KamataEngine::Vector3 focus_{};

    // 追従設定
    float interpolationRate_ = 0.1f;
    // 移動方向へ少し先を映す(0で無効)
    float velocityBias_ = 8.0f;

    // 注視点の移動範囲(XZ)
    CameraRect movableArea_{ -100.0f, 100.0f, -100.0f, 100.0f };

    // プレイヤーを画面内に収める余裕(プレイヤーからの注視点のずれの最大値)
    CameraRect margin_{ -5.0f, 5.0f, -5.0f, 5.0f };
};
