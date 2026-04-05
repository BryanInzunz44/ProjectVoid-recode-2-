// AutoSprint.cpp
#include "AutoSprint.h"

// Provide VK_* if not present (ASCII uppercase codes)
#ifndef VK_W
#define VK_W 0x57
#endif
#ifndef VK_A
#define VK_A 0x41
#endif
#ifndef VK_S
#define VK_S 0x53
#endif
#ifndef VK_D
#define VK_D 0x44
#endif

#ifdef _WIN32
#include <Windows.h>
#endif

static inline bool keyDown(int vk) {
#ifdef _WIN32
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
#else
    // Fallback; adjust if you have an engine helper
    return false;
#endif
}

AutoSprint::AutoSprint()
    : Module("AutoSprint",
        "Automatically sets u sprinting\n§7AutoSprint from Merci",
        Category::MOVEMENT) {

    registerSetting(new EnumSetting(
        "Mode",
        "Sprinting logic\nNormal: Sets you sprinting via client\nIGN: Sprint for IGN servers so u can eat properly",
        { "Normal", "IGN" },
        &mode, mode));

    registerSetting(new BoolSetting(
        "Omnidirectional",
        "Sprint backwards, left, right and forwards",
        &omni, omni));
}

void AutoSprint::onNormalTick(LocalPlayer* localPlayer) {
    if (!localPlayer) return;

    const bool forward = keyDown(VK_W);
    const bool anyMove = forward || keyDown(VK_A) || keyDown(VK_S) || keyDown(VK_D);

    if (mode == 0) { // Normal
        if ((!omni && forward) || (omni && anyMove)) {
            localPlayer->setSprinting(true);
        }
    }
    else { // mode == 1 (IGN)
        if (((!omni && forward) || (omni && anyMove))
            && localPlayer->getItemUseDuration() <= 0) {
            // In IGN mode, avoid breaking eating/interactions
            localPlayer->setSprinting(true);
        }
    }
}