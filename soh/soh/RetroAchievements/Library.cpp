/*
 * Lists the RetroAchievements sets for the port's ROMs and fetches their achievements, for the menu to browse.
 *
 * The list and each set are fetched the first time the menu asks, then kept until the user changes. The list starts
 * on a background job, since Port::Roms() can take a while. Answers come in on HTTP threads, so everything shared is
 * under sMutex, and a user change bumps sGeneration so late answers for the old user are dropped. RedownloadBadges
 * drops the list and the sets too, so every badge gets requested again.
 *
 * Browsing doesn't start a session, since that would show the player in the game on RetroAchievements. That's also
 * why a browsed set has no unlock dates. The set in play comes from rc_client.
 */

#ifdef USE_RETROACHIEVEMENTS

#include "Library.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <utility>

#include <rc_api_runtime.h>
#include <rc_api_user.h>
#include <rc_client.h>

#include "Badges.h"
#include "HTTP.h"
#include "RetroAchievements.h"

namespace RetroAchievements::Library {

namespace {

typedef struct Fetched {
    bool definitionsDone = false;
    bool unlocksDone = false;
    std::string error;
    std::vector<Achievement> achievements;
    std::set<uint32_t> unlockedIds;
} Fetched;

typedef struct ListRequest {
    uintptr_t generation;
    std::vector<Rom> roms;
} ListRequest;

std::mutex sMutex;
std::string sUsername;
uintptr_t sGeneration = 0;
bool sListRequested = false;
std::string sListError;
std::vector<Game> sGames;
std::map<uint32_t, Fetched> sSets;
bool sPreloadPending = false;
int sPending = 0;

typedef struct Arrival {
    ~Arrival() {
        std::lock_guard lock(sMutex);
        sPending--;
    }
} Arrival;

void ResetFor(const std::string& username) {
    if (username == sUsername) {
        return;
    }
    sUsername = username;
    sGeneration++;
    sListRequested = false;
    sListError.clear();
    sGames.clear();
    sSets.clear();
    sPreloadPending = false;
}

// rcheevos gives nullptr for a JSON null
std::string Text(const char* text) {
    return text ? text : "";
}

void ListFailed(uintptr_t generation, int result, const char* error) {
    std::lock_guard lock(sMutex);
    if (generation == sGeneration) {
        sListError = error ? error : rc_error_str(result);
        sGames.clear();
    }
}

void TitlesCallback(int result, const char* error, rc_client_game_title_list_t* list, rc_client_t*, void* generation) {
    const Arrival arrival;
    if (list == nullptr) {
        ListFailed((uintptr_t)generation, result, error);
        return;
    }
    for (uint32_t i = 0; i < list->num_entries; i++) {
        const rc_client_game_title_entry_t& entry = list->entries[i];
        const std::string badge = Badges::GameKey(entry.badge_name);
        Badges::Request(entry.game_id, badge, entry.badge_url);
        std::lock_guard lock(sMutex);
        if ((uintptr_t)generation != sGeneration) {
            break;
        }
        for (Game& game : sGames) {
            if (game.id == entry.game_id) {
                game.title = Text(entry.title);
                game.badge = badge;
            }
        }
    }
    rc_client_destroy_game_title_list(list);
}

void ProgressCallback(int result, const char* error, rc_client_all_user_progress_t* list, rc_client_t*,
                      void* generation) {
    const Arrival arrival;
    if (list == nullptr) {
        ListFailed((uintptr_t)generation, result, error);
        return;
    }
    {
        std::lock_guard lock(sMutex);
        if ((uintptr_t)generation == sGeneration) {
            // A set with no achievements isn't in the list
            for (Game& game : sGames) {
                game.counted = true;
            }
            for (uint32_t i = 0; i < list->num_entries; i++) {
                const rc_client_all_user_progress_entry_t& entry = list->entries[i];
                for (Game& game : sGames) {
                    if (game.id == entry.game_id) {
                        game.unlocked = entry.num_unlocked_achievements;
                        game.total = entry.num_achievements;
                    }
                }
            }
        }
    }
    rc_client_destroy_all_user_progress(list);
}

// The hash library has some hashes in uppercase, and rc_hash writes them in lowercase
std::string Lowercase(std::string hash) {
    std::transform(hash.begin(), hash.end(), hash.begin(), [](unsigned char c) { return std::tolower(c); });
    return hash;
}

void HashLibraryCallback(int result, const char* error, rc_client_hash_library_t* library, rc_client_t* client,
                         void* userdata) {
    std::unique_ptr<ListRequest> request((ListRequest*)userdata);
    const Arrival arrival;
    if (library == nullptr) {
        ListFailed(request->generation, result, error);
        return;
    }
    std::map<std::string, uint32_t> gameIds;
    for (uint32_t i = 0; i < library->num_entries; i++) {
        gameIds[Lowercase(library->entries[i].hash)] = library->entries[i].game_id;
    }
    rc_client_destroy_hash_library(library);

    std::vector<Game> games;
    std::vector<uint32_t> ids;
    for (const Rom& rom : request->roms) {
        const auto id = gameIds.find(Lowercase(rom.hash));
        if (id == gameIds.end()) {
            continue;
        }
        // Versions of a game share one set
        auto game = std::find_if(games.begin(), games.end(), [&](const Game& g) { return g.id == id->second; });
        if (game != games.end()) {
            game->installed |= rom.installed;
            continue;
        }
        games.push_back({ id->second, rom.installed });
        ids.push_back(id->second);
    }
    bool preload;
    {
        std::lock_guard lock(sMutex);
        if (request->generation != sGeneration) {
            return;
        }
        sGames = std::move(games);
        preload = std::exchange(sPreloadPending, false);
        if (!ids.empty()) {
            sPending += 2;
        }
    }
    if (ids.empty()) {
        return;
    }
    void* generation = (void*)request->generation;
    rc_client_begin_fetch_game_titles(client, ids.data(), (uint32_t)ids.size(), TitlesCallback, generation);
    rc_client_begin_fetch_all_user_progress(client, Port::ConsoleId(), ProgressCallback, generation);
    if (preload) {
        for (uint32_t id : ids) {
            GetSet(id);
        }
    }
}

void RequestList(uintptr_t generation) {
    HTTP::Detach([generation] {
        rc_client_begin_fetch_hash_library(GetClient(), Port::ConsoleId(), HashLibraryCallback,
                                           new ListRequest{ generation, Port::Roms() });
    });
}

Fetched* Answer(uint32_t gameId, uintptr_t generation, int result, const rc_api_response_t& response) {
    const auto it = sSets.find(gameId);
    if (generation != sGeneration || it == sSets.end()) {
        return nullptr;
    }
    Fetched& set = it->second;
    if (result != RC_OK || !response.succeeded) {
        set.error = response.error_message ? response.error_message : rc_error_str(result);
        return nullptr;
    }
    return &set;
}

void RequestSet(uint32_t gameId, uintptr_t generation) {
    const auto [username, token] = GetUserAndToken();
    if (username.empty()) {
        return;
    }

    rc_api_request_t request;
    rc_api_fetch_game_sets_request_t setsParams = { username.c_str(), token.c_str(), gameId, nullptr };
    if (rc_api_init_fetch_game_sets_request(&request, &setsParams) == RC_OK) {
        {
            std::lock_guard lock(sMutex);
            sPending++;
        }
        HTTP::Send(request, [gameId, generation](const rc_api_server_response_t& server) {
            const Arrival arrival;
            rc_api_fetch_game_sets_response_t response;
            const int result = rc_api_process_fetch_game_sets_server_response(&response, &server);
            std::vector<Achievement> achievements;
            for (uint32_t i = 0; result == RC_OK && i < response.num_sets; i++) {
                const rc_api_achievement_set_definition_t& set = response.sets[i];
                for (uint32_t j = 0; set.type == RC_ACHIEVEMENT_SET_TYPE_CORE && j < set.num_achievements; j++) {
                    const rc_api_achievement_definition_t& achievement = set.achievements[j];
                    if (achievement.category != RC_ACHIEVEMENT_CATEGORY_CORE || IsClientWarning(achievement.id)) {
                        continue;
                    }
                    if (achievement.badge_name != nullptr) {
                        Badges::RequestAchievement(gameId, achievement.badge_name, achievement.badge_url,
                                                   achievement.badge_locked_url);
                    }
                    achievements.push_back({ achievement.id, achievement.title, Text(achievement.description),
                                             Text(achievement.badge_name), achievement.points,
                                             (uint8_t)achievement.type, achievement.rarity });
                }
            }
            {
                std::lock_guard lock(sMutex);
                if (Fetched* set = Answer(gameId, generation, result, response.response)) {
                    set->achievements = std::move(achievements);
                    set->definitionsDone = true;
                }
            }
            rc_api_destroy_fetch_game_sets_response(&response);
        });
        rc_api_destroy_request(&request);
    }

    rc_api_fetch_user_unlocks_request_t unlocksParams = { username.c_str(), token.c_str(), gameId, 0 };
    if (rc_api_init_fetch_user_unlocks_request(&request, &unlocksParams) == RC_OK) {
        {
            std::lock_guard lock(sMutex);
            sPending++;
        }
        HTTP::Send(request, [gameId, generation](const rc_api_server_response_t& server) {
            const Arrival arrival;
            rc_api_fetch_user_unlocks_response_t response;
            const int result = rc_api_process_fetch_user_unlocks_server_response(&response, &server);
            {
                std::lock_guard lock(sMutex);
                if (Fetched* set = Answer(gameId, generation, result, response.response)) {
                    set->unlockedIds.insert(response.achievement_ids,
                                            response.achievement_ids + response.num_achievement_ids);
                    set->unlocksDone = true;
                }
            }
            rc_api_destroy_fetch_user_unlocks_response(&response);
        });
        rc_api_destroy_request(&request);
    }
}

} // namespace

std::vector<Game> GetGames() {
    const std::string username = GetUsername();
    if (username.empty()) {
        return {};
    }
    std::lock_guard lock(sMutex);
    ResetFor(username);
    if (!sListRequested) {
        sListRequested = true;
        sPending++;
        RequestList(sGeneration);
    }
    return sGames;
}

std::string GetGamesError() {
    std::lock_guard lock(sMutex);
    return sListError;
}

void RetryGames() {
    std::lock_guard lock(sMutex);
    sListRequested = false;
    sListError.clear();
}

Set GetSet(uint32_t gameId) {
    const std::string username = GetUsername();
    if (username.empty()) {
        return {};
    }
    Set set;
    set.id = gameId;
    uintptr_t generation;
    {
        std::lock_guard lock(sMutex);
        ResetFor(username);
        for (const Game& game : sGames) {
            if (game.id == gameId) {
                set.title = game.title;
                set.badge = game.badge;
                set.installed = game.installed;
            }
        }
        if (auto it = sSets.find(gameId); it != sSets.end()) {
            const Fetched& fetched = it->second;
            set.loading = fetched.error.empty() && !(fetched.definitionsDone && fetched.unlocksDone);
            set.error = fetched.error;
            set.achievements = fetched.achievements;
            for (Achievement& achievement : set.achievements) {
                achievement.unlocked = fetched.unlockedIds.count(achievement.id) > 0;
                achievement.group = achievement.unlocked ? "Unlocked" : "Locked";
                set.points += achievement.points;
                if (achievement.unlocked) {
                    set.unlocked++;
                    set.pointsUnlocked += achievement.points;
                }
            }
            set.total = (uint32_t)set.achievements.size();
            std::stable_partition(set.achievements.begin(), set.achievements.end(),
                                  [](const Achievement& achievement) { return achievement.unlocked; });
            return set;
        }
        sSets[gameId];
        generation = sGeneration;
    }
    RequestSet(gameId, generation);
    set.loading = true;
    return set;
}

void RetrySet(uint32_t gameId) {
    std::lock_guard lock(sMutex);
    sSets.erase(gameId);
}

Set GetLoadedSet() {
    rc_client_t* client = GetClient();
    Set set;
    const std::unique_lock lock = LockClient();
    if (!rc_client_is_game_loaded(client)) {
        return set;
    }
    const rc_client_game_t* game = rc_client_get_game_info(client);
    rc_client_user_game_summary_t summary;
    rc_client_get_user_game_summary(client, &summary);
    set.id = game->id;
    set.title = game->title;
    set.badge = Badges::GameKey(game->badge_name);
    set.unlocked = summary.num_unlocked_achievements;
    set.total = summary.num_core_achievements;
    set.pointsUnlocked = summary.points_unlocked;
    set.points = summary.points_core;
    set.unsupported = summary.num_unsupported_achievements;
    set.beatenTime = summary.beaten_time;

    rc_client_achievement_list_t* list = rc_client_create_achievement_list(
        client, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE, RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_PROGRESS);
    for (uint32_t i = 0; i < list->num_buckets; i++) {
        const rc_client_achievement_bucket_t& bucket = list->buckets[i];
        for (uint32_t j = 0; j < bucket.num_achievements; j++) {
            const rc_client_achievement_t* achievement = bucket.achievements[j];
            if (IsClientWarning(achievement->id)) {
                continue;
            }
            set.achievements.push_back(
                { achievement->id, achievement->title, Text(achievement->description), achievement->badge_name,
                  achievement->points, achievement->type, achievement->rarity, achievement->unlocked != 0, bucket.label,
                  achievement->unlock_time, bucket.bucket_type == RC_CLIENT_ACHIEVEMENT_BUCKET_UNSUPPORTED,
                  achievement->measured_percent, achievement->measured_progress });
        }
    }
    rc_client_destroy_achievement_list(list);
    return set;
}

void PreloadBadges() {
    GetGames();
    std::vector<uint32_t> ids;
    {
        std::lock_guard lock(sMutex);
        sPreloadPending = sGames.empty();
        for (const Game& game : sGames) {
            ids.push_back(game.id);
        }
    }
    for (uint32_t id : ids) {
        GetSet(id);
    }
}

void RedownloadBadges() {
    Badges::Redownload();
    {
        std::lock_guard lock(sMutex);
        sGeneration++;
        sListRequested = false;
        sListError.clear();
        sGames.clear();
        sSets.clear();
    }
    PreloadBadges();
}

bool IsLoading() {
    std::lock_guard lock(sMutex);
    return sPending > 0 || sPreloadPending;
}

} // namespace RetroAchievements::Library

#endif
