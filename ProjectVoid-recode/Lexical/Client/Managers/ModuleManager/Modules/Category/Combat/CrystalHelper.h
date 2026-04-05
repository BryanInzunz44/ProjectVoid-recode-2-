#pragma once
#include "../../ModuleBase/Module.h"

class CrystalHelper : public Module {
public:
    CrystalHelper();

    void onNormalTick(LocalPlayer* localPlayer) override;

private:
    bool wasRightClicking = false;
    int scanTicks = 0; // how long we keep scanning after placing
};