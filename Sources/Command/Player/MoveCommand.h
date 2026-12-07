#pragma once

#include "Command/ICommand.h"

class MoveCommand : public ICommand {
public:
    MoveCommand(float dirX, float dirZ);

    void Execute(Player &player) override;

private:
    // 移動方向
    float dirX_ = 0.0f;
    float dirZ_ = 0.0f;
};