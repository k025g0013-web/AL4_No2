#pragma once
#include "IGameState.h"

class BossIntroductionState : public IGameState {
public:
    void Initialize(GameScene &scene) override;
    void Update(GameScene &scene) override;
    void Draw(GameScene &scene) override;
};
