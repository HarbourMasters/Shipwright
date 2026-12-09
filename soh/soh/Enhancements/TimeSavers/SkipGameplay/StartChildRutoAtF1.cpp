#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "overlays/actors/ovl_En_Ru1/z_en_ru1.h"
}

static constexpr const char* CVAR_START_F1_NAME = CVAR_ENHANCEMENT("TimeSavers.StartChildRutoAtF1");
#define CVAR_START_F1_VALUE CVarGetInteger(CVAR_START_F1_NAME, 0)

static void Ru1PreInit(void* actorRef, bool* should) {
    // Skips the Child Ruto introduction cutscene, but leaves the dialogue of letting you carry her
    Flags_SetInfTable(INFTABLE_RUTO_IN_JJ_MEET_RUTO);
    Flags_SetInfTable(INFTABLE_RUTO_IN_JJ_TALK_FIRST_TIME);

    // Sets up Ruto in holes room as if carried there, thus skipping the basement portion of carrying her
    Flags_SetInfTable(INFTABLE_147);
}

static void RegisterStartChildRutoAtF1() {
    bool enable = IS_RANDO ? RAND_GET_OPTION(RSK_START_RUTO_AT_F1).IsNot(0) : CVAR_START_F1_VALUE;
    COND_ID_HOOK(ShouldActorInit, ACTOR_EN_RU1, enable, Ru1PreInit);
}

static RegisterShipInitFunc initFunc(RegisterStartChildRutoAtF1, { CVAR_START_F1_NAME, "IS_RANDO" });
