#include "PistonCrystal.h"

PistonCrystal::PistonCrystal() : Module("PistonCrystal", "Pushes crystals into enemies", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Range", "Range", &range, 5.f, 2.f, 8.f));
    registerSetting(new EnumSetting("Switch", "Switch mode", { "None", "Normal", "Silent" }, &switchMode, 2));
    registerSetting(new BoolSetting("Packet", "Packet Place", &packetPlace, true));
    registerSetting(new BoolSetting("Rotate", "Rotate", &rotate, true));
    registerSetting(new BoolSetting("Support", "Support", &support, true));
    registerSetting(new BoolSetting("AutoBreak", "Auto Break", &autoBreak, true));
    registerSetting(new BoolSetting("Self", "Self Test", &selfTest, false));

    registerSetting(new SliderSetting<int>("Place Delay", "Place Delay", &placeDelay, 1, 0, 10));
    registerSetting(new SliderSetting<int>("Break Delay", "Break Delay", &breakDelay, 1, 0, 10));
}

void PistonCrystal::onEnable() {
    reset();
}

void PistonCrystal::onDisable() {
    performRestore();
    reset();
}

void PistonCrystal::reset() {
    stage = Stage::Searching;
    actionTimer = 0;
    currentPlace = {};
    isRotating = false;
    oldSlot = -1;
    currentTarget = nullptr;
}

int PistonCrystal::getSlot(int id) {
    int s = InventoryUtil::findItemSlotInHotbar(id);
    if (s == -1 && id == idPiston) s = InventoryUtil::findItemSlotInHotbar(idStickyPiston);
    if (s == -1 && id == idRedstoneBlock) s = InventoryUtil::findItemSlotInHotbar(idRedstoneTorch);
    return s;
}

void PistonCrystal::performSwitch(int slot) {
    if (slot == -1) return;
    LocalPlayer* lp = Game::getLocalPlayer();
    if (!lp) return;

    // Save old slot if not already saved
    if (oldSlot == -1) oldSlot = lp->playerInventory->selectedSlot;

    if (switchMode == 1) { // Normal
        InventoryUtil::switchSlot(slot);
    }
    else if (switchMode == 2) { // Silent
        // For silent, we perform a quick switch, place, then restore in performRestore
        InventoryUtil::switchSlot(slot);
    }
}

void PistonCrystal::performRestore() {
    if (oldSlot == -1) return;

    // Only restore if Silent mode or if we force it
    if (switchMode == 2) {
        InventoryUtil::switchSlot(oldSlot);
    }
    // Normal mode keeps the item held

    oldSlot = -1;
}

bool PistonCrystal::isAir(const BlockPos& pos) {
    Block* b = WorldUtil::getBlock(pos);
    if (!b || !b->blockLegacy) return true;
    int id = b->blockLegacy->blockId;
    return id == 0 || id == 6 || id == 31; // Air, sapling, tall grass
}

bool PistonCrystal::canPlace(const BlockPos& pos) {
    return isAir(pos);
}

void PistonCrystal::findTarget(LocalPlayer* lp) {
    if (selfTest) {
        currentTarget = lp;
        return;
    }

    if (currentTarget && !TargetUtil::isTargetValid(currentTarget, false, true, range)) currentTarget = nullptr;

    if (!currentTarget) {
        float bestDist = range;
        for (auto* actor : lp->level->getRuntimeActorList()) {
            if (TargetUtil::isTargetValid(actor, false, true, range)) {
                float d = lp->getPos().dist(actor->getPos());
                if (d < bestDist) {
                    bestDist = d;
                    currentTarget = actor;
                }
            }
        }
    }
}

bool PistonCrystal::scanForPlacement(LocalPlayer* lp, Actor* target) {
    AABB aabb = target->aabbShape->aabb;
    Vec3<float> feet = aabb.getCenter();
    feet.y = aabb.lower.y;

    // Head Position (Feet + 1)
    BlockPos headPos = feet.add(0, 1.5f, 0).floor().CastTo<int>();

    struct Dir { int x, z; };
    Dir dirs[] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };

    for (auto& d : dirs) {
        // [Target] [Crystal] [Piston]
        BlockPos crystal = headPos.add(d.x, 0, d.z);
        BlockPos piston = headPos.add(d.x * 2, 0, d.z * 2);

        if (!isAir(crystal) || !isAir(piston)) continue;

        BlockPos cSup = crystal.add(0, -1, 0);
        BlockPos pSup = piston.add(0, -1, 0);
        bool needCSup = isAir(cSup);
        bool needPSup = isAir(pSup);

        if (!support && (needCSup || needPSup)) continue;
        if (needCSup && !isAir(cSup)) continue;
        if (needPSup && !isAir(pSup)) continue;

        BlockPos redstone;
        bool foundRedstone = false;

        BlockPos rOffs[] = {
             {0, 1, 0}, {0, -1, 0},
             {d.x, 0, d.z}, // Behind
             {d.z, 0, d.x}, // Right
             {-d.z, 0, -d.x} // Left
        };

        for (auto& ro : rOffs) {
            BlockPos rp = piston.add(ro);
            if (rp == crystal) continue;
            if (rp == pSup && needPSup) continue;
            if (isAir(rp)) {
                redstone = rp;
                foundRedstone = true;
                break;
            }
        }

        if (!foundRedstone) continue;

        currentPlace.valid = true;
        currentPlace.targetPos = headPos;
        currentPlace.crystalPos = crystal;
        currentPlace.pistonPos = piston;
        currentPlace.redstonePos = redstone;
        currentPlace.crystalSupport = needCSup ? cSup : BlockPos(0, -100, 0);
        currentPlace.pistonSupport = needPSup ? pSup : BlockPos(0, -100, 0);

        // Yaw Calculation:
        // Piston at P, Crystal at C. Piston must face C.
        // Piston places facing Player. Player must look from C to P.
        Vec3<float> cC = crystal.CastTo<float>().add(0.5f, 0.5f, 0.5f);
        Vec3<float> pC = piston.CastTo<float>().add(0.5f, 0.5f, 0.5f);
        currentPlace.pistonYaw = cC.CalcAngle(pC).y;

        return true;
    }
    return false;
}

bool PistonCrystal::placeBlock(LocalPlayer* lp, const BlockPos& pos, int slot) {
    if (slot == -1) return false;
    performSwitch(slot);
    bool s = PlayerUtil::tryPlaceBlock(pos, true, packetPlace);
    performRestore();
    return s;
}

bool PistonCrystal::placeCrystal(LocalPlayer* lp, const BlockPos& pos, int slot) {
    if (slot == -1) return false;
    performSwitch(slot);
    // Build on the support block
    BlockPos sup = pos.add(0, -1, 0);
    lp->gameMode->buildBlock(sup, 1, false);
    performRestore();
    return true;
}

void PistonCrystal::breakCrystal(LocalPlayer* lp) {
    AABB box(currentPlace.crystalPos.CastTo<float>(), currentPlace.crystalPos.CastTo<float>().add(1.f, 2.f, 1.f));
    box.lower = box.lower.sub(0.1f);
    box.upper = box.upper.add(0.1f);

    for (auto* actor : lp->level->getRuntimeActorList()) {
        if (actor->getActorTypeComponent()->id == idCrystalEntity) {
            if (actor->aabbShape->aabb.intersects(box)) {
                lp->gameMode->attack(actor);
                lp->swing();
                break;
            }
        }
    }
}

void PistonCrystal::onNormalTick(LocalPlayer* lp) {
    if (!lp || !lp->level) return;

    if (stage == Stage::Searching) {
        findTarget(lp);
        if (currentTarget) {
            if (scanForPlacement(lp, currentTarget)) {
                stage = Stage::Support;
                actionTimer = 0;
            }
        }
        return;
    }

    if (actionTimer > 0) {
        actionTimer--;
        return;
    }

    switch (stage) {
    case Stage::Support: {
        bool placed = false;
        if (support) {
            if (currentPlace.crystalSupport.y > -50)
                if (placeBlock(lp, currentPlace.crystalSupport, getSlot(idObsidian))) placed = true;
            if (currentPlace.pistonSupport.y > -50)
                if (placeBlock(lp, currentPlace.pistonSupport, getSlot(idObsidian))) placed = true;
        }
        if (placed) {
            actionTimer = placeDelay;
        }
        // Always move to PistonRotate next. If supports already existed, we just move on.
        stage = Stage::PistonRotate;
        break;
    }
    case Stage::PistonRotate: {
        // Set rotation and wait 1 tick for packet to send
        targetRot.y = currentPlace.pistonYaw;
        targetRot.x = 0.f;
        isRotating = true;

        stage = Stage::PistonPlace;
        // No delay here, just wait for next tick natural cycle
        break;
    }
    case Stage::PistonPlace: {
        // Rotate flag is still true, so packet is being sent every tick
        if (placeBlock(lp, currentPlace.pistonPos, getSlot(idPiston))) {
            actionTimer = placeDelay;
            stage = Stage::Crystal;
        }
        else {
            reset();
        }
        break;
    }
    case Stage::Crystal: {
        isRotating = false;
        if (placeCrystal(lp, currentPlace.crystalPos, getSlot(idCrystal))) {
            actionTimer = placeDelay;
            stage = Stage::Redstone;
        }
        else {
            reset();
        }
        break;
    }
    case Stage::Redstone: {
        if (placeBlock(lp, currentPlace.redstonePos, getSlot(idRedstoneBlock))) {
            actionTimer = breakDelay;
            stage = Stage::Break;
        }
        else {
            reset();
        }
        break;
    }
    case Stage::Break: {
        if (autoBreak) breakCrystal(lp);
        stage = Stage::Reset;
        actionTimer = 2;
        break;
    }
    case Stage::Reset: {
        reset();
        break;
    }
    }
}

void PistonCrystal::onSendPacket(Packet* packet, bool& cancel) {
    if (!rotate || !isRotating) return;
    if (packet->getId() == PacketID::PlayerAuthInput) {
        auto* p = (PlayerAuthInputPacket*)packet;
        p->rotation = targetRot;
        p->headYaw = targetRot.y;
    }
}

void PistonCrystal::onLevelRender() {
    if (!currentPlace.valid || stage == Stage::Searching) return;

    MCR::drawBox3dFilled(AABB(currentPlace.pistonPos.CastTo<float>(), currentPlace.pistonPos.CastTo<float>().add(1.f)), UIColor(100, 100, 100, 100), UIColor(100, 100, 100, 255));
    MCR::drawBox3dFilled(AABB(currentPlace.crystalPos.CastTo<float>(), currentPlace.crystalPos.CastTo<float>().add(1.f)), UIColor(255, 0, 255, 100), UIColor(255, 0, 255, 255));
    MCR::drawBox3dFilled(AABB(currentPlace.redstonePos.CastTo<float>(), currentPlace.redstonePos.CastTo<float>().add(1.f)), UIColor(255, 0, 0, 100), UIColor(255, 0, 0, 255));

    if (support) {
        if (currentPlace.crystalSupport.y > -50)
            MCR::drawBox3dFilled(AABB(currentPlace.crystalSupport.CastTo<float>(), currentPlace.crystalSupport.CastTo<float>().add(1.f)), UIColor(0, 0, 255, 60), UIColor(0, 0, 255, 255));
        if (currentPlace.pistonSupport.y > -50)
            MCR::drawBox3dFilled(AABB(currentPlace.pistonSupport.CastTo<float>(), currentPlace.pistonSupport.CastTo<float>().add(1.f)), UIColor(0, 0, 255, 60), UIColor(0, 0, 255, 255));
    }
}