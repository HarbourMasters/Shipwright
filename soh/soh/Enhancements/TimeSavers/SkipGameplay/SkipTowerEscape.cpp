#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "functions.h"
#include "z64save.h"
#include "z64scene.h"

extern SaveContext gSaveContext;
}

static constexpr const char* CVAR_SKIP_NAME = CVAR_ENHANCEMENT("TimeSavers.SkipTowerEscape");
#define CVAR_SKIP_VALUE CVarGetInteger(CVAR_SKIP_NAME, 0)

static void RegisterSkipTowerEscape() {
    COND_VB_SHOULD(VB_PLAY_TRANSITION_CS, CVAR_SKIP_VALUE || IS_BOSS_RUSH, {
        if (gSaveContext.entranceIndex == ENTR_GANONS_TOWER_COLLAPSE_EXTERIOR_0) {
            Flags_SetEventChkInf(EVENTCHKINF_WATCHED_GANONS_CASTLE_COLLAPSE_CAUGHT_BY_GERUDO);
            gSaveContext.entranceIndex = ENTR_GANON_BOSS_0;
            *should = false;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterSkipTowerEscape, { CVAR_SKIP_NAME, "IS_BOSS_RUSH" });
