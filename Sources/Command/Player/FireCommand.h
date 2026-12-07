#pragma once

#include "Command/ICommand.h"

class FireCommand : public ICommand {
public:
    explicit FireCommand(bool isPressed);

    void Execute(Player &player) override;

private:
    // 入力中か
    bool isPressed_ = false;
};