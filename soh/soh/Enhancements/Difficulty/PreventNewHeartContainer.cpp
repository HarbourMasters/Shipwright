#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"

static constexpr int32_t CVAR_PREVENT_NEW_HEART_CONTAINER_DEFAULT = 0;
#define CVAR_PREVENT_NEW_HEART_CONTAINER_NAME CVAR_ENHANCEMENT("PreventNewHeartContainer")
#define CVAR_PREVENT_NEW_HEART_CONTAINER_VALUE \
    CVarGetInteger(CVAR_PREVENT_NEW_HEART_CONTAINER_NAME, CVAR_PREVENT_NEW_HEART_CONTAINER_DEFAULT)

static void RegisterPreventNewHeartContainer() {
    COND_VB_SHOULD(VB_HEARTS_INCREASE_WITH_CONTAINERS, CVAR_PREVENT_NEW_HEART_CONTAINER_VALUE, { *should = false; });
}

static RegisterShipInitFunc initFunc(RegisterPreventNewHeartContainer, { CVAR_PREVENT_NEW_HEART_CONTAINER_NAME });
