#pragma once
#include "../../FuncHook.h"

class GetBlockHook : public FuncHook {
private:
	using func_t = Block*(__thiscall*)(BlockSource*, const BlockPos&);
	static inline func_t oFunc;

	static Block* BlockSourceGetBlockCallback(BlockSource* _this, const BlockPos& blockPos) {
		Block* result = oFunc(_this, blockPos);
		static PortalESP* portalEsp = ModuleManager::getModule<PortalESP>();
		static StorageESP* storageEsp = ModuleManager::getModule<StorageESP>();
		static TunnelESP* tunnelEsp = ModuleManager::getModule<TunnelESP>();
		static NewChunks* newChunkMod = ModuleManager::getModule<NewChunks>();
		if (newChunkMod->isEnabled()) {
			static uint16_t checkingBlockIds[3] = { 9, 10, 11 };
			uint16_t currentBlockId = result->blockLegacy->blockId;

			bool hasId = false;
			for (auto& idCheck : checkingBlockIds) {
				if (currentBlockId == idCheck) {
					hasId = true;
					break;
				}
			}

			if (hasId) {
				if (oFunc(_this, BlockPos(blockPos.x, blockPos.y - 1, blockPos.z))->blockLegacy->blockId == 0) {
					ChunkPos chunkPos = ChunkPos(blockPos);
					uint64_t chunkHash = std::hash<int>()(chunkPos.x) ^ std::hash<int>()(chunkPos.z);
					if (!newChunkMod->chunkMap[chunkHash].has_value()) {
						newChunkMod->chunkMap[chunkHash] = chunkPos;
						NotificationManager::addNotification("New chunk detected!", 3.f);
					}
				}
			}
		}
		if (storageEsp->isEnabled()) {
			int blockId = oFunc(_this, blockPos)->blockLegacy->blockId;
			if (blockId == 54) { // chest
				storageEsp->blockList[blockPos] = UIColor(255, 165, 0);
			}
			else if (blockId == 130) { // ender chest
				storageEsp->blockList[blockPos] = UIColor(255, 0, 255);
			}
			else if (oFunc(_this, blockPos)->blockLegacy->mName.find("shulker_box") != std::string::npos) { // shulker (all colors)
				const std::string& name = oFunc(_this, blockPos)->blockLegacy->mName;
				UIColor color = UIColor(128, 0, 128); // default
				if (name.find("white_shulker_box") != std::string::npos) color = UIColor(240, 240, 240);
				else if (name.find("orange_shulker_box") != std::string::npos) color = UIColor(255, 165, 0);
				else if (name.find("magenta_shulker_box") != std::string::npos) color = UIColor(255, 0, 255);
				else if (name.find("light_blue_shulker_box") != std::string::npos) color = UIColor(173, 216, 230);
				else if (name.find("yellow_shulker_box") != std::string::npos) color = UIColor(255, 255, 0);
				else if (name.find("lime_shulker_box") != std::string::npos) color = UIColor(50, 205, 50);
				else if (name.find("pink_shulker_box") != std::string::npos) color = UIColor(255, 192, 203);
				else if (name.find("gray_shulker_box") != std::string::npos) color = UIColor(128, 128, 128);
				else if (name.find("light_gray_shulker_box") != std::string::npos) color = UIColor(211, 211, 211);
				else if (name.find("cyan_shulker_box") != std::string::npos) color = UIColor(0, 255, 255);
				else if (name.find("purple_shulker_box") != std::string::npos) color = UIColor(128, 0, 128);
				else if (name.find("blue_shulker_box") != std::string::npos) color = UIColor(0, 0, 255);
				else if (name.find("brown_shulker_box") != std::string::npos) color = UIColor(139, 69, 19);
				else if (name.find("green_shulker_box") != std::string::npos) color = UIColor(0, 128, 0);
				else if (name.find("red_shulker_box") != std::string::npos) color = UIColor(255, 0, 0);
				else if (name.find("black_shulker_box") != std::string::npos) color = UIColor(0, 0, 0);
				storageEsp->blockList[blockPos] = color;
			}
			else if (blockId == 458) { // barrel
				storageEsp->blockList[blockPos] = UIColor(155, 75, 0);
			}
			else if (blockId == 154) { // hopper
				storageEsp->blockList[blockPos] = UIColor(128, 128, 128);
			}
			else if (blockId == 61 || blockId == 451 || blockId == 453) { // furnace
				storageEsp->blockList[blockPos] = UIColor(70, 70, 70);
			}
		}
		if (portalEsp->isEnabled()) {
			if (oFunc(_this, blockPos)->blockLegacy->blockId == 90) {
				portalEsp->portalList.insert(blockPos);
			}
		}
		if (tunnelEsp->isEnabled()) {
			auto isTunnel = [&]() {
				static std::vector<BlockPos> xTunnel = { {1, 0, 0}, {-1, 0, 0}, {1, 1, 0}, {-1, 1, 0} };
				static std::vector<BlockPos> zTunnel = { {1, 0, 0}, {-1, 0, 0}, {1, 1, 0}, {-1, 1, 0} };

				if (!oFunc(_this, blockPos.add(0, -1, 0))->blockLegacy->isSolid()) {
					return false;
				}
				if (!oFunc(_this, blockPos.add(0, 2, 0))->blockLegacy->isSolid()) {
					return false;
				}

				if (oFunc(_this, blockPos)->blockLegacy->isSolid()) {
					return false;
				}
				if (oFunc(_this, blockPos.add(0, 1, 0))->blockLegacy->isSolid()) {
					return false;
				}

				int check = 0;
				for (BlockPos tun : xTunnel) {
					BlockPos pos = blockPos.add(tun);
					if (!oFunc(_this, pos)->blockLegacy->isSolid()) {
						check++;
						break;
					}
				}
				for (BlockPos tun : zTunnel) {
					BlockPos pos = blockPos.add(tun);
					if (!oFunc(_this, pos)->blockLegacy->isSolid()) {
						check++;
						break;
					}
				}

				if (check != 2) {
					return true;
				}

				return false;
			};
			if (isTunnel()) {
				tunnelEsp->tunnelList.insert(blockPos);
			}
		}
		return result;
	}
public:
	GetBlockHook() {
		OriginFunc = (void*)&oFunc;
		func = (void*)&BlockSourceGetBlockCallback;
	}
};