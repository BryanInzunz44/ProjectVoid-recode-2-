#include "ViewModel.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <cstdint>

// Helpers assumed from your base:
// FindSignature(pattern) -> uintptr_t or void*
// MemoryUtil::copyBytes(src, dst, len)
// MemoryUtil::patchBytes(dst, src, len)
// Game::getLocalPlayer()
// Game::isRightClickDown()

ViewModel::ViewModel()
    : Module("ViewModel", "Custom item view model", Category::RENDER) {
    installSettings();
    tryLocateNoEat();                // early: so the first tick can patch if enabled
    if (NoEatBob) applyNoEat();      // immediate compliance with saved config
}

ViewModel::~ViewModel() {
    restoreEat(); // guarantee original instructions on teardown
}

void ViewModel::installSettings() {
    registerSetting(new BoolSetting("Reset", "Reset all viewmodel settings", &Reset, false));
    registerSetting(new BoolSetting("NoEatBob", "Disable vanilla eat-bob animation", &NoEatBob, false));
    registerSetting(new BoolSetting("Eating", "Apply eating-only transforms while eating", &Eating, false));

    // Normal transforms
    registerSetting(new Vec3Setting<float>("M-Hand Translate", "Offset the main-hand item",
        &mhTrans, mhTrans, Vec3<float>(-2.f, -2.f, -2.f), Vec3<float>(2.f, 2.f, 2.f)));
    registerSetting(new Vec3Setting<float>("M-Hand Scale", "Scale the main-hand item",
        &mhScale, mhScale, Vec3<float>(0.f, 0.f, 0.f), Vec3<float>(4.f, 4.f, 4.f)));

    registerSetting(new Vec3Setting<float>("O-Hand Translate", "Offset the off-hand item",
        &ohTrans, ohTrans, Vec3<float>(-2.f, -2.f, -2.f), Vec3<float>(2.f, 2.f, 2.f)));
    registerSetting(new Vec3Setting<float>("O-Hand Scale", "Scale the off-hand item",
        &ohScale, ohScale, Vec3<float>(0.f, 0.f, 0.f), Vec3<float>(4.f, 4.f, 4.f)));

    // Eating-only transforms (main-hand while eating)
    registerSetting(new Vec3Setting<float>("Eating Translate", "Main-hand offset while eating",
        &eatTrans, eatTrans, Vec3<float>(-2.f, -2.f, -2.f), Vec3<float>(2.f, 2.f, 2.f)));
    registerSetting(new Vec3Setting<float>("Eating Scale", "Main-hand scale while eating",
        &eatScale, eatScale, Vec3<float>(0.f, 0.f, 0.f), Vec3<float>(4.f, 4.f, 4.f)));
}

void ViewModel::onEnable() {
    tryLocateNoEat();
    if (NoEatBob) applyNoEat(); else restoreEat();
}

void ViewModel::onDisable() {
    restoreEat();
}

void ViewModel::onClientTick() {
    if (Reset) {
        mhTrans = { 0.f, 0.f, 0.f };
        mhScale = { 1.f, 1.f, 1.f };
        ohTrans = { 0.f, 0.f, 0.f };
        ohScale = { 1.f, 1.f, 1.f };
        eatTrans = { 0.f, 0.f, 0.f };
        eatScale = { 1.f, 1.f, 1.f };
        Reset = false;
    }

    // keep patch state aligned with toggle; idempotent
    if (NoEatBob) applyNoEat(); else restoreEat();
}

void ViewModel::onNormalTick(LocalPlayer* /*lp*/) {
    // no special logic here; transforms are applied in hooks
}

void ViewModel::onLevelRender() {
    // keep it tidy; no special logic needed
    if (NoEatBob) applyNoEat(); else restoreEat();
}

bool ViewModel::isEatingNow() {
#ifdef _WIN32
    if ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) == 0) return false;
    if (auto* lp = Game::getLocalPlayer()) {
        // Prefer lp->isUsingItem() if available
        // return lp->isUsingItem();
        return lp->getItemUseDuration() > 0;
    }
    return false;
#else
    return false;
#endif
}

void ViewModel::tryLocateNoEat() {
    if (sNoEatAddr) return;

    // Anchor on MOVSS so sNoEatAddr points exactly at F3 0F 10 0C 88
    void* p = (void*)FindSignature("F3 0F 10 0C 88 F3 0F 59 0D ? ? ? ? 8B 05");
    if (!p) return;

    sNoEatAddr = p;
    if (!sOgSaved) {
        MemoryUtil::copyBytes(sNoEatAddr, sOg5, 5);
        sOgSaved = true;
    }
}

void ViewModel::applyNoEat() {
    if (!sNoEatAddr || !sOgSaved) return;

    uint8_t cur[5] = {};
    MemoryUtil::copyBytes(sNoEatAddr, cur, 5);

    // Already XORPS?
    if (cur[0] == 0x0F && cur[1] == 0x57) { sPatched = true; return; }
    // Sanity: MOVSS F3 0F 10
    if (!(cur[0] == 0xF3 && cur[1] == 0x0F && cur[2] == 0x10)) return;

    // Extract XMM reg from ModRM (cur[3]): reg = (ModRM>>3)&7
    const uint8_t modrm = cur[3];
    const uint8_t reg = (modrm >> 3) & 0x07;          // xmm0..xmm7
    const uint8_t rr = (uint8_t)(0xC0 | (reg << 3) | reg); // 11 | reg | r/m=reg

    uint8_t patch[5] = { 0x0F, 0x57, rr, 0x90, 0x90 }; // XORPS xmmN,xmmN ; NOP ; NOP

#ifdef _WIN32
    DWORD oldProt{};
    VirtualProtect(sNoEatAddr, 5, PAGE_EXECUTE_READWRITE, &oldProt);
#endif

    MemoryUtil::patchBytes(sNoEatAddr, patch, 5);

#ifdef _WIN32
    FlushInstructionCache(GetCurrentProcess(), sNoEatAddr, 5);
    VirtualProtect(sNoEatAddr, 5, oldProt, &oldProt);
#endif

    sPatched = true;
}

void ViewModel::restoreEat() {
    if (!sNoEatAddr || !sOgSaved) { sPatched = false; return; }

    uint8_t cur[5] = {};
    MemoryUtil::copyBytes(sNoEatAddr, cur, 5);

    // Only restore if our XORPS is present
    if (!(cur[0] == 0x0F && cur[1] == 0x57)) { sPatched = false; return; }

#ifdef _WIN32
    DWORD oldProt{};
    VirtualProtect(sNoEatAddr, 5, PAGE_EXECUTE_READWRITE, &oldProt);
#endif

    MemoryUtil::patchBytes(sNoEatAddr, sOg5, 5);

#ifdef _WIN32
    FlushInstructionCache(GetCurrentProcess(), sNoEatAddr, 5);
    VirtualProtect(sNoEatAddr, 5, oldProt, &oldProt);
#endif

    sPatched = false;
}
