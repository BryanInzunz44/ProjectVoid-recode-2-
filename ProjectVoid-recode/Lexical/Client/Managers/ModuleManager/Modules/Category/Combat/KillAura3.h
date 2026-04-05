#pragma once
#include "../../ModuleBase/Module.h"

class KillAura3 : public Module {
private:
	float range = 5.f;
	float wallRange = 3.f;
	int interval = 1;
	int rotMode = 1;
	int hitType = 0;
	int hitAttempts = 1;
	int hitChance = 100;
	int autoWeaponMode = 0;
	bool eatStop = false;
	bool includeMobs = false;
	bool packetAttack = false;
	bool quantum = false;
	bool quantumAutoTune = true;
	bool quantumPingComp = true;
	int quantumAlgorithm = 0;
	float quantumStrength = 1.5f;
	int quantumHistorySize = 10;
	std::vector<Vec3<float>> positionHistory;
	std::vector<Vec3<float>> velocityHistory;
	Actor* lastQuantumTarget = nullptr;
	float quantumConfidence = 1.0f;

public:
	bool render = false;
	UIColor renderColor = UIColor(255, 255, 255, 255);
private:
	std::vector<Actor*> targetList;
	bool shouldRot = false;
	Vec2<float> rotAngle;

	Vec3<float> predictWithQuantum(Actor* target, const Vec3<float>& currentPos);
	Vec3<float> predictDynamic(const Vec3<float>& currentPos);
	Vec3<float> predictAdvancedVelocity(const Vec3<float>& currentPos);
	Vec3<float> predictPatternBased(const Vec3<float>& currentPos);
	Vec3<float> predictNeural(const Vec3<float>& currentPos);
	Vec3<float> predictSimpleVelocity(const Vec3<float>& currentPos);

	static bool sortByDist(Actor* a1, Actor* a2);
	int getBestWeaponSlot(Actor* target);
	void Attack(Actor* target);
public:
	KillAura3();

	std::string getModeText() override;
	void onDisable() override;
	void onEnable() override;
	void onNormalTick(LocalPlayer* localPlayer) override;
	void onUpdateRotation(LocalPlayer* localPlayer) override;
	void onSendPacket(Packet* packet, bool& cancel) override;
	void onLevelRender() override;
};