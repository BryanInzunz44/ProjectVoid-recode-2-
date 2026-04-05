#pragma once
#include "../../ModuleBase/Module.h"

class ClickGUI : public Module {
private:
	struct ClickWindow {
		std::string name;
		Category category;
		Vec2<float> pos;
		bool extended = true;

		// Animation
		float selectedAnim = 0.f;

		std::vector<Module*> moduleList;
		std::vector<Module*> filteredModuleList;

		ClickWindow(std::string windowName, Vec2<float> startPos, Category c);
	};

	std::vector<ClickWindow*> windowList;
	float openAnim = 0.0f;
	bool initialized = false;

	Vec2<float> mousePos = Vec2<float>(0.f, 0.f);
	Vec2<float> mouseDelta = Vec2<float>(0.f, 0.f);

	bool isLeftClickDown = false;
	bool isHoldingLeftClick = false;
	bool isRightClickDown = false;
	bool isHoldingRightClick = false;

	bool isHoldingShift = false;

	ClickWindow* draggingWindowPtr = nullptr;

	KeybindSetting* capturingKbSettingPtr = nullptr;
	SliderSettingBase* draggingSliderSettingPtr = nullptr;

	void updateSelectedAnimRect(Vec4<float>& rect, float& anim);
private:
	UIColor mainColor = UIColor(150, 150, 200, 200);	// 135
	float blurStrength = 5.f;
	bool showDescription = true;
	bool enableGlow = false;
	bool enableCircle = false;
	bool enableBackground = false;
	bool enableOutline = true;
	UIColor moduleColor = UIColor(0, 0, 0, 0);	// 135
	UIColor backgroundColor = UIColor(0, 0, 0, 125);	// 135
	UIColor windowColor = UIColor(0, 0, 0, 75);	// 135
	UIColor particleColor = UIColor(255, 255, 255, 255);
	float textScale = 1.f;	// 135
	int paddingX = 3;
	int paddingY = 0;
public:
	ClickGUI();
	~ClickGUI();

	void onDisable() override;
	void onEnable() override;
	bool isVisible() override;
	void onKeyUpdate(int key, bool isDown) override;
	void onMouseUpdate(Vec2<float> mousePos, char mouseButton, char isDown);	// Don't need override

	void InitClickGUI();
	void Render();

	void onLoadConfig(void* conf) override;
	void onSaveConfig(void* conf) override;
};