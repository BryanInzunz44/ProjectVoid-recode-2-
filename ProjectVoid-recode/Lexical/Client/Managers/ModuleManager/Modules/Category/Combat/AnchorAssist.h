#pragma once
#include "../../ModuleBase/Module.h"

class AnchorHelper : public Module {
private:
	int range = 5;
	int delay = 5;
	int tickDelay = 0;
	int attempts = 1;

public:
	AnchorHelper();

	void onNormalTick(LocalPlayer* localPlayer) override;
};