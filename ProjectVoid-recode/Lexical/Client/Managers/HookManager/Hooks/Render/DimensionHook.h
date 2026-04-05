#pragma once
#include "../FuncHook.h"



class Dimension;

class DimensionHook : public FuncHook {
private:
    using func_t = float(__thiscall*)(Dimension*, int, float);
    static inline func_t oFunc;

    static float getTimeOfDayCallback(Dimension* _this, int a2, float a3) {
        static TimeChanger* timeChangerMod = ModuleManager::getModule<TimeChanger>();

        if (timeChangerMod && timeChangerMod->isEnabled()) {
            return timeChangerMod->time;
        }

        return oFunc(_this, a2, a3);
    }

public:
    DimensionHook() {
        OriginFunc = (void*)&oFunc;
        func = (void*)&getTimeOfDayCallback;
    }
};