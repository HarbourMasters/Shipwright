#pragma once

#include <functional>
#include <memory>
#include <string>

#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/SohGui/SohGui.hpp"
#include "soh/SohGui/UIWidgets.hpp"
#include "soh/cvar_prefixes.h"

namespace SohGui {
extern std::shared_ptr<SohMenu> mSohMenu;
} // namespace SohGui

namespace RetroAchievements::Port {

inline SohGui::SohMenu& MainMenu() {
    return *SohGui::mSohMenu;
}

inline void Popup(const std::string& title, const std::string& message, const std::string& confirm,
                  const std::string& cancel, std::function<void()> onConfirm) {
    SohGui::RegisterPopup(title, message, confirm, cancel, std::move(onConfirm));
}

inline bool BeginIndicators(float& iconSize) {
    const int position = CVarGetInteger(CVAR_SETTING("Notifications.Position"), 3);
    if (position == 4) {
        return false;
    }
    const bool right = position == 0 || position == 2;
    const bool bottom = position == 2 || position == 3;
    const float margin = 30.0f;
    auto vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowViewport(vp->ID);
    ImGui::SetNextWindowPos(ImVec2(right ? vp->Pos.x + vp->Size.x - margin : vp->Pos.x + margin,
                                   bottom ? vp->Pos.y + vp->Size.y - margin : vp->Pos.y + margin),
                            ImGuiCond_Always, ImVec2(right ? 1.0f : 0.0f, bottom ? 1.0f : 0.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg,
                          ImVec4(0, 0, 0, CVarGetFloat(CVAR_SETTING("Notifications.BgOpacity"), 0.5f)));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);
    ImGui::Begin("RetroAchievementsIndicators", nullptr,
                 ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings);
    ImGui::SetWindowFontScale(CVarGetFloat(CVAR_SETTING("Notifications.Size"), 1.8f));
    iconSize = ImGui::GetFrameHeight();
    return true;
}

inline void EndIndicators() {
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
}

} // namespace RetroAchievements::Port
