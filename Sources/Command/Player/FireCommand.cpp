#include "FireCommand.h"
#include "Objects/Player/Player.h"

FireCommand::FireCommand(bool isPressed)
    : isPressed_(isPressed) {}

void FireCommand::Execute(Player &player) {
    if (isPressed_) {
        player.Fire();
    }
}