#include "Notifications.h"

Notifications::Notifications() : Module("Notifications", "Player enter/leave notifications", Category::CLIENT) {
	registerSetting(new BoolSetting("Visual Range", "Notify when players enter/leave your range", &visualRange, true));
	//registerSetting(new BoolSetting("Module Toggle", "Notify when modules toggle", &moduleToggling, true)); crashes
}

void Notifications::onNormalTick(LocalPlayer* localPlayer) {
	if (!visualRange) return;
	if (!localPlayer || !localPlayer->level) return;

	std::unordered_set<std::string> current;
	for (Actor* actor : localPlayer->level->getRuntimeActorList()) {
		if (!actor) continue;
		if (actor == (Actor*)localPlayer) continue;
		std::string name = *actor->getNameTag();
		if (name.empty()) continue;
		current.insert(name);
		if (!inRange.count(name)) {
			char buf[512];
			std::snprintf(buf, sizeof(buf), "%s[VisualRange] %s%s %shas entered your visual range.", MCTF::BLUE, MCTF::GRAY, name.c_str(), MCTF::WHITE);
			localPlayer->displayClientMessage(std::string(buf));
		}
	}

	for (const auto& oldName : inRange) {
		if (!current.count(oldName)) {
			char buf[512];
			std::snprintf(buf, sizeof(buf), "%s[VisualRange] %s%s %shas left your visual range.", MCTF::BLUE, MCTF::GRAY, oldName.c_str(), MCTF::WHITE);
			localPlayer->displayClientMessage(std::string(buf));
		}
	}

	inRange = std::move(current);
}