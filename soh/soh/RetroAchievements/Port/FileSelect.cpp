#ifdef USE_RETROACHIEVEMENTS

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/RetroAchievements/RetroAchievements.h"
#include "soh/ShipInit.hpp"

static void RegisterRetroAchievementsFileSelect() {
    COND_VB_SHOULD(VB_FILE_SELECT_DRAW_QUEST_LABEL, true, {
        const char** questLabelText = va_arg(args, const char**);
        const int32_t file = va_arg(args, s32);
        if (!RetroAchievements::Port::FileOwner(file).empty()) {
            *questLabelText = "RA";
            *should = true;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterRetroAchievementsFileSelect);

#endif
