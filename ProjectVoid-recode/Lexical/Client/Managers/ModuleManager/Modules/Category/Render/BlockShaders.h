#pragma once
#include "../../ModuleBase/Module.h"

class BlockShaders : public Module {
public:
	BlockShaders();
	~BlockShaders();

	int range = 5;
	UIColor color = UIColor(255, 255, 255);

	void onLevelRender() override;
};