#pragma once
#include "../../ModuleBase/Module.h"

class HUD : public Module {
private:
	bool showPosition = true;
	bool showDirection = false;
	bool showArmor = true;
	bool showEffects = true;
	bool watermark = true;
	bool ping = true;
	bool fps = false;
	int offset = 15;
	int opacity = 125;
	int spacing = -1;
	float textSize = 1.0f;
	bool useWavyText = true;
	bool useMCR = false;
	inline std::string getEffectTimeLeftStr(MobEffectInstance* mEffectInstance) {
		uint32_t timeLeft = mEffectInstance->mDuration;
		uint32_t timeReal = (uint32_t)(timeLeft / 20);
		std::string m = std::to_string(timeReal / 60);
		std::string s;
		if (timeReal % 60 < 10)
			s += "0";
		s += std::to_string(timeReal % 60);
		return m + ":" + s;
	}
public:
	HUD();
	~HUD();

	void onD2DRender() override;
	void onMCRender(MinecraftUIRenderContext* ctx) override;
};