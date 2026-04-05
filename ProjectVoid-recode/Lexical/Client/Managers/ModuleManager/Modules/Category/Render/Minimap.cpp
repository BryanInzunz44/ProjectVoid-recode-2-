#include "Minimap.h"
#include <cmath>

#ifndef PI
#define PI 3.14159265359f
#endif

Minimap::Minimap() : Module("Minimap", "Displays a 2D map of the surroundings", Category::RENDER) {
	registerSetting(new SliderSetting<float>("X", "Screen X Position", &mX, mX, 0.f, 500.f));
	registerSetting(new SliderSetting<float>("Y", "Screen Y Position", &mY, mY, 0.f, 500.f));
	registerSetting(new SliderSetting<float>("Size", "Width/Height of the map", &mSize, mSize, 50.f, 300.f));
	registerSetting(new SliderSetting<float>("Radius", "Blocks to show in each direction", &mRadius, mRadius, 8.f, 64.f));
	registerSetting(new SliderSetting<float>("Opacity", "Background opacity", &mOpacity, mOpacity, 0.0f, 1.f));
	registerSetting(new BoolSetting("Rotate", "Rotates map with player view", &mRotate, mRotate));
	registerSetting(new BoolSetting("Circle", "Circular map shape", &mCircle, mCircle));
}

UIColor Minimap::getBlockColor(Block* block) {
	if (!block || !block->blockLegacy) return UIColor(0, 0, 0, 0);

	// Read mce::Color from BlockLegacy + 0x18C (Same offset used in AutoMapart)
	mce::Color itemColor = *(mce::Color*)((uintptr_t)block->blockLegacy + 0x18C);

	// Ignore fully transparent or near-transparent blocks
	if (itemColor.a < 0.1f) return UIColor(0, 0, 0, 0);

	return ColorUtil::toUIColor(itemColor);
}

void Minimap::onMCRender(MinecraftUIRenderContext* ctx) {
	LocalPlayer* localPlayer = Game::getLocalPlayer();
	// Check pointers based on your HUD.cpp implementation logic
	if (!localPlayer || !localPlayer->rotation) return;

	// --- 1. Draw Background ---
	Vec4<float> bgRect(mX, mY, mX + mSize, mY + mSize);
	MCR::fillRectangle(bgRect, UIColor(0, 0, 0, (uint8_t)(mOpacity * 255)));

	// --- 2. Setup Variables ---
	Vec3<float> playerPos = localPlayer->getPos();
	
	// FIX: Use rotation->presentRot as seen in HUD.cpp
	float playerYaw = localPlayer->rotation->presentRot.y;

	Vec2<float> center(mX + mSize / 2.f, mY + mSize / 2.f);
	float pixelSize = mSize / (mRadius * 2.f);
	int radiusInt = (int)mRadius;

	float rad = 0.f;
	float cosRad = 1.f;
	float sinRad = 0.f;

	if (mRotate) {
		rad = (playerYaw + 90.f) * (PI / 180.f);
		cosRad = std::cos(rad);
		sinRad = std::sin(rad);
	}

	// --- 3. Iterate Surroundings ---
	for (int x = -radiusInt; x <= radiusInt; x++) {
		for (int z = -radiusInt; z <= radiusInt; z++) {

			int worldX = (int)std::floor(playerPos.x) + x;
			int worldZ = (int)std::floor(playerPos.z) + z;
			int worldY = (int)std::floor(playerPos.y);

			UIColor finalColor = UIColor(0, 0, 0, 0);

			// Scan from head height downwards to find the surface
			for (int yOffset = 4; yOffset >= -5; yOffset--) {
				BlockPos bPos(worldX, worldY + yOffset, worldZ);
				Block* block = WorldUtil::getBlock(bPos);

				if (!block || !block->blockLegacy) continue;

				// FIX: Removed dependency on 'material'. 
				// Just check if ID is not 0 (Air) and color has alpha.
				if (block->blockLegacy->blockId != 0) {
					UIColor c = getBlockColor(block);
					if (c.a > 0) {
						finalColor = c;
						break; // Found the top-most visible block
					}
				}
			}

			if (finalColor.a == 0) continue;

			// --- Map Transformation ---
			float drawX, drawY;

			if (mRotate) {
				float rotX = (float)x * cosRad - (float)z * sinRad;
				float rotZ = (float)x * sinRad + (float)z * cosRad;

				drawX = center.x + rotX * pixelSize;
				drawY = center.y + rotZ * pixelSize;
			}
			else {
				drawX = center.x + (float)x * pixelSize;
				drawY = center.y + (float)z * pixelSize;
			}

			// Center the pixel
			drawX -= pixelSize / 2.f;
			drawY -= pixelSize / 2.f;

			// Check Bounds (Square)
			if (drawX < mX || drawX > mX + mSize || drawY < mY || drawY > mY + mSize) continue;

			// Check Bounds (Circle)
			if (mCircle) {
				float dx = drawX + (pixelSize / 2.f) - center.x;
				float dy = drawY + (pixelSize / 2.f) - center.y;
				if ((dx * dx + dy * dy) > ((mSize / 2.f) * (mSize / 2.f))) continue;
			}

			MCR::fillRectangle(Vec4<float>(drawX, drawY, drawX + pixelSize, drawY + pixelSize), finalColor);
		}
	}

	// --- 4. Draw Player Marker ---
	float pSize = 3.f;
	MCR::fillRectangle(Vec4<float>(center.x - pSize, center.y - pSize, center.x + pSize, center.y + pSize), UIColor(255, 0, 0, 255));

	// Optional: Border
	MCR::drawQuad(Vec2<float>(mX, mY), Vec2<float>(mX + mSize, mY), Vec2<float>(mX + mSize, mY + mSize), Vec2<float>(mX, mY + mSize), UIColor(255, 255, 255, 255));
}