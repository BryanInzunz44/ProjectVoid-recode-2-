#include "HUD.h"
#include "../../../ModuleManager.h"
#include "../../Client/Client.h"

HUD::HUD() : Module("HUD", "Displays HUD Elements", Category::CLIENT) {
	registerSetting(new BoolSetting("Frames", "NULL", &fps, true));
	registerSetting(new BoolSetting("Position", "NULL", &showPosition, true));
	registerSetting(new BoolSetting("Direction", "NULL", &showDirection, false));
	registerSetting(new BoolSetting("Armor", "NULL", &showArmor, true));
	registerSetting(new BoolSetting("Effects", "NULL", &showEffects, true));
	registerSetting(new BoolSetting("Watermark", "NULL", &watermark, true));
	registerSetting(new BoolSetting("Ping", "NULL", &ping, true));
	registerSetting(new BoolSetting("Wavy Text", "Toggle wavy text animation", &useWavyText, true));
	registerSetting(new SliderSetting<int>("Opacity", "NULL", &opacity, 130, 0, 255));
	registerSetting(new SliderSetting<int>("Spacing", "NULL", &spacing, -2, -3, 3));
	registerSetting(new SliderSetting<int>("Offset", "NULL", &offset, 10, 0, 30));
	registerSetting(new SliderSetting<float>("Text Size", "NULL", &textSize, 1.0f, 0.5f, 2.0f));
}

HUD::~HUD() {}

void HUD::onD2DRender() {
	LocalPlayer* localPlayer = Game::getLocalPlayer();
	if (!localPlayer) return;

	static Colors* colorMod = ModuleManager::getModule<Colors>();
	Vec2<float> windowSize = Game::clientInstance->guiData->windowSizeReal;

	float textPaddingX = std::max(1.f, ((float)spacing + 3.f)) * textSize;
	float textPaddingY = (float)spacing * textSize;
	float textHeight = D2D::getTextHeight("", textSize);
	float posX = 0.f + (float)offset;
	float posY = windowSize.y - (textHeight + textPaddingY * 2.f) - (float)offset;

	static float timeAccumulator = 0.f;
	timeAccumulator += D2D::deltaTime;

	auto drawWavyText = [&](const std::string& text, float x, float y, bool useWave = true) {
		if (!useWavyText || !useWave) {
			D2D::drawText(Vec2<float>(x, y), text, colorMod->getColor(), textSize, true);
			return;
		}

		float xOffset = 0.f;
		for (int i = 0; i < (int)text.size(); i++) {
			char c = text[i];
			float wavePhase = timeAccumulator * 10.f + i;
			float waveValue = (std::sin(wavePhase) + 1.f) / 2.f;

			UIColor darkColor(
				(int)(colorMod->getColor().r * 0.75f),
				(int)(colorMod->getColor().g * 0.75f),
				(int)(colorMod->getColor().b * 0.75f),
				255
			);
			UIColor charColor(
				(int)(darkColor.r + (colorMod->getColor().r - darkColor.r) * waveValue),
				(int)(darkColor.g + (colorMod->getColor().g - darkColor.g) * waveValue),
				(int)(darkColor.b + (colorMod->getColor().b - darkColor.b) * waveValue),
				255
			);

			D2D::drawText(Vec2<float>(x + xOffset, y), std::string(1, c), charColor, textSize, true);
			xOffset += D2D::getTextWidth(std::string(1, c), textSize);
		}
		};

	if (watermark) {
		drawWavyText(Client::getClientName(), 5.f + offset, 5.f);
	}

	if (showPosition) {
		Vec3<float> lpPos = localPlayer->getPos();
		int dimensionId = localPlayer->getDimensionTypeComponent()->type;

		char overworld[50], nether[50];
		sprintf_s(overworld, 50, "%.1f, %.1f, %.1f", lpPos.x, lpPos.y - 1.6f, lpPos.z);

		float nx = lpPos.x / 8.f, ny = lpPos.y - 1.6f, nz = lpPos.z / 8.f;
		if (dimensionId == 1) nx = lpPos.x * 8.f, nz = lpPos.z * 8.f;
		sprintf_s(nether, 50, "%.1f, %.1f, %.1f", nx, ny, nz);

		std::string label = "XYZ: ";
		std::string openBracket = "[";
		std::string closeBracket = "]";

		float xOffset = posX;

		drawWavyText(label, xOffset, posY + textPaddingY);
		xOffset += D2D::getTextWidth(label, textSize);

		D2D::drawText(Vec2<float>(xOffset, posY + textPaddingY), overworld, UIColor(255, 255, 255), textSize, false);
		xOffset += D2D::getTextWidth(overworld, textSize, false);

		drawWavyText(openBracket, xOffset, posY + textPaddingY);
		xOffset += D2D::getTextWidth(openBracket, textSize);

		D2D::drawText(Vec2<float>(xOffset, posY + textPaddingY), nether, UIColor(255, 255, 255), textSize, false);
		xOffset += D2D::getTextWidth(nether, textSize, false);

		drawWavyText(closeBracket, xOffset, posY + textPaddingY);
		xOffset += D2D::getTextWidth(closeBracket, textSize);

		posY -= textHeight + textPaddingY * 2.f;
	}

	if (showDirection) {
		float rotation = localPlayer->rotation->presentRot.y;
		if (rotation < 0) rotation += 360.0f;

		std::string dirVal, bracketText;
		std::string innerText;

		if ((0 <= rotation && rotation < 45) || (315 <= rotation && rotation < 360)) { dirVal = "South"; innerText = "+Z"; }
		else if (45 <= rotation && rotation < 135) { dirVal = "West"; innerText = "-X"; }
		else if (135 <= rotation && rotation < 225) { dirVal = "North"; innerText = "-Z"; }
		else if (225 <= rotation && rotation < 315) { dirVal = "East"; innerText = "+X"; }
		else { dirVal = "NULL"; innerText = ""; }

		float valueWidth = D2D::getTextWidth(dirVal, textSize, false);
		float bracketWidth = D2D::getTextWidth("[]", textSize, true) + D2D::getTextWidth(innerText, textSize, false);

		
		D2D::fillRectangle(Vec4<float>(posX, posY, posX + valueWidth + bracketWidth, posY + textHeight + textPaddingY * 2.f), UIColor(0, 0, 0, opacity));

		
		D2D::drawText(Vec2<float>(posX, posY + textPaddingY), dirVal, UIColor(255, 255, 255), textSize, false);

		drawWavyText("[", posX + valueWidth, posY + textPaddingY);

		D2D::drawText(Vec2<float>(posX + valueWidth + D2D::getTextWidth("[", textSize), posY + textPaddingY), innerText, UIColor(255, 255, 255), textSize, false);
		drawWavyText("]", posX + valueWidth + D2D::getTextWidth("[", textSize) + D2D::getTextWidth(innerText, textSize, false), posY + textPaddingY);

		posY -= textHeight + textPaddingY * 2.f;
	}

	static Arraylist* arrayListMod = ModuleManager::getModule<Arraylist>();
	Vec2<float> EffectPos = Vec2<float>(windowSize.x - (float)offset, (float)offset);
	if (!arrayListMod->bottom) EffectPos.y = windowSize.y - (textHeight + textPaddingY * 2.f) - (float)offset;

	auto drawRightText = [&](const std::string& label, const std::string& value = "", bool valueWhite = true) {
		float labelWidth = D2D::getTextWidth(label, textSize, true);
		float valueWidth = D2D::getTextWidth(value, textSize, false);
		float width = labelWidth + valueWidth;

		D2D::fillRectangle(Vec4<float>(EffectPos.x - width - textPaddingX * 2.f, EffectPos.y, EffectPos.x, EffectPos.y + textHeight + textPaddingY * 2.f), UIColor(0, 0, 0, opacity));
		drawWavyText(label, EffectPos.x - width + textPaddingX, EffectPos.y + textPaddingY);
		if (valueWhite) D2D::drawText(Vec2<float>(EffectPos.x - width + textPaddingX + labelWidth, EffectPos.y + textPaddingY), value, UIColor(255, 255, 255), textSize, false);
		else drawWavyText(value, EffectPos.x - width + textPaddingX + labelWidth, EffectPos.y + textPaddingY);
		EffectPos.y -= (textHeight + textPaddingY * 2.f) * (arrayListMod->bottom ? -1.f : 1.f);
		};

	if (showEffects) {
		for (uint32_t effectId = 1; effectId < 37; effectId++) {
			MobEffect* mEffect = MobEffect::getById(effectId);
			if (!mEffect || !localPlayer->hasEffect(mEffect)) continue;
			MobEffectInstance* mEffectInstance = localPlayer->getEffect(mEffect);
			if (!mEffectInstance) continue;

			std::string text1 = mEffectInstance->getDisplayName() + " ";
			std::string text2 = getEffectTimeLeftStr(mEffectInstance);

			
			float labelWidth = D2D::getTextWidth(text1, textSize, true);
			float valueWidth = D2D::getTextWidth(text2, textSize, false);
			float width = labelWidth + valueWidth;

			
			D2D::fillRectangle(Vec4<float>(EffectPos.x - width - textPaddingX * 2.f, EffectPos.y,
				EffectPos.x, EffectPos.y + textHeight + textPaddingY * 2.f),
				UIColor(0, 0, 0, opacity));

			
			float textX = EffectPos.x - width + textPaddingX;
			float textY = EffectPos.y + textPaddingY;

			
			D2D::drawText(Vec2<float>(textX, textY), text1, mEffect->color, textSize, true);

			
			D2D::drawText(Vec2<float>(textX + labelWidth, textY), text2, UIColor(255, 255, 255), textSize, false);

			EffectPos.y -= (textHeight + textPaddingY * 2.f) * (arrayListMod->bottom ? -1.f : 1.f);
		}
	}

	if (ping) {
		int pingVal = -1;
		if (localPlayer->level && localPlayer->level->getPacketSender() &&
			localPlayer->level->getPacketSender()->networkSystem &&
			localPlayer->level->getPacketSender()->networkSystem->remoteConnector &&
			localPlayer->level->getPacketSender()->networkSystem->remoteConnector->rakNet &&
			localPlayer->level->getPacketSender()->networkSystem->remoteConnector->rakNet->peer) {
			pingVal = localPlayer->level->getPacketSender()->networkSystem->remoteConnector->rakNet->peer->getPing();
		}
		drawRightText("Ping: ", std::to_string(pingVal) + "ms");
	}

	if (fps) {
		static float fpsAccumulator = 0.f;
		static int frameCounter = 0;
		static float fps = 0.f;
		static float timeAccumulator = 0.f;

		// Add the delta time of this frame
		timeAccumulator += D2D::deltaTime;
		frameCounter++;

		// Update FPS every 0.5 seconds (or 1 second)
		if (timeAccumulator >= 0.5f) {
			fps = frameCounter / timeAccumulator;  // average FPS
			frameCounter = 0;
			timeAccumulator = 0.f;
		}

		// Then display FPS
		drawRightText("FPS: ", std::to_string((int)fps));

	}
}

void HUD::onMCRender(MinecraftUIRenderContext* ctx) {
	LocalPlayer* localPlayer = Game::getLocalPlayer();
	if (!localPlayer || !Game::canUseMoveKeys()) return;

	Vec2<float> windowSizeScaled = Game::clientInstance->guiData->windowSizeScaled;
	if (!showArmor) return;

	static float constexpr scale = 1.f;
	static float constexpr spacing = 18.f * scale;
	Vec2<float> armorHudPos = Vec2<float>(windowSizeScaled.x / 2.f + 50.f, windowSizeScaled.y - 58.f);
	ItemStack* armorItemStack[4] = { nullptr, nullptr, nullptr, nullptr };

	for (int i = 0; i < 4; i++) {
		ItemStack* stack = localPlayer->getArmor(i);
		if (stack && stack->isValid()) {
			armorItemStack[i] = stack;
			armorHudPos.x -= spacing / 2.f;
		}
	}
	for (int i = 0; i < 4; i++) {
		if (armorItemStack[i]) {
			MCR::drawItem(armorHudPos, armorItemStack[i], scale, true);
			armorHudPos.x += spacing;
		}
	}
}

