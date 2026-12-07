#pragma once

#include "Command/ICommand.h"

class SwitchTargetCommand : public ICommand {
public:
    explicit SwitchTargetCommand(int direction);

    void Execute(Player &player) override;

private:
    // 切り替え方向（右：+1、左：-1）
    int direction_ = 0;
};