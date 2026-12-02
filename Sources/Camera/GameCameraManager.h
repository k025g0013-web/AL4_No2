#pragma once
#include "KamataEngine.h"

#include "GameCamera.h"
#include "GameDebugCamera.h"

class Player;

class GameCameraManager {
public:
    enum class Type {
        kNormal,
        kDebug,
    };

    void Initialize();
    void Update();

    void Reset();

    void SetTarget(Player *target) {
        normalCamera_.SetTarget(target);
    }

    void SetMovableArea(const CameraRect &area) {
        normalCamera_.SetMovableArea(area);
    }

    void SetType(Type type);
    void ToggleType();

    Type GetType() const {
        return type_;
    }

    bool IsDebugCamera() const {
        return type_ == Type::kDebug;
    }

    const KamataEngine::Camera &GetCamera() const;

    GameNormalCamera &GetNormalCamera() {
        return normalCamera_;
    }

private:
    GameNormalCamera normalCamera_;
    GameDebugCamera debugCamera_;

    Type type_ = Type::kNormal;
};