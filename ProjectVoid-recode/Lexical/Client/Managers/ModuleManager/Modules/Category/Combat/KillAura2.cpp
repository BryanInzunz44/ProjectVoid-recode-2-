#include "KillAura2.h"
#include "../../../ModuleManager.h"
#include <chrono>
#include <deque>

float antiKillauraRange = 0.f;
bool antiKillaura = false;
bool rotateBody = false;
int offsetY = 5;
bool hitauth = false;
bool raytrace = false;

int vortexMode = 0;
float jitterIntensity = 2.0f;
int patternSamples = 10;
bool dynamicPred = true;
std::deque<Vec3<float>> targetHistory;
Vec2<float> lastRealRot;

float aimSmoothness = 80.0f;
bool precisionHeadshots = true;

KillAura2::KillAura2() : Module("KillAuraOFJA", "WI.HK KillAura with OFJA rotation logic implemented", Category::COMBAT) {
	registerSetting(new SliderSetting<float>("Range", "Range in which targets will be hit", &range, 5.f, 3.f, 40.f));
	registerSetting(new SliderSetting<float>("WallRange", "Range in which targets will be hit through walls", &wallRange, 0.f, 0.f, 40.f));
	registerSetting(new SliderSetting<int>("APS", "Attacks per second", &delayFE, 15, 1, 50));
	registerSetting(new EnumSetting("Rotations", "Rotates to the targets", { "None", "Normal", "Strafe", "Edge" }, &rotMode, 1));
	registerSetting(new EnumSetting("MetaRots", "Rots for metas", { "Normal", "Small" }, &metaRotMode, 0));
	registerSetting(new SliderSetting<int>("Y Offset", "offset the y level", &offsetY, 0, 0, 30));
	registerSetting(new EnumSetting("AimPos", "Aim at body or eyes", { "Body", "Eyes" }, &aimPosMode, 0));
	registerSetting(new BoolSetting("Body Yaw", "Enable body yaw", &rotateBody, true));
	//registerSetting(new BoolSetting("Randomize", "NULL", &randomize, false));
	//registerSetting(new BoolSetting("CA-Compatibility", "Better compatibility with AutoCrystal", &caCompatibility, false));
	registerSetting(new EnumSetting("HitType", "NULL", { "Single", "Multi" }, &hitType, 0));
	registerSetting(new BoolSetting("PacketAttack", "Uses packets to attack", &packetAttack, false));
	registerSetting(new SliderSetting<int>("Packets", "Amount of packets to send", &packetAmount, 1, 1, 20));
	registerSetting(new SliderSetting<int>("HitChance", "NULL", &hitChance, 100, 0, 100));
	registerSetting(new SliderSetting<int>("Hit Attempts", "NULL", &hitAttempts, 1, 1, 20));
	registerSetting(new BoolSetting("HitAuth", "NULL", &hitauth, false));
	//registerSetting(new BoolSetting("Raytrace", "NULL", &raytrace, false));
	registerSetting(new BoolSetting("OFJA", "Method for more consistent dmg", &ofja, false));
	registerSetting(new EnumSetting("Weapon", "Auto switch to best weapon", { "None", "Switch", "Spoof" }, &autoWeaponMode, 0));
	registerSetting(new BoolSetting("Mobs", "Attack Mobs", &includeMobs, false));
	registerSetting(new BoolSetting("EatStop", "StopOnEat", &eatStop, false));
	registerSetting(new BoolSetting("Render", "NULL", &render, false));
	registerSetting(new ColorSetting("Color", "Render Color", &renderColor, renderColor, true, true, [&]() -> bool {
		return render;
		})
	);
	registerSetting(new BoolSetting("Anti Killaura", "Enable Anti Killaura rotation adjustments", &antiKillaura, false));
	registerSetting(new SliderSetting<float>("AntiKA Range", "Range to trigger Anti Killaura predictive rotations", &antiKillauraRange, 2.f, 0.f, 5.f));

	registerSetting(new EnumSetting("OFJA Rots", "Advanced rotation logic", { "Off", "Counteract", "Jitter", "Adapt" }, &vortexMode, 0));
	registerSetting(new SliderSetting<float>("Jitter Intensity", "How much to jitter the aim", &jitterIntensity, 2.0f, 0.5f, 5.0f, [&]() -> bool {
		return vortexMode == 2;
		})
	);
	registerSetting(new SliderSetting<int>("Analyze Time (ticks)", "Ticks to analyze opponent pattern", &patternSamples, 10, 5, 20, [&]() -> bool {
		return vortexMode == 1 || vortexMode == 3;
		})
	);
	registerSetting(new BoolSetting("Dynamic Prediction", "Adjust prediction based on target behavior", &dynamicPred, true));

	registerSetting(new SliderSetting<float>("Smoothness", "Smoothness of aim movements", &aimSmoothness, 80.0f, 0.0f, 100.0f));
	//registerSetting(new BoolSetting("Precision Headshots", "Aim for head at close range", &precisionHeadshots, true));
}

Vec2<float> KillAura2::normAngles(Vec2<float> angle) {
	while (angle.y > 180.0f) angle.y -= 360.0f;
	while (angle.y < -180.0f) angle.y += 360.0f;
	if (angle.x > 89.0f) angle.x = 89.0f;
	if (angle.x < -89.0f) angle.x = -89.0f;
	return angle;
}

std::string KillAura2::getModeText() {
	switch (hitType) {
	case 0: {
		return "Single";
		break;
	}
	case 1: {
		return "Multi";
		break;
	}
	}
	return "NULL";
}

void KillAura2::onDisable() {
	targetList.clear();
	targetHistory.clear();
	shouldRot = false;
	attackCounter = 0;
	accumulatedTime = 0.f;
	strafeAngle = 0.f;
	currentRot = Vec2<float>(0.f, 0.f);
}

void KillAura2::onEnable() {
	attackCounter = 0;
	accumulatedTime = 0.f;
	lastAttackTime = std::chrono::steady_clock::now();
	strafeAngle = 0.f;
	currentRot = Vec2<float>(0.f, 0.f);
	targetHistory.clear();
}

bool KillAura2::sortByDist(Actor* a1, Actor* a2) {
	Vec3<float> lpPos = Game::getLocalPlayer()->getPos();
	return ((a1->getPos().dist(lpPos)) < (a2->getPos().dist(lpPos)));
}

int KillAura2::getBestWeaponSlot(Actor* target) {
	LocalPlayer* localPlayer = Game::getLocalPlayer();
	Container* inventory = localPlayer->playerInventory->container;
	float damage = 0.f;
	int slot = localPlayer->playerInventory->selectedSlot;
	int oldSlot = localPlayer->playerInventory->selectedSlot;
	for (int i = 0; i < 9; i++) {
		localPlayer->playerInventory->selectedSlot = i;
		float currentDamage = localPlayer->calculateAttackDamage(target);
		if (currentDamage > damage) {
			damage = currentDamage;
			slot = i;
		}
		localPlayer->playerInventory->selectedSlot = oldSlot;
	}

	return slot;
}

void KillAura2::Attack(Actor* target) {
	LocalPlayer* localPlayer = Game::getLocalPlayer();
	GameMode* gm = localPlayer->gameMode;

	float distance = localPlayer->getPos().dist(target->getPos());
	int adaptivePackets = packetAmount;

	if (distance < 3.5f) {
		adaptivePackets = packetAmount * 2;
	}
	else if (distance > 10.0f) {
		adaptivePackets = std::max<int>(1, packetAmount / 2);
	}

	const int randomNumber = (int)(rand() % 100);
	if (randomNumber < hitChance) {
		for (int i = 0; i < hitAttempts; i++) {
			if (packetAttack) {
				for (int j = 0; j < adaptivePackets; j++) {
					std::unique_ptr<ItemUseOnActorInventoryTransaction> attackInvTransac = ItemUseOnActorInventoryTransaction::make_unique();
					attackInvTransac->actorRuntimeId = target->getRuntimeIDComponent()->runtimeId.id;
					attackInvTransac->actionType = ItemUseOnActorInventoryTransaction::ActionType::Attack;
					attackInvTransac->slot = localPlayer->playerInventory->selectedSlot;
					attackInvTransac->itemInHand = NetworkItemStackDescriptor(localPlayer->playerInventory->container->getItem(attackInvTransac->slot));
					attackInvTransac->playerPos = localPlayer->getPos();
					attackInvTransac->clickPos = Vec3<float>(0.f, 0.f, 0.f);
					InventoryTransactionPacket itp(std::move(attackInvTransac));
					localPlayer->level->getPacketSender()->send(&itp);
				}
			}
			else {
				gm->attack(target);
			}
		}
	}
	localPlayer->swing();
}

void KillAura2::onNormalTick(LocalPlayer* localPlayer) {
	static std::vector<Actor*> crystalList;
	static AutoCrystal* crystalAura = ModuleManager::getModule<AutoCrystal>();
	Level* level = localPlayer->level;
	BlockSource* region = Game::clientInstance->getRegion();
	crystalList.clear();
	targetList.clear();
	auto now = std::chrono::steady_clock::now();
	float deltaTime = std::chrono::duration<float>(now - lastAttackTime).count();
	lastAttackTime = now;
	accumulatedTime += deltaTime;
	float expectedAttacks = delayFE * accumulatedTime;
	int attacksToDo = static_cast<int>(expectedAttacks);
	if (eatStop && localPlayer->getItemUseDuration() > 0) {
		shouldRot = false;
		return;
	}
	for (auto& entity : level->getRuntimeActorList()) {
		if (entity == nullptr) continue;
		if (WorldUtil::distanceToEntity(localPlayer->getPos(), entity) > range) continue;
		if (entity->getActorTypeComponent()->id == 71) crystalList.push_back(entity);
		if (TargetUtil::isTargetValid(entity, includeMobs)) {
			float rangeCheck = range;
			if (region->getSeenPercent(localPlayer->getEyePos(), entity->aabbShape->aabb) == 0.0f)
				rangeCheck = wallRange;

			if (WorldUtil::distanceToEntity(localPlayer->getPos(), entity) <= rangeCheck)
				targetList.push_back(entity);
		}
	}

	if (hitauth) {
		if (localPlayer && localPlayer->level) {
			auto* hitResult = localPlayer->level->getHitResult();
			if (hitResult) {
				hitResult->type = HitResultType::ENTITY;
			}
		}
	}

	if (raytrace) {
		if (localPlayer && localPlayer->level && !targetList.empty()) {
			auto* hitResult = localPlayer->level->getHitResult();
			Actor* target = targetList[0];

			if (hitResult && target) {
				Vec3<float> eyePos = localPlayer->getEyePos();
				Vec3<float> targetPos = target->getPos();

				hitResult->startPos = eyePos;
				hitResult->endPos = eyePos;
				hitResult->rayDirection = (targetPos - eyePos).normalize();
				hitResult->type = HitResultType::ENTITY;
			}
		}
	}

	if (targetList.empty()) {
		shouldRot = false;
		targetHistory.clear();
		return;
	}

	std::sort(targetList.begin(), targetList.end(), KillAura2::sortByDist);

	if (!targetList.empty()) {
		targetHistory.push_front(targetList[0]->getPos());
		if (targetHistory.size() > patternSamples) {
			targetHistory.pop_back();
		}
	}

	int oldSlot = localPlayer->playerInventory->selectedSlot;

	Vec3<float> aimPos = targetList[0]->getEyePos();
	if (aimPosMode == 0) {
		aimPos.y = targetList[0]->aabbShape->aabb.getCenter().y;
	}

	if (precisionHeadshots) {
		float targetDistance = localPlayer->getPos().dist(targetList[0]->getPos());
		if (targetDistance < 4.0f) {
			aimPos = targetList[0]->getEyePos();
		}
	}

	rotAngle = localPlayer->getEyePos().CalcAngle(aimPos);

	if (dynamicPred && targetHistory.size() > 3) {

		Vec3<float> recentVelocity = targetHistory[0].sub(targetHistory[2]).div(2.0f);

		// Adjust prediction based on velocity consistency
		float speed = recentVelocity.magnitude();
		if (speed > 0.1f) {
			Vec3<float> predictedAimPos = Vec3<float>(
				aimPos.x + (recentVelocity.x * 0.2f),
				aimPos.y + (recentVelocity.y * 0.2f),
				aimPos.z + (recentVelocity.z * 0.2f)
			);
			rotAngle = localPlayer->getEyePos().CalcAngle(predictedAimPos);
		}
	}

	if (randomize)
		rotAngle = rotAngle.add(Vec2<float>(Math::randomFloat(-minY, -maxY), Math::randomFloat(minX, maxX)));
	rotAngle = rotAngle.add(Vec2<float>(-offsetY));

	shouldRot = true;

	// Update strafe angle for strafe modes
	if (rotMode == 3 || rotMode == 4) {
		strafeAngle += 5.f;
		if (strafeAngle >= 360.f) strafeAngle = 0.f;
	}

	const int weaponSlot = getBestWeaponSlot(targetList[0]);
	if (crystalAura->isEnabled() && !crystalAura->placeList.empty() && caCompatibility) return;
	if (attacksToDo > 0) {
		accumulatedTime -= attacksToDo / static_cast<float>(delayFE);
		if (autoWeaponMode != 0) {
			if (localPlayer->playerInventory->selectedSlot != weaponSlot) localPlayer->playerInventory->selectedSlot = weaponSlot;
			if (autoWeaponMode == 2 && PlayerUtil::selectedSlotServerSide != weaponSlot) {
				MobEquipmentPacket mep(localPlayer->getRuntimeIDComponent()->runtimeId, localPlayer->playerInventory->container->getItem(weaponSlot), weaponSlot, weaponSlot);
				level->getPacketSender()->send(&mep);
			}
		}
		for (auto& target : targetList) {
			for (int i = 0; i < attacksToDo; i++) {
				Attack(target);
				attackCounter++;
			}
			if (hitType != 1) break;
		}
		if (autoWeaponMode == 2) {
			if (localPlayer->playerInventory->selectedSlot != oldSlot) localPlayer->playerInventory->selectedSlot = oldSlot;
		}
	}
}

void KillAura2::onUpdateRotation(LocalPlayer* localPlayer) {
	if (!shouldRot || targetList.empty()) return;

	ActorRotationComponent* rotation = localPlayer->rotation;
	ActorHeadRotationComponent* headRot = localPlayer->getActorHeadRotationComponent();
	MobBodyRotationComponent* bodyRot = localPlayer->getMobBodyRotationComponent();

	Actor* target = targetList[0];
	Vec3<float> playerPos = localPlayer->getEyePos();
	Vec3<float> targetPos = target->getPos();

	Vec3<float> aimPos = target->getEyePos();
	if (aimPosMode == 0) aimPos.y = target->aabbShape->aabb.getCenter().y;
	rotAngle = localPlayer->getEyePos().CalcAngle(aimPos);

	if (randomize) rotAngle = rotAngle.add(Vec2<float>(Math::randomFloat(-minY, -maxY), Math::randomFloat(minX, maxX)));
	rotAngle = rotAngle.add(Vec2<float>(-offsetY));

	lastRealRot = rotAngle;


	if (vortexMode > 0 && targetHistory.size() >= 5) {
		switch (vortexMode) {
		case 1: {

			Vec3<float> avgVelocity(0.f, 0.f, 0.f);
			for (size_t i = 1; i < targetHistory.size(); i++) {
				avgVelocity = avgVelocity.add(targetHistory[i - 1].sub(targetHistory[i]));
			}
			avgVelocity = avgVelocity.div(static_cast<float>(targetHistory.size() - 1));


			if (avgVelocity.magnitude() > 0.1f) {

				Vec3<float> orbitCenter = playerPos;

				float orbitRadius = targetPos.sub(orbitCenter).magnitude();
				Vec3<float> toTarget = targetPos.sub(orbitCenter).normalize();


				Vec3<float> perpendicular(-toTarget.z, 0.f, toTarget.x);


				Vec3<float> predictedPos = Vec3<float>(
					targetPos.x + (perpendicular.x * orbitRadius * 0.3f),
					targetPos.y + (perpendicular.y * orbitRadius * 0.3f),
					targetPos.z + (perpendicular.z * orbitRadius * 0.3f)
				);


				rotAngle = normAngles(playerPos.CalcAngle(predictedPos));
			}
			break;
		}

		case 2: {

			float jitterX = Math::randomFloat(-jitterIntensity, jitterIntensity);
			float jitterY = Math::randomFloat(-jitterIntensity * 0.5f, jitterIntensity * 0.5f);
			rotAngle = rotAngle.add(Vec2<float>(jitterX, jitterY));
			break;
		}

		case 3: {

			float distance = targetPos.dist(playerPos);
			if (distance < 3.0f) {

				float jitterX = Math::randomFloat(-jitterIntensity, jitterIntensity);
				float jitterY = Math::randomFloat(-jitterIntensity * 0.5f, jitterIntensity * 0.5f);
				rotAngle = rotAngle.add(Vec2<float>(jitterX, jitterY));
			}
			else {

				Vec3<float> avgVelocity(0.f, 0.f, 0.f);
				for (size_t i = 1; i < targetHistory.size(); i++) {
					avgVelocity = avgVelocity.add(targetHistory[i - 1].sub(targetHistory[i]));
				}
				avgVelocity = avgVelocity.div(static_cast<float>(targetHistory.size() - 1));

				if (avgVelocity.magnitude() > 0.1f) {
					Vec3<float> orbitCenter = playerPos;
					float orbitRadius = targetPos.sub(orbitCenter).magnitude();
					Vec3<float> toTarget = targetPos.sub(orbitCenter).normalize();
					Vec3<float> perpendicular(-toTarget.z, 0.f, toTarget.x);
					Vec3<float> predictedPos = Vec3<float>(
						targetPos.x + (perpendicular.x * orbitRadius * 0.3f),
						targetPos.y + (perpendicular.y * orbitRadius * 0.3f),
						targetPos.z + (perpendicular.z * orbitRadius * 0.3f)
					);
					rotAngle = normAngles(playerPos.CalcAngle(predictedPos));
				}
			}
			break;
		}
		}
	}

	if (metaRotMode == 1) {
		rotAngle = localPlayer->getEyePos().CalcAngle(targetList[0]->getEyePos());
	}


	if (antiKillaura && !targetList.empty()) {
		float distanceXZ = localPlayer->getPos().dist(Vec3<float>(targetList[0]->getPos().x, localPlayer->getPos().y, targetList[0]->getPos().z));
		if (distanceXZ < antiKillauraRange) {
			Actor* target = targetList[0];
			float targetYaw = target->rotation->presentRot.y;
			float predictYaw = targetYaw + 180.0f; // Predict 180 degrees behind
			float predictRad = predictYaw * (PI / 180.0f);
			Vec3<float> targetPos = target->getPos();
			Vec3<float> backwardOffset(-cos(predictRad) * 1.f, 0, -sin(predictRad) * 1.f);
			Vec3<float> backwardPos = Vec3<float>(targetPos.x + backwardOffset.x, targetPos.y + backwardOffset.y, targetPos.z + backwardOffset.z);
			rotAngle = normAngles(localPlayer->getPos().CalcAngle(backwardPos));
			rotation->presentRot.y = rotAngle.y;
			rotation->presentRot.x = rotAngle.x;
			headRot->headYaw = rotAngle.y;
			if (rotateBody) bodyRot->bodyYaw = rotAngle.y;
			return;
		}
	}


	currentRot = normAngles(rotAngle);


	static Vec2<float> lastRot = currentRot;
	if (aimSmoothness < 100.0f) {

		float smoothFactor = aimSmoothness / 100.0f;
		currentRot.x = lastRot.x + (currentRot.x - lastRot.x) * smoothFactor;
		currentRot.y = lastRot.y + (currentRot.y - lastRot.y) * smoothFactor;
	}
	lastRot = currentRot; // Store for next frame

	switch (rotMode) {
	case 0: {
		return;
		break;
	}
	case 1: {
		rotation->presentRot.x = currentRot.x;
		headRot->headYaw = currentRot.y;
		if (rotateBody) bodyRot->bodyYaw = currentRot.y;
		break;
	}
	case 2: {
		rotation->presentRot = currentRot;
		headRot->headYaw = currentRot.y;
		if (rotateBody) bodyRot->bodyYaw = currentRot.y;
		break;
	}
	case 3: {
		if (!targetList.empty()) {
			Actor* target = targetList[0];
			Vec3<float> playerPos = localPlayer->getEyePos();
			Vec3<float> targetPos = target->getPos();

			// Get target hitbox
			AABBShapeComponent* targetAABB = target->aabbShape;
			Vec3<float> targetMin = targetAABB->aabb.lower;
			Vec3<float> targetMax = targetAABB->aabb.upper;
			Vec3<float> targetCenter = targetAABB->aabb.getCenter();


			Vec3<float> toTarget = targetCenter.sub(playerPos);
			float distance = toTarget.magnitude();


			float rad = strafeAngle * (PI / 180.0f);
			Vec3<float> perpendicular(cos(rad), 0.f, sin(rad));


			float halfWidth = (targetMax.x - targetMin.x) * 0.5f;
			float halfHeight = (targetMax.y - targetMin.y) * 0.5f;
			float halfDepth = (targetMax.z - targetMin.z) * 0.5f;

			Vec3<float> edgeOffset(perpendicular.x * halfWidth, perpendicular.y * halfHeight, perpendicular.z * halfDepth);
			Vec3<float> edgePos = targetCenter.add(edgeOffset);


			if (edgePos.x < targetMin.x) edgePos.x = targetMin.x;
			if (edgePos.x > targetMax.x) edgePos.x = targetMax.x;
			if (edgePos.y < targetMin.y) edgePos.y = targetMin.y;
			if (edgePos.y > targetMax.y) edgePos.y = targetMax.y;
			if (edgePos.z < targetMin.z) edgePos.z = targetMin.z;
			if (edgePos.z > targetMax.z) edgePos.z = targetMax.z;


			Vec2<float> edgeRot = playerPos.CalcAngle(edgePos);
			currentRot = normAngles(edgeRot);

			rotation->presentRot.x = currentRot.x;
			rotation->presentRot.y = currentRot.y;
			headRot->headYaw = currentRot.y;
			if (rotateBody) bodyRot->bodyYaw = currentRot.y;
		}
		break;
	}
	}
}

void KillAura2::onSendPacket(Packet* packet, bool& cancel) {
	if (rotMode == 0)
		return;

	if (!shouldRot)
		return;

	if (packet->getId() == PacketID::PlayerAuthInput) {
		PlayerAuthInputPacket* paip = static_cast<PlayerAuthInputPacket*>(packet);
		paip->rotation = currentRot;
		paip->headYaw = currentRot.y;
		if (ofja) {

		}
	}
}

void KillAura2::onLevelRender() {
	if (!render) return;
	if (targetList.empty())
		return;

	Vec3<float> origin = Game::clientInstance->getLevelRenderer()->levelRendererPlayer->realOrigin;

	Actor* target = targetList[0];
	AABBShapeComponent* targetAABBShape = target->aabbShape;
	Vec3<float> targetPos = target->getEyePos();

	if (target->getActorTypeComponent()->id != 319)
		targetPos.y += targetAABBShape->height;

	static float anim = 0.f;
	anim += MCR::deltaTime * 45.f;
	const float coolAnim = 1.f + 1.f * sin((anim / 60.f) * PI);

	targetPos.y -= 1.6f;
	targetPos.y += coolAnim;

	Vec3<float> posList[360];
	for (int i = 0; i < 360; i++) {
		float calcYaw = (i + 90.f) * (PI / 180.f);
		Vec3<float> perm = Vec3<float>(cos(calcYaw) * 0.58f, 0.f, sin(calcYaw) * 0.58f);
		posList[i] = targetPos.add(perm).sub(origin);
	}

	MCR::setColor(UIColor(renderColor.r, renderColor.g, renderColor.b, 5));
	MCR::tessellator->begin(VertextFormat::QUAD);

	static float oldCoolAnim = 1.f;
	oldCoolAnim = Math::lerp(oldCoolAnim, coolAnim, MCR::deltaTime * 5.f);
	float oldY = targetPos.y - coolAnim + oldCoolAnim;

	int quatily = 15;
	int times = 0;
	for (float yAdd = targetPos.y; yAdd != oldY;) {
		for (int i = 0; i < 360; i++) {
			Vec3<float> p1 = posList[i];
			Vec3<float> p2 = posList[(i + 1) % 360];  // loop back to first point when reaching end of list
			Vec3<float> p3 = Vec3<float>(p2.x, yAdd - origin.y, p2.z);      // bottom point of cylinder
			Vec3<float> p4 = Vec3<float>(p1.x, yAdd - origin.y, p1.z);      // bottom point of cylinder

			// Front side
			MCR::tessellator->vertex(p1.x, p1.y, p1.z);
			MCR::tessellator->vertex(p2.x, p2.y, p2.z);
			MCR::tessellator->vertex(p3.x, p3.y, p3.z);
			MCR::tessellator->vertex(p4.x, p4.y, p4.z);

			// Back side
			MCR::tessellator->vertex(p4.x, p4.y, p4.z);
			MCR::tessellator->vertex(p3.x, p3.y, p3.z);
			MCR::tessellator->vertex(p2.x, p2.y, p2.z);
			MCR::tessellator->vertex(p1.x, p1.y, p1.z);

		}

		yAdd = Math::lerp(yAdd, oldY, 0.08f);
		if (times >= quatily)
			break;

		times++;
	}

	MeshHelpers::renderMeshImmediately(MCR::screenCtx, MCR::tessellator, MCR::blendMaterial);

	MCR::setColor(renderColor);
	MCR::tessellator->begin(VertextFormat::LINE_LIST);

	for (int i = 0; i < 360; i++) {
		Vec3<float> p1 = posList[i];
		Vec3<float> p2 = posList[(i + 1) % 360];  // loop back to first point when reaching end of list

		MCR::tessellator->vertex(p1.x, p1.y, p1.z);
		MCR::tessellator->vertex(p2.x, p2.y, p2.z);
	}

	MeshHelpers::renderMeshImmediately(MCR::screenCtx, MCR::tessellator, MCR::blendMaterial);
}