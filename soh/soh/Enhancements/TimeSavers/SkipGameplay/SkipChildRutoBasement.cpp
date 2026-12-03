#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "overlays/actors/ovl_En_Ru1/z_en_ru1.h"
}

static constexpr const char* CVAR_SKIP_B1_NAME = CVAR_ENHANCEMENT("TimeSavers.SkipChildRutoBasement");
#define CVAR_SKIP_B1_VALUE CVarGetInteger(CVAR_SKIP_B1_NAME, 0)

static void Ru1PreInit(void* actorRef, bool* should) {
    // Skips the Child Ruto introduction cutscene, but leaves the dialogue of letting you carry her
    Flags_SetInfTable(INFTABLE_RUTO_IN_JJ_MEET_RUTO);
    Flags_SetInfTable(INFTABLE_RUTO_IN_JJ_TALK_FIRST_TIME);

    // Sets up Ruto in holes room as if carried there, thus skipping the basement portion of carrying her
    Flags_SetInfTable(INFTABLE_147);
}

static void RegisterSkipChildRutoBasement() {
    bool enable = CVAR_SKIP_B1_VALUE || (IS_RANDO && RAND_GET_OPTION(RSK_SKIP_CHILD_RUTO_BASEMENT));
    COND_ID_HOOK(ShouldActorInit, ACTOR_EN_RU1, enable, Ru1PreInit);
}

static RegisterShipInitFunc initFunc(RegisterSkipChildRutoBasement, { CVAR_SKIP_B1_NAME, "IS_RANDO" });
