#include "soh/Enhancements/DamageTicks.h"

#include <optional>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "functions.h"
#include "macros.h"
#include "variables.h"
extern PlayState* gPlayState;
}

static bool sSuppressed = false;
static std::optional<uint32_t> sTickFrame;

void DamageTicks::SetSuppressed(bool suppressed) {
    sSuppressed = suppressed;
}

bool DamageTicks::ConsumeTick() {
    if (gPlayState == nullptr || sTickFrame != gPlayState->gameplayFrames) {
        return false;
    }

    sTickFrame.reset();
    return true;
}

// One handler per tick VB so suppressing and marking a tick can't race each other
static void HandleDamageTick(bool* should, bool blockedByCutscene) {
    if (sSuppressed) {
        *should = false;
        return;
    }

    Player* player = GET_PLAYER(gPlayState);
    if (*should && player->invincibilityTimer == 0 && !blockedByCutscene) {
        sTickFrame = gPlayState->gameplayFrames;
    }
}

static void RegisterDamageTicks() {
    COND_VB_SHOULD(VB_INFLICT_BURN_DAMAGE, true,
                   { HandleDamageTick(should, Player_InBlockingCsMode(gPlayState, GET_PLAYER(gPlayState))); });
    COND_VB_SHOULD(VB_INFLICT_FREEZE_DAMAGE, true,
                   { HandleDamageTick(should, Player_InBlockingCsMode(gPlayState, GET_PLAYER(gPlayState))); });
    COND_VB_SHOULD(VB_INFLICT_SHOCK_DAMAGE, true, { HandleDamageTick(should, false); });
}

static RegisterShipInitFunc initFunc(RegisterDamageTicks);
