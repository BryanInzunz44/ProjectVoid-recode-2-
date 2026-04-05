#pragma once
#include "../../ModuleBase/Module.h"

class Notifications : public Module {
private:
	bool visualRange = true;
	std::unordered_set<std::string> inRange;

public:
	Notifications();
	virtual void onNormalTick(LocalPlayer* localPlayer) override;
	bool moduleToggling = true;
};