#pragma once
#include "../../ModuleBase/Module.h"

class WorldShaders : public Module {
public:
    WorldShaders();
    void onLevelRender();

private:
    int radius = 10;
    UIColor cubeColor;
};