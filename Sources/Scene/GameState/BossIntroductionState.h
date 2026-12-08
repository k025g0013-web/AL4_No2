#pragma once
#include "IGameState.h"

#include "Scene/GameScene.h"
#include "Scene/BossIntroduction.h"

class BossIntroductionState : public IGameState {
public:
    void Initialize(GameScene &scene) override;
    void Update(GameScene &scene) override;
    void Draw(GameScene &scene) override;

private:
    BossIntroduction introduction_;

};
