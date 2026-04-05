#pragma once
#include "../../ModuleBase/Module.h"

class AutoTrap2 : public Module {
private:
    int mode = 0;
    int range = 5;
    int switchMode = 0;
    int bpt = 1;
    int headSpace = 0;
    bool airplace = false;
    bool packetPlace = false;
    bool button = false;

    bool useNetherite = false;

    UIColor color = UIColor(255, 255, 255, 40);

    std::vector<BlockPos> placeList;
    std::unordered_map<BlockPos, float> fadeList;

private:
    inline AABB getBlockAABB(const BlockPos& blockPos) {
        AABB result;
        result.lower = blockPos.CastTo<float>();
        result.upper = result.lower.add(Vec3<float>(1.f, 1.f, 1.f));
        return result;
    }

public:
    AutoTrap2();
    virtual void onNormalTick(LocalPlayer* localPlayer) override;
    virtual void onLevelRender() override;
};
