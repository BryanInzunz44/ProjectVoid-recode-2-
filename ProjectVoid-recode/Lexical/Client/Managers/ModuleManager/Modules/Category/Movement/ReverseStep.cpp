#include "ReverseStep.h"
#include "../../../ModuleManager.h"
#include "../../Client/Client.h"
#include <Windows.h>

ReverseStep::ReverseStep()
    : Module("ReverseStep", "Reverse step down", Category::MOVEMENT), isActive(false) {
}

void ReverseStep::onNormalTick(LocalPlayer* localPlayer) {
    static Fly* flyMod = ModuleManager::getModule<Fly>();
    static NoClip* clipMod = ModuleManager::getModule<NoClip>();
    static bool wasOnGround = false;


    Jetpack* jetpack = ModuleManager::getModule<Jetpack>();

    if (jetpack && jetpack->isEnabled()) {
        return;
    }

    if (localPlayer->onGround())
        wasOnGround = true;
    if (wasOnGround && !localPlayer->onGround())
        wasOnGround = false;

    if ((flyMod && flyMod->isEnabled()) || (clipMod && clipMod->isEnabled())) {
        isActive = false;
        return;
    }

    if (!Game::isKeyDown(VK_SPACE) && wasOnGround) {
        localPlayer->stateVector->velocity.y = -1;
        isActive = true;
    }
    else {
        isActive = false;
    }
}

std::string ReverseStep::getModeText() {
    return isActive ? "Active" : "Idle";
}