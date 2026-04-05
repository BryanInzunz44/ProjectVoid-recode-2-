#pragma once
#include "../../ModuleBase/Module.h"

class CrystalChams : public Module {

public:
	struct CrystalAnimationData {
		float angle;
		bool alive;
		float fadeStartTime;
		float bobOffset;
	};

	std::unordered_map<int, float> actorAngles;
	std::unordered_map<int, float> actorYOffsets;
	std::unordered_map<int, bool> actorMoveUps;
public:
	UIColor fillColor = UIColor(255, 255, 255, 60);
	UIColor lineColor = UIColor(255, 255, 255, 100);
	float scale = 1.f;
	float rotateSpeed = 1.f;
	float fadeDuration = 0.4f;
	float bobAmount = 0.35f;
	float bobSpeed = 1.35f;
	std::unordered_map<int, CrystalAnimationData> crystalAnimations;
	std::unordered_map<int, Vec3<float>> lastKnownPositions;
public:
	CrystalChams();
	virtual void onLevelRender() override;
};