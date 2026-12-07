#include "LockFacingCommand.h"
#include "Objects/Player/Player.h"

LockFacingCommand::LockFacingCommand(bool isLocked)
    : isLocked_(isLocked) {}

void LockFacingCommand::Execute(Player &player) {
    player.isFacingLocked_ = isLocked_;
}