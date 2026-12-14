#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "z64save.h"
#include "z64scene.h"

extern SaveContext gSaveContext;
}

static constexpr const char* CVAR_SKIP_NAME = CVAR_ENHANCEMENT("TimeSavers.SkipChildStealth");
#define CVAR_SKIP_VALUE CVarGetInteger(CVAR_SKIP_NAME, 0)

static void RegisterSkipChildStealth() {
    COND_VB_SHOULD(VB_PLAY_TRANSITION_CS, CVAR_SKIP_VALUE, {
        if (gSaveContext.entranceIndex == ENTR_CASTLE_COURTYARD_GUARDS_DAY_0) {
            gSaveContext.entranceIndex = ENTR_CASTLE_COURTYARD_ZELDA_0;
            *should = false;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterSkipChildStealth, { CVAR_SKIP_NAME });
