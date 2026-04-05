#pragma once
#include "../../ModuleBase/Module.h"
#include <deque>

class KillAura2 : public Module {
private:
	float range = 5.f;
	float wallRange = 3.f;
	int interval = 1;
	int rotMode = 1;
	bool randomize = true;
	int hitType = 0;
	int hitAttempts = 1;
	int hitChance = 100;
	int autoWeaponMode = 0;
	bool eatStop = false;
	bool includeMobs = false;
	bool hurtTimeCheck = false;
	bool caCompatibility = true;
	bool packetAttack = false;
	bool ofja = false;
	bool java = false;
	int delayFE = 15;
	std::chrono::time_point<std::chrono::steady_clock> lastAttackTime;
	int attackCounter = 0;
	float accumulatedTime = 0.f;
	int packetAmount = 1;
	int aimPosMode = 0;
	int metaRotMode = 0;
	int minX = 0.f;
	int minY = 0.f;
	int maxX = 0.f;
	int maxY = 0.f;
	float strafeAngle = 0.f;

	// Vortex mode variables
	int vortexMode = 0;
	float jitterIntensity = 2.0f;
	int patternSamples = 10;
	bool dynamicPred = true;
	std::deque<Vec3<float>> targetHistory;
	Vec2<float> lastRealRot;

	Vec2<float> normAngles(Vec2<float> angle);
public:
	bool render = false;
	UIColor renderColor = UIColor(255, 255, 255, 255);
private:
	std::vector<Actor*> targetList;
	int oTick = INT_MAX;
	bool shouldRot = false;
	Vec2<float> rotAngle;
	Vec2<float> currentRot;

	static bool sortByDist(Actor* a1, Actor* a2);
	int getBestWeaponSlot(Actor* target);
	void Attack(Actor* target);
public:
	KillAura2();

	std::string getModeText() override;
	void onDisable() override;
	void onEnable() override;
	void onNormalTick(LocalPlayer* localPlayer) override;
	void onUpdateRotation(LocalPlayer* localPlayer) override;
	void onSendPacket(Packet* packet, bool& cancel) override;
	void onLevelRender() override;
};