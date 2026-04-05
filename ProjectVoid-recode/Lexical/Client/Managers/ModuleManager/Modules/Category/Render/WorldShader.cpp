#include "WorldShader.h"

WorldShaders::WorldShaders() : Module("WorldShaders", "shades blocks around u", Category::RENDER) {
    registerSetting(new SliderSetting<int>("Radius", "Cube radius around player", &radius, 10, 5, 50));
    registerSetting(new ColorSetting("Color", "Color of the cube filter", &cubeColor, UIColor(255, 255, 255, 30)));
}

void WorldShaders::onLevelRender() {
    LocalPlayer* player = Game::getLocalPlayer();
    if (!player) return;

    Vec3<float> playerPos = player->getEyePos();


    Vec3<float> lowerBound = Vec3<float>(
        playerPos.x - radius,
        playerPos.y - radius,
        playerPos.z - radius
    );

    Vec3<float> upperBound = Vec3<float>(
        playerPos.x + radius,
        playerPos.y + radius,
        playerPos.z + radius
    );

    AABB cubeAABB(lowerBound, upperBound);


    MCR::drawBox3dFilled(cubeAABB, cubeColor, UIColor(0, 0, 0, 0), 1.f);
}