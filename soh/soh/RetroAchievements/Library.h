#pragma once

#ifdef USE_RETROACHIEVEMENTS

#include <cstdint>
#include <ctime>
#include <string>
#include <vector>

namespace RetroAchievements::Library {

typedef struct Game {
    uint32_t id;
    bool installed;
    std::string title;
    std::string badge;
    uint32_t unlocked = 0;
    uint32_t total = 0;
    bool counted = false;
} Game;

typedef struct Achievement {
    uint32_t id;
    std::string title;
    std::string description;
    std::string badge;
    uint32_t points;
    uint8_t type;
    float rarity;
    bool unlocked = false;
    std::string group;
    time_t unlockTime = 0;
    bool unsupported = false;
    float measuredPercent = 0.0f;
    std::string measuredProgress;
} Achievement;

typedef struct Set {
    uint32_t id = 0;
    std::string title;
    std::string badge;
    bool installed = true;
    bool loading = false;
    std::string error;
    std::vector<Achievement> achievements;
    uint32_t unlocked = 0;
    uint32_t total = 0;
    uint32_t pointsUnlocked = 0;
    uint32_t points = 0;
    uint32_t unsupported = 0;
    time_t beatenTime = 0;
} Set;

std::vector<Game> GetGames();
std::string GetGamesError();
void RetryGames();
Set GetSet(uint32_t gameId);
void RetrySet(uint32_t gameId);
Set GetLoadedSet();
void PreloadBadges();
void RedownloadBadges();
bool IsLoading();

} // namespace RetroAchievements::Library

#endif
