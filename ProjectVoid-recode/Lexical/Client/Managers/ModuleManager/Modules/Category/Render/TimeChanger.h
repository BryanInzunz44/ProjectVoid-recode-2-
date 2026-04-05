#pragma once
#include "../../ModuleBase/Module.h"

class TimeChanger : public Module {
public:
	float time = 1.f;
	TimeChanger();
};