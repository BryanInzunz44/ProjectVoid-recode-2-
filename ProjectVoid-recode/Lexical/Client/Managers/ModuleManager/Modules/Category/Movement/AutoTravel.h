#pragma once
#include "../../ModuleBase/Module.h"

class AutoTravel : public Module {
private:
    float speed = 1.0f;
    bool isTraveling = false;
    Vec3<float> targetPos = Vec3<float>(0, 0, 0);

public:
    AutoTravel();

    void startTravel(float x, float z);
    void stopTravel();
    void setSpeed(float newSpeed) { speed = newSpeed; }

    bool getIsTraveling() const { return isTraveling; }
    Vec3<float> getTargetPos() const { return targetPos; }
    float getSpeed() const { return speed; }

    void onEnable() override;
    void onDisable() override;
    void onNormalTick(LocalPlayer* localPlayer) override;
};