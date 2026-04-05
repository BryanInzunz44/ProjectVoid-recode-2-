#include "AutoTravelCommand.h"
#include "../../ModuleManager/ModuleManager.h"
#include <sstream>

bool AutoTravelCommand::execute(const std::vector<std::string>& args) {
    if (args.size() < 2) {
        Game::DisplayClientMessage("[%sAutoTravel%s] %sUsage: .autotravel <start/stop/speed> [args]",
            MCTF::RED, MCTF::WHITE, MCTF::AQUA);
        return false;
    }

    static AutoTravel* autoTravel = ModuleManager::getModule<AutoTravel>();

    if (args[1] == "start" || args[1] == "s") {
        if (args.size() < 4) {
            Game::DisplayClientMessage("[%sAutoTravel%s] %sUsage: .autotravel start <x> <z>",
                MCTF::RED, MCTF::WHITE, MCTF::AQUA);
            return false;
        }

        try {
            float x = std::stof(args[2]);
            float z = std::stof(args[3]);
            autoTravel->startTravel(x, z);
        }
        catch (...) {
            Game::DisplayClientMessage("[%sAutoTravel%s] %sInvalid coordinates!", MCTF::RED, MCTF::WHITE, MCTF::AQUA);
        }
    }
    else if (args[1] == "stop") {
        autoTravel->stopTravel();
    }
    else if (args[1] == "speed") {
        if (args.size() < 3) {
            Game::DisplayClientMessage("[%sAutoTravel%s] %sUsage: .autotravel speed <value>",
                MCTF::RED, MCTF::WHITE, MCTF::AQUA);
            return false;
        }

        try {
            float speed = std::stof(args[2]);
            if (speed >= 0.1f && speed <= 5.0f) {
                autoTravel->setSpeed(speed);
                Game::DisplayClientMessage("[%sAutoTravel%s] %sSpeed set to %.1f",
                    MCTF::GREEN, MCTF::WHITE, MCTF::AQUA, speed);
            }
            else {
                Game::DisplayClientMessage("[%sAutoTravel%s] %sSpeed must be between 0.1 and 5.0",
                    MCTF::RED, MCTF::WHITE, MCTF::AQUA);
            }
        }
        catch (...) {
            Game::DisplayClientMessage("[%sAutoTravel%s] %sInvalid speed value!", MCTF::RED, MCTF::WHITE, MCTF::AQUA);
        }
    }
    else {
        Game::DisplayClientMessage("[%sAutoTravel%s] %sUnknown command. Use: start, stop, speed",
            MCTF::RED, MCTF::WHITE, MCTF::AQUA);
    }

    return true;
}