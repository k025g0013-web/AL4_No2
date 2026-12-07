#include "InputManager.h"

#include "Objects/Player/Player.h"

#include "Command/Player/MoveCommand.h"
#include "Command/Player/FireCommand.h"
#include "Command/Player/LockFacingCommand.h"
#include "Command/Player/SwitchTargetCommand.h"

#include "KamataEngine.h"

using namespace KamataEngine;

void InputManager::Update(Player &player) {

    Input *input = Input::GetInstance();

    // 移動方向
    float dirX = 0.0f;
    float dirZ = 0.0f;

    if (input->PushKey(DIK_D) || input->PushKey(DIK_RIGHT)) {
        dirX += 1.0f;
    }

    if (input->PushKey(DIK_A) || input->PushKey(DIK_LEFT)) {
        dirX -= 1.0f;
    }

    if (input->PushKey(DIK_W) || input->PushKey(DIK_UP)) {
        dirZ += 1.0f;
    }

    if (input->PushKey(DIK_S) || input->PushKey(DIK_DOWN)) {
        dirZ -= 1.0f;
    }

    // 向き固定
    bool isFacingLocked =
        input->PushKey(DIK_LSHIFT) ||
        input->PushKey(DIK_RSHIFT);

    LockFacingCommand lockCommand(isFacingLocked);
    lockCommand.Execute(player);

    // 移動
    MoveCommand moveCommand(dirX, dirZ);
    moveCommand.Execute(player);

    // 発射
    bool isFirePressed = input->PushKey(DIK_SPACE);

    FireCommand fireCommand(isFirePressed);
    fireCommand.Execute(player);

    // ターゲット切り替え
    int cycleDirection = 0;

    if (input->TriggerKey(DIK_E)) {
        cycleDirection += 1;
    }

    if (input->TriggerKey(DIK_Q)) {
        cycleDirection -= 1;
    }

    if (cycleDirection != 0) {
        SwitchTargetCommand switchCommand(cycleDirection);
        switchCommand.Execute(player);
    }
}