#pragma once
#include "../../ModuleBase/Module.h"

class HoleESP : public Module {
public:
    enum class HoleType {
        Invalid,
        Bedrock,
        Obsidian,
        Mixed
    };

    HoleESP();
    std::string getModeText();
    void onLevelRender();
    HoleType getHoleType(const BlockPos& pos);
private:
    int hRadius = 7;
    int vRadius = 6;
    int renderDistance = 30;
    bool fill = true;
    bool outline = false;
    int holeCount = 0;

    UIColor bHoleColor;
    UIColor oHoleColor;
    UIColor mHoleColor;

    std::unordered_map<BlockPos, std::pair<HoleType, float>> holeMap;

    bool isAir(const BlockPos& pos);
    bool isSolidBlock(const BlockPos& pos);
    bool is1x1Hole(const BlockPos& pos);
    bool is2x1HoleX(const BlockPos& pos);
    bool is2x1HoleZ(const BlockPos& pos);
    bool isGoodHole(const BlockPos& pos) { return getHoleType(pos) != HoleType::Invalid; }
    //HoleType getHoleType(const BlockPos& pos);

    void renderHoleOutline(const BlockPos& pos, HoleType type, float alpha);
};