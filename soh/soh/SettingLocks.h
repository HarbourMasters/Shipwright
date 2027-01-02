#pragma once

#include <cstddef>
#include <cstdint>

namespace SettingLocks {

void LockInt(const char* owner, const char* cvar, int32_t value);
void LockFloat(const char* owner, const char* cvar, float value);
size_t Unlock(const char* owner);
void ReloadNow();
void RestoreLeftovers();

} // namespace SettingLocks
