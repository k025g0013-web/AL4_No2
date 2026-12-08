#include "InputManager.h"

#include "Objects/Player/Player.h"
#include "Command/Player/MoveCommand.h"
#include "Command/Player/FireCommand.h"
#include "Command/Player/LockFacingCommand.h"
#include "Command/Player/SwitchTargetCommand.h"
#include "KamataEngine.h"

#include <algorithm>
#include <cmath>

using namespace KamataEngine;

InputManager& InputManager::GetInstance() {
    static InputManager instance;
    return instance;
}

void InputManager::UpdateFrame() {
    previousState_ = currentState_;
    ZeroMemory(&currentState_, sizeof(currentState_));
    gamePadConnected_ = false;

    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        XINPUT_STATE state{};
        if (XInputGetState(i, &state) == ERROR_SUCCESS) {
            currentState_ = state;
            gamePadConnected_ = true;
            break;
        }
    }
    DetectLastUsedDevice();
}

void InputManager::DetectLastUsedDevice() {
    Input* input = Input::GetInstance();

    // キーボード操作があったか
    bool keyboardUsed = false;
    for (int key = 0; key < 256; ++key) {
        if (input->TriggerKey(static_cast<BYTE>(key))) {
            keyboardUsed = true;
            break;
        }
    }

    // ゲームパッドのボタン・スティック・トリガー操作があったか
    bool padUsed = false;
    if (gamePadConnected_) {
        padUsed = currentState_.Gamepad.wButtons != previousState_.Gamepad.wButtons ||
            std::abs(static_cast<int>(currentState_.Gamepad.sThumbLX)) > kStickDeadZone ||
            std::abs(static_cast<int>(currentState_.Gamepad.sThumbLY)) > kStickDeadZone ||
            currentState_.Gamepad.bLeftTrigger > kTriggerThreshold ||
            currentState_.Gamepad.bRightTrigger > kTriggerThreshold;
    }

    if (padUsed) lastUsedDevice_ = Device::GamePad;
    else if (keyboardUsed) lastUsedDevice_ = Device::Keyboard;
}

bool InputManager::IsGamePadButtonPressed(WORD button) const {
    return gamePadConnected_ && (currentState_.Gamepad.wButtons & button) != 0;
}

bool InputManager::IsGamePadButtonTriggered(WORD button) const {
    return gamePadConnected_ &&
        (currentState_.Gamepad.wButtons & button) != 0 &&
        (previousState_.Gamepad.wButtons & button) == 0;
}

bool InputManager::IsLeftTriggerPressed() const {
    return gamePadConnected_ && currentState_.Gamepad.bLeftTrigger > kTriggerThreshold;
}

bool InputManager::IsLeftTriggerTriggered() const {
    return gamePadConnected_ &&
        currentState_.Gamepad.bLeftTrigger > kTriggerThreshold &&
        previousState_.Gamepad.bLeftTrigger <= kTriggerThreshold;
}

bool InputManager::IsRightTriggerPressed() const {
    return gamePadConnected_ && currentState_.Gamepad.bRightTrigger > kTriggerThreshold;
}

bool InputManager::IsConfirmTriggered() const {
    Input* input = Input::GetInstance();
    return input->TriggerKey(DIK_RETURN) || input->TriggerKey(DIK_SPACE) ||
        IsGamePadButtonTriggered(XINPUT_GAMEPAD_A);
}

bool InputManager::IsCancelTriggered() const {
    Input* input = Input::GetInstance();
    return input->TriggerKey(DIK_ESCAPE) ||
        IsGamePadButtonTriggered(XINPUT_GAMEPAD_B);
}

bool InputManager::IsMenuTriggered() const {
    return IsGamePadButtonTriggered(XINPUT_GAMEPAD_START);
}

bool InputManager::IsSkipTriggered() const {
    return Input::GetInstance()->TriggerKey(DIK_RETURN) ||
        IsGamePadButtonTriggered(XINPUT_GAMEPAD_Y);
}

int InputManager::GetMenuVerticalDirection() {
    Input* input = Input::GetInstance();
    if (input->TriggerKey(DIK_UP) || input->TriggerKey(DIK_W) ||
        IsGamePadButtonTriggered(XINPUT_GAMEPAD_DPAD_UP)) return -1;
    if (input->TriggerKey(DIK_DOWN) || input->TriggerKey(DIK_S) ||
        IsGamePadButtonTriggered(XINPUT_GAMEPAD_DPAD_DOWN)) return 1;

    const float y = GetLeftStickY();
    const int axis = y > 0.5f ? -1 : (y < -0.5f ? 1 : 0);
    if (axis != 0 && previousMenuAxis_ == 0) {
        previousMenuAxis_ = axis;
        return axis;
    }
    if (axis == 0) previousMenuAxis_ = 0;
    return 0;
}

float InputManager::GetLeftStickX() const {
    if (!gamePadConnected_) return 0.0f;
    const float value = static_cast<float>(currentState_.Gamepad.sThumbLX);
    if (std::abs(value) <= kStickDeadZone) return 0.0f;
    return std::clamp(value / 32767.0f, -1.0f, 1.0f);
}

float InputManager::GetLeftStickY() const {
    if (!gamePadConnected_) return 0.0f;
    const float value = static_cast<float>(currentState_.Gamepad.sThumbLY);
    if (std::abs(value) <= kStickDeadZone) return 0.0f;
    return std::clamp(value / 32767.0f, -1.0f, 1.0f);
}

void InputManager::ApplyPlayerInput(Player& player) {
    Input* input = Input::GetInstance();

    float dirX = 0.0f;
    float dirZ = 0.0f;

    if (input->PushKey(DIK_D) || input->PushKey(DIK_RIGHT)) dirX += 1.0f;
    if (input->PushKey(DIK_A) || input->PushKey(DIK_LEFT)) dirX -= 1.0f;
    if (input->PushKey(DIK_W) || input->PushKey(DIK_UP)) dirZ += 1.0f;
    if (input->PushKey(DIK_S) || input->PushKey(DIK_DOWN)) dirZ -= 1.0f;

    dirX += GetLeftStickX();
    dirZ += GetLeftStickY();

    const bool facingLocked =
        input->PushKey(DIK_LSHIFT) || input->PushKey(DIK_RSHIFT) ||
        IsRightTriggerPressed();
    LockFacingCommand lockCommand(facingLocked);
    lockCommand.Execute(player);

    MoveCommand moveCommand(dirX, dirZ);
    moveCommand.Execute(player);

    FireCommand fireCommand(
        input->PushKey(DIK_SPACE) || IsGamePadButtonPressed(XINPUT_GAMEPAD_A));
    fireCommand.Execute(player);

    int cycleDirection = 0;
    if (input->TriggerKey(DIK_E) ||
        IsGamePadButtonTriggered(XINPUT_GAMEPAD_RIGHT_SHOULDER)) ++cycleDirection;
    if (input->TriggerKey(DIK_Q) ||
        IsGamePadButtonTriggered(XINPUT_GAMEPAD_LEFT_SHOULDER)) --cycleDirection;

    if (cycleDirection != 0) {
        SwitchTargetCommand command(cycleDirection);
        command.Execute(player);
    }
}
