#include "AnchorAura.h"
#include "../../../ModuleManager.h"
#include <algorithm>
#include <cmath>
#include <cfloat>
#include <array>

#if defined(_MSC_VER)
#  define AI_FORCEINLINE __forceinline
#else
#  define AI_FORCEINLINE inline __attribute__((always_inline))
#endif

// Optional LocalPlayer client-slot fields (uncomment the one your SDK has)
// #define HAS_LP_FIELD_selectedHotbarSlot
// #define HAS_LP_FIELD_mSelectedSlot
// #define HAS_LP_FIELD_hotbarSlot
// #define HAS_LP_FIELD_mSelectedItemSlot

// ---------------- IDs ----------------
static constexpr int kIdGlowstone = 89;
static constexpr int kIdRespawnAnchor = 527;
static constexpr int kItemRespAnchor = 65264;
static constexpr int kIdObsidian = 49;
static constexpr int kIdEndCrystalATC = 71;   // ActorTypeComponent id for End Crystal (Bedrock)

static constexpr uint8_t kExplosionSize = 6;

// ---------------- Net budget & sync gates ----------------
namespace {
    constexpr int  kNetCapPerTick = 10;
    constexpr int  kUseAttempts = 3;
    constexpr int  kDetSyncDelayMinTicks = 3;
    constexpr int  kDetSoundGateTicks = 6;
    constexpr int  kDetStaticExtraTicks = 3;

    struct ShadowAnchor {
        BlockPos pos{};
        int      tickPlaced = -1000000;
        int      lastChargeTick = -1000000;
        int      level = 0; // 0..4
        bool     used = false;
    };
    constexpr int kShadowCap = 8;
    ShadowAnchor g_shadow[kShadowCap];

    struct SoundLatch { BlockPos pos{}; int tick = -1000000; bool used = false; };
    constexpr int kSoundCap = 16;
    SoundLatch g_chargeSounds[kSoundCap];

    struct DetPending {
        BlockPos pos{};
        int readyTick = -1000000;
        int startedTick = -1000000;
        bool used = false;
    };
    constexpr int kDetCap = 8;
    DetPending g_det[kDetCap];

    int  g_tick = 0;
    int  g_actionsThisTick = 0;

    bool g_inSilentAct = false;

    inline void shadowReset() { for (auto& s : g_shadow) s.used = false; }
    inline ShadowAnchor* shadowFind(const BlockPos& p) { for (auto& s : g_shadow) if (s.used && s.pos == p) return &s; return nullptr; }
    inline ShadowAnchor* shadowAlloc(const BlockPos& p) {
        ShadowAnchor* slot = nullptr; for (auto& s : g_shadow) if (!s.used) { slot = &s; break; }
        if (!slot) { slot = &g_shadow[0]; for (auto& s : g_shadow) if (s.tickPlaced < slot->tickPlaced) slot = &s; }
        slot->used = true; slot->pos = p; slot->tickPlaced = g_tick; slot->lastChargeTick = -1000000; slot->level = 0; return slot;
    }
    inline void shadowMarkPlaced(const BlockPos& p) { auto* s = shadowFind(p); if (!s) s = shadowAlloc(p); s->tickPlaced = g_tick; }
    inline void shadowBumpCharge(const BlockPos& p) { auto* s = shadowFind(p); if (!s) s = shadowAlloc(p); s->lastChargeTick = g_tick; s->level = std::min(4, s->level + 1); }
    inline int  shadowChargeAge(const BlockPos& p) { if (auto* s = shadowFind(p)) return g_tick - s->lastChargeTick; return 1e9; }
    inline void shadowResetAt(const BlockPos& p) { if (auto* s = shadowFind(p)) s->used = false; }

    inline void soundReset() { for (auto& s : g_chargeSounds) s.used = false; }
    inline void soundHit(const BlockPos& p) {
        for (auto& s : g_chargeSounds) if (s.used && s.pos == p) { s.tick = g_tick; return; }
        SoundLatch* slot = nullptr; for (auto& s : g_chargeSounds) if (!s.used) { slot = &s; break; }
        if (!slot) { slot = &g_chargeSounds[0]; for (auto& s : g_chargeSounds) if (s.tick < slot->tick) slot = &s; }
        slot->used = true; slot->pos = p; slot->tick = g_tick;
    }
    inline int soundAge(const BlockPos& p) { for (auto& s : g_chargeSounds) if (s.used && s.pos == p) return g_tick - s.tick; return 1e9; }

    inline void detReset() { for (auto& d : g_det) d.used = false; }
    inline DetPending* detFind(const BlockPos& p) { for (auto& d : g_det) if (d.used && d.pos == p) return &d; return nullptr; }
    inline DetPending* detAlloc(const BlockPos& p) {
        DetPending* slot = nullptr; for (auto& d : g_det) if (!d.used) { slot = &d; break; }
        if (!slot) { slot = &g_det[0]; for (auto& d : g_det) if (d.startedTick < slot->startedTick) slot = &d; }
        slot->used = true; slot->pos = p; slot->readyTick = g_tick + kDetSyncDelayMinTicks; slot->startedTick = g_tick;
        return slot;
    }
    inline void detClearAt(const BlockPos& p) { if (auto* d = detFind(p)) d->used = false; }

#ifdef HAS_WORLDUTIL_GETBLOCKDATAAUX
    inline int getAnchorAux(const BlockPos& p) { return WorldUtil::getBlockDataAux(p); }
#else
    inline int getAnchorAux(const BlockPos& p) { (void)p; return -1; }
#endif

    inline int getAnchorChargeLevelFast(const BlockPos& p) {
        if (auto* s = shadowFind(p)) return std::min(4, std::max(0, s->level));
        return getAnchorAux(p);
    }

    // Use-on helper
    inline bool useItemOn(LocalPlayer* lp, const BlockPos& pos, int face, const Vec3<float>& hit) {
        if (!lp || !lp->gameMode) return false;
#ifdef HAS_GAMEMODE_USEITEMON_V2_HITVEC
        return lp->gameMode->useItemOn(pos, face, hit, false);
#elif defined(HAS_GAMEMODE_USEITEMON_V1)
        return lp->gameMode->useItemOn(pos, face, pos.CastTo<float>().add(0.5f, 0.5f, 0.5f), false);
#elif defined(HAS_PLAYERUTIL_USEITEMONBLOCK_HITVEC)
        return PlayerUtil::useItemOnBlock(pos, face, hit);
#else
        return lp->gameMode->buildBlock(pos, face, false);
#endif
    }

    // client-slot field read/write
    static AI_FORCEINLINE uint8_t readClientSlot(LocalPlayer* lp) {
        if (!lp) return InventoryUtil::getSelectedSlot();
#if defined(HAS_LP_FIELD_selectedHotbarSlot)
        return lp->selectedHotbarSlot;
#elif defined(HAS_LP_FIELD_mSelectedSlot)
        return lp->mSelectedSlot;
#elif defined(HAS_LP_FIELD_hotbarSlot)
        return lp->hotbarSlot;
#elif defined(HAS_LP_FIELD_mSelectedItemSlot)
        return lp->mSelectedItemSlot;
#else
        return InventoryUtil::getSelectedSlot();
#endif
    }
    static AI_FORCEINLINE void writeClientSlot(LocalPlayer* lp, uint8_t idx, bool& usedVisibleFallback) {
        usedVisibleFallback = false;
        if (!lp) return;
#if defined(HAS_LP_FIELD_selectedHotbarSlot)
        lp->selectedHotbarSlot = idx; return;
#elif defined(HAS_LP_FIELD_mSelectedSlot)
        lp->mSelectedSlot = idx; return;
#elif defined(HAS_LP_FIELD_hotbarSlot)
        lp->hotbarSlot = idx; return;
#elif defined(HAS_LP_FIELD_mSelectedItemSlot)
        lp->mSelectedItemSlot = idx; return;
#else
        InventoryUtil::switchSlot(idx);
        usedVisibleFallback = true;
        return;
#endif
    }

    // Robust glowstone slot finder
    AI_FORCEINLINE uint8_t findGlowHotbarSlot() {
        uint8_t s = InventoryUtil::findItemSlotInHotbar(kIdGlowstone);
        if (s != 0xFF) return s;
#ifdef HAS_INV_FIND_BY_NAME_HOTBAR
        s = InventoryUtil::findItemSlotInHotbarByName("glowstone");
        if (s != 0xFF) return s;
        s = InventoryUtil::findItemSlotInHotbarByName("glow");
        if (s != 0xFF) return s;
#endif
#ifdef HAS_INVENTORYUTIL_GETHOTBARITEM
        for (uint8_t i = 0; i < 9; ++i) {
            const ItemStack* it = InventoryUtil::getHotbarItem(i);
            if (!it || !it->isValid()) continue;
#ifdef HAS_ITEMSTACK_GETNAME
            std::string nm = it->getName();
            for (auto& c : nm) c = (char)std::tolower((unsigned char)c);
            if (nm.find("glowstone") != std::string::npos) return i;
            if (nm.find("glow") != std::string::npos && nm.find("dust") == std::string::npos) return i;
#endif
        }
#endif
        return 0xFF;
    }
}

// ---------------- Member silent-swap wrapper ----------------
template<typename F>
inline bool AnchorAura::swap_act(uint8_t wantSlot, F&& act) {
    LocalPlayer* lp = Game::getLocalPlayer();
    if (!lp) return false;
    if (g_actionsThisTick >= kNetCapPerTick) return false;

    ensureCycleStartSnapshot();

    const uint8_t prevClient = readClientSlot(lp);
    const uint8_t prevServer = PlayerUtil::selectedSlotServerSide;
    const bool    needSwitch = (wantSlot != 0xFF && wantSlot != prevClient);

    if (silent) {
        g_inSilentAct = true;

        bool usedVisibleFallback = false;
        if (needSwitch) {
            writeClientSlot(lp, wantSlot, usedVisibleFallback);
            if (prevServer != wantSlot && g_actionsThisTick < kNetCapPerTick) {
                InventoryUtil::sendMobEquipment(wantSlot);
                ++g_actionsThisTick;
            }
        }

        const bool ok = act();
        if (ok) ++g_actionsThisTick;

        if (needSwitch) {
            bool dummy = false;
            writeClientSlot(lp, prevClient, dummy);
            if (prevServer != wantSlot && g_actionsThisTick < kNetCapPerTick) {
                InventoryUtil::sendMobEquipment(prevServer);
                ++g_actionsThisTick;
            }
        }

        g_inSilentAct = false;
        return ok;
    }

    if (needSwitch) {
        InventoryUtil::switchSlot(wantSlot);
        ++g_actionsThisTick;
        if (java && PlayerUtil::selectedSlotServerSide != wantSlot && g_actionsThisTick < kNetCapPerTick) {
            InventoryUtil::sendMobEquipment(wantSlot);
            ++g_actionsThisTick;
        }
        if (g_actionsThisTick >= kNetCapPerTick) return false;
    }

    const bool ok = act();
    if (ok) ++g_actionsThisTick;

    if (needSwitch && g_actionsThisTick < kNetCapPerTick) {
        InventoryUtil::switchSlot(prevClient);
        ++g_actionsThisTick;
        if (java && PlayerUtil::selectedSlotServerSide != prevClient && g_actionsThisTick < kNetCapPerTick) {
            InventoryUtil::sendMobEquipment(prevClient);
            ++g_actionsThisTick;
        }
    }
    return ok;
}

// Aim at the block center (slight Y bias)
void AnchorAura::aimAtBlock(const BlockPos& pos, float yOffset) {
    Vec3<float> hit = pos.CastTo<float>().add(0.5f, yOffset, 0.5f);
#ifdef HAS_PLAYERUTIL_FACEPOSITION
    PlayerUtil::facePosition(hit, /*silent*/true);
#elif defined(HAS_PLAYERUTIL_FACEPOSITION_INSTANT)
    PlayerUtil::facePositionInstant(hit);
#else
    (void)hit;
#endif
}

// ---------------- caches ----------------
inline uint32_t AnchorAura::hashPos(const BlockPos& p) {
    uint32_t x = (uint32_t)p.x, y = (uint32_t)p.y, z = (uint32_t)p.z;
    uint32_t h = x * 0x9E3779B1u ^ y * 0x85EBCA6Bu ^ z * 0xC2B2AE35u;
    h ^= h >> 16; h *= 0x7FEB352Du; h ^= h >> 15; h *= 0x846CA68Bu; h ^= h >> 16; return h;
}
bool AnchorAura::validLookup(const BlockPos& p, bool& out) {
    const uint32_t m = VALID_CAP - 1; uint32_t i = hashPos(p) & m;
    for (int s = 0; s < VALID_CAP; ++s, i = (i + 1) & m) { auto& e = validCache[i]; if (!e.used) return false; if (e.p == p) { out = e.ok; return true; } }
    return false;
}
void AnchorAura::validStore(const BlockPos& p, bool ok) {
    const uint32_t m = VALID_CAP - 1; uint32_t i = hashPos(p) & m;
    for (int s = 0; s < VALID_CAP; ++s, i = (i + 1) & m) { auto& e = validCache[i]; if (!e.used || e.p == p) { e.p = p; e.ok = ok; e.used = true; return; } }
    validCache[0] = { p, ok, true };
}
bool AnchorAura::seenLookup(const BlockPos& p, float& out) {
    const uint32_t m = SEEN_CAP - 1; uint32_t i = hashPos(p) & m;
    for (int s = 0; s < SEEN_CAP; ++s, i = (i + 1) & m) { auto& e = seenCache[i]; if (!e.used) return false; if (e.p == p) { out = e.val; return true; } }
    return false;
}
void AnchorAura::seenStore(const BlockPos& p, float v) {
    const uint32_t m = SEEN_CAP - 1; uint32_t i = hashPos(p) & m;
    for (int s = 0; s < SEEN_CAP; ++s, i = (i + 1) & m) { auto& e = seenCache[i]; if (!e.used || e.p == p) { e.p = p; e.val = v; e.used = true; return; } }
    seenCache[0] = { p, v, true };
}
bool AnchorAura::blockLookup(const BlockPos& p, int& out) {
    const uint32_t m = BLOCK_CAP - 1; uint32_t i = hashPos(p) & m;
    for (int s = 0; s < BLOCK_CAP; ++s, i = (i + 1) & m) { auto& e = blockCache[i]; if (!e.used) return false; if (e.p == p) { out = e.id; return true; } }
    return false;
}
void AnchorAura::blockStore(const BlockPos& p, int id) {
    const uint32_t m = BLOCK_CAP - 1; uint32_t i = hashPos(p) & m;
    for (int s = 0; s < BLOCK_CAP; ++s, i = (i + 1) & m) { auto& e = blockCache[i]; if (!e.used || e.p == p) { e.p = p; e.id = id; e.used = true; return; } }
    blockCache[0] = { p, id, true };
}
AI_FORCEINLINE int AnchorAura::getBlockIdCached(const BlockPos& p) {
    if (shadowFind(p)) return kIdRespawnAnchor;
    int id; if (blockLookup(p, id)) return id;
    Block* b = WorldUtil::getBlock(p);
    id = (b && b->blockLegacy) ? b->blockLegacy->blockId : -1;
    blockStore(p, id); return id;
}

// ---------------- ctor ----------------
AnchorAura::AnchorAura()
    : Module("AnchorAura", "Automaticlly anchor others", Category::COMBAT) {
    // Ranges & delays
    registerSetting(new SliderSetting<float>("Target Range", "Scan radius for targets", &targetRange, 12.f, 1.f, 12.f));
    registerSetting(new SliderSetting<float>("Place Range", "Max place distance", &placeRange, 6.f, 1.f, 12.f));
    registerSetting(new SliderSetting<int>("Place Delay", "Ticks between place attempts", &placeDelay, 0, 0, 20));
    registerSetting(new SliderSetting<int>("Ignite Delay", "Ticks between charge attempts", &igniteDelay, 0, 0, 20));
    registerSetting(new SliderSetting<int>("Detonate Delay", "Ticks between detonation attempts", &detonateDelay, 0, 0, 20));

    // Search behavior
    registerSetting(new BoolSetting("Hardcode", "Use quick patterns (else damage scan)", &hardcode, false));
    registerSetting(new SliderSetting<float>("Min Damage", "Minimum damage (scan mode)", &minDamage, 6.f, 1.f, 20.f, [&] {return !hardcode; }));
    registerSetting(new SliderSetting<int>("Proximity", "Search radius (scan mode)", &proximity, 3, 0, 6, [&] {return !hardcode; }));
    registerSetting(new BoolSetting("Diagonals", "Try diagonal offsets", &diagonals, true));
    registerSetting(new BoolSetting("Damage Priority", "Sort by damage (else distance)", &damagePriority, true));
    registerSetting(new BoolSetting("Self", "Include yourself as a target", &self, false));

    // QoL
    registerSetting(new BoolSetting("Java", "Java logic", &java, false));
    registerSetting(new BoolSetting("EatStop", "Pause while eating/using items", &eatStop, true));
    registerSetting(new BoolSetting("Silent", "Swap → act → swap back instantly", &silent, true));

    // NEW: Surround-like crystal check
    registerSetting(new BoolSetting("Crystal Check", "Attack nearby end crystals each tick", &crystalCheck, true));
    registerSetting(new SliderSetting<float>("Crystal Range", "Range for crystal check (eye to eye)", &crystalRange, 4.f, 1.f, 6.f, [&] {return crystalCheck; }));

    // NEW: breaker toggles (advanced)
    registerSetting(new BoolSetting("BreakToPlace", "Break crystals blocking placement", &breakToPlace, false));
    registerSetting(new SliderSetting<int>("BreakAttempts", "Max crystals per burst near spot", &breakAttempts, 2, 1, 8, [&] {return breakToPlace; }));

    // Support
    registerSetting(new BoolSetting("Support", "Build a 3-block obsidian/netherite pillar", &support, true));

    // NEW: Netherite support option
    registerSetting(new BoolSetting("Use Netherite Support", "Prefer netherite block for support (fallback to obsidian)", &useNetheriteSupport, false));
    registerSetting(new SliderSetting<int>("Netherite Item ID", "Numeric item id for netherite block", &netheriteSupportItemId, 65266, 1, 200000));

    registerSetting(new ColorSetting("Render Color", "Placement box color (legacy)", &renderColor, renderColor));
    registerSetting(new BoolSetting("Render Support", "Draw planned support pillar", &renderSupport, renderSupport));
    registerSetting(new ColorSetting("Support Color", "Support pillar color (legacy)", &supportColor, supportColor));
    registerSetting(new BoolSetting("Disable Support On Complete", "Temporarily disable support after a successful head placement", &disableSupportOnComplete, true));

    // Render
    registerSetting(new BoolSetting("Render", "Render placement visuals", &render, true));
    registerSetting(new BoolSetting("Render Damage", "Show damage numbers", &dmgText, false, [&] {return render; }));
    registerSetting(new BoolSetting("Fade", "Fade render visuals", &fade, true, [&] {return render; }));
    registerSetting(new SliderSetting<float>("Fade Duration", "Duration of fade (s)", &fadeDuration, 1.f, 0.1f, 3.f, [&] {return render && fade; }));
    registerSetting(new BoolSetting("Lerp", "Slide animation for render", &lerp, true, [&] {return render; }));
    registerSetting(new SliderSetting<float>("Speed", "Lerp speed", &lerpSpeed, 10.f, 1.f, 20.f, [&] {return render && lerp; }));
    registerSetting(new BoolSetting("Flat", "Use 2D rendering", &flat, false, [&] {return render; }));
    registerSetting(new ColorSetting("Fill Color", "Render fill color", &color, UIColor(255, 255, 255, 120), true, true, [&] {return render; }));
    registerSetting(new ColorSetting("Line Color", "Render outline color", &lineColor, UIColor(255, 255, 255, 120), true, true, [&] {return render; }));
    registerSetting(new ColorSetting("Text Color", "Damage text color", &damageColor, UIColor(255, 255, 255, 255), false, true, [&] {return render && dmgText; }));

    entityList.reserve(64);
    targetList.reserve(16);
    renderList.reserve(8);
    renderSupportList.reserve(8);
    renderSlots.reserve(4);
    supportQueue.reserve(3);
}

// ---------------- utils ----------------
AI_FORCEINLINE void AnchorAura::clearLists() { entityList.clear(); targetList.clear(); renderList.clear(); renderSlots.clear(); }

AI_FORCEINLINE void AnchorAura::resetCycle(bool keepVisuals) {
    phase = Phase::WantPlace;
    haveCurrent = false;
    chargedOnce = false;
    currentScore = -FLT_MAX;
    currentTarget = nullptr;

    cdPlace = cdCharge = cdDet = 0;
    cycleFinishedThisTick = false;
    stallTicks = 0;

    // reset internal built-in pace on cycle reset
    internalPaceCd = 0;

    supportQueue.clear();
    plannedHeadPos = BlockPos{};
    supportPlanned = false;
    supportTarget = nullptr;
    lastPlacementWasSupport = false;
    cdSupport = 0;

    if (!keepVisuals) {
        renderSupportList.clear();
        renderSlots.clear();
        renderList.clear();
        fadeList.clear();
        boxAlpha = 0.f;
    }
}

AI_FORCEINLINE void AnchorAura::ensureCycleStartSnapshot() {
    if (!cycleHasStart) { cycleStartClientSlot = InventoryUtil::getSelectedSlot(); cycleHasStart = true; }
}
AI_FORCEINLINE void AnchorAura::restoreIfNeeded(LocalPlayer* lp) {
    if (!lp) return;
    if (!silent && cycleHasStart) {
        const uint8_t want = cycleStartClientSlot;
        if (want != 0xFF && InventoryUtil::getSelectedSlot() != want) {
            InventoryUtil::switchSlot(want);
            if (java && PlayerUtil::selectedSlotServerSide != want) InventoryUtil::sendMobEquipment(want);
        }
    }
    cycleHasStart = false; cycleStartClientSlot = 0xFF;
}

// Always keep the SERVER held slot on anchor when idle; never touch client/UI in silent mode
AI_FORCEINLINE void AnchorAura::ensureAnchorSelected() {
    if (slotAnchor == 0xFF)
        slotAnchor = InventoryUtil::findItemSlotInHotbar(kItemRespAnchor);

    const uint8_t want = slotAnchor;
    if (want == 0xFF) return;

    if (g_inSilentAct) return;

    if (silent) {
        if (PlayerUtil::selectedSlotServerSide != want && g_actionsThisTick < kNetCapPerTick) {
            InventoryUtil::sendMobEquipment(want);
            ++g_actionsThisTick;
        }
        return;
    }

    if (InventoryUtil::getSelectedSlot() != want) {
        InventoryUtil::switchSlot(want);
        if (java && PlayerUtil::selectedSlotServerSide != want)
            InventoryUtil::sendMobEquipment(want);
    }
}

// --- helpers reused ---
static AI_FORCEINLINE bool broadReject(const Vec3<float>& ec, float bx, float by, float bz) {
    const float ex = std::fabs(bx - ec.x), ez = std::fabs(bz - ec.z);
    if (ex > 1.7f || ez > 1.7f) return true;
    if (ec.y < by - 3.0f || ec.y > by + 3.5f) return true;
    return false;
}
AI_FORCEINLINE AnchorAura::ArmorInfo AnchorAura::computeArmorInfo(Actor* target) {
    uint8_t armor = 0, epf = 0;
    for (int i = 0; i < 4; ++i) { const ItemStack* a = target->getArmor(i); if (a->isValid()) { armor += a->item.get()->getArmorValue(); epf += 5; } }
    static constexpr uint8_t maxEpf = 25;
    const float armorF = 1.f - armor * 0.04f;
    const float epfR = std::min(std::ceilf(std::min(epf, maxEpf) * 0.5f), 20.f);
    return ArmorInfo{ armorF * (1.f - epfR * 0.04f) };
}
AI_FORCEINLINE float AnchorAura::damageUpperBound(float feetToBlockDist, const ArmorInfo& ai) {
    const float d = feetToBlockDist / (float)kExplosionSize; if (d > 1.f) return 0.f;
    const float impact = (1.f - d);
    const float raw = ((impact * impact + impact) * 0.5f) * (8.f * (float)kExplosionSize) + 1.f;
    return raw * ai.reductionFactor;
}
AI_FORCEINLINE float AnchorAura::getExplosionDamage(const BlockPos& p, Actor* actor, float exposure) {
    if (!actor || !actor->aabbShape) return 0.f;
    const AABB& aabb = actor->aabbShape->aabb;
    const Vec3<float> c = aabb.getCenter();
    const Vec3<float> feet(c.x, aabb.lower.y, c.z);
    const float dn = feet.dist(p.CastTo<float>()) / (float)kExplosionSize; if (dn > 1.f) return 0.f;
    const float impact = (1.f - dn) * exposure;
    const float rawf = ((impact * impact + impact) * 0.5f) * (8.f * kExplosionSize) + 1.f;
    uint8_t armor = 0, epf = 0; for (int i = 0; i < 4; ++i) { const ItemStack* ar = actor->getArmor(i); if (ar->isValid()) { armor += ar->item.get()->getArmorValue(); epf += 5; } }
    static constexpr uint8_t maxEpf = 25;
    float dmg = rawf; dmg -= dmg * armor * 0.04f; dmg -= dmg * std::min(std::ceilf(std::min(epf, maxEpf) * 0.5f), 20.f) * 0.04f;
    return std::max(0.f, dmg);
}

bool AnchorAura::isValid(const BlockPos& blockPos, Actor* actor, LocalPlayer* lp) {
    if (!lp || !actor) return false;
    bool cached; if (validLookup(blockPos, cached)) return cached;

    const int id = this->getBlockIdCached(blockPos);
    if (id == -1) { validStore(blockPos, false); return false; }
    if (id == kIdRespawnAnchor) { validStore(blockPos, true); return true; } // allow pre-placed anchors

    const Vec3<float> lpPos = lp->getPos();
    const float bx = blockPos.x + 0.5f, by = blockPos.y + 0.5f, bz = blockPos.z + 0.5f;
    {
        const float dx = lpPos.x - bx, dy = lpPos.y - by, dz = lpPos.z - bz;
        const float pr = (placeRange + 0.75f);
        if ((dx * dx + dy * dy + dz * dz) > pr * pr) { validStore(blockPos, false); return false; }
    }

    const AABB a(blockPos.CastTo<float>(), blockPos.CastTo<float>().add(1.f));
    for (Actor* e : entityList) {
        if (!e || !e->getActorTypeComponent() || !e->aabbShape) continue;
        if (!TargetUtil::isTargetValid(e, true, false) && e != lp) continue;
        const Vec3<float> ec = e->getPos(); if (broadReject(ec, bx, by, bz)) continue;

        AABB eA = e->aabbShape->aabb;
        if (e->getActorTypeComponent()->id == 319) {
            eA = TargetUtil::makeAABB(0.6f, e->aabbShape->height, e->getEyePos());
            if (!java) { eA.lower = eA.lower.sub(0.1f, 0, 0.1f); eA.upper = eA.upper.add(0.1f, 0, 0.1f); }
        }
        if (eA.intersects(a)) { validStore(blockPos, false); return false; }
    }
    if (!PlayerUtil::canPlaceBlock(blockPos, java)) { validStore(blockPos, false); return false; }

    validStore(blockPos, true); return true;
}

AI_FORCEINLINE float AnchorAura::scoreSpot(LocalPlayer* lp, Actor* target, const BlockPos& p) {
    if (!this->isValid(p, target, lp)) return -FLT_MAX;
    if (hardcode) { if (!damagePriority) return -lp->getPos().dist(p.CastTo<float>()); return 1.f; }
    const AABB& aabb = target->aabbShape->aabb;
    const Vec3<float> feet(aabb.getCenter().x, aabb.lower.y, aabb.getCenter().z);
    const float ub = damageUpperBound(feet.dist(p.CastTo<float>()), computeArmorInfo(target));
    if (ub < minDamage) return -FLT_MAX;

    float expo = 1.0f; const int id = this->getBlockIdCached(p);
    if (id != kIdRespawnAnchor) {
        float cached; if (!seenLookup(p, cached)) { cached = WorldUtil::getSeenPercent(p.CastTo<float>().add(0.5f, 0.f, 0.5f), target); seenStore(p, cached); }
        expo = cached;
    }
    return this->getExplosionDamage(p, target, expo);
}

bool AnchorAura::pickBestSpot(LocalPlayer* lp, Actor* target, BlockPos& outPos, float& outScore) {
    if (!lp || !target) return false;
    Vec3<float> tf = target->getPos().floor().sub(0.f, 1.f, 0.f);
    const BlockPos base((int)tf.x, (int)tf.y, (int)tf.z);

    bool have = false; float bestScore = -FLT_MAX; float bestDist2 = FLT_MAX; BlockPos best{};
    const Vec3<float> lpPos = lp->getPos(); const float pr = (placeRange + 0.75f); const float pr2 = pr * pr;

    const AABB& taabb = target->aabbShape->aabb;
    const Vec3<float> tFeet(taabb.getCenter().x, taabb.lower.y, taabb.getCenter().z);
    const ArmorInfo ai = computeArmorInfo(target);

    auto betterTie = [&](const BlockPos& p)->bool {
        if (p.y != best.y) return p.y > best.y;
        if (p.x != best.x) return p.x < best.x;
        return p.z < best.z;
        };
    auto consider = [&](const BlockPos& p, float hint) {
        const Vec3<float> pf = p.CastTo<float>();
        const float dx = lpPos.x - pf.x, dy = lpPos.y - pf.y, dz = lpPos.z - pf.z;
        if ((dx * dx + dy * dy + dz * dz) > pr2) return;
        if (!hardcode) {
            const float ub = damageUpperBound(tFeet.dist(p.CastTo<float>()), ai);
            if (ub < minDamage) return;
        }
        if (!this->isValid(p, target, lp)) return;
        if (hardcode && !damagePriority) {
            const float d2 = dx * dx + dy * dy + dz * dz;
            if (!have || d2 < bestDist2 || (d2 == bestDist2 && betterTie(p))) { bestDist2 = d2; best = p; have = true; }
            return;
        }
        float score = hint;
        if (!hardcode) {
            float expo = 1.0f; const int idLocal = this->getBlockIdCached(p);
            if (idLocal != kIdRespawnAnchor) {
                float cached; if (!seenLookup(p, cached)) { cached = WorldUtil::getSeenPercent(p.CastTo<float>().add(0.5f, 0.f, 0.5f), target); seenStore(p, cached); }
                expo = cached;
            }
            score = this->getExplosionDamage(p, target, expo);
            if (score < minDamage) return;
        }
        if (damagePriority) {
            if (!have || score > bestScore || (score == bestScore && betterTie(p))) { bestScore = score; best = p; have = true; }
        }
        };

    if (hardcode) {
        consider(base.add(0, 2, 0), 1000.f);
        for (int dy : {0, 1}) {
            const BlockPos p = base.add(0, dy, 0);
            if (PlayerUtil::canPlaceBlock(p.add(0, 1, 0), java)) consider(p, 800.f - 10.f * dy);
        }
        static const BlockPos card[4] = { {1,0,0},{-1,0,0},{0,0,1},{0,0,-1} };
        for (const auto& d : card) {
            consider(base.add(d).add(0, 1, 0), 700.f);
            consider(base.add(d), 600.f);
            consider(base.add(0, 2, 0).add(d), 650.f);
        }
    }
    else {
        for (int x = -proximity; x <= proximity; ++x)
            for (int y = -3; y <= proximity; ++y)
                for (int z = -proximity; z <= proximity; ++z) {
                    if (!diagonals && ((x != 0) + (z != 0) == 2)) continue;
                    const BlockPos p = base.add(x, y, z);
                    if (p.y == base.y + 1) continue;
                    consider(p, 0.f);
                }
    }

    if (!have) return false;
    outPos = best; outScore = damagePriority ? bestScore : -std::sqrt(bestDist2);
    return true;
}

// ----------------------------------- Support (kept, with netherite option) -------------------------------------
bool AnchorAura::planSupportPillar(LocalPlayer* lp, Actor* target, BlockPos& headPosOut) {
    if (!lp || !target) return false;
    Vec3<float> tf = target->getPos().floor().sub(0.f, 1.f, 0.f);
    const BlockPos base((int)tf.x, (int)tf.y, (int)tf.z);
    const BlockPos headPos = base.add(0, 2, 0);
    headPosOut = headPos;

    if (supportPlanned && supportTarget == target) return true;

    auto needsAir = [&](const BlockPos& p)->bool { return this->getBlockIdCached(p) == 0; };
    auto clearOfEnt = [&](const BlockPos& p)->bool {
        const float bx = p.x + 0.5f, by = p.y + 0.5f, bz = p.z + 0.5f;
        const AABB aabb(p.CastTo<float>(), p.CastTo<float>().add(1.f));
        for (Actor* e : entityList) {
            if (!e || !e->getActorTypeComponent() || !e->aabbShape) continue;
            if (!TargetUtil::isTargetValid(e, true, false) && e != lp) continue;
            const Vec3<float> ec = e->getPos();
            if (broadReject(ec, bx, by, bz)) continue;
            AABB ea = e->aabbShape->aabb;
            if (e->getActorTypeComponent()->id == 319) {
                ea = TargetUtil::makeAABB(0.6f, e->aabbShape->height, e->getEyePos());
                if (!java) { ea.lower = ea.lower.sub(0.1f, 0.f, 0.1f); ea.upper = ea.upper.add(0.1f, 0.f, 0.1f); }
            }
            if (ea.intersects(aabb)) return false;
        }
        return true;
        };
    auto setPlan = [&](const std::initializer_list<BlockPos>& q)->bool {
        supportQueue.assign(q.begin(), q.end());
        plannedHeadPos = headPos; supportPlanned = true; supportTarget = target;
        renderSupportList = supportQueue; lastPlacementWasSupport = false; return true;
        };

    struct Dir { int x, z; float s; }; std::array<Dir, 4> dirs = { {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}} };
    const Vec3<float> center((float)base.x + 0.5f, (float)base.y + 0.5f, (float)base.z + 0.5f);
    const Vec3<float> toLP = lp->getPos().sub(center);
    for (auto& d : dirs) d.s = d.x * toLP.x + d.z * toLP.z;
    std::sort(dirs.begin(), dirs.end(), [](const Dir& a, const Dir& b) { return a.s > b.s; });

    for (const auto& d : dirs) {
        BlockPos p0 = base.add(d.x, 0, d.z), p1 = base.add(d.x, 1, d.z), p2 = base.add(d.x, 2, d.z);
        bool ok = true; BlockPos need[3]; int n = 0;
        if (needsAir(p0)) { if (!clearOfEnt(p0)) ok = false; else need[n++] = p0; }
        if (ok && needsAir(p1)) { if (!clearOfEnt(p1)) ok = false; else need[n++] = p1; }
        if (ok && needsAir(p2)) { if (!clearOfEnt(p2)) ok = false; else need[n++] = p2; }
        if (ok) { if (n == 0) return setPlan({}); if (n == 1) return setPlan({ need[0] }); if (n == 2) return setPlan({ need[0],need[1] }); return setPlan({ need[0],need[1],need[2] }); }
    }
    for (const auto& d : dirs) {
        BlockPos p2 = base.add(d.x, 2, d.z);
        if (this->getBlockIdCached(p2) != 0) return setPlan({});
        if (clearOfEnt(p2)) return setPlan({ p2 });
    }
    BlockPos ceil = base.add(0, 3, 0);
    if (this->getBlockIdCached(ceil) != 0) return setPlan({});
    if (clearOfEnt(ceil)) return setPlan({ ceil });
    return false;
}

// ---------- Surround-like simple crystal attacker ----------
void AnchorAura::attackCrystalsSimple(LocalPlayer* lp) {
    if (!crystalCheck || !lp || !lp->level || !lp->gameMode) return;

    const Vec3<float> myEye = lp->getEyePos();
    const float maxDist = std::max(1.0f, crystalRange);

    for (Actor* actor : lp->level->getRuntimeActorList()) {
        if (!actor) continue;
        auto* atc = actor->getActorTypeComponent();
        if (!atc || atc->id != kIdEndCrystalATC) continue;

        if (actor->getEyePos().dist(myEye) > maxDist) continue;

        lp->gameMode->attack(actor);
        lp->swing();
    }
}

// ---------- crystal breaker (advanced; returns count; hits in one silent swap) ----------
AI_FORCEINLINE bool AnchorAura::isEndCrystal(Actor* a) {
    if (!a) return false;
    auto* atc = a->getActorTypeComponent();
    return atc && atc->id == kIdEndCrystalATC;
}

static uint8_t findAttackSlotAvoid(uint8_t avoid1, uint8_t avoid2) {
    static const int kSwordIds[] = { 622, 276, 267, 272, 268, 743 }; // trident/diamond/iron/stone/wood/gold
    for (int id : kSwordIds) {
        uint8_t s = InventoryUtil::findItemSlotInHotbar(id);
        if (s != 0xFF && s != avoid1 && s != avoid2) return s;
    }
    return 0xFF;
}

int AnchorAura::breakCrystalsNear(const Vec3<float>& center, float radius, int maxBreak) {
    if (!breakToPlace || maxBreak <= 0) return 0;
    LocalPlayer* lp = Game::getLocalPlayer();
    if (!lp || !lp->gameMode || !lp->level) return 0;

    struct EC { Actor* a; float d2; };
    std::vector<EC> list; list.reserve(8);
    const float r2 = radius * radius;

    // collect from level (fresh)
    for (Actor* e : lp->level->getRuntimeActorList()) {
        if (!isEndCrystal(e)) continue;
        const Vec3<float> ep = e->getPos();
        const float dx = ep.x - center.x, dy = ep.y - center.y, dz = ep.z - center.z;
        const float d2 = dx * dx + dy * dy + dz * dz;
        if (d2 <= r2) list.push_back({ e, d2 });
    }
    if (list.empty()) return 0;
    std::sort(list.begin(), list.end(), [](const EC& a, const EC& b) { return a.d2 < b.d2; });

    uint8_t attackSlot = findAttackSlotAvoid(slotGlow, slotAnchor);
    if (attackSlot == 0xFF && cycleStartClientSlot != 0xFF &&
        cycleStartClientSlot != slotGlow && cycleStartClientSlot != slotAnchor) {
        attackSlot = cycleStartClientSlot;
    }

    int broken = 0;
    (void)this->swap_act(attackSlot, [&]() -> bool {
        for (const auto& ec : list) {
            if (broken >= maxBreak) break;
            lp->gameMode->attack(ec.a);
            lp->swing();
            ++broken;
            if (g_actionsThisTick >= 8) break;
        }
        return broken > 0;
        });

    return broken;
}

// ---------- place-with-clear burst: hits 1 crystal → retry place, repeat ----------
bool AnchorAura::tryPlaceBurst(LocalPlayer* lp, const BlockPos& pos, uint8_t itemSlot, bool useJava, int maxCrystalBursts) {
    if (!lp || !lp->gameMode) return false;

    auto attemptPlace = [&]() -> bool {
        return this->swap_act(itemSlot, [&]() { return PlayerUtil::tryPlaceBlock(pos, useJava, true); });
        };

    // 1) First quick try
    if (attemptPlace()) return true;

    if (!breakToPlace) return false;

    // 2) Chip away crystals one-by-one and retry immediately
    Vec3<float> c = pos.CastTo<float>().add(0.5f, 0.7f, 0.5f);
    int bursts = std::max(1, maxCrystalBursts);
    while (bursts-- > 0 && g_actionsThisTick < 9) {
        int hit = breakCrystalsNear(c, 2.75f, 1); // ONE crystal per burst
        if (hit <= 0) break; // nothing left to break
        if (attemptPlace()) return true; // as soon as there is room, place
    }

    // 3) Final mini-burst: if still blocked, try breaking 1–2 more and last attempt
    if (g_actionsThisTick < 9) {
        int extra = breakCrystalsNear(c, 2.75f, std::min(2, std::max(1, breakAttempts - 1)));
        if (extra > 0) {
            (void)attemptPlace();
        }
    }

    return false;
}

// ---------------- Actions ----------------
// NOTE: this now prefers netheriteSupportItemId when useNetheriteSupport is ON.
// Falls back to obsidian if netherite not found.
bool AnchorAura::tryPlaceObsidian(LocalPlayer* lp, const BlockPos& pos) {
    if (!lp || !lp->gameMode) return false;

    // pick support block slot (netherite first, then obsidian)
    uint8_t supportSlot = 0xFF;
    if (useNetheriteSupport) {
        supportSlot = InventoryUtil::findItemSlotInHotbar(netheriteSupportItemId);
    }
    if (supportSlot == 0xFF) {
        if (slotObsid == 0xFF) slotObsid = InventoryUtil::findItemSlotInHotbar(kIdObsidian);
        supportSlot = slotObsid;
    }
    if (supportSlot == 0xFF) { slotRefreshCd = 0; return false; }

    int id = this->getBlockIdCached(pos);
    if (id != 0) {
        return true;
    }
    return tryPlaceBurst(lp, pos, supportSlot, /*useJava=*/true, /*maxCrystalBursts=*/std::max(2, breakAttempts));
}

bool AnchorAura::tryPlace(LocalPlayer* lp, const BlockPos& pos) {
    if (!lp || !lp->gameMode) return false;
    const int id = this->getBlockIdCached(pos);
    if (id == kIdRespawnAnchor) return true;  // already there
    if (!WorldUtil::canBuildOn(pos)) return false;

    if (slotAnchor == 0xFF) slotAnchor = InventoryUtil::findItemSlotInHotbar(kItemRespAnchor);
    if (slotAnchor == 0xFF) { slotRefreshCd = 0; return false; }

    const bool ok = tryPlaceBurst(lp, pos, slotAnchor, /*useJava=*/java, /*maxCrystalBursts=*/std::max(2, breakAttempts));
    if (ok) shadowMarkPlaced(pos);

    ensureAnchorSelected();
    return ok;
}

bool AnchorAura::tryCharge(LocalPlayer* lp, const BlockPos& pos) {
    if (!lp || !lp->gameMode) return false;
    if (this->getBlockIdCached(pos) != kIdRespawnAnchor) return false;

    if (slotGlow == 0xFF) slotGlow = findGlowHotbarSlot();
    if (slotGlow == 0xFF) { slotRefreshCd = 0; return false; }

    int aux = getAnchorChargeLevelFast(pos);
    if (aux >= 4) { ensureAnchorSelected(); return false; }

    // Pre-clear 1–2 crystals before charging (charging can be blocked)
    if (breakToPlace && g_actionsThisTick < 9) {
        const Vec3<float> c = pos.CastTo<float>().add(0.5f, 1.0f, 0.5f);
        (void)breakCrystalsNear(c, 2.75f, std::min(2, breakAttempts));
    }

    static const struct { int face; float y; float hx, hz; } hits[5] = {
        { 1, 0.62f, 0.50f, 0.50f }, // top center
        { 2, 0.60f, 0.20f, 0.50f }, // north
        { 3, 0.60f, 0.80f, 0.50f }, // south
        { 4, 0.60f, 0.50f, 0.20f }, // west
        { 5, 0.60f, 0.50f, 0.80f }, // east
    };

    ShadowAnchor* s = shadowFind(pos);
    const bool prePlaced = (s == nullptr) || (g_tick - s->tickPlaced > 2);
    const int maxTries = prePlaced ? 1 : std::min(kUseAttempts, (int)(sizeof(hits) / sizeof(hits[0])));

    const bool ok = this->swap_act(slotGlow, [&]() {
        for (int i = 0; i < maxTries; ++i) {
            this->aimAtBlock(pos, hits[i].y);
            const Vec3<float> hit = pos.CastTo<float>().add(hits[i].hx, hits[i].y, hits[i].hz);
            if (useItemOn(lp, pos, hits[i].face, hit)) return true;
        }
        return false;
        });

    if (ok) {
        shadowBumpCharge(pos);
        soundHit(pos);
        chargedOnce = true;
        auto* d = detFind(pos); if (!d) d = detAlloc(pos);
        d->readyTick = std::max(d->readyTick, g_tick + kDetSyncDelayMinTicks);
    }

    ensureAnchorSelected();
    return ok;
}

// ---------------- Detonate ----------------
bool AnchorAura::tryDetonate(LocalPlayer* lp, const BlockPos& pos) {
    if (!lp || !lp->gameMode) return false;
    if (this->getBlockIdCached(pos) != kIdRespawnAnchor) { detClearAt(pos); ensureAnchorSelected(); return true; }

    const int  aux = getAnchorChargeLevelFast(pos);
    const bool auxCharged = (aux >= 1);
    const bool timeGate = (shadowChargeAge(pos) >= (kDetSyncDelayMinTicks + kDetStaticExtraTicks));
    const bool soundGate = (soundAge(pos) >= kDetSoundGateTicks);
    if (!(auxCharged || timeGate || soundGate)) { ensureAnchorSelected(); return false; }

    // pick any non-anchor/glow slot (or fallback to cycle start)
    uint8_t detSlot = 0xFF;
    static const int kSwordIds[] = { 268,272,267,276,283,743 };
    for (int id : kSwordIds) {
        uint8_t s = InventoryUtil::findItemSlotInHotbar(id);
        if (s != 0xFF && s != slotGlow && s != slotAnchor) { detSlot = s; break; }
    }
    if (detSlot == 0xFF && cycleStartClientSlot != 0xFF &&
        cycleStartClientSlot != slotGlow && cycleStartClientSlot != slotAnchor) {
        detSlot = cycleStartClientSlot;
    }

    const bool ok = this->swap_act(detSlot, [&]() {
        const int faces[] = { 1, 2, 3, 4, 5 };
        for (int i = 0; i < 5; ++i) {
            float y = (faces[i] == 1 ? 0.56f : 0.60f);
            this->aimAtBlock(pos, y);
            Vec3<float> hit = pos.CastTo<float>().add(0.5f, y, 0.5f);
            if (faces[i] == 2) hit.x = 0.20f + pos.x;
            if (faces[i] == 3) hit.x = 0.80f + pos.x;
            if (faces[i] == 4) hit.z = 0.20f + pos.z;
            if (faces[i] == 5) hit.z = 0.80f + pos.z;
            if (useItemOn(lp, pos, faces[i], hit)) return true;
        }
        return false;
        });

    shadowResetAt(pos);
    detClearAt(pos);

    haveCurrent = false;
    currentTarget = nullptr;
    chargedOnce = false;
    phase = Phase::WantPlace;
    cycleFinishedThisTick = ok;

    ensureAnchorSelected();
    return ok;
}

// ---------------- Instant combo ----------------
void AnchorAura::tryInstantCombo(LocalPlayer* lp, const BlockPos& pos) {
    // Built-in pacing: after we attempt a combo, we wait ~1 tick
    // before trying to start another combo. This slows down placement
    // a bit even with user delays set to 0.
    internalPaceCd = 1; // change to 2 if you ever want it even slower

    if (this->getBlockIdCached(pos) != kIdRespawnAnchor) {
        if (!this->tryPlace(lp, pos)) return;
    }
    if (getAnchorChargeLevelFast(pos) < 1) {
        if (!this->tryCharge(lp, pos)) return;
    }
    if (!detFind(pos)) detAlloc(pos);
}

// ---------------- single FSM step ----------------
bool AnchorAura::stepOnce(LocalPlayer* lp, Actor* target, bool haveBest, const BlockPos& bestPos, float /*bestScore*/) {
    if (phase == Phase::WantSupport) return this->processSupportOnce(lp);
    if (!haveBest) return false;

    // NEW: internal throttle – if we still have internalPaceCd,
    // don’t advance the combo this tick. This gives a “slower” feel
    // without forcing you to turn up the delays.
    if (internalPaceCd > 0) {
        return false;
    }

    currentPos = bestPos; haveCurrent = true; currentTarget = target;
    this->tryInstantCombo(lp, currentPos);
    phase = Phase::WantDetonate;
    return true;
}

// -------------------------------- main loop --------------------------------
void AnchorAura::onNormalTick(LocalPlayer* lp) {
    ++g_tick;
    g_actionsThisTick = 0;

    // Tick internal pacing cooldown
    if (internalPaceCd > 0)
        --internalPaceCd;

    this->clearLists(); this->validReset(); this->seenReset(); this->blockReset();
    cycleFinishedThisTick = false;

    if (!lp || !lp->gameMode) { this->restoreIfNeeded(lp); return; }
    if (eatStop && lp->getItemUseDuration() > 0) { this->restoreIfNeeded(lp); return; }

    // 🔹 Surround-style crystal check (simple), every tick
    attackCrystalsSimple(lp);

    // refresh hotbar ids aggressively
    if (slotRefreshCd-- <= 0) {
        slotAnchor = InventoryUtil::findItemSlotInHotbar(kItemRespAnchor);
        slotGlow = findGlowHotbarSlot();
        slotObsid = InventoryUtil::findItemSlotInHotbar(kIdObsidian);
        slotRefreshCd = 1;
    }

    if (haveCurrent && phase == Phase::WantDetonate) {
        if (this->getBlockIdCached(currentPos) != kIdRespawnAnchor) {
            detClearAt(currentPos);
            shadowResetAt(currentPos);
            haveCurrent = false; currentTarget = nullptr; chargedOnce = false; phase = Phase::WantPlace;
        }
    }

    const Vec3<float> lpPos = lp->getPos();
    const float nearR = std::max(placeRange + 6.f, targetRange + 2.f);
    const float nearR2 = nearR * nearR;
    const float hardR = std::max(placeRange + 6.f, targetRange + 2.f);
    const float hardR2 = hardR * hardR;

    Actor* nearest = nullptr; float bestDist2 = FLT_MAX;

    for (Actor* a : lp->level->getRuntimeActorList()) {
        if (!a) continue;
        const Vec3<float> d = a->getPos().sub(lpPos);
        const float dsq = d.x * d.x + d.y * d.y + d.z * d.z;

        if (dsq <= nearR2) {
            auto* atc = a->getActorTypeComponent();
            if (atc) { const int id = atc->id; if (id != 64 && id != 69 && id != 80) entityList.push_back(a); }
        }
        if (!TargetUtil::isTargetValid(a, false, true, targetRange)) continue;
        targetList.push_back(a);
        if (dsq < bestDist2 && dsq <= hardR2) { bestDist2 = dsq; nearest = a; }
    }

    if (self) { targetList.push_back(lp); if (!nearest) nearest = lp; }

    // sticky
    if (lastTargetGrace > 0 && lastTarget && TargetUtil::isTargetValid(lastTarget, false, true, targetRange)) {
        const Vec3<float> d = lastTarget->getPos().sub(lpPos);
        const float dsq = d.x * d.x + d.y * d.y + d.z * d.z;
        if (dsq <= (targetRange + 1.5f) * (targetRange + 1.5f)) nearest = lastTarget; else { lastTarget = nullptr; lastTargetGrace = 0; }
    }
    if (nearest != lastTarget) {
        lastTarget = nearest; lastTargetGrace = nearest ? 8 : 0;
    }
    else if (lastTargetGrace > 0) --lastTargetGrace;

    if (!nearest) { this->resetCycle(/*keepVisuals=*/true); this->restoreIfNeeded(lp); ensureAnchorSelected(); return; }

    // support bookkeeping
    Vec3<float> tfFeet = nearest->getPos().floor().sub(0.f, 1.f, 0.f);
    BlockPos targetFeet((int)tfFeet.x, (int)tfFeet.y, (int)tfFeet.z);
    if (supportLocked && (targetFeet != supportLockFeet)) { supportLocked = false; supportLockFeet = BlockPos{}; }
    if (nearest != supportTarget) {
        supportLocked = false; supportLockFeet = BlockPos{};
        supportQueue.clear(); supportPlanned = false; supportTarget = nullptr; renderSupportList.clear();
    }

    // Pick best
    BlockPos best{}; float bestScore = -FLT_MAX;
    const bool haveBest = this->pickBestSpot(lp, nearest, best, bestScore);

    // Render preview
    if (render && haveBest) {
        const BlockPos p = haveCurrent ? currentPos : best;
        float expo = 1.0f; const int id = this->getBlockIdCached(p);
        if (id != kIdRespawnAnchor) {
            float cached; if (!seenLookup(p, cached)) { cached = WorldUtil::getSeenPercent(p.CastTo<float>().add(0.5f, 0.f, 0.5f), nearest); seenStore(p, cached); }
            expo = cached;
        }
        renderList.clear();
        renderSlots.clear();
        renderList.push_back(p);
        renderSlots.push_back({ p, this->getExplosionDamage(p, nearest, expo) });
    }

    // Support fallback (kept)
    bool wantSupportThisTick = false;
    if (!haveBest && support && !supportLocked) {
        const BlockPos headPos = targetFeet.add(0, 2, 0);
        if (this->getBlockIdCached(headPos) == kIdRespawnAnchor) {
            plannedHeadPos = headPos; currentPos = headPos; haveCurrent = true;
            supportQueue.clear(); supportPlanned = false; supportTarget = nullptr; renderSupportList.clear();
            phase = Phase::WantCharge;
        }
        else {
            if (!supportPlanned || supportTarget != nearest) {
                BlockPos hp; if (this->planSupportPillar(lp, nearest, hp)) { plannedHeadPos = hp; supportTarget = nearest; wantSupportThisTick = true; }
            }
            else wantSupportThisTick = true;
        }
    }
    if (wantSupportThisTick) phase = Phase::WantSupport; else if (phase == Phase::WantSupport) phase = Phase::WantPlace;
    if (phase != Phase::WantSupport && !haveBest) { this->resetCycle(/*keepVisuals=*/true); this->restoreIfNeeded(lp); ensureAnchorSelected(); return; }

    ensureCycleStartSnapshot();
    ++cdPlace; ++cdCharge; ++cdDet; ++cdSupport;

    // 1) place/charge quickly — up to 3 steps per tick
    for (int i = 0; i < 3; ++i) {
        const bool progressed = (phase == Phase::WantSupport)
            ? this->processSupportOnce(lp)
            : this->stepOnce(lp, nearest, haveBest, best, bestScore);
        if (cycleFinishedThisTick) break;
        if (!progressed) break;
        if (g_actionsThisTick >= kNetCapPerTick) break;
    }

    // 2) drive pending dets — single shot then clear
    for (auto& d : g_det) {
        if (!d.used) continue;

        if (this->getBlockIdCached(d.pos) != kIdRespawnAnchor) {
            d.used = false; shadowResetAt(d.pos);
            if (haveCurrent && d.pos == currentPos) { haveCurrent = false; currentTarget = nullptr; chargedOnce = false; phase = Phase::WantPlace; }
            continue;
        }

        if (g_tick >= d.readyTick) {
            (void)this->tryDetonate(lp, d.pos);
            d.used = false;
        }
    }

    // watchdog — ensure we don't get stuck
    if (haveCurrent && phase == Phase::WantDetonate) {
        bool detQueued = false; for (auto& d : g_det) if (d.used && d.pos == currentPos) { detQueued = true; break; }
        if (!detQueued) {
            if (++stallTicks >= 4) {
                detClearAt(currentPos);
                shadowResetAt(currentPos);
                haveCurrent = false; currentTarget = nullptr; chargedOnce = false; phase = Phase::WantPlace;
                stallTicks = 0;
            }
        }
        else stallTicks = 0;
    }
    else stallTicks = 0;

    ensureAnchorSelected();
}

// -----------------------------------------------------------------------------------------
void AnchorAura::onLevelRender() {
    if (!render) return;

    for (auto it = fadeList.begin(); it != fadeList.end();) {
        it->t += D2D::deltaTime;
        const float a = 1.f - (it->t / std::max(0.001f, it->duration));
        if (a <= 0.f) { it = fadeList.erase(it); continue; }
        const AABB fbAABB(it->fadePos.add(0.f, flat ? 1.f : 0.f, 0.f), it->fadePos.add(1.f));
        MCR::drawBox3dFilled(
            fbAABB,
            UIColor(renderColor.r, renderColor.g, renderColor.b, (uint8_t)((float)renderColor.a * a)),
            UIColor(lineColor.r, lineColor.g, lineColor.b, (uint8_t)((float)lineColor.a * a))
        );
        ++it;
    }

    if (renderSlots.empty()) return;

    const auto& slot = renderSlots.front();
    const Vec3<float> targetPos = slot.pos.CastTo<float>();

    boxAlpha = Math::lerp(boxAlpha, 1.f, D2D::deltaTime * 8.f);
    const float s = D2D::deltaTime * std::max(1.f, lerpSpeed);
    const Vec3<float> drawPos = lerp ? lastDrawPos.lerp(targetPos, s, s, s) : targetPos;

    const AABB aabb(drawPos.add(0.f, flat ? 1.f : 0.f, 0.f), drawPos.add(1.f));
    MCR::drawBox3dFilled(
        aabb,
        UIColor(renderColor.r, renderColor.g, renderColor.b, (uint8_t)((float)renderColor.a * boxAlpha)),
        UIColor(lineColor.r, lineColor.g, lineColor.b, (uint8_t)((float)lineColor.a * boxAlpha))
    );
    lastDrawPos = drawPos;
}

void AnchorAura::onMCRender(MinecraftUIRenderContext* renderCtx) {
    if (!renderCtx || !render || !dmgText) return;
    if (renderSlots.empty()) return;
    const auto& slot = renderSlots.front();
    const Vec3<float> textPos = slot.pos.CastTo<float>();
    const int dmgInt = (int)std::round(slot.damage);
    MCR::drawTextInWorld(textPos.sub(0.f, 0.3f, 0.f), std::to_string(dmgInt), damageColor, 0.7f);
}

void AnchorAura::onEnable() {
    this->resetCycle(/*keepVisuals=*/true);
    shadowReset();
    soundReset();
    detReset();
}
void AnchorAura::onDisable() {
    this->restoreIfNeeded(Game::getLocalPlayer());
    this->resetCycle(/*keepVisuals=*/false);
    shadowReset();
    soundReset();
    detReset();
}

// ---------------- Support driver (kept) ----------------
bool AnchorAura::processSupportOnce(LocalPlayer* lp) {
    if (!support || !supportPlanned) return false;

    bool did = false; int budget = 3;
    while (budget-- > 0 && !supportQueue.empty()) {
        const BlockPos next = supportQueue.front();
        did |= this->tryPlaceObsidian(lp, next);
        supportQueue.erase(supportQueue.begin());
        renderSupportList = supportQueue;
    }

    if (supportQueue.empty()) {
        const int id = this->getBlockIdCached(plannedHeadPos);
        if (id != kIdRespawnAnchor) {
            if (this->tryPlace(lp, plannedHeadPos)) {
                did = true; currentPos = plannedHeadPos; haveCurrent = true; phase = Phase::WantCharge; cdCharge = 0; lastPlacementWasSupport = true;
            }
        }
        else {
            currentPos = plannedHeadPos; haveCurrent = true; phase = Phase::WantCharge; cdCharge = 0; lastPlacementWasSupport = true;
        }
        supportPlanned = false; supportTarget = nullptr; renderSupportList.clear();
    }
    return did;
}
