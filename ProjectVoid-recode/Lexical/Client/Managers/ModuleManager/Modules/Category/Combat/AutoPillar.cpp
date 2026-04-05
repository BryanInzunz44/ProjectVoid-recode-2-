#include "AutoPillar.h"

AutoTrap2::AutoTrap2() : Module("AutoPillar", "Support for Anchors", Category::COMBAT) {
    registerSetting(new EnumSetting("Mode", "NULL", { "Normal", "Minimal" }, &mode, 0));
    registerSetting(new SliderSetting<int>("BPT", "Blocks place per tick", &bpt, 1, 1, 10));
    registerSetting(new BoolSetting("AirPlace", "Place on air", &airplace, false));
    registerSetting(new SliderSetting<int>("Head Space", "Amount of head allowance", &headSpace, 0, 0, 3));
    registerSetting(new EnumSetting("Switch Mode", "Switch Type\nNone: Dont switch\nNormal: Switch to end crystal\nSilent: Switches silently\nSpoof: Uses MobEquipmentPackets to switch to end crystal, 'real silent'", { "None", "Normal", "Silent", "Spoof" }, &switchMode, 0));
    registerSetting(new BoolSetting("Packet Place", "Place using packets", &packetPlace, false));
    registerSetting(new BoolSetting("Button", "Places button above and below u", &button, false));

    registerSetting(new BoolSetting("Netherite", "Use Netherite blocks instead of Obsidian", &useNetherite, false));

    registerSetting(new ColorSetting("Color", "Render color for trap", &color, UIColor(255, 255, 255, 40)));
}

void AutoTrap2::onNormalTick(LocalPlayer* localPlayer) {
    if (!localPlayer) return;

    BlockSource* region = Game::clientInstance->getRegion();
    if (!region) return;

    static std::vector<Actor*> targetList;
    static std::vector<BlockPos> buttonList;
    targetList.clear();
    buttonList.clear();
    placeList.clear();

    if (localPlayer->getItemUseDuration() > 0) return;

    for (Actor* actor : localPlayer->level->getRuntimeActorList()) {
        if (!TargetUtil::isTargetValid(actor, false, true, 12.f)) continue;
        if (actor == localPlayer) continue;
        targetList.push_back(actor);
    }

    if (targetList.empty()) return;

    std::sort(targetList.begin(), targetList.end(), TargetUtil::sortByDist);
    Actor* target = targetList.front();
    if (!target) return;

    int blockId = useNetherite ? 65266 : 49;
    int fallbackId = useNetherite ? 49 : -1;
    int trapSlot = InventoryUtil::findItemSlotInHotbar(blockId);
    if (trapSlot == -1 && fallbackId != -1)
        trapSlot = InventoryUtil::findItemSlotInHotbar(fallbackId);
    if (trapSlot == -1) return;

    int buttonSlot = InventoryUtil::findItemSlotInHotbar(143);

    Vec3<float> feetPos = target->aabbShape->aabb.getCenter();
    feetPos.y = target->aabbShape->aabb.lower.y;
    BlockPos actorPos = feetPos.add(Vec3<float>(0.f, 0.5f, 0.f)).floor().CastTo<int>();

    int xStart = -1, zStart = -1, xEnd = 1, zEnd = 1;

    if (mode == 0) { // Normal
        for (int x = xStart; x <= xEnd; x++) {
            for (int z = zStart; z <= zEnd; z++) {
                if ((x == xStart && z == zStart) || (x == xStart && z == zEnd) ||
                    (x == xEnd && z == zEnd) || (x == xEnd && z == zStart)) continue;

                for (int y = 0; y < 3 + headSpace; y++) {
                    BlockPos pos = actorPos.add(BlockPos(x, y, z));

                    if (pos.y >= actorPos.y + 2) continue;

                    if (WorldUtil::getBlock(pos)->blockLegacy->canBeBuiltOver(region, pos) &&
                        PlayerUtil::canPlaceBlock(pos, airplace))
                        placeList.push_back(pos);
                }

                BlockPos below = actorPos.add(BlockPos(x, -1, z));

                if (PlayerUtil::canPlaceBlock(below, airplace))
                    placeList.push_back(below);

                // if (PlayerUtil::canPlaceBlock(above, airplace)) placeList.push_back(above);
                // if (button && PlayerUtil::canPlaceBlock(above.sub(0, 1, 0), airplace))
                //     buttonList.push_back(above.sub(0, 1, 0));
            }
        }
    }
    else { // Minimal
        for (int i = 0; i < 3; i++) {
            BlockPos support(actorPos.x + 1, actorPos.y + i, actorPos.z);
            if (PlayerUtil::canPlaceBlock(support, airplace))
                placeList.push_back(support);
        }
    }

    int oldSlot = InventoryUtil::getSelectedSlot();

    if (!placeList.empty()) {
        std::sort(placeList.begin(), placeList.end(), [localPlayer](const BlockPos& a1, const BlockPos& a2) {
            Vec3<float> feetPos = localPlayer->aabbShape->aabb.getCenter();
            feetPos.y = localPlayer->aabbShape->aabb.lower.y;
            return WorldUtil::distanceToBlock(feetPos, a1) < WorldUtil::distanceToBlock(feetPos, a2);
            });

        if (switchMode != 0) {
            if (switchMode == 1 || switchMode == 2)
                InventoryUtil::switchSlot(trapSlot);
            if (switchMode == 3 && PlayerUtil::selectedSlotServerSide != trapSlot)
                InventoryUtil::sendMobEquipment(trapSlot);
        }

        int placed = 0;
        for (BlockPos& blockPos : placeList) {
            if (PlayerUtil::tryPlaceBlock(blockPos, airplace, packetPlace)) {
                fadeList[blockPos] = 1.f;
                placed++;
            }
            if (placed >= bpt) break;
        }
    }

    if (button && !buttonList.empty()) {
        if (switchMode != 0) {
            if (switchMode == 1 || switchMode == 2)
                InventoryUtil::switchSlot(buttonSlot);
            if (switchMode == 3 && PlayerUtil::selectedSlotServerSide != buttonSlot)
                InventoryUtil::sendMobEquipment(buttonSlot);
        }

        for (BlockPos& blockPos : buttonList)
            PlayerUtil::tryPlaceBlock(blockPos, airplace, packetPlace);
    }

    if (switchMode == 2 || switchMode == 1)
        InventoryUtil::switchSlot(oldSlot);
    else if (switchMode == 3)
        InventoryUtil::sendMobEquipment(oldSlot);

    oldSlot = -1;
}


void AutoTrap2::onLevelRender() {
    for (BlockPos& blockPos : placeList) {
        MCR::drawBox3dFilled(getBlockAABB(blockPos), color, color);
    }

    for (auto it = fadeList.begin(); it != fadeList.end(); ) {
        if (it->second > 0.f) {
            MCR::drawBox3dFilled(
                getBlockAABB(it->first),
                UIColor(color.r, color.g, color.b, (int)(color.a * it->second)),
                UIColor(color.r, color.g, color.b, (int)(color.a * it->second))
            );
            it->second -= MCR::deltaTime * 1.5f;
            it++;
        }
        else {
            it = fadeList.erase(it);
        }
    }
}
