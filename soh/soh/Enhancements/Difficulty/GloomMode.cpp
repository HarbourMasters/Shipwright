#include "soh/Enhancements/Difficulty/GloomMode.h"

#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/DamageTicks.h"
#include "soh/Enhancements/enhancementTypes.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "z64.h"
#include "functions.h"
#include "macros.h"
#include "variables.h"
extern PlayState* gPlayState;
extern SaveContext gSaveContext;
}

static constexpr int32_t CVAR_GLOOM_MODE_DEFAULT = 0;
#define CVAR_GLOOM_MODE_NAME CVAR_ENHANCEMENT("GloomMode.Enabled")
#define CVAR_GLOOM_MODE_VALUE CVarGetInteger(CVAR_GLOOM_MODE_NAME, CVAR_GLOOM_MODE_DEFAULT)

static constexpr int32_t CVAR_GLOOM_MODE_VOID_OUT_DEFAULT = 0;
#define CVAR_GLOOM_MODE_VOID_OUT_NAME CVAR_ENHANCEMENT("GloomMode.VoidOut")
#define CVAR_GLOOM_MODE_VOID_OUT_VALUE CVarGetInteger(CVAR_GLOOM_MODE_VOID_OUT_NAME, CVAR_GLOOM_MODE_VOID_OUT_DEFAULT)

#define GLOOM_MODE_VOID_OUT_ACTIVE (CVAR_GLOOM_MODE_VALUE && CVAR_GLOOM_MODE_VOID_OUT_VALUE)

static constexpr int32_t CVAR_GLOOM_MODE_DOUBLE_DEFENSE_DEFAULT = GLOOM_DOUBLE_DEFENSE_OFF;
#define CVAR_GLOOM_MODE_DOUBLE_DEFENSE_NAME CVAR_ENHANCEMENT("GloomMode.DoubleDefense")
#define CVAR_GLOOM_MODE_DOUBLE_DEFENSE_VALUE \
    CVarGetInteger(CVAR_GLOOM_MODE_DOUBLE_DEFENSE_NAME, CVAR_GLOOM_MODE_DOUBLE_DEFENSE_DEFAULT)

#define GLOOM_MODE_DOUBLE_DEFENSE_ACTIVE \
    (CVAR_GLOOM_MODE_VALUE && CVAR_GLOOM_MODE_DOUBLE_DEFENSE_VALUE != GLOOM_DOUBLE_DEFENSE_OFF)

static constexpr s16 VOID_OUT_INVINCIBILITY_FRAMES = -60;

static bool sVoidOutPending = false;
static bool sSuppressVoidDamage = false;
static bool sGrantInvincibility = false;

bool GloomMode::IsEnabled() {
    return CVAR_GLOOM_MODE_VALUE != 0;
}

static void VoidOutOnHit() {
    // The void out respawn point is not updated in these scenes, so return to their entrance instead
    if (gPlayState->sceneNum == SCENE_GROTTOS || gPlayState->sceneNum == SCENE_FAIRYS_FOUNTAIN) {
        Play_TriggerRespawn(gPlayState);
    } else {
        Play_TriggerVoidOut(gPlayState);
    }

    gPlayState->haltAllActors = true;
    Sfx_PlaySfxCentered(NA_SE_OC_ABYSS);
    sVoidOutPending = true;
}

static bool AbsorbHitWithDoubleDefense() {
    if (!GLOOM_MODE_DOUBLE_DEFENSE_ACTIVE || !gSaveContext.isDoubleDefenseAcquired) {
        return false;
    }

    if (!Flags_GetRandomizerInf(RAND_INF_GLOOM_MODE_DOUBLE_DEFENSE_USED)) {
        Flags_SetRandomizerInf(RAND_INF_GLOOM_MODE_DOUBLE_DEFENSE_USED);
        return true;
    }

    if (CVAR_GLOOM_MODE_DOUBLE_DEFENSE_VALUE == GLOOM_DOUBLE_DEFENSE_EVERY_OTHER_HIT) {
        Flags_UnsetRandomizerInf(RAND_INF_GLOOM_MODE_DOUBLE_DEFENSE_USED);
    }
    return false;
}

static void RegisterGloomMode() {
    COND_HOOK(OnPlayerHealthChange, CVAR_GLOOM_MODE_VALUE, [](int16_t amount) {
        if (amount >= 0 || !GameInteractor::IsSaveLoaded()) {
            return;
        }

        if (!AbsorbHitWithDoubleDefense()) {
            gSaveContext.healthCapacity = std::max(gSaveContext.healthCapacity - FULL_HEART_HEALTH, 0);
        }
        gSaveContext.health = gSaveContext.healthCapacity;

        if (!GLOOM_MODE_VOID_OUT_ACTIVE || gSaveContext.healthCapacity <= 0) {
            return;
        }

        // Void damage is applied while unk_A86 is set, and must not cause another void out
        const bool isVoidDamage = GET_PLAYER(gPlayState)->unk_A86 != 0;
        const bool isTransitioning =
            gPlayState->transitionTrigger != TRANS_TRIGGER_OFF || gPlayState->transitionMode != TRANS_MODE_OFF;
        if (!isVoidDamage && !isTransitioning) {
            VoidOutOnHit();
        }
    });

    // A burn, freeze or shock costs one Heart Container for the hit that caused it, not one per damage tick
    DamageTicks::SetSuppressed(CVAR_GLOOM_MODE_VALUE != 0);

    COND_VB_SHOULD(VB_REVIVE_WITH_FAIRY, CVAR_GLOOM_MODE_VALUE, {
        if (gSaveContext.healthCapacity <= 0) {
            *should = false;
        }
    });

    // Loading or continuing a save with no Heart Containers left ends in an immediate game over
    COND_HOOK(OnSceneInit, CVAR_GLOOM_MODE_VALUE, [](int16_t) {
        if (gSaveContext.healthCapacity <= 0) {
            gSaveContext.health = 0;
        }
    });

    if (!GLOOM_MODE_VOID_OUT_ACTIVE) {
        sVoidOutPending = false;
        sSuppressVoidDamage = false;
        sGrantInvincibility = false;
    }

    // Runs before the player is spawned, so the request only applies to the load it triggered
    COND_HOOK(OnSceneInit, GLOOM_MODE_VOID_OUT_ACTIVE, [](int16_t) {
        sSuppressVoidDamage = sVoidOutPending;
        sGrantInvincibility = sVoidOutPending;
        sVoidOutPending = false;
    });

    // The hit already cost a Heart Container, so the reload must not deal void damage too
    COND_VB_SHOULD(VB_INFLICT_VOID_DAMAGE, GLOOM_MODE_VOID_OUT_ACTIVE, {
        if (sSuppressVoidDamage) {
            *should = false;
            sSuppressVoidDamage = false;
        }
    });

    COND_HOOK(OnPlayerUpdate, GLOOM_MODE_VOID_OUT_ACTIVE, []() {
        if (sGrantInvincibility) {
            GET_PLAYER(gPlayState)->invincibilityTimer = VOID_OUT_INVINCIBILITY_FRAMES;
            sGrantInvincibility = false;
        }
    });

    // The last heart drops its Double Defense outline while the protection is used up
    COND_VB_SHOULD(VB_DRAW_REGULAR_HEART, GLOOM_MODE_DOUBLE_DEFENSE_ACTIVE, {
        const s32 heartIndex = va_arg(args, s32);
        if (Flags_GetRandomizerInf(RAND_INF_GLOOM_MODE_DOUBLE_DEFENSE_USED) &&
            heartIndex == gSaveContext.healthCapacity / FULL_HEART_HEALTH - 1) {
            *should = true;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterGloomMode, { CVAR_GLOOM_MODE_NAME, CVAR_GLOOM_MODE_VOID_OUT_NAME,
                                                          CVAR_GLOOM_MODE_DOUBLE_DEFENSE_NAME });
