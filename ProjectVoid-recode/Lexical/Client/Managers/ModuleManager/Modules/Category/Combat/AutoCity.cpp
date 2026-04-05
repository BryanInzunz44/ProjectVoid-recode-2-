#include "AutoCity.h"
#include "../../../ModuleManager.h"

bool selfTesXTXt = false;

AutoCity::AutoCity() : Module("AutoCity", "Automatically mines their surround", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Range", "NULL", &range, 6.f, 1.f, 12.f));
    registerSetting(new BoolSetting("Burrow", "Mine their burrow", &burrow, false));
    registerSetting(new BoolSetting("Priority", "priority mining surr before packetmine", &priority, false));
    registerSetting(new BoolSetting("SelfTest", "Perform self-test mining", &selfTesXTXt, false));
}

bool isMineBlockValid(const BlockPos& pos, Actor* target) {
    Block* block = WorldUtil::getBlock(pos);
    if (!block) return false;
    if (WorldUtil::canBuildOn(pos)) return false;
    if (block->blockLegacy->blockId == 0) return false;
    const std::unordered_set<int> badBlocks = { 26, 55, 76, 143, 399, 396, 398, 395, 397, 77, 515, 516, 30, 90 };
    Block* blockBelow = WorldUtil::getBlock(pos.sub(0, 1, 0));
    if (badBlocks.find(blockBelow->blockLegacy->blockId) != badBlocks.end()) return false;
    return true;
}

float getMineBlockExposure(const BlockPos& pos, Actor* target) {
    const Vec3<float>& actorPos = target->getPos().floor().sub(0, 1, 0);
    const AABB blockAABB(pos.CastTo<float>(), pos.CastTo<float>().add(1.f));
    const AABB actorAABB = target->aabbShape->aabb;
    return WorldUtil::getExposure(pos.CastTo<float>(), actorAABB, 26);
}

BlockPos AutoCity::getMinePos(Actor* target) const {
    static std::vector<BlockPos> candidates;
    candidates.clear();
    const Vec3<float>& feetPos = target->getPos().floor().sub(0, 1, 0);
    static const std::vector<BlockPos> offsets = {
        {0,0,0}, {1,0,0}, {0,0,1}, {1,0,1},
        {-1,0,0}, {0,0,-1}, {-1,0,-1}, {1,0,-1}, {-1,0,1}
    };
    for (const BlockPos& offset : offsets) {
        BlockPos checkPos = feetPos.CastTo<int>().add(offset);
        if (isMineBlockValid(checkPos, target)) candidates.push_back(checkPos);
    }
    if (candidates.empty()) return BlockPos(0, 0, 0);
    std::sort(candidates.begin(), candidates.end(), [&](const BlockPos& b1, const BlockPos& b2) {
        float dmg1 = getMineBlockExposure(b1, target);
        float dmg2 = getMineBlockExposure(b2, target);
        if (priority) return dmg1 > dmg2;
        return WorldUtil::distanceToBlock(feetPos, b1) < WorldUtil::distanceToBlock(feetPos, b2);
        });
    return candidates[0];
}

void AutoCity::onNormalTick(LocalPlayer* localPlayer) {
    static bool b = false;
    static PacketMine* packetMine = ModuleManager::getModule<PacketMine>();
    GameMode* gm = localPlayer->gameMode;
    actorList.clear();
    if (localPlayer->getItemUseDuration() > 0) return;

    if (selfTesXTXt) {
        actorList.push_back(localPlayer);
    }
    else {
        for (Actor* actor : localPlayer->level->getRuntimeActorList()) {
            if (!TargetUtil::isTargetValid(actor, false, true, range)) continue;
            actorList.push_back(actor);
        }
    }

    std::sort(actorList.begin(), actorList.end(), TargetUtil::sortByDist);
    if (actorList.empty()) return;

    const BlockPos& minePos = getMinePos(actorList[0]);
    if (!packetMine->isEnabled()) packetMine->setEnabled(true);
    if ((!priority && (localPlayer->gameMode->destroyProgress == 0.f || packetMine->getBreakPos() == BlockPos(0, 0, 0))) || (priority && packetMine->getBreakPos() != minePos)) {
        packetMine->mineBlock(minePos, 0);
        gm->startDestroyBlock(minePos, 0, b);
    }
}