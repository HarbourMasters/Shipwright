#pragma once

#ifdef USE_RETROACHIEVEMENTS

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace RetroAchievements::Sounds {

std::string DefaultFolder();
std::filesystem::path CustomFolder();
void CopySettings();
void Refresh();
std::vector<std::string> List();
std::string Selected();
bool IsLoaded();
// Returns false when there is no sound to play: it's off, missing or unreadable.
bool Play();
void Mix(int16_t* stereo, size_t frames);

} // namespace RetroAchievements::Sounds

#endif
