#include "StairAura.h"

StairAura::StairAura() : Module("StairAura", "Places stairs on players", Category::COMBAT) {
    registerSetting(new SliderSetting<int>("Range", "NULL", &range, 5, 1, 10));
    registerSetting(new BoolSetting("Multi", "Place on multiple targets", &multi, false));
    registerSetting(new BoolSetting("Hole Only", "Only place when target is in 1x1 hole", &holeOnly, true));
    registerSetting(new BoolSetting("Packet Place", "Place using packets", &packetPlace, true));
    registerSetting(new BoolSetting("Self Test", "Test on self", &selfTest, false));
    registerSetting(new ColorSetting("Color", "NULL", &color, UIColor(255, 165, 0, 40)));
}

bool StairAura::isIn1x1Hole(Actor* actor) {
    BlockSource* region = Game::clientInstance->getRegion();
    if (!region) return false;

    Vec3<float> feetPos = actor->aabbShape->aabb.getCenter();
    feetPos.y = actor->aabbShape->aabb.lower.y;
    BlockPos actorPos = feetPos.add(Vec3<float>(0.f, 0.5f, 0.f)).floor().CastTo<int>();

   
    BlockPos sides[] = {
        actorPos.add(BlockPos(1, 0, 0)),
        actorPos.add(BlockPos(-1, 0, 0)),
        actorPos.add(BlockPos(0, 0, 1)),
        actorPos.add(BlockPos(0, 0, -1))
    };

    for (BlockPos side : sides) {
        Block* block = WorldUtil::getBlock(side);
        if (!block || !block->blockLegacy->isSolid()) return false;
    }

    return true;
}

void StairAura::onNormalTick(LocalPlayer* player) {
    static std::vector<Actor*> targetList;
    targetList.clear();
    placeList.clear();

    
    for (Actor* actor : player->level->getRuntimeActorList()) {
        if (!TargetUtil::isTargetValid(actor)) continue;
        if (actor->getEyePos().dist(player->getEyePos()) > range) continue;
        if (holeOnly && !isIn1x1Hole(actor)) continue;
        targetList.push_back(actor);
    }

    if (selfTest) {
        if (!holeOnly || isIn1x1Hole(player)) {
            targetList.push_back(player);
        }
    }

    if (targetList.empty()) return;

    
    int stairSlot = -1;
    int stairIds[] = { 53, 67, 108, 109, 114, 128, 134, 135, 136, 156, 163, 164, 180, 203 };
    for (int stairId : stairIds) {
        stairSlot = InventoryUtil::findItemSlotInHotbar(stairId);
        if (stairSlot != -1) break;
    }

    if (stairSlot == -1) return;

    int oldSlot = player->playerInventory->selectedSlot;
    player->playerInventory->selectedSlot = stairSlot;

    
    for (Actor* actor : targetList) {
        Vec3<float> feetPos = actor->aabbShape->aabb.getCenter();
        feetPos.y = actor->aabbShape->aabb.lower.y;
        BlockPos placePos = feetPos.add(Vec3<float>(0.f, 0.5f, 0.f)).floor().CastTo<int>();

        if (PlayerUtil::tryPlaceBlock(placePos, false, packetPlace)) {
            placeList.push_back(placePos);
        }

        if (!multi) break; // Only place for one target if multi is off
    }

    player->playerInventory->selectedSlot = oldSlot;
}

void StairAura::onLevelRender() {
    for (BlockPos& blockPos : placeList) {
        MCR::drawBox3dFilled(getBlockAABB(blockPos), color, color);
    }
}

AABB StairAura::getBlockAABB(const BlockPos& pos) {
    return AABB(
        Vec3<float>(pos.x, pos.y, pos.z),
        Vec3<float>(pos.x + 1.f, pos.y + 1.f, pos.z + 1.f)
    );
}