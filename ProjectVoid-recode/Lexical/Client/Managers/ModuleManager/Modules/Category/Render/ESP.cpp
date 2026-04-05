#include "ESP.h"

ESP::ESP() : Module("ESP", "Highlights player/entity", Category::RENDER) {
	registerSetting(new ColorSetting("Color", "NULL", &color, UIColor(255, 255, 255), false));
	registerSetting(new SliderSetting<int>("Alpha", "NULL", &alpha, 40, 0, 255));
	registerSetting(new SliderSetting<int>("LineAlpha", "NULL", &lineAlpha, 135, 0, 255));
	registerSetting(new BoolSetting("Mobs", "NULL", &mobs, false));
	registerSetting(new BoolSetting("Items", "NULL", &items, false));
	registerSetting(new BoolSetting("Arrows", "Shows direction to entities", &arrows, false));
}

void ESP::onLevelRender() {
	LocalPlayer* localPlayer = Game::getLocalPlayer();
	for (auto& entity : localPlayer->level->getRuntimeActorList()) {
		uint32_t entityId = entity->getActorTypeComponent()->id;
		if (TargetUtil::isTargetValid(entity, mobs) || (items && entityId == 64)) {
			Vec3<float> entityEyePos = entity->getEyePos();
			AABBShapeComponent* entityAABBShape = entity->aabbShape;

			AABB aabbRender;
			float lowerOffsetY = 0.f;
			if (entityId == 319)
				lowerOffsetY = 1.6f;
			if (entity->getActorTypeComponent()->id != 319) {
				aabbRender.lower = entityEyePos.sub(Vec3<float>(entityAABBShape->width / 2.f, lowerOffsetY, entityAABBShape->width / 2.f));
				aabbRender.upper = aabbRender.lower.add(Vec3<float>(entityAABBShape->width, entityAABBShape->height, entityAABBShape->width));
			}
			else {
				aabbRender.lower = entityEyePos.sub(Vec3<float>(0.6f / 2.f, lowerOffsetY, 0.6f / 2.f));
				aabbRender.upper = aabbRender.lower.add(Vec3<float>(0.6f, entityAABBShape->height, 0.6f));
			}
			MCR::drawBox3dFilled(aabbRender, UIColor(color.r, color.g, color.b, alpha), UIColor(color.r, color.g, color.b, lineAlpha));
		}
	}
}
void ESP::onD2DRender() {
	if (!arrows) return;

	LocalPlayer* localPlayer = Game::getLocalPlayer();
	if (!localPlayer || !localPlayer->level) return;

	Vec2<float> center = D2D::getWindowSize();
	center.x /= 2.f;
	center.y /= 2.f;
	float radius = 67.f;

	for (auto& entity : localPlayer->level->getRuntimeActorList()) {
		// Strict filter: No items (ID 64).
		if (entity->getActorTypeComponent()->id == 64) continue;
		
		// Mobs/Players check
		if (!TargetUtil::isTargetValid(entity, mobs)) continue;
		if (entity == localPlayer) continue;

		Vec3<float> pos = entity->getPos();
		Vec3<float> myPos = localPlayer->getPos();

		float diffX = pos.x - myPos.x;
		float diffZ = pos.z - myPos.z;

		// Calculate angle to entity
		float angle = atan2(diffZ, diffX) * 180.f / 3.14159f;
		float yaw = localPlayer->rotation->presentRot.y;
		float finalAngle = angle - yaw + 180.f;
		float rad = finalAngle * 3.14159f / 180.f;

		// Calculate position on circumference
		float arrowRadius = radius; // 100.f
		float arrowSize = 8.f; 
		
		Vec2<float> arrowCenter(
			center.x + cos(rad) * arrowRadius,
			center.y + sin(rad) * arrowRadius
		);

		// Calculate triangle vertices relative to arrowCenter
		// Tip pointing outwards (direction of rad)
		Vec2<float> p1(
			arrowCenter.x + cos(rad) * arrowSize,
			arrowCenter.y + sin(rad) * arrowSize
		);

		// Back corners
		// 150 degrees from forward direction for a nice triangle shape
		float radLeft = rad + (120.f * 3.14159f / 180.f);
		float radRight = rad - (120.f * 3.14159f / 180.f);

		Vec2<float> p2(
			arrowCenter.x + cos(radLeft) * arrowSize,
			arrowCenter.y + sin(radLeft) * arrowSize
		);

		Vec2<float> p3(
			arrowCenter.x + cos(radRight) * arrowSize,
			arrowCenter.y + sin(radRight) * arrowSize
		);

		D2D::fillRoundedTriangle(p1, p2, p3, UIColor(color.r, color.g, color.b, 255), 2.f);
	}
}
