#include "AutoCrystal.h"

bool breakSwing = true;
bool idPredictSwing = true;

AutoCrystal::AutoCrystal() : Module("AutoCrystal", "Automatically Places and Breaks End Crystals", Category::COMBAT) {
	// Targeting
	registerSetting(new SliderSetting<float>("Target Range", "Max distance to consider a player a valid target", &targetRange, 12.f, 1.f, 20.f));
	registerSetting(new EnumSetting("Priority", "Target priority", { "Distance", "Damage" }, &priority, 0));
	registerSetting(new EnumSetting("WhileEating", "What actions to allow while eating", { "None", "Attack", "Place", "Both" }, &whileEating, 0));
	registerSetting(new BoolSetting("Compatibility", "Better compatibility with KA", &requireWeapon, false));

	// Breaking
	registerSetting(new BoolSetting("AutoBreak", "Break end crystals", &explode, true));
	registerSetting(new BoolSetting("Smart", "prevent excessive attacks", &inhibit, true, [&]() { return explode; }));
	registerSetting(new SliderSetting<float>("Break Delay", "Delay between breaks (ticks)", &breakDelay, 0.01, 0.00, 20.00, [&]() { return explode; }));
	registerSetting(new SliderSetting<float>("Break Range", "Max break range", &breakRange, 6.f, 1.f, 12.f, [&]() { return explode; }));
	// Misc / Combat
	//registerSetting(new BoolSetting("Compatibility", "Better compatibility with KA", &requireWeapon, false));
	//registerSetting(new SliderSetting<int>("BuildSpeed", "Speed", &buildSpeed, 1, 1, 15, [&]() { return buildSpeed; }));


	// Placing
	registerSetting(new BoolSetting("AutoPlace", "Place end crystals", &place, true));
	registerSetting(new SliderSetting<float>("Place Delay", "Delay between placements (ticks)", &placeDelay, 1.05, 1.05, 20.00, [&]() { return place; }));
	registerSetting(new SliderSetting<float>("Place Range", "Max placement range", &placeRange, 6.f, 1.f, 12.f, [&]() { return place; }));
	registerSetting(new BoolSetting("Packet Place", "Place using packets", &packetPlace, false, [&]() { return place; }));
	registerSetting(new SliderSetting<float>("Proximity", "Max distance from crystal to target", &placeProximity, 6.f, 1.f, 12.f, [&]() { return place; }));
	registerSetting(new SliderSetting<float>("Enemy Damage", "Min enemy damage required for placing", &enemyDamage, 4.f, 0.f, 20.f, [&]() { return place; }));
	registerSetting(new SliderSetting<float>("Self Damage", "Max self-damage allowed for placing", &selfDamage, 4.f, 0.f, 20.f, [&]() { return place; }));

	// Switching
	registerSetting(new EnumSetting("Switch Mode", "Item switching mode", { "None", "Normal", "Silent", "Spoof" }, &switchMode, 0));
	registerSetting(new BoolSetting("Alternate", "Alternate smartly between slots", &alternate, false, [&]() { return switchMode == 3; }));
	registerSetting(new SliderSetting<int>("Waste Amount", "Multi-place count", &wasteAmount, 1, 1, 5));

	// Terrain Placement
	registerSetting(new BoolSetting("Terrain", "Place obsidian for optimal damage", &obsidian, false));
	registerSetting(new BoolSetting("Packet Terrain", "Place obsidian using packets", &packetTerrain, false, [&]() { return obsidian; }));
	registerSetting(new BoolSetting("AirPlace", "Allow obsidian placement on air", &airplace, false, [&]() { return obsidian; }));
	registerSetting(new SliderSetting<float>("Min Damage", "Min damage required to place obsidian", &minTerrainDamage, 6.f, 0.f, 20.f, [&]() { return obsidian; }));
	registerSetting(new SliderSetting<int>("Blocks Per Tick", "Obsidian blocks per tick", &blocksPerTick, 4, 1, 10, [&]() { return obsidian; }));
	registerSetting(new SliderSetting<int>("Proximity", "Target proximity for obsidian placement", &terrainProximity, 4, 1, 10, [&]() { return obsidian; }));
	registerSetting(new SliderSetting<int>("Terrain Delay", "Delay between terrain placements", &terrainDelay, 0, 0, 20, [&]() { return obsidian; }));

	// Predictive Attacks
	registerSetting(new BoolSetting("IDPredict", "Predicts crystal entity IDs pre-spawn", &idPredict, false));
	registerSetting(new SliderSetting<int>("Packets", "Amount of packets to send for prediction", &idPackets, 1, 1, 15, [&]() { return idPredict; }));
	registerSetting(new SliderSetting<float>("ID Delay", "Delay before predicted attack (ticks)", &idDelay, 0.01, 0.00, 20.00, [&]() { return idPredict; }));

	// Misc
	registerSetting(new BoolSetting("Rotate", "Rotate to target before attack/place", &rotate, false));
	registerSetting(new BoolSetting("Self", "Include self in placement consideration", &self, false));

	// Rendering
	registerSetting(new BoolSetting("Render", "Render the placement", &render, true));
	registerSetting(new BoolSetting("Render Damage", "NULL", &dmgText, false, [&]() -> bool {
		return render;
		}));
	registerSetting(new BoolSetting("Fade", "Fade render!!", &fade, true, [&]() -> bool {
		return render;
		}));
	registerSetting(new SliderSetting<float>("Fade Duration", "Fading duration in seconds", &fadeDuration, 1.f, 0.1f, 3.f, [&]() -> bool {
		return (render && fade);
		}));
	registerSetting(new BoolSetting("Lerp", "Slide renders yeah", &lerp, true, [&]() -> bool {
		return (render);
		}));
	registerSetting(new SliderSetting<float>("Speed", "Sliding speed", &lerpSpeed, 10.f, 1.f, 20.f, [&]() -> bool {
		return (render && lerp);
		}));
	registerSetting(new BoolSetting("Flat", "2D Render!", &flat, false, [&]() -> bool {
		return render;
		}));
	registerSetting(new ColorSetting("Fill Color", "Color of the render", &color, UIColor(255, 255, 255), true, true, [&]() -> bool {
		return render;
		}));
	registerSetting(new ColorSetting("Line Color", "Color of the render", &lineColor, UIColor(255, 255, 255), true, true, [&]() -> bool {
		return render;
		}));
	registerSetting(new ColorSetting("Text Color", "Color of the render", &damageColor, UIColor(255, 255, 255), false, true, [&]() -> bool {
		return render && dmgText;
		}));
}

bool AutoCrystal::sortByDamage(CrystalData d1, CrystalData d2) {
	return d1.targetDamage > d2.targetDamage;
}

bool AutoCrystal::isPlaceValid(const BlockPos& blockPos, Actor* actor) {
	if (blockPos.CastTo<float>().dist(Game::getLocalPlayer()->getPos()) > placeRange) return false;
	const Vec3<float>& actorPos = actor->getPos().floor().sub(0.f, 1.f, 0.f);
	if ((blockPos.CastTo<float>() == actorPos || blockPos.CastTo<float>() == actorPos.add(0, 1, 0)) && phasePlace) return false;
	BlockLegacy* base = WorldUtil::getBlock(blockPos)->blockLegacy;
	if (!(base->blockId == 7 || base->blockId == 49)) return false;
	BlockLegacy* upper = WorldUtil::getBlock(blockPos.add(0, 1, 0))->blockLegacy;
	if (upper->blockId != 0) return false;
	if (!java) {
		BlockLegacy* upper2 = WorldUtil::getBlock(blockPos.add(0, 2, 0))->blockLegacy;
		if (upper2->blockId != 0) return false;
	}
	const AABB blockAABB(blockPos.add(0, 1, 0).CastTo<float>(), blockPos.add(0, 1, 0).CastTo<float>().add(1.f));
	for (Actor* entity : entityList) {
		if (entity->getActorTypeComponent()->id != 71) {
			AABB entityAABB = entity->aabbShape->aabb;
			if (entity->getActorTypeComponent()->id == 319) {
				entityAABB = TargetUtil::makeAABB(0.6f, entity->aabbShape->height, entity->getEyePos());
				if (!java) {
					entityAABB.lower = entityAABB.lower.sub(0.1f, 0.f, 0.1f);
					entityAABB.upper = entityAABB.upper.add(0.1f, 0.f, 0.1f);
				}
			}
			if (entityAABB.intersects(blockAABB)) return false;
		}
	}
	return true;
}

float AutoCrystal::getExposure(const Vec3<float>& blockPos, Actor* actor) const {
	if (phasePlace) {
		const Vec3<float>& actorPos = actor->getPos().floor().sub(0.f, 1.f, 0.f);
		const AABB& actorAABB = actor->aabbShape->aabb;
		const AABB& blockAABB = AABB(actorPos.sub(0, 1, 0), actorPos.sub(0, 1, 0).add(1.f));
		if (actorAABB.intersects(blockAABB)) {
			Block* block = WorldUtil::getBlock(blockAABB.lower.CastTo<int>());
			if (block->blockLegacy->isSolid()) return 1.f;
		}
	}
	return WorldUtil::getSeenPercent(blockPos, actor);
}

bool AutoCrystal::isInList(const BlockPos& blockPos) {
	if (placeList.empty()) return false;
	std::vector<Place>::iterator it = std::find_if(placeList.begin(), placeList.end(), [blockPos](const Place& place) {
		return place.placePos == blockPos;
		});
	return it != placeList.end();
}

void AutoCrystal::generatePlacement(LocalPlayer* localPlayer, Actor* actor) {
	const Vec3<float>& actorPos = Vec3<float>(actor->getPos().x, ceil(actor->aabbShape->aabb.lower.y), actor->getPos().z);
	const int& radius = (int)placeProximity;
	for (int x = -radius; x <= radius; x++) {
		for (int y = -5; y <= 3; y++) {
			for (int z = -radius; z <= radius; z++) {
				const BlockPos& blockPos = BlockPos(actorPos.x + x, actorPos.y + y, actorPos.z + z);
				if (!isInList(blockPos)) {
					const bool& isValid = isPlaceValid(blockPos, actor);
					if (isValid) {
						const Place placement(localPlayer, blockPos, actor, getExposure(blockPos.CastTo<float>().add(0.5f, 1.f, 0.5f), actor));
						if (placement.targetDamage > enemyDamage && placement.localDamage <= selfDamage) placeList.emplace_back(placement);
					}
				}
			}
		}
	}
	std::sort(placeList.begin(), placeList.end(), AutoCrystal::sortByDamage);
}

bool AutoCrystal::isTerrainValid(const BlockPos& blockPos, Actor* actor) {
	if (actor->getPos().dist(Game::getLocalPlayer()->getPos()) > placeRange) return false;
	BlockLegacy* base = WorldUtil::getBlock(blockPos)->blockLegacy;
	if (base->blockId != 0) return false;
	BlockLegacy* upper = WorldUtil::getBlock(blockPos.add(0, 1, 0))->blockLegacy;
	if (upper->blockId != 0) return false;
	if (!java) {
		BlockLegacy* upper2 = WorldUtil::getBlock(blockPos.add(0, 2, 0))->blockLegacy;
		if (upper2->blockId != 0) return false;
	}
	const AABB blockAABB(blockPos.CastTo<float>(), blockPos.CastTo<float>().add(1.f));
	const AABB blockUpperAABB(blockPos.CastTo<float>().add(0, 1, 0), blockPos.CastTo<float>().add(0, 1, 0).add(1.f));
	for (Actor* entity : entityList) {
		if (entity->getActorTypeComponent()->id != 71) {
			AABB entityAABB = entity->aabbShape->aabb;
			if (entity->getActorTypeComponent()->id == 319 && !java) {
				entityAABB.lower = entityAABB.lower.sub(0.1f, 1.f, 0.1f);
				entityAABB.upper = entityAABB.upper.add(0.1f, 1.f, 0.1f);
			}
			if (entityAABB.intersects(blockUpperAABB)) return false;
			if (!TargetUtil::isTargetValid(entity, true, false) && entity != Game::getLocalPlayer()) continue;
			if (entityAABB.intersects(blockAABB)) return false;
		}
	}
	return true;
}

void AutoCrystal::getTerrainList(Actor* actor) {
	const int radius = terrainProximity;
	const Vec3<float>& actorPos = Vec3<float>(actor->getPos().x, ceil(actor->aabbShape->aabb.lower.y), actor->getPos().z);
	for (int x = -radius; x <= radius; x++) {
		for (int y = -5; y < 0; y++) {
			for (int z = -radius; z <= radius; z++) {
				const BlockPos& blockPos = actorPos.CastTo<int>().add(x, y, z);
				const bool& isValid = isTerrainValid(blockPos, actor);
				if (isValid) {
					const Terrain terrain(blockPos, actor, getExposure(blockPos.CastTo<float>().add(0.5f, 1.f, 0.5f), actor));
					if (terrain.targetDamage >= minTerrainDamage) terrainList.emplace_back(terrain);
				}
			}
		}
	}
	std::sort(terrainList.begin(), terrainList.end(), AutoCrystal::sortByDamage);
}

void AutoCrystal::placeObsidian(GameMode* gm) {
	if (terrainList.empty()) return;
	static float iDelay = 0;
	if (InventoryUtil::getHeldItemId() != 49 && switchMode != 3) return;
	if (TimerUtil::hasReached<ticks>(&iDelay, terrainDelay)) {
		if (!PlayerUtil::tryPlaceBlock(terrainList[0].placePos, airplace, packetTerrain) && WorldUtil::canBuildOn(terrainList[0].placePos)) PlayerUtil::tryPlaceBlockSupport(terrainList[0].placePos, terrainProximity, airplace, packetTerrain);
	}
}

void AutoCrystal::onTerrain(LocalPlayer* localPlayer, Actor* actor) {
	if (!placeList.empty()) {
		terrainList.clear();
		return;
	}
	getTerrainList(actor);
	uint8_t oldSlot = InventoryUtil::getSelectedSlot();
	if (switchMode != 0) {
		if (switchMode != 3 && localPlayer->playerInventory->selectedSlot != InventoryUtil::findItemSlotInHotbar(49)) localPlayer->playerInventory->selectedSlot = InventoryUtil::findItemSlotInHotbar(49);
		else if (switchMode == 3) {
			if (PlayerUtil::selectedSlotServerSide != InventoryUtil::findItemSlotInHotbar(49)) InventoryUtil::sendMobEquipment(InventoryUtil::findItemSlotInHotbar(49));
		}
	}
	placeObsidian(localPlayer->gameMode);
	if (switchMode != 0) {
		if (switchMode == 2 && localPlayer->playerInventory->selectedSlot != oldSlot && !packetPlace) localPlayer->playerInventory->selectedSlot = oldSlot;
		else if (switchMode == 3 && PlayerUtil::selectedSlotServerSide != oldSlot) InventoryUtil::sendMobEquipment(oldSlot);
	}
}

void AutoCrystal::getCrystalList(LocalPlayer* localPlayer, Actor* actor) {
	for (Actor* entity : entityList) {
		if (entity->getActorTypeComponent()->id != 71) continue;
		if (entity->getPos().dist(Game::getLocalPlayer()->getPos()) > breakRange) continue;
		highestID = entity->getRuntimeIDComponent()->runtimeId.id;
		const Break breakment(localPlayer, entity, actor, getExposure(entity->getPos(), actor));
		if (breakment.targetDamage > enemyDamage && breakment.localDamage <= selfDamage) {
			highestID = entity->getRuntimeIDComponent()->runtimeId.id;
			breakList.emplace_back(breakment);
		}
	}
	std::sort(breakList.begin(), breakList.end(), AutoCrystal::sortByDamage);
}

void AutoCrystal::attackCrystal(GameMode* gm, LocalPlayer* localPlayer) {
	static float iDelay = 0;

	if (!breakList.empty() && !idPredict && TimerUtil::hasReached<ticks>(&iDelay, breakDelay)) {
		if (breakList[0].endCrystal != nullptr) {

			if (requireWeapon) {
				static std::vector<int> swordIDs = { 622, 276, 267, 272, 268, 325, 625, 326, 562 };
				int swordSlot = -1;
				for (int id : swordIDs) {
					swordSlot = InventoryUtil::findItemSlotInHotbar(id);
					if (swordSlot != -1) break;
				}

				if (swordSlot != -1) {
					if (switchMode == 3)
						InventoryUtil::sendMobEquipment(swordSlot);
					else
						localPlayer->playerInventory->selectedSlot = swordSlot;
				}
			}

			gm->attack(breakList[0].endCrystal);

			if (breakSwing)
				localPlayer->swing();
		}
	}

	// Predict ID attacks (��� ���������)
	if (idPredict && TimerUtil::hasReached<ticks>(&iDelay, breakDelay)) {
		if (requireWeapon) {
			static std::vector<int> swordIDs = { 622, 276, 267, 272, 268, 325, 625, 326, 562 };
			int swordSlot = -1;
			for (int id : swordIDs) {
				swordSlot = InventoryUtil::findItemSlotInHotbar(id);
				if (swordSlot != -1) break;
			}

			if (swordSlot != -1) {
				if (switchMode == 3)
					InventoryUtil::sendMobEquipment(swordSlot);
				else
					localPlayer->playerInventory->selectedSlot = swordSlot;
			}
		}

		for (int i = 0; i < idPackets; i++) {
			auto attackInvTransac = ItemUseOnActorInventoryTransaction::make_unique();
			attackInvTransac->actorRuntimeId = highestID;
			attackInvTransac->actionType = ItemUseOnActorInventoryTransaction::ActionType::Attack;
			attackInvTransac->slot = localPlayer->playerInventory->selectedSlot;
			attackInvTransac->itemInHand = NetworkItemStackDescriptor(localPlayer->playerInventory->container->getItem(attackInvTransac->slot));
			attackInvTransac->playerPos = localPlayer->getPos();
			attackInvTransac->clickPos = Vec3<float>(0.f, 0.f, 0.f);

			InventoryTransactionPacket itp(std::move(attackInvTransac));
			localPlayer->level->getPacketSender()->send(&itp);
			highestID++;

			if (idPredictSwing)
				localPlayer->swing();
		}
		highestID -= idPackets;
	}
}

void AutoCrystal::placeCrystal(GameMode* gm, LocalPlayer* localPlayer) {
	if (placeList.empty()) return;

	static float iPlaceDelay = 0;
	int placed = 0;


	if ((TimerUtil::hasReached<ticks>(&iPlaceDelay, placeDelay / buildSpeed)) &&
		((!check && alternate && switchMode == 3) || (!alternate))) {


		if (alternate && switchMode == 3 && PlayerUtil::selectedSlotServerSide != InventoryUtil::findItemSlotInHotbar(758))
			InventoryUtil::sendMobEquipment(InventoryUtil::findItemSlotInHotbar(758));

		for (const Place& place : placeList) {
			if (!packetPlace) {

				gm->buildBlock(place.placePos, 0, false);
			}
			else {

				std::unique_ptr<ItemUseInventoryTransaction> itemUseInvTransac = ItemUseInventoryTransaction::make_unique();
				itemUseInvTransac->actionType = ItemUseInventoryTransaction::ActionType::Place;
				itemUseInvTransac->blockPos = place.placePos;
				itemUseInvTransac->targetBlockRuntimeId = *Game::clientInstance->getRegion()->getBlock(place.placePos)->getRuntimeId();
				itemUseInvTransac->face = 0;
				itemUseInvTransac->slot = InventoryUtil::getSelectedSlot();
				itemUseInvTransac->itemInHand = NetworkItemStackDescriptor(InventoryUtil::getItem(InventoryUtil::getSelectedSlot()));
				itemUseInvTransac->playerPos = localPlayer->getPos();
				itemUseInvTransac->clickPos = Vec3<float>(0.5f, 0.5f, 0.5f);

				InventoryTransactionPacket pk(std::move(itemUseInvTransac));
				localPlayer->level->getPacketSender()->send(&pk);
			}

			check = true;
			if (++placed >= wasteAmount)
				break;
		}
	}
}

void AutoCrystal::updateBlacklist(float deltaTime) {
	std::vector<uint64_t> toRemove;
	for (auto& [crystalID, timer] : crystalBlacklist) {
		timer += deltaTime;
		if (timer > blacklistDuration) {
			toRemove.push_back(crystalID);
		}
	}
	for (uint64_t id : toRemove) {
		crystalBlacklist.erase(id);
	}
}

void AutoCrystal::onNormalTick(LocalPlayer* localPlayer) {
	terrainList.clear();
	placeList.clear();
	breakList.clear();
	entityList.clear();
	targetList.clear();
	updateBlacklist(D2D::deltaTime);
	if (Game::clientInstance == nullptr || Game::clientInstance->getRegion() == nullptr) return;
	if (localPlayer == nullptr) return;
	if (localPlayer->level == nullptr) return;
	if (localPlayer->playerInventory == nullptr) return;

	bool usingItem = localPlayer->getItemUseDuration() > 0;

	if (switchMode == 0) {
		if (InventoryUtil::getHeldItemId() != 758) return;
	}

	if (usingItem) {
		if (whileEating == 0) {
			if (alternate && switchMode == 3 && PlayerUtil::selectedSlotServerSide != oldSlot && oldSlot != -1) {
				InventoryUtil::sendMobEquipment(oldSlot);
				oldSlot = -1;
			}
			check = false;
			return;
		}
	}

	for (Actor* actor : localPlayer->level->getRuntimeActorList()) {
		if (actor == nullptr) continue;
		entityList.push_back(actor);
		if (!TargetUtil::isTargetValid(actor, false, true, targetRange)) continue;
		targetList.push_back(actor);
	}

	if (self) targetList.push_back((Actor*)localPlayer);

	if (entityList.empty()) return;
	if (targetList.empty()) {
		if (alternate && switchMode == 3 && PlayerUtil::selectedSlotServerSide != oldSlot && oldSlot != -1) {
			InventoryUtil::sendMobEquipment(oldSlot);
			oldSlot = -1;
		}
		check = false;
		return;
	}

	std::sort(targetList.begin(), targetList.end(), TargetUtil::sortByDist);

	for (Actor* actor : targetList) {
		if (actor == nullptr) continue;
		if (place) generatePlacement(localPlayer, actor);
		if (explode) getCrystalList(localPlayer, actor);
		if (obsidian) onTerrain(localPlayer, actor);
		if (priority != 1) break;
	}

	oldSlot = localPlayer->playerInventory->selectedSlot;

	if (switchMode != 0 && !placeList.empty()) {
		uint8_t endCrystal = InventoryUtil::findItemSlotInHotbar(758);
		if (switchMode != 3 && InventoryUtil::getSelectedSlot() != endCrystal) InventoryUtil::switchSlot(endCrystal);
		else if (switchMode == 3 && PlayerUtil::selectedSlotServerSide != endCrystal && !alternate) InventoryUtil::sendMobEquipment(endCrystal);
	}

	if (place && (!usingItem || whileEating == 2 || whileEating == 3)) {
		placeCrystal(localPlayer->gameMode, localPlayer);
	}

	if (explode && (!usingItem || whileEating == 1 || whileEating == 3)) {
		attackCrystal(localPlayer->gameMode, localPlayer);
	}

	if (switchMode == 2 && InventoryUtil::getSelectedSlot() != oldSlot) InventoryUtil::switchSlot(oldSlot);
	if (!alternate && switchMode == 3 && PlayerUtil::selectedSlotServerSide != oldSlot) InventoryUtil::sendMobEquipment(oldSlot);
}

void AutoCrystal::onDisable() {
	if (alternate && switchMode == 3 && PlayerUtil::selectedSlotServerSide != oldSlot && oldSlot != -1) {
		InventoryUtil::sendMobEquipment(oldSlot);
		oldSlot = -1;
	}
	check = false;
}

void AutoCrystal::onSendPacket(Packet* packet, bool& cancel) {
	if (placeList.empty()) return;
	if (!rotate) return;
	const Vec2<float>& angle = Game::getLocalPlayer()->getPos().CalcAngle(placeList[0].placePos.CastTo<float>());
	if (packet->getId() == PacketID::PlayerAuthInput) {
		PlayerAuthInputPacket* authPkt = (PlayerAuthInputPacket*)packet;
		authPkt->rotation = angle;
		authPkt->headYaw = angle.y;
	}
}

void AutoCrystal::onLevelRender() {
	if (!render) return;
	static std::vector<Fade> fadeList;
	static Vec3<float> lastPlaceLoc;
	static float decreasingAlpha = 0.f;
	int placed = 0;
	for (auto it = fadeList.begin(); it != fadeList.end(); ) {
		it->deltaTime += D2D::deltaTime;
		const float fadeAlpha = 1.f - (it->deltaTime / it->duration);
		if (fadeAlpha <= 0.0f) it = fadeList.erase(it);
		else {
			const AABB blockAABB(it->fadePos.add(0.f, flat ? 1.f : 0.f, 0.f), it->fadePos.add(1.f));
			MCR::drawBox3dFilled(blockAABB, UIColor(color.r, color.g, color.b, (uint8_t)((float)color.a * fadeAlpha)), UIColor(lineColor.r, lineColor.g, lineColor.b, (uint8_t)((float)lineColor.a * fadeAlpha)));
			it++;
		}
	}
	if (placeList.empty()) {
		decreasingAlpha = Math::lerp(decreasingAlpha, 0.f, D2D::deltaTime * 4.f);
		const AABB blockAABB(lastPlaceLoc.add(0.f, flat ? 1.f : 0.f, 0.f), lastPlaceLoc.add(1.f));
		MCR::drawBox3dFilled(blockAABB, UIColor(color.r, color.g, color.b, (uint8_t)((float)color.a * decreasingAlpha)), UIColor(lineColor.r, lineColor.g, lineColor.b, (uint8_t)((float)lineColor.a * decreasingAlpha)));
	}
	else {
		decreasingAlpha = Math::lerp(decreasingAlpha, 1.f, D2D::deltaTime * 8.f);
		for (int i = 0; i < placeList.size(); i++) {
			Vec3<float> placeLoc = placeList[i].placePos.CastTo<float>();
			if (fade && placeLoc != lastPlaceLoc) fadeList.emplace_back(Fade(lastPlaceLoc, fadeDuration));
			const float animSpeed = D2D::deltaTime * lerpSpeed;
			if (lerp) placeLoc = lastPlaceLoc.lerp(placeLoc, animSpeed, animSpeed, animSpeed);
			AABB blockAABB(placeLoc.add(0.f, flat ? 1.f : 0.f, 0.f), placeLoc.add(1.f));
			MCR::drawBox3dFilled(blockAABB, UIColor(color.r, color.g, color.b, (uint8_t)((float)color.a * decreasingAlpha)), UIColor(lineColor.r, lineColor.g, lineColor.b, (uint8_t)((float)lineColor.a * decreasingAlpha)));
			lastPlaceLoc = placeLoc;
			if (++placed >= wasteAmount) break;
		}
	}
}

void AutoCrystal::onMCRender(MinecraftUIRenderContext* renderCtx) { // this is so retarded
	if (!dmgText || !render) return;
	if (placeList.empty()) return;
	int placed = 0;
	for (int i = 0; i < placeList.size(); i++) {
		Vec3<float> placeLoc = placeList[i].placePos.CastTo<float>();
		const int& damage = placeList[i].targetDamage;
		MCR::drawTextInWorld(placeLoc.sub(0.f, 0.3f, 0.f), std::to_string(damage), damageColor, 0.7f);
		if (++placed >= wasteAmount) break;
	}
}