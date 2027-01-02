/*
 * Lets a mode force settings to a value while it runs, and give them back after.
 *
 * A lock sets the CVar and keeps the player's value in a CVar of its own, under gSettingLocks. Both are saved in the
 * same config write, so the player's value survives a crash, and RestoreLeftovers puts it back on the next boot.
 *
 * Each lock has an owner, so one mode ending doesn't release another's. A setting has one lock at a time: the latest
 * owner takes it over. A value set while its lock is held, such as by loading a config, becomes the player's value.
 *
 * Locking and unlocking queue the setting's hooks to reload. Graph_StartFrame calls ReloadNow, since reloading during
 * a hook would change the list of hooks being run.
 */

#include "SettingLocks.h"

#include <algorithm>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include <libultraship/libultraship.h>

#include "soh/ShipInit.hpp"

namespace SettingLocks {

namespace {

constexpr const char* kPlayerValues = CVAR_PREFIX_SETTING_LOCKS;

typedef struct Lock {
    std::string owner;
    std::variant<int32_t, float> value;
} Lock;

std::map<std::string, Lock> sLocks;
std::vector<std::string> sReloads;

std::string PlayerValueName(const std::string& cvar) {
    return std::string(kPlayerValues) + "." + cvar;
}

bool IsHeld(const std::string& cvar) {
    const auto lock = sLocks.find(cvar);
    const auto current = CVarGet(cvar.c_str());
    if (lock == sLocks.end() || current == nullptr) {
        return false;
    }
    if (const int32_t* value = std::get_if<int32_t>(&lock->second.value)) {
        return current->Type == Ship::ConsoleVariableType::Integer && current->Integer == *value;
    }
    return current->Type == Ship::ConsoleVariableType::Float && current->Float == std::get<float>(lock->second.value);
}

// An empty string stands for a setting the player never set.
void KeepPlayerValue(const std::string& cvar) {
    const std::string kept = PlayerValueName(cvar);
    CVarClear(kept.c_str());
    if (CVarGet(cvar.c_str()) != nullptr) {
        CVarCopy(cvar.c_str(), kept.c_str());
    } else {
        CVarSetString(kept.c_str(), "");
    }
}

void RestorePlayerValue(const std::string& cvar) {
    const std::string kept = PlayerValueName(cvar);
    const auto value = CVarGet(kept.c_str());
    if (value == nullptr) {
        return;
    }
    if (value->Type == Ship::ConsoleVariableType::String) {
        CVarClear(cvar.c_str());
    } else {
        CVarCopy(kept.c_str(), cvar.c_str());
    }
    CVarClear(kept.c_str());
}

void Hold(const char* owner, const char* cvar, std::variant<int32_t, float> value) {
    if (!IsHeld(cvar)) {
        KeepPlayerValue(cvar);
    }
    if (const int32_t* integer = std::get_if<int32_t>(&value)) {
        CVarSetInteger(cvar, *integer);
    } else {
        CVarSetFloat(cvar, std::get<float>(value));
    }
    sLocks[cvar] = { owner, value };
    sReloads.push_back(cvar);
}

} // namespace

void LockInt(const char* owner, const char* cvar, int32_t value) {
    Hold(owner, cvar, value);
}

void LockFloat(const char* owner, const char* cvar, float value) {
    Hold(owner, cvar, value);
}

size_t Unlock(const char* owner) {
    std::vector<std::string> cvars;
    for (const auto& [cvar, lock] : sLocks) {
        if (lock.owner == owner) {
            cvars.push_back(cvar);
        }
    }
    for (const std::string& cvar : cvars) {
        if (IsHeld(cvar)) {
            RestorePlayerValue(cvar);
        } else {
            CVarClear(PlayerValueName(cvar).c_str());
        }
        sLocks.erase(cvar);
        sReloads.push_back(cvar);
    }
    if (!cvars.empty()) {
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }
    return cvars.size();
}

void ReloadNow() {
    std::vector<std::string> reloads;
    reloads.swap(sReloads);
    for (const std::string& cvar : reloads) {
        ShipInit::Init(cvar);
    }
}

// For boot, before anything uses the settings.
void RestoreLeftovers() {
    const auto config = Ship::Context::GetRawInstance()->GetConfig()->GetNestedJson();
    if (!config.contains("CVars") || !config.at("CVars").contains(kPlayerValues)) {
        return;
    }
    const auto leftovers = config.at("CVars").at(kPlayerValues).flatten();
    for (const auto& [path, value] : leftovers.items()) {
        if (path.empty()) {
            continue;
        }
        std::string cvar = path.substr(1);
        std::replace(cvar.begin(), cvar.end(), '/', '.');
        RestorePlayerValue(cvar);
    }
    CVarSave();
}

} // namespace SettingLocks
