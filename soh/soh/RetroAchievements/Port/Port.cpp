/*
 * This is Shipwright's side of RetroAchievements. It gives the core what it asks the port for, and calls the core
 * from the game's hooks.
 *
 * A file plays for achievements once it has an owner. A new file gets one when it's created with RetroAchievements
 * Mode on. Returning to the title screen ends a session.
 *
 * The lock turns checkboxes off and sets everything else to its default. Rando's settings stay unlocked, since they
 * only shape the next seed.
 */

#ifdef USE_RETROACHIEVEMENTS

#include <algorithm>
#include <atomic>
#include <cstdio>

#include <libultraship/libultraship.h>
#include <rc_consoles.h>
#include <spdlog/fmt/fmt.h>
#include <spdlog/spdlog.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Network/Anchor/Anchor.h"
#include "soh/Network/CrowdControl/CrowdControl.h"
#include "soh/Network/Sail/Sail.h"
#include "soh/Notification/Notification.h"
#include "soh/OTRGlobals.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/RetroAchievements/Menu.h"
#include "soh/RetroAchievements/Port/Lock.h"
#include "soh/RetroAchievements/RetroAchievements.h"
#include "soh/SaveManager.h"
#include "soh/SettingLocks.h"
#include "soh/ShipInit.hpp"
#include "soh/ShipUtils.h"
#include "soh/SohGui/SohGui.hpp"
#include "soh/SohGui/SohMenu.h"
#include "soh/SohGui/UIWidgets.hpp"
#include "soh/cvar_prefixes.h"

extern "C" {
#include "functions.h"
#include "macros.h"
#include "variables.h"
#include "src/overlays/gamestates/ovl_file_choose/file_choose.h"
}

namespace SohGui {
extern std::shared_ptr<SohMenu> mSohMenu;
} // namespace SohGui

namespace {

// The NTSC 1.0 hash, linked to set 10113. Memory.cpp uses the 1.0 layout for every ROM, so all vanilla ROMs share it.
constexpr const char* kVanillaHash = "5bd1fe107bf8106b2ab6650abecd54d6";

constexpr const char* kLockOwner = "RetroAchievements Mode";

int32_t sShownFile = -1;
std::atomic<bool> sLocked = false;

SaveFileMetaInfo* FileMeta(int32_t file) {
    if (file < 0 || file >= SaveManager::MaxFiles || !SaveManager::Instance->fileMetaInfo.at(file).valid) {
        return nullptr;
    }
    return &SaveManager::Instance->fileMetaInfo.at(file);
}

bool IsRetroAchievementsFile(int32_t file) {
    return !RetroAchievements::Port::FileOwner(file).empty();
}

void SelectFile(int32_t file) {
    sShownFile = file;
    RetroAchievements::OnFileSelected(file);
}

int32_t OpenFile(const FileChooseContext& fileChoose) {
    const bool open = fileChoose.menuMode == FS_MENU_MODE_SELECT &&
                      (fileChoose.selectMode == SM_CONFIRM_FILE || fileChoose.selectMode == SM_FADE_OUT ||
                       fileChoose.selectMode == SM_LOAD_GAME);
    return open ? fileChoose.buttonIndex : -1;
}

void OnCreateFile(int32_t file) {
    if (!CVarGetInteger(CVAR_RA("Mode"), 0) || gSaveContext.ship.quest.id != QUEST_NORMAL) {
        return;
    }
    if (file == 0 && CVarGetInteger(CVAR_DEVELOPER_TOOLS("DebugEnabled"), 0)) {
        RetroAchievements::Port::Notify(
            "RetroAchievements:", "This file won't play for achievements, since it was created with Debug Mode on.");
        return;
    }
    const std::string user = RetroAchievements::GetUsername();
    if (user.empty()) {
        RetroAchievements::Port::Notify(
            "RetroAchievements:", "This file won't play for achievements, since it was created while logged out.");
        return;
    }
    gSaveContext.ship.retroAchievementsRevoked = 0;
    std::snprintf(gSaveContext.ship.retroAchievementsUser, sizeof(gSaveContext.ship.retroAchievementsUser), "%s",
                  user.c_str());
}

void RegisterRetroAchievements() {
    if (RetroAchievements::GetClient() != nullptr) {
        return;
    }
    RetroAchievements::Init();

    COND_HOOK(OnGameFrameUpdate, true, []() { RetroAchievements::OnGameFrame(); });

    // Used specifically for stealing Epona
    COND_HOOK(OnGameStateMainStart, true, []() {
        if (gPlayState != nullptr && gPlayState->state.frames == 0) {
            RetroAchievements::OnGameFrame();
        }
    });

    COND_HOOK(OnFileChooseMain, true, [](void* gameState) {
        const int32_t file = OpenFile(*static_cast<FileChooseContext*>(gameState));
        if (file != sShownFile) {
            SelectFile(file);
        }
    });

    COND_HOOK(OnExitGame, true, [](int32_t) { SelectFile(-1); });
    COND_HOOK(OnZTitleInit, true, [](void*) { SelectFile(-1); });

    COND_HOOK(OnLoadGame, true, [](int32_t file) {
        sShownFile = -1;
        RetroAchievements::OnFileStarted(file);
    });

    COND_VB_SHOULD(VB_SAVE_NEW_FILE, true, {
        const int32_t file = va_arg(args, s32);
        if (*should) {
            OnCreateFile(file);
        }
    });

    COND_VB_SHOULD(VB_FILE_SELECT_START_GAME, true, {
        const int32_t file = va_arg(args, s32);
        const std::string reason = RetroAchievements::Port::ModeBlocker();
        if (*should && IsRetroAchievementsFile(file) && !reason.empty()) {
            SPDLOG_INFO("[RetroAchievements] File {} didn't start: {}", file, reason);
            RetroAchievements::Port::Notify("RetroAchievements:", reason);
            Audio_PlaySfxGeneral(NA_SE_SY_FSEL_ERROR, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
            *should = false;
        }
    });
}

void LockMenu(std::vector<std::string>& changed) {
    auto gui = Ship::Context::GetRawInstance()->GetWindow()->GetGui();

    auto hide = [&](const char* name) {
        if (auto window = gui->GetGuiWindow(name); window != nullptr && window->IsVisible()) {
            window->Hide();
            changed.push_back(name);
        }
    };
    auto lockInt = [&](WidgetInfo& widget, int32_t codeDefault, int32_t vanilla) {
        if (CVarGetInteger(widget.cVar, codeDefault) != vanilla) {
            SettingLocks::LockInt(kLockOwner, widget.cVar, vanilla);
            changed.push_back(widget.name);
        }
    };
    SohGui::mSohMenu->ForEachWidget([&](const std::string& menu, WidgetInfo& widget) {
        if (widget.HasOverride(SAFE_FOR_RETROACHIEVEMENTS)) {
            return;
        }
        if (menu == "Randomizer") {
            return;
        }
        if (widget.type == WIDGET_WINDOW_BUTTON) {
            hide(widget.windowName);
            return;
        }
        if (widget.cVar == nullptr) {
            return;
        }
        switch (widget.type) {
            case WIDGET_CVAR_CHECKBOX: {
                lockInt(widget, std::static_pointer_cast<UIWidgets::CheckboxOptions>(widget.options)->defaultValue, 0);
            } break;
            case WIDGET_CVAR_COMBOBOX: {
                const int32_t codeDefault =
                    (int32_t)std::static_pointer_cast<UIWidgets::ComboboxOptions>(widget.options)->defaultIndex;
                lockInt(widget, codeDefault, codeDefault);
            } break;
            case WIDGET_CVAR_SLIDER_INT: {
                const int32_t codeDefault =
                    std::static_pointer_cast<UIWidgets::IntSliderOptions>(widget.options)->defaultValue;
                lockInt(widget, codeDefault, codeDefault);
            } break;
            case WIDGET_CVAR_SLIDER_FLOAT: {
                const float codeDefault =
                    std::static_pointer_cast<UIWidgets::FloatSliderOptions>(widget.options)->defaultValue;
                if (CVarGetFloat(widget.cVar, codeDefault) != codeDefault) {
                    SettingLocks::LockFloat(kLockOwner, widget.cVar, codeDefault);
                    changed.push_back(widget.name);
                }
            } break;
            default: {
                break;
            }
        }
    });

    hide("Console");
}

} // namespace

namespace RetroAchievements::Port {

void RegisterMenu() {
    Menu::Register();
    SohGui::mSohMenu->ForEachWidget([](const std::string& menu, WidgetInfo& widget) {
        if (menu == "RetroAchievements") {
            widget.OverrideFor(SAFE_FOR_RETROACHIEVEMENTS);
        }
    });
}

// RetroAchievements reads the client name up to the first slash.
// So owner/name becomes owner-name.
std::string Product() {
    std::string client = gGitRepo[0] != '\0' ? gGitRepo : "Shipwright";
    std::replace(client.begin(), client.end(), '/', '-');
    std::string product =
        fmt::format("{}/{}.{}.{}", client, gBuildVersionMajor, gBuildVersionMinor, gBuildVersionPatch);
    if (gGitCommitHash[0] != '\0') {
        product += fmt::format("-g{}{}", gGitCommitHash, gGitDirty ? "-dirty" : "");
    }
    return product;
}

std::string Name() {
    return "Ship of Harkinian";
}

std::string IssuesUrl() {
    return gGitRepoUrl[0] != '\0' ? std::string(gGitRepoUrl) + "/issues" : "";
}

std::string GameHash(std::string& unavailable) {
    if (!ResourceMgr_GameHasOriginal()) {
        unavailable = "Master Quest isn't supported yet. Achievements need a ROM of the original game.";
        return "";
    }
    for (uint32_t i = 0; i < ResourceMgr_GetNumGameVersions(); i++) {
        SPDLOG_INFO("[RetroAchievements] Loaded ROM version: {:08X}", ResourceMgr_GetGameVersion(i));
    }
    return kVanillaHash;
}

uint32_t ConsoleId() {
    return RC_CONSOLE_NINTENDO_64;
}

std::vector<Rom> Roms() {
    return { { kVanillaHash, ResourceMgr_GameHasOriginal() != 0 } };
}

int FramesPerTick() {
    return std::max<int>(R_UPDATE_RATE, 1);
}

uint32_t SampleRate() {
    return 32000;
}

std::string ModeBlocker() {
    if (Anchor::Instance != nullptr && Anchor::Instance->isEnabled) {
        return "Anchor is connected. Disconnect it first.";
    }
    if (CrowdControl::Instance != nullptr && CrowdControl::Instance->isEnabled) {
        return "Crowd Control is connected. Disconnect it first.";
    }
    if (Sail::Instance != nullptr && Sail::Instance->isEnabled) {
        return "Sail is connected. Disconnect it first.";
    }
    return "";
}

std::vector<std::string> LockSettings() {
    std::vector<std::string> changed;
    sLocked = true;
    LockMenu(changed);
    return changed;
}

size_t UnlockSettings() {
    sLocked = false;
    return SettingLocks::Unlock(kLockOwner);
}

bool AreSettingsLocked() {
    return sLocked;
}

bool IsFileRevoked(int32_t file) {
    const SaveFileMetaInfo* meta = FileMeta(file);
    return meta != nullptr && meta->retroAchievementsRevoked != 0;
}

// Only the file in play is ever revoked, and its next save writes this out.
void RevokeFile(int32_t file) {
    if (SaveFileMetaInfo* meta = FileMeta(file); meta != nullptr && file == gSaveContext.fileNum) {
        meta->retroAchievementsRevoked = 1;
        gSaveContext.ship.retroAchievementsRevoked = 1;
    }
}

std::string FileOwner(int32_t file) {
    const SaveFileMetaInfo* meta = FileMeta(file);
    return meta != nullptr ? meta->retroAchievementsUser : "";
}

void Notify(const std::string& prefix, const std::string& message) {
    Notification::Emit({ .prefix = prefix, .message = message });
}

void Toast(const char* badge, const std::string& heading, const std::string& title, const std::string& suffix,
           float seconds, bool mute) {
    Notification::Emit({
        .itemIcon = badge,
        .prefix = heading,
        .prefixColor = ImVec4(1.0f, 0.8f, 0.2f, 1.0f),
        .message = title,
        .suffix = suffix,
        .remainingTime = seconds,
        .mute = mute,
        .stacked = true,
    });
}

} // namespace RetroAchievements::Port

static RegisterShipInitFunc initFunc(RegisterRetroAchievements);

#endif
