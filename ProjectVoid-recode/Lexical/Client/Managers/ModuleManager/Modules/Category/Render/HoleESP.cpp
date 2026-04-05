#include "HoleESP.h"
#include <queue>

float height = 0.f;

HoleESP::HoleESP() : Module("HoleESP", "Show safe holes for crystal pvp", Category::RENDER) {
    registerSetting(new SliderSetting<int>("HRadius", "Horizontal radius in which to search for holes", &hRadius, 7, 1, 20));
    registerSetting(new SliderSetting<int>("VRadius", "Vertical radius in which to search for holes", &vRadius, 6, 1, 10));
    registerSetting(new SliderSetting<int>("Distance", "Maximum distance to render holes", &renderDistance, 30, 10, 100));
    registerSetting(new SliderSetting<float>("Height", "Height of the render", &height, 0.75f, 0.05f, 1.f));
    registerSetting(new BoolSetting("Fill", "NULL", &fill, true));
    registerSetting(new ColorSetting("BedrockHole", "Color of bedrock hole", &bHoleColor, UIColor(0, 255, 0, 50)));
    registerSetting(new ColorSetting("ObsidianHole", "Color of obsidian hole", &oHoleColor, UIColor(255, 0, 0, 50)));
    registerSetting(new ColorSetting("MixedHole", "Color of mixed hole", &mHoleColor, UIColor(255, 255, 0, 50)));
}

std::string HoleESP::getModeText() {
    return std::to_string(holeCount);
}

bool HoleESP::isAir(const BlockPos& pos) {
    return WorldUtil::canBuildOn(pos);
}

bool HoleESP::isSolidBlock(const BlockPos& pos) {
    Block* block = WorldUtil::getBlock(pos);
    if (!block || !block->blockLegacy) return false;

    int id = block->blockLegacy->blockId;
    return id == 7 || id == 49;
}

bool HoleESP::is1x1Hole(const BlockPos& pos) {
    if (!isAir(pos) || !isAir(pos.add(0, 1, 0))) return false;
    if (!isSolidBlock(pos.sub(0, 1, 0))) return false;

    static const BlockPos sides[4] = {
        {1,0,0},{-1,0,0},{0,0,1},{0,0,-1}
    };

    for (auto& s : sides) {
        if (!isSolidBlock(pos.add(s))) return false;
    }

    return true;
}

bool HoleESP::is2x1HoleX(const BlockPos& pos) {
    BlockPos b1 = pos;
    BlockPos b2 = pos.add(1, 0, 0);

    if (!isAir(b1) || !isAir(b1.add(0, 1, 0))) return false;
    if (!isAir(b2) || !isAir(b2.add(0, 1, 0))) return false;

    if (!isSolidBlock(b1.sub(0, 1, 0)) || !isSolidBlock(b2.sub(0, 1, 0))) return false;

    if (!isSolidBlock(b1.add(-1, 0, 0)) || !isSolidBlock(b2.add(1, 0, 0))) return false;

    if (!isSolidBlock(b1.add(0, 0, 1)) || !isSolidBlock(b1.add(0, 0, -1))) return false;
    if (!isSolidBlock(b2.add(0, 0, 1)) || !isSolidBlock(b2.add(0, 0, -1))) return false;

    return true;
}

bool HoleESP::is2x1HoleZ(const BlockPos& pos) {
    BlockPos b1 = pos;
    BlockPos b2 = pos.add(0, 0, 1);

    if (!isAir(b1) || !isAir(b1.add(0, 1, 0))) return false;
    if (!isAir(b2) || !isAir(b2.add(0, 1, 0))) return false;

    if (!isSolidBlock(b1.sub(0, 1, 0)) || !isSolidBlock(b2.sub(0, 1, 0))) return false;

    if (!isSolidBlock(b1.add(0, 0, -1)) || !isSolidBlock(b2.add(0, 0, 1))) return false;

    if (!isSolidBlock(b1.add(1, 0, 0)) || !isSolidBlock(b1.add(-1, 0, 0))) return false;
    if (!isSolidBlock(b2.add(1, 0, 0)) || !isSolidBlock(b2.add(-1, 0, 0))) return false;

    return true;
}

HoleESP::HoleType HoleESP::getHoleType(const BlockPos& pos) {
    if (is1x1Hole(pos) || is2x1HoleX(pos) || is2x1HoleZ(pos)) {
        Block* below = WorldUtil::getBlock(pos.sub(0, 1, 0));
        if (!below || !below->blockLegacy) return HoleType::Invalid;

        int id = below->blockLegacy->blockId;
        if (id == 7) return HoleType::Bedrock;
        if (id == 49) return HoleType::Obsidian;
        return HoleType::Mixed;
    }
    return HoleType::Invalid;
}

void HoleESP::renderHoleOutline(const BlockPos& pos, HoleType type, float alpha) {
    UIColor color;
    switch (type) {
    case HoleType::Bedrock: color = bHoleColor; break;
    case HoleType::Obsidian: color = oHoleColor; break;
    case HoleType::Mixed:    color = mHoleColor; break;
    default: return;
    }

    color.a = (uint8_t)(color.a * alpha);
    AABB aabb(Vec3<float>(pos.x, pos.y, pos.z),
        Vec3<float>(pos.x + 1.f, pos.y + 1.f, pos.z + 1.f));

    MCR::drawBox3dFilled(aabb, UIColor(0, 0, 0, 0), color, 1.f);
}

void HoleESP::onLevelRender() {
    LocalPlayer* player = Game::getLocalPlayer();
    if (!player || !player->aabbShape) return;

    // safe
    auto& bbox = player->aabbShape->aabb;

    Vec3<float> feet = bbox.getCenter();
    feet.y = bbox.lower.y;

    BlockPos current = feet.add(Vec3<float>(0, 0.5f, 0)).floor().CastTo<int>();

    static int xAdd = 0, yAdd = 0, zAdd = 0;
    int checked = 0;
    int maxIterations = (hRadius * 2 + 1) * (vRadius * 2 + 1) * (hRadius * 2 + 1);

    while (checked < 1024 && checked < maxIterations) {
        BlockPos checkPos = current.add(BlockPos(xAdd, yAdd, zAdd));

        HoleType type = getHoleType(checkPos);
        if (type != HoleType::Invalid) {
            holeMap[checkPos] = std::make_pair(type, 1.f);
        }

        xAdd++;
        if (xAdd > hRadius) { xAdd = -hRadius; zAdd++; }
        if (zAdd > hRadius) { zAdd = -hRadius; yAdd++; }
        if (yAdd > vRadius) { yAdd = -vRadius; }

        checked++;
    }

    // cleanup safely
    for (auto it = holeMap.begin(); it != holeMap.end();) {
        if (getHoleType(it->first) == HoleType::Invalid)
            it = holeMap.erase(it);
        else
            ++it;
    }

    if (fill && !holeMap.empty()) {
        std::unordered_map<BlockPos, bool> rendered;

        Vec3<float> eyePos = player->getEyePos();

        for (auto& it : holeMap) {
            Vec3<float> hole(it.first.x, it.first.y, it.first.z);
            if (hole.dist(eyePos) > (float)renderDistance) continue;

            if (rendered[it.first]) continue;
            rendered[it.first] = true;

            HoleType type = it.second.first;
            float alpha = it.second.second;
            int y = it.first.y;

            int minX = it.first.x;
            int maxX = it.first.x;
            int minZ = it.first.z;
            int maxZ = it.first.z;

            if (is2x1HoleX(it.first)) maxX++;
            if (is2x1HoleZ(it.first)) maxZ++;

            AABB merged(
                Vec3<float>(minX, y, minZ),
                Vec3<float>(maxX + 1.f, y + height, maxZ + 1.f)
            );

            UIColor base;
            switch (type) {
            case HoleType::Bedrock: base = bHoleColor; break;
            case HoleType::Obsidian: base = oHoleColor; break;
            case HoleType::Mixed: base = mHoleColor; break;
            default: base = UIColor(0, 0, 0, 0); break;
            }

            UIColor bottom = base; bottom.a = (uint8_t)(base.a * alpha);
            UIColor top = base;    top.a = 0;

            MCR::drawBox3dGradient2(merged, bottom, top);
        }
    }

    holeCount = holeMap.size();
}
