#pragma once
#include "../../ModuleBase/Module.h"


class ViewModel : public Module {
public:
    
    Vec3<float> mhTrans = { 0.f, 0.f, 0.f };
    Vec3<float> mhScale = { 1.f, 1.f, 1.f };

    Vec3<float> ohTrans = { 0.f, 0.f, 0.f };
    Vec3<float> ohScale = { 1.f, 1.f, 1.f };

    
    Vec3<float> eatTrans = { 0.f, 0.f, 0.f };
    Vec3<float> eatScale = { 1.f, 1.f, 1.f };

    
    bool Reset = false;
    bool NoEatBob = false;
    bool Eating = false;

    
    glm::mat4x4 oldMatrix{};

public:
    ViewModel();
    ~ViewModel();

    
    void onEnable() override;
    void onDisable() override;
    void onClientTick() override;
    void onNormalTick(LocalPlayer*) override;
    void onLevelRender() override;

private:
    
    void installSettings();
    bool isEatingNow();

    
    void tryLocateNoEat();
    void applyNoEat();
    void restoreEat();

    
    static inline void* sNoEatAddr = nullptr;
    static inline uint8_t sOg5[5]{};
    static inline bool sOgSaved = false;
    static inline bool sPatched = false;
};
