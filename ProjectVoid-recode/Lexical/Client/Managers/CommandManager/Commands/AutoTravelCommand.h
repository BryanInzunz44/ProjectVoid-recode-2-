#pragma once
#include "CommandBase.h"

class AutoTravelCommand : public CommandBase {
public:
    AutoTravelCommand() : CommandBase("autotravel", "Automatically travels to XZ coordinates", "<start/stop/speed> [args]", { "at", "travel" }) {
    }

    virtual bool execute(const std::vector<std::string>& args);
};