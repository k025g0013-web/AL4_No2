#include "MoveCommand.h"
#include "Objects/Player/Player.h"

MoveCommand::MoveCommand(float dirX, float dirZ)
    : dirX_(dirX), dirZ_(dirZ) {}

void MoveCommand::Execute(Player &player) {
    player.Move(dirX_, dirZ_);
}