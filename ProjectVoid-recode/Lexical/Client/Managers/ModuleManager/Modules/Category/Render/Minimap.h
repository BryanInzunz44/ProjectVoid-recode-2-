#pragma once
#include "../../ModuleBase/Module.h"

class Minimap : public Module {
private:
	// Settings
	float mX = 20.f;
	float mY = 20.f;
	float mSize = 100.f;
	float mRadius = 16.f;
	float mOpacity = 0.5f;
	bool mRotate = true;
	bool mCircle = true;

	UIColor getBlockColor(Block* block);

public:
	Minimap();
	virtual void onMCRender(MinecraftUIRenderContext* ctx) override;
	virtual std::string getModeText() override { return "Normal"; }
};