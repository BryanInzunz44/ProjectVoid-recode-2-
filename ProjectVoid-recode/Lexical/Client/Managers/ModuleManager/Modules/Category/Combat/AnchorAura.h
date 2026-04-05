#pragma once
#include "../../ModuleBase/Module.h"
#include <vector>
#include <cfloat>
#include <cstdint>

#if defined(_MSC_VER)
#  define AI_FORCEINLINE __forceinline
#else
#  define AI_FORCEINLINE inline __attribute__((always_inline))
#endif

class AnchorAura : public Module {
public:
    // Ranges & delays
    float targetRange = 12.f;
    float placeRange = 6.f;
    int   placeDelay = 0;
    int   igniteDelay = 0;
    int   detonateDelay = 0;

    // Search behavior
    bool  hardcode = false;
    float minDamage = 6.f;
    int   proximity = 3;
    bool  diagonals = true;
    bool  damagePriority = true;
    bool  self = false;

    // QoL
    bool  java = false;
    bool  eatStop = true;
    bool  silent = true;

    // NEW: simple Surround-like crystal check
    bool  crystalCheck = true;
    float crystalRange = 4.f;

    // NEW: break end crystals that block placement/charging (advanced)
    bool  breakToPlace = false;
    int   breakAttempts = 2; // crystals per burst window near spot

    // Support pillar
    bool  support = true;

    // Render
    UIColor renderColor = UIColor(255, 255, 255, 120);
    bool    renderSupport = false;
    UIColor supportColor = UIColor(160, 90, 255, 120);
    bool    disableSupportOnComplete = true;

    bool    render = true;
    bool    dmgText = false;
    bool    fade = true;
    float   fadeDuration = 1.f;
    bool    lerp = true;
    float   lerpSpeed = 10.f;
    bool    flat = false;
    UIColor color = UIColor(255, 255, 255, 120);
    UIColor lineColor = UIColor(255, 255, 255, 120);
    UIColor damageColor = UIColor(255, 255, 255, 255);

    // NEW: Netherite support (for support pillar)
    bool useNetheriteSupport = false;  // prefer netherite block for support
    int  netheriteSupportItemId = 65266; // Nukkit netherite block item id

    struct ArmorInfo { float reductionFactor; };

    AnchorAura();

    void onNormalTick(LocalPlayer* localPlayer) override;
    void onLevelRender() override;
    void onMCRender(MinecraftUIRenderContext* renderCtx) override;
    void onEnable() override;
    void onDisable() override;

private:
    // ---------------- runtime / lists ----------------
    std::vector<Actor*>   entityList;
    std::vector<Actor*>   targetList;
    std::vector<BlockPos> renderList;
    std::vector<BlockPos> renderSupportList;

    enum class Phase { WantPlace, WantCharge, WantDetonate, WantSupport };
    Phase phase = Phase::WantPlace;

    BlockPos currentPos{};
    bool     haveCurrent = false;
    bool     chargedOnce = false;
    float    currentScore = -FLT_MAX;
    Actor* currentTarget = nullptr;

    int  cdPlace = 0, cdCharge = 0, cdDet = 0;
    int  stallTicks = 0;
    bool cycleFinishedThisTick = false;

    // NEW: internal pacing (built-in slowdown so you don’t have to touch delays)
    int  internalPaceCd = 0;   // ticks until we’re allowed to run a new combo step

    // silent restore
    bool    cycleHasStart = false;
    uint8_t cycleStartClientSlot = 0xFF;

    // Hotbar caches
    uint8_t slotAnchor = 0xFF; // respawn anchor item runtime id (65264)
    uint8_t slotGlow = 0xFF;   // glowstone
    uint8_t slotObsid = 0xFF;  // obsidian (fallback if netherite unavailable)
    int     slotRefreshCd = 0;

    // Sticky target
    Actor* lastTarget = nullptr;
    int    lastTargetGrace = 0;

    // ---------------- per-tick caches ----------------
    static constexpr int VALID_CAP = 256;
    static constexpr int SEEN_CAP = 256;
    static constexpr int BLOCK_CAP = 512;
    struct ValidEntry { BlockPos p; bool  ok;  bool used; };
    struct SeenEntry { BlockPos p; float val; bool used; };
    struct BlockEntry { BlockPos p; int   id;  bool used; };
    ValidEntry validCache[VALID_CAP];
    SeenEntry  seenCache[SEEN_CAP];
    BlockEntry blockCache[BLOCK_CAP];

    inline void validReset() { for (int i = 0; i < VALID_CAP; ++i) validCache[i].used = false; }
    inline void seenReset() { for (int i = 0; i < SEEN_CAP;  ++i) seenCache[i].used = false; }
    inline void blockReset() { for (int i = 0; i < BLOCK_CAP; ++i) blockCache[i].used = false; }

    static inline uint32_t hashPos(const BlockPos& p);
    bool validLookup(const BlockPos& p, bool& out);
    void validStore(const BlockPos& p, bool ok);
    bool seenLookup(const BlockPos& p, float& out);
    void seenStore(const BlockPos& p, float v);
    bool blockLookup(const BlockPos& p, int& out);
    void blockStore(const BlockPos& p, int id);
    int  getBlockIdCached(const BlockPos& p);

    // ---- helpers & scoring ----
    static inline ArmorInfo computeArmorInfo(Actor* target);
    bool  isValid(const BlockPos& p, Actor* actor, LocalPlayer* lp);
    float getExplosionDamage(const BlockPos& p, Actor* actor, float exposure);
    static inline float damageUpperBound(float feetToBlockDist, const ArmorInfo& ai);
    bool  pickBestSpot(LocalPlayer* lp, Actor* target, BlockPos& outPos, float& outScore);
    float scoreSpot(LocalPlayer* lp, Actor* target, const BlockPos& p);

    // --- Support ---
    bool planSupportPillar(LocalPlayer* lp, Actor* target, BlockPos& headPosOut);
    bool tryPlaceObsidian(LocalPlayer* lp, const BlockPos& pos); // (now chooses netherite first if enabled)
    bool processSupportOnce(LocalPlayer* lp);
    std::vector<BlockPos> supportQueue;
    BlockPos plannedHeadPos{};
    bool     supportPlanned = false;
    Actor* supportTarget = nullptr;
    bool     lastPlacementWasSupport = false;
    bool     supportLocked = false;
    BlockPos supportLockFeet{};
    int      cdSupport = 0;

    // --- ultra-fast swap wrapper (true silent) ---
    template<typename F>
    inline bool swap_act(uint8_t wantSlot, F&& act);

    // aim helper
    void aimAtBlock(const BlockPos& pos, float yOffset = 0.55f);

    // actions
    bool tryPlace(LocalPlayer* lp, const BlockPos& pos);
    bool tryCharge(LocalPlayer* lp, const BlockPos& pos);
    bool tryDetonate(LocalPlayer* lp, const BlockPos& pos);

    // combo
    void tryInstantCombo(LocalPlayer* lp, const BlockPos& pos);

    // utils
    void resetCycle(bool keepVisuals = true);
    void clearLists();
    void ensureCycleStartSnapshot();
    void restoreIfNeeded(LocalPlayer* lp);
    AI_FORCEINLINE void ensureAnchorSelected();

    // FSM step
    bool stepOnce(LocalPlayer* lp, Actor* target, bool haveBest, const BlockPos& bestPos, float bestScore);
    static inline bool allowNow(int cd, int delay) { return delay <= 0 || cd >= delay; }

    // ---------- Render ----------
    struct RenderSlot { BlockPos pos; float damage; };
    std::vector<RenderSlot> renderSlots;
    struct FadeBox { Vec3<float> fadePos; float duration; float t; FadeBox(const Vec3<float>& p, float d) :fadePos(p), duration(d), t(0.f) {} };
    std::vector<FadeBox> fadeList;
    Vec3<float> lastDrawPos{ 0.f,0.f,0.f };
    float       boxAlpha = 0.f;

    // ---------- Surround-like simple crystal attacker ----------
    void attackCrystalsSimple(LocalPlayer* lp);

    // ---------- Advanced: crystal breaker used by burst placement ----------
    AI_FORCEINLINE bool isEndCrystal(Actor* a);
    int breakCrystalsNear(const Vec3<float>& center, float radius, int maxBreak);

    // ---------- place burst that clears crystals one-by-one ----------
    bool tryPlaceBurst(LocalPlayer* lp, const BlockPos& pos, uint8_t itemSlot, bool useJava, int maxCrystalBursts);
};
