#include "CrystalChams.h"
#include <unordered_map>
#include <cmath>
bool drawCenter = true;

CrystalChams::CrystalChams() : Module("CrystalChams", "Chams for end crystal", Category::RENDER) {
    registerSetting(new ColorSetting("Fill Color", "Color of the chams", &fillColor, fillColor));
    registerSetting(new ColorSetting("Line Color", "Color of the chams", &lineColor, lineColor));
    registerSetting(new SliderSetting<float>("Speed", "Rotating speed", &rotateSpeed, rotateSpeed, 0.f, 2.f));
    registerSetting(new SliderSetting<float>("Scale", "Crystal scale", &scale, scale, 0.f, 2.f));
    registerSetting(new SliderSetting<float>("Fade Duration", "Fade out duration in seconds", &fadeDuration, fadeDuration, 0.1f, 2.0f));
    registerSetting(new SliderSetting<float>("Bob Amount", "Height of bobbing animation", &bobAmount, bobAmount, 0.0f, 2.0f));
    registerSetting(new SliderSetting<float>("Bob Speed", "Speed of bobbing animation", &bobSpeed, bobSpeed, 0.1f, 5.0f));
    //registerSetting(new BoolSetting("Center", "Draw the center box", &drawCenter, true));
}

void CrystalChams::onLevelRender() {
    LocalPlayer* localPlayer = Game::getLocalPlayer();
    if (!localPlayer || !localPlayer->level) return;

    static float bobTime = 0.0f;
    bobTime += MCR::deltaTime * bobSpeed;

    std::unordered_map<int, Actor*> currentCrystals;
    for (Actor* actor : localPlayer->level->getRuntimeActorList()) {
        if (!actor) continue;
        if (actor->getActorTypeComponent()->id != 71) continue;

        int rId = actor->getRuntimeIDComponent()->runtimeId.id;
        currentCrystals[rId] = actor;

        if (crystalAnimations.find(rId) == crystalAnimations.end()) {
            CrystalAnimationData animData;
            animData.angle = Math::randomFloat(0.f, 360.f);
            animData.alive = true;
            animData.fadeStartTime = 0.0f;
            animData.bobOffset = 0.0f;
            crystalAnimations[rId] = animData;
        }
        else {
            crystalAnimations[rId].alive = true;
            crystalAnimations[rId].fadeStartTime = 0.0f;
        }
    }

    for (auto it = crystalAnimations.begin(); it != crystalAnimations.end();) {
        int rId = it->first;
        CrystalAnimationData& animData = it->second;

        animData.bobOffset = (sin(bobTime) + 1.0f) * 0.5f * bobAmount;

        if (currentCrystals.find(rId) == currentCrystals.end()) {
            if (animData.alive) {
                animData.alive = false;
                animData.fadeStartTime = 0.0f; 
            }

            animData.fadeStartTime += MCR::deltaTime; 
            float fadeProgress = animData.fadeStartTime / fadeDuration;
            if (fadeProgress >= 1.0f) {
                it = crystalAnimations.erase(it);
                continue;
            }
        }

        ++it;
    }

    for (auto& [rId, animData] : crystalAnimations) {
        Actor* actor = nullptr;
        if (currentCrystals.find(rId) != currentCrystals.end()) {
            actor = currentCrystals[rId];
        }

        animData.angle = fmod(animData.angle + (rotateSpeed * MCR::deltaTime), 360.f);

        float fadeFactor;
        if (animData.alive) {
            fadeFactor = 1.0f;
        }
        else {
            fadeFactor = 1.0f - animData.fadeStartTime / fadeDuration;
            if (fadeFactor < 0.0f) fadeFactor = 0.0f;
        }


        if (fadeFactor <= 0.0f) continue;

        Vec3<float> crystalPos;
       
        if (actor) {
            crystalPos = actor->getEyePos().add(0.f, 0.4f + animData.bobOffset, 0.f);
            lastKnownPositions[rId] = actor->getEyePos();
        }
        else if (lastKnownPositions.find(rId) != lastKnownPositions.end()) {
            crystalPos = lastKnownPositions[rId].add(0.f, 0.4f + animData.bobOffset, 0.f);
        }
        else {
            continue;
        }


        AABB aabb = AABB(crystalPos.sub(0.5f), crystalPos.add(0.5f));

        UIColor fadedFillColor = fillColor;
        UIColor fadedLineColor = lineColor;

        fadedFillColor.a = static_cast<int>(fillColor.a * fadeFactor);
        fadedLineColor.a = static_cast<int>(lineColor.a * fadeFactor);

        float finalScale = scale;
        if (!animData.alive) {
            finalScale = scale * (0.8f + 0.2f * fadeFactor);
        }

        MCR::drawBox3dFilled(aabb, fadedFillColor, fadedLineColor, 0.65f * finalScale, MCR::BoxRotation(Vec3<float>(1.f, 1.f, 0.f), animData.angle));
        MCR::drawBox3dFilled(aabb, fadedFillColor, fadedLineColor, 0.90f * finalScale, MCR::BoxRotation(Vec3<float>(1.f, 1.f, 0.f), animData.angle - 5.f));
        MCR::drawBox3dFilled(aabb, fadedFillColor, fadedLineColor, 1.f * finalScale, MCR::BoxRotation(Vec3<float>(1.f, 1.f, 0.f), animData.angle - 10.f));
    }
}