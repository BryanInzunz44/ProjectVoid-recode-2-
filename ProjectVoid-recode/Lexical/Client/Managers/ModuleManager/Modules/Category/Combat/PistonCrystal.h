#pragma once
#include "../../ModuleBase/Module.h"

class PistonCrystal : public Module {
private:
    enum class Stage {
        Searching,
        Support,
        PistonRotate, // New stage to ensure rotation is sent
        PistonPlace,
        Crystal,
        Redstone,
        Break,
        Reset
    };

    struct PlacementInfo {
        bool valid = false;
        BlockPos targetPos;
        BlockPos crystalPos;
        BlockPos pistonPos;
        BlockPos redstonePos;
        BlockPos crystalSupport;
        BlockPos pistonSupport;
        float pistonYaw = 0.f;
    };

    // Settings
    float range = 5.f;
    bool rotate = true;
    bool packetPlace = true;
    bool support = true;
    bool autoBreak = true;
    bool selfTest = false;

    // Switch Settings: 0=None, 1=Normal, 2=Silent
    int switchMode = 2;

    // Delays
    int placeDelay = 1;
    int breakDelay = 1;
    int actionTimer = 0;

    // State
    Stage stage = Stage::Searching;
    PlacementInfo currentPlace;
    bool isRotating = false;
    Vec2<float> targetRot = { 0.f, 0.f };
    int oldSlot = -1;
    Actor* currentTarget = nullptr;

    // Item IDs
    const int idObsidian = 49;
    const int idCrystal = 758;
    const int idPiston = 33;
    const int idStickyPiston = 29;
    const int idRedstoneBlock = 152;
    const int idRedstoneTorch = 76;
    const int idCrystalEntity = 71;

public:
    PistonCrystal();
    virtual void onEnable() override;
    virtual void onDisable() override;
    virtual void onNormalTick(LocalPlayer* lp) override;
    virtual void onSendPacket(Packet* packet, bool& cancel) override;
    virtual void onLevelRender() override;
    virtual std::string getModeText() override { return "Beta"; }

private:
    void reset();
    int getSlot(int id);

    // Switching helpers
    void performSwitch(int slot);
    void performRestore();

    bool isAir(const BlockPos& pos);
    bool canPlace(const BlockPos& pos);

    void findTarget(LocalPlayer* lp);
    bool scanForPlacement(LocalPlayer* lp, Actor* target);

    // Action wrappers
    bool placeBlock(LocalPlayer* lp, const BlockPos& pos, int slot);
    bool placeCrystal(LocalPlayer* lp, const BlockPos& pos, int slot);
    void breakCrystal(LocalPlayer* lp);
};