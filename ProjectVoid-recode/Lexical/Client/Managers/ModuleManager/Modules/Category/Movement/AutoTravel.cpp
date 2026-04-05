#include "AutoTravel.h"
#include "../../../ModuleManager.h"
#include <cmath>

AutoTravel::AutoTravel() : Module("AutoTravel", "Automatically travels to XZ coordinates", Category::MOVEMENT) {
    registerSetting(new SliderSetting<float>("Speed", "Travel speed", &speed, 1.0f, 0.1f, 5.0f));
}

void AutoTravel::onEnable() {
    isTraveling = false;
    targetPos = Vec3<float>(0, 0, 0);
}

void AutoTravel::onDisable() {
    stopTravel();
}

void AutoTravel::startTravel(float x, float z) {
    targetPos = Vec3<float>(x, 0, z);
    isTraveling = true;

    Game::DisplayClientMessage("[%sAutoTravel%s] %sTraveling to X:%.1f Z:%.1f",
        MCTF::GREEN, MCTF::WHITE, MCTF::AQUA, x, z);
}

void AutoTravel::stopTravel() {
    if (isTraveling) {
        Game::DisplayClientMessage("[%sAutoTravel%s] %sStopped", MCTF::YELLOW, MCTF::WHITE, MCTF::AQUA);
    }
    isTraveling = false;
}

void AutoTravel::onNormalTick(LocalPlayer* lp) {
    if (!isTraveling || !lp) return;

    Vec3<float> currentPos = lp->getPos();

    
    float dx = targetPos.x - currentPos.x;
    float dz = targetPos.z - currentPos.z;
    float distance = std::sqrt(dx * dx + dz * dz);

    
    if (distance < 2.0f) {
        Game::DisplayClientMessage("[%sAutoTravel%s] %sArrived at destination!", MCTF::GREEN, MCTF::WHITE, MCTF::AQUA);
        isTraveling = false;
        return;
    }

    
    Vec3<float> direction(0, 0, 0);
    if (distance > 0) {
        direction.x = (dx / distance) * speed;
        direction.z = (dz / distance) * speed;
    }

    
    direction.y = lp->stateVector->velocity.y;

    
    lp->lerpMotion(direction);
}