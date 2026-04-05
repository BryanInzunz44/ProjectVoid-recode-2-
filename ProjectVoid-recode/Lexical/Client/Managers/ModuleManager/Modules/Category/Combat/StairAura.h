#pragma once
#include "../../ModuleBase/Module.h"

class StairAura : public Module {
public:
    StairAura();
    void onNormalTick(LocalPlayer* player);
    void onLevelRender();

private:
    int range = 5;
    bool packetPlace = true;
    bool selfTest = false;
    bool holeOnly = true;
	bool multi = false;
    UIColor color = UIColor(255, 165, 0, 40);

    std::vector<BlockPos> placeList;

    bool isIn1x1Hole(Actor* actor);
    AABB getBlockAABB(const BlockPos& pos);
};