#pragma once

#include "Command/ICommand.h"

class LockFacingCommand : public ICommand {
public:
    explicit LockFacingCommand(bool isLocked);

    void Execute(Player &player) override;

private:
    // 視点固定中か
    bool isLocked_ = false;
};