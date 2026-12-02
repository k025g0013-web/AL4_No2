#include "GameCameraManager.h"

using namespace KamataEngine;

void GameCameraManager::Initialize() {
    normalCamera_.Initialize();
    debugCamera_.Initialize();
    type_ = Type::kNormal;
}

void GameCameraManager::Update() {
#ifdef _DEBUG
    if (Input::GetInstance()->TriggerKey(DIK_F1)) {
        ToggleType();
    }
#endif

    normalCamera_.Update();

    if (type_ == Type::kDebug) {
        debugCamera_.Update();
    }
}

void GameCameraManager::Reset() {
    normalCamera_.Reset();
}

void GameCameraManager::SetType(Type type) {
#ifndef _DEBUG
    type = Type::kNormal;
#endif

    if (type_ != Type::kDebug && type == Type::kDebug) {
        const Camera &normal = normalCamera_.GetCamera();
        debugCamera_.SetTransform(normal.translation_, normal.rotation_);
    }

    type_ = type;
}

void GameCameraManager::ToggleType() {
    SetType(type_ == Type::kNormal ? Type::kDebug : Type::kNormal);
}

const Camera &GameCameraManager::GetCamera() const {
    if (type_ == Type::kDebug) {
        return debugCamera_.GetCamera();
    }
    return normalCamera_.GetCamera();
}