#include "CrystalHelper.h"
#include "../../../ModuleManager.h""

CrystalHelper::CrystalHelper()
    : Module("CrystalHelper", "Automatically breaks crystals you place", Category::COMBAT) {
}

void CrystalHelper::onNormalTick(LocalPlayer* localPlayer) {
    if (!localPlayer || !localPlayer->level || !localPlayer->gameMode) return;

    int heldId = InventoryUtil::getHeldItemId();
    if (heldId != 758) { // End Crystal ID
        wasRightClicking = false;
        scanTicks = 0;
        return;
    }

    bool isRightClicking = Game::isRightClickDown();

    // detect a fresh right click
    if (isRightClicking && !wasRightClicking) {
        scanTicks = 8; // scan for the next ~8 ticks to catch spawn delay
    }
    wasRightClicking = isRightClicking;

    if (scanTicks > 0) {
        scanTicks--;

        Actor* closestCrystal = nullptr;
        float closestDist = 999.f;

        for (Actor* actor : localPlayer->level->getRuntimeActorList()) {
            if (!actor) continue;
            auto typeComp = actor->getActorTypeComponent();
            if (!typeComp || typeComp->id != 71) continue; // End Crystal ID

            float dist = actor->getPos().dist(localPlayer->getPos());
            if (dist < 6.0f && dist < closestDist) { // prioritize closest
                closestDist = dist;
                closestCrystal = actor;
            }
        }

        if (closestCrystal) {
            localPlayer->gameMode->attack(closestCrystal);
            localPlayer->swing();
            scanTicks = 0; // stop after hitting one
        }
    }
}
