#include "AnchorAssist.h"
#include <cmath>
#include "../../../ModuleManager.h"

AnchorHelper::AnchorHelper()
    : Module("AnchorAssist", "Explodes all respawn anchors in range", Category::COMBAT) {

    range = 5;
    delay = 5;

    registerSetting(new SliderSetting<int>("Range", "Max distance to search for anchors", &range, range, 1, 12));
    registerSetting(new SliderSetting<int>("Delay", "Delay between explosions (in ticks)", &delay, delay, 0, 40));
    registerSetting(new SliderSetting<int>("Attempts", "How many times u wanna try to explode", &attempts, attempts, 1, 20));
}

void AnchorHelper::onNormalTick(LocalPlayer* localPlayer) {
    if (!localPlayer || !localPlayer->gameMode)
        return;

    static auto* killAura = ModuleManager::getModule<KillAura>();
    if (killAura && killAura->isEnabled()) {
    }

    if (tickDelay > 0) {
        tickDelay--;
        return;
    }

    const int anchorId = 527;
    Vec3<float> playerPos = localPlayer->getPos();

    std::vector<BlockPos> anchors;

    for (int x = -range; x <= range; ++x) {
        for (int y = -range; y <= range; ++y) {
            for (int z = -range; z <= range; ++z) {
                BlockPos pos(
                    static_cast<int>(std::floor(playerPos.x)) + x,
                    static_cast<int>(std::floor(playerPos.y)) + y,
                    static_cast<int>(std::floor(playerPos.z)) + z
                );

                Block* block = WorldUtil::getBlock(pos);
                if (!block || !block->blockLegacy) continue;
                if (block->blockLegacy->blockId != anchorId) continue;

                anchors.push_back(pos);
            }
        }
    }

    if (anchors.empty())
        return;

    uint8_t oldSlot = InventoryUtil::getSelectedSlot();

    static std::vector<int> swordIDs = { 622, 276, 267, 272, 268, 325, 625, 326, 562 };
    int swordSlot = -1;

    for (int id : swordIDs) {
        swordSlot = InventoryUtil::findItemSlotInHotbar(id);
        if (swordSlot != -1) break;
    }

    if (swordSlot != -1)
        InventoryUtil::switchSlot(swordSlot);

    //for (const auto& pos : anchors)
        //localPlayer->gameMode->buildBlock(pos, 1, false);
    //idk js testing
    for (int i = 0; i < attempts; ++i) {
        for (const auto& pos : anchors)
            localPlayer->gameMode->buildBlock(pos, 1, false);
    }

    InventoryUtil::switchSlot(oldSlot);

    tickDelay = delay;
}