#pragma once

class GameScene;

class IGameState {
public:
	// ゲームの状態
	enum class GameStateType {
		kTutorial,
		kBossIntroduction,
		kBattle,
	};

public:
	virtual ~IGameState() = default;

	virtual void Initialize(GameScene &scene) = 0;
	virtual void Update(GameScene &scene) = 0;
	virtual void Draw(GameScene &scene) = 0;

	// 状態遷移要求の取得
	bool HasGameStateChangeRequested() const {
		return isGameStateChangeRequested_;
	}

	// 遷移要求をStateからGameSceneに伝達
	GameStateType TakeNextGameState() {
		isGameStateChangeRequested_ = false;
		return nextGameState_;
	}

protected:
	// 状態遷移を要求
	void RequestGameStateChange(GameStateType nextGameState) {
		nextGameState_ = nextGameState;
		isGameStateChangeRequested_ = true;
	}

private:
	// 遷移先
	GameStateType nextGameState_ = GameStateType::kTutorial;

	// シーン遷移要求フラグ
	bool isGameStateChangeRequested_ = false;
};