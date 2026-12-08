#pragma once

#include <Windows.h>
#include <Xinput.h>
#pragma comment(lib, "XInput.lib")

class Player;

class InputManager {
public:
    enum class Device { Keyboard, GamePad };

    static InputManager& GetInstance();

    // 各 Scene の Update 冒頭で、必ず1フレームに1回だけ呼び出す。
    void UpdateFrame();

    // Player::Update から呼び出す。デバイス状態のポーリングは行わない。
    void ApplyPlayerInput(Player& player);

    Device GetLastUsedDevice() const { return lastUsedDevice_; }
    bool IsGamePadConnected() const { return gamePadConnected_; }

    bool IsGamePadButtonPressed(WORD button) const;
    bool IsGamePadButtonTriggered(WORD button) const;
    bool IsLeftTriggerPressed() const;
    bool IsLeftTriggerTriggered() const;
    bool IsRightTriggerPressed() const;

    bool IsConfirmTriggered() const; // Enter / Space / A
    bool IsCancelTriggered() const;  // Escape / B
    bool IsMenuTriggered() const;    // Menu(Start)
    bool IsSkipTriggered() const;    // Enter / Y
    int GetMenuVerticalDirection();
    int previousMenuAxis_ = 0; // -1:上, +1:下

    float GetLeftStickX() const;
    float GetLeftStickY() const;

private:
    InputManager() = default;
    void DetectLastUsedDevice();

    XINPUT_STATE currentState_{};
    XINPUT_STATE previousState_{};
    bool gamePadConnected_ = false;
    Device lastUsedDevice_ = Device::Keyboard;
    static constexpr SHORT kStickDeadZone = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
    static constexpr BYTE kTriggerThreshold = 30;
};
