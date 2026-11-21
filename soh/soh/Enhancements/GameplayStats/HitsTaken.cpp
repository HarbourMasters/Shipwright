#include "HitsTaken.h"

#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/Enhancements/DamageTicks.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/gameplaystats.h"
#include "soh/OTRGlobals.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"

extern "C" {
#include "z64.h"
#include "macros.h"
#include "variables.h"
extern PlayState* gPlayState;
}

void HitsTakenWindow::InitElement() {
}

void HitsTakenWindow::DrawElement() {
}

void HitsTakenWindow::UpdateElement() {
}

void HitsTakenWindow::Draw() {
    if (gPlayState == nullptr || !GameInteractor::IsSaveLoaded() ||
        !CVarGetInteger(CVAR_GAMEPLAY_STATS("ShowIngameHitsTaken"), 0)) {
        return;
    }

    ImGui::PushFont(OTRGlobals::Instance->fontMono);
    ImGui::SetNextWindowViewport(ImGui::GetMainViewport()->ID);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);
    ImGui::Begin("Hits Taken", nullptr,
                 ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoTitleBar |
                     ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar);
    ImGui::SetWindowFontScale(2.5f);
    ImGui::Text("Hits Taken: %u", gSaveContext.ship.stats.count[COUNT_HITS_TAKEN]);
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
    ImGui::PopFont();
}

static void RegisterHitsTaken() {
    COND_HOOK(OnPlayerHealthChange, true, [](int16_t amount) {
        if (amount < 0 && GameInteractor::IsSaveLoaded() && !DamageTicks::ConsumeTick()) {
            gSaveContext.ship.stats.count[COUNT_HITS_TAKEN]++;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterHitsTaken);
