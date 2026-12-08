#pragma once
#include "KamataEngine.h"

#include "Objects/Boss/BossAppearance.h"

class BossIntroduction {
public:
	struct CameraPose {
		KamataEngine::Vector3 position{ 0.0f, 0.0f, 0.0f };
		KamataEngine::Vector3 rotation{ 0.0f, 0.0f, 0.0f }; // X = 見下ろし角、Y = 向き
	};

	// その瞬間の状態。初期値は「演出が終わった状態」(戦闘開始時と同じ)
	struct State {
		CameraPose camera;
		BossAppearance boss;
		float targetScale = 0.0f; // チュートリアルの的の大きさの倍率(1 → 0 で消える)
		float letterbox = 0.0f;   // 画面の上下の黒帯の出具合(0〜1)
		float warningFlash = 0.0f; // 画面を赤くする強さ(0〜1)
		float nameAlpha = 0.0f;    // ボスの名前の濃さ(0〜1)
		float nameSlide = 1.0f;    // ボスの名前が滑り込む進み具合(0 → 1)
		float skipHint = 0.0f;     // 「ENTER でスキップ」の濃さ(0〜1)
		bool roarStarted = false;  // 咆哮が始まったフレームだけ true(SE を鳴らす合図)
		bool bodyLanded = false;   // ボスの身体が着地したフレームだけ true(衝撃音の合図)
		bool handLanded = false;   // ボスの手(左右どちらか)が着地したフレームだけ true(衝撃音の合図)
	};

	// 演出の長さ(秒)
	static constexpr float kDuration = 7.8f;

	// 演出を始める
	//   bossPosition : ボス本体の位置(固定)
	//   start        : 演出の開始時のカメラ(いまの自機追従カメラ)
	//   end          : 演出の終了時のカメラ(戦闘開始時の自機追従カメラ。ここへつながる)
	void Begin(
		const KamataEngine::Vector3 &bossPosition,
		const CameraPose &start,
		const CameraPose &end);

	// 1フレーム(1/60秒)進める
	void Update();

	bool IsFinished() const {
		return time_ >= kDuration;
	}

	float GetTime() const {
		return time_;
	}

	const State &GetState() const {
		return state_;
	}

	// time_ に対応する状態を計算する(Begin の後なら、いつでも呼べる)
	State Evaluate(float time) const;

private:
	float time_ = 0.0f;
	KamataEngine::Vector3 bossPosition_{ 0.0f, 0.0f, 0.0f };

	// カメラのキーフレーム
	CameraPose start_;    // 開始時
	CameraPose overview_; // ステージ全体の俯瞰
	CameraPose closeUp_;  // ボスの正面へ寄ったところ
	CameraPose end_;      // 終了時

	State state_;
};