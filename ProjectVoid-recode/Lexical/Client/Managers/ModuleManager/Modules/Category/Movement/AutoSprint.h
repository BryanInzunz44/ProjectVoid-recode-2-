// AutoSprint.h
#pragma once
#include "../../ModuleBase/Module.h"

class LocalPlayer;

/**
 * AutoSprint
 * - Automatically sets you sprinting
 * - Modes:
 *   � Normal: client-side sprint
 *   � IGN: compatible with IGN servers (lets you eat while sprinting)
 * - Optional omnidirectional sprint
 *
 * Credits: AutoSprint from Merci
 */
class AutoSprint : public Module {
public:
    AutoSprint();

    void onNormalTick(LocalPlayer* localPlayer) override;

private:
    // Settings
    int  mode = 0;     // 0 = Normal, 1 = IGN
    bool omni = false; // Sprint in all directions
};
