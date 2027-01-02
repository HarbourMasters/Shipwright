#pragma once

namespace RetroAchievements::Port {

#ifdef USE_RETROACHIEVEMENTS
bool AreSettingsLocked();
void RegisterMenu();
#else
inline bool AreSettingsLocked() {
    return false;
}
inline void RegisterMenu() {
}
#endif

} // namespace RetroAchievements::Port
