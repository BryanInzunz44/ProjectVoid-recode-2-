#include "Ambience.h"
#include <chrono>
#include "../../../../../../SDK/Game.h"

Ambience::Ambience() : Module("Ambience", "Change The Game Ambience.", Category::RENDER) {
    registerSetting(new BoolSetting("Rain", "", &radulasso1, false));
    registerSetting(new BoolSetting("Fog", "", &radulasso2, false));
    registerSetting(new SliderSetting<float>("Rain Level", "", &radulasso_rain_level, 0.f, 0.f, 1.f));
    registerSetting(new SliderSetting<float>("Fog Level", "", &radulasso_fog_level, 0.f, 0.f, 2.f));
}

Ambience::~Ambience() {
}

void Ambience::onClientTick() {
    if (Game::getLocalPlayer() == nullptr) {
        return;
    }

    if (radulasso1) {
        Game::clientInstance->getRegion()->getDimension()->getWeather()->fogLevel = radulasso_fog_level;
    }

    if (radulasso2) {
        Game::clientInstance->getRegion()->getDimension()->getWeather()->fogLevel = radulasso_fog_level;
    }
}

void Ambience::onDisable() {
    if (Game::getLocalPlayer() == nullptr) {
        return;
    }

    Game::clientInstance->getRegion()->getDimension()->getWeather()->rainLevel = 0;
    Game::clientInstance->getRegion()->getDimension()->getWeather()->fogLevel = 0;
}

void Ambience::onEnable() {
    if (Game::getLocalPlayer() == nullptr) {
        return;
    }
}
