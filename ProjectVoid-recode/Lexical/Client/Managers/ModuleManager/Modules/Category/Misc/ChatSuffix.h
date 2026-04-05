#pragma once
#include "../../ModuleBase/Module.h"

class ChatSuffix : public Module {
private:
	bool greenText = false;
	bool suffix = false;
	bool fancyText = false;
	bool randomText = false;
	int randomTextLength = 12;

public:
	ChatSuffix() : Module("Chat", "Adds stuff next to ur message", Category::MISC) {
		registerSetting(new BoolSetting("Suffix", "Suffix", &suffix, false));
		registerSetting(new BoolSetting("Fancy Text", "fancy!", &fancyText, false));
		registerSetting(new BoolSetting("Green Text", "Adds > before to ur message", &greenText, false));
		registerSetting(new BoolSetting("Random Text", "Adds random characters", &randomText, false));

		registerSetting(new SliderSetting<int>("Random Length", "Length of random text",
			&randomTextLength, 12, 5, 50, [&]() -> bool {
				return randomText;
			}));
	}

	virtual void onSendPacket(Packet* packet, bool& cancel) override;
};