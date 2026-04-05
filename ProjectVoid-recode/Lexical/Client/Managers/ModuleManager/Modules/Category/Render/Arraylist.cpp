#include "Arraylist.h"
#include "../../../../../../Utils/TimerUtil.h"
#include "../../../ModuleManager.h"

bool useWavyText = false;

Arraylist::Arraylist() : Module("Arraylist", "Display module enabled", Category::CLIENT) {
    registerSetting(new BoolSetting("Bottom", "Fat", &bottom, false));
    registerSetting(new BoolSetting("Show Modes", "Show Modes", &showModes, true));
    registerSetting(new BoolSetting("Outline", "NULL", &outline, false));
    registerSetting(new ColorSetting("MainColor", "NULL", &color, color, false));
    registerSetting(new ColorSetting("BracketColor", "Color of brackets around mode", &bracketColor, bracketColor, false));
    registerSetting(new BoolSetting("Rainbow", "Gay", &rainbow, false));
    registerSetting(new BoolSetting("Rainbow Brackets", "Rainbow bracket colors", &rainbowBrackets, false));
    registerSetting(new EnumSetting("ModeColor", "NULL", { "White", "Gray" }, &modeColorEnum, 0));
    registerSetting(new BoolSetting("Wavy Text", "Toggle wavy text animation", &useWavyText, true));
    registerSetting(new SliderSetting<int>("Opacity", "NULL", &opacity, 0, 0, 255));
    registerSetting(new SliderSetting<int>("Spacing", "NULL", &spacing, -2, -3, 3));
    registerSetting(new SliderSetting<int>("Offset", "NULL", &offset, 0, 0, 30));
    registerSetting(new SliderSetting<float>("Text Size", "NULL", &textSize, 1.0f, 0.5f, 2.0f));
}

bool Arraylist::sortByLength(Module* lhs, Module* rhs) {
    // NULL CHECKS
    if (!lhs || !rhs)
        return false;

    float textSize = 1.f;

    float textWidth1 = D2D::getTextWidth(lhs->getModuleName(), textSize);
    float textWidth2 = D2D::getTextWidth(rhs->getModuleName(), textSize);

    static Arraylist* arralistMod = ModuleManager::getModule<Arraylist>();
    if (!arralistMod)
        return false;

    if (arralistMod->showModes) {
        std::string lMode = lhs->getModeText();
        std::string rMode = rhs->getModeText();

        if (!lMode.empty() && lMode != "NULL") {
            // Add width for brackets and space
            textWidth1 += D2D::getTextWidth(" [" + lMode + "]", textSize);
        }
        if (!rMode.empty() && rMode != "NULL") {
            textWidth2 += D2D::getTextWidth(" [" + rMode + "]", textSize);
        }
    }

    return (textWidth1 > textWidth2);
}

void Arraylist::onD2DRender() {
    // NULL CHECKS
    LocalPlayer* localPlayer = Game::getLocalPlayer();
    if (!localPlayer)
        return;

    if (!Game::clientInstance || !Game::clientInstance->guiData)
        return;

    Vec2<float> windowSize = Game::clientInstance->guiData->windowSizeReal;
    Vec2<float> windowSizeScaled = Game::clientInstance->guiData->windowSizeScaled;

    //float textSize = 1.f;
    float textPaddingX = std::max(1.f, ((float)spacing + 3.f)) * textSize;
    float textPaddingY = (float)spacing * textSize;
    float textHeight = D2D::getTextHeight("", textSize);

    float lineWidth = 1.5f * textSize;

    Vec2<float> Pos = Vec2<float>(windowSize.x - (float)offset, (float)offset);
    if (bottom)
        Pos.y = windowSize.y - (textHeight + textPaddingY * 2.f) - (float)offset;

    UIColor mainColor = UIColor(color.r, color.g, color.b);
    UIColor bracketUIColor = UIColor(bracketColor.r, bracketColor.g, bracketColor.b);
    UIColor modeColor = UIColor(255, 255, 255);
    if (modeColorEnum == 1)
        modeColor = UIColor(175, 175, 175);

    static float timeAccumulator = 0.f;
    timeAccumulator += D2D::deltaTime;

    // MODULE LIST SAFE COPY
    static std::vector<Module*> moduleList = ModuleManager::moduleList;
    std::sort(moduleList.begin(), moduleList.end(), sortByLength);

    int index = 0;
    Vec4<float> lastRect;

    for (auto& mod : moduleList) {
        // NULL CHECK
        if (!mod)
            continue;

        std::string moduleName = mod->getModuleName();
        if (moduleName.empty())
            continue;

        std::string modeText = mod->getModeText();
        if (modeText.empty())
            modeText = "NULL";

        bool shouldRender = (mod->isEnabled() && mod->isVisible());

        if (!showModes)
            modeText = "NULL";

        if (rainbow)
            mainColor = ColorUtil::getRainbowColor(7.f, 1.f, 1.f, (int)(index * 200 * (bottom ? -1.f : 1.f)));

        if (rainbowBrackets)
            bracketUIColor = ColorUtil::getRainbowColor(7.f, 1.f, 1.f, (int)(index * 200 * (bottom ? -1.f : 1.f) + 100));

        // Safe animation
        mod->arraylistAnim = Math::lerp(mod->arraylistAnim, shouldRender ? 1.05f : -0.1f, D2D::deltaTime * 15.f);
        mod->arraylistAnim = std::clamp(mod->arraylistAnim, 0.f, 1.f);

        if (mod->arraylistAnim > 0.f) {
            float fullTextWidth = D2D::getTextWidth(moduleName, textSize);

            if (modeText != "NULL")
                fullTextWidth += D2D::getTextWidth(" [" + modeText + "]", textSize);

            Vec4<float> rectPos = Vec4<float>(
                Pos.x - textPaddingX - fullTextWidth - textPaddingX,
                Pos.y,
                Pos.x,
                Pos.y + textPaddingY + textHeight + textPaddingY
            );

            float animRect = (windowSize.x + 25.f - rectPos.x) * (1.f - mod->arraylistAnim);
            rectPos.x += animRect;
            rectPos.z += animRect;

            Vec2<float> textPos = Vec2<float>(rectPos.x + textPaddingX, rectPos.y + textPaddingY);

            D2D::fillRectangle(rectPos, UIColor(0, 0, 0, opacity));

            float waveFrequency = 10.f;
            float waveAmplitude = 0.15f;
            float xOffset = 0.f;

            // DEFENSIVE DRAWING
            if (useWavyText && !moduleName.empty()) {
                for (int i = 0; i < (int)moduleName.size(); i++) {
                    char c = moduleName[i];
                    float wavePhase = timeAccumulator * waveFrequency + i;
                    float waveValue = (std::sin(wavePhase) + 1.f) / 2.f;

                    UIColor darkColor(
                        (int)(mainColor.r * 0.75f),
                        (int)(mainColor.g * 0.75f),
                        (int)(mainColor.b * 0.75f),
                        mainColor.a
                    );

                    UIColor charColor(
                        (int)(darkColor.r + (mainColor.r - darkColor.r) * waveValue),
                        (int)(darkColor.g + (mainColor.g - darkColor.g) * waveValue),
                        (int)(darkColor.b + (mainColor.b - darkColor.b) * waveValue),
                        mainColor.a
                    );

                    D2D::drawText(Vec2<float>(textPos.x + xOffset, textPos.y), std::string(1, c), charColor, textSize, true);
                    xOffset += D2D::getTextWidth(std::string(1, c), textSize);
                }
            }
            else {
                D2D::drawText(textPos, moduleName, mainColor, textSize, true);
                xOffset += D2D::getTextWidth(moduleName, textSize);
            }

            // Draw mode text with brackets
            if (modeText != "NULL" && !modeText.empty()) {
                // Draw opening bracket
                D2D::drawText(Vec2<float>(textPos.x + xOffset, textPos.y), " [", bracketUIColor, textSize, true);
                xOffset += D2D::getTextWidth(" [", textSize);

                // Draw mode text
                D2D::drawText(Vec2<float>(textPos.x + xOffset, textPos.y), modeText, modeColor, textSize, true);
                xOffset += D2D::getTextWidth(modeText, textSize);

                // Draw closing bracket
                D2D::drawText(Vec2<float>(textPos.x + xOffset, textPos.y), "]", bracketUIColor, textSize, true);
            }

            // Outline
            if (outline) {
                D2D::fillRectangle(Vec4<float>(rectPos.x - lineWidth, rectPos.y, rectPos.x, rectPos.w), mainColor);
                D2D::fillRectangle(Vec4<float>(rectPos.z, rectPos.y, rectPos.z + lineWidth, rectPos.w), mainColor);

                if (index == 0) {
                    if (bottom)
                        D2D::fillRectangle(Vec4<float>(rectPos.x - lineWidth, rectPos.w, rectPos.z + lineWidth, rectPos.w + lineWidth), mainColor);
                    else
                        D2D::fillRectangle(Vec4<float>(rectPos.x - lineWidth, rectPos.y - lineWidth, rectPos.z + lineWidth, rectPos.y), mainColor);
                }
                else {
                    if (bottom)
                        D2D::fillRectangle(Vec4<float>(lastRect.x - lineWidth, rectPos.w - lineWidth, rectPos.x, rectPos.w), mainColor);
                    else
                        D2D::fillRectangle(Vec4<float>(lastRect.x - lineWidth, rectPos.y, rectPos.x, rectPos.y + lineWidth), mainColor);
                }
            }

            lastRect = rectPos;
        }

        float yAnim = mod->arraylistAnim * 1.25f;
        yAnim = std::min(yAnim, 1.f);

        Pos.y += (textHeight + textPaddingY * 2.f) * yAnim * (bottom ? -1.f : 1.f);

        if (shouldRender)
            index++;
    }

    if (outline) {
        if (bottom)
            D2D::fillRectangle(Vec4<float>(lastRect.x - lineWidth, lastRect.y - lineWidth, lastRect.z + lineWidth, lastRect.y), mainColor);
        else
            D2D::fillRectangle(Vec4<float>(lastRect.x - lineWidth, lastRect.w, lastRect.z + lineWidth, lastRect.w + lineWidth), mainColor);
    }
}