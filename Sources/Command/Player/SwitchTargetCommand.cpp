#include "SwitchTargetCommand.h"
#include "Objects/Player/Player.h"

SwitchTargetCommand::SwitchTargetCommand(int direction)
    : direction_(direction) {}

void SwitchTargetCommand::Execute(Player &player) {
    player.RequestTargetSwitch(direction_);
}