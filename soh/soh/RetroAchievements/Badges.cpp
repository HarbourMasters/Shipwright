/*
 * Loads badges, game icons and avatars as GUI textures.
 *
 * An image is looked for in the player's badge folder, then in our own cache, and only then downloaded. File names
 * match RetroArch's, so the badge folder can be pointed at its cache. Downloads run one at a time since a new set can
 * queue over a hundred, and a broken image is never saved. Names come from the server and end up in file names.
 * After Redownload, every image is downloaded again and replaces the saved copy.
 *
 * Textures upload on the render thread.
 */

#ifdef USE_RETROACHIEVEMENTS

#include "Badges.h"

#include <algorithm>
#include <cctype>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <libultraship/libultraship.h>
#include <fast/Fast3dGui.h>
#include <ship/window/gui/resource/GuiTexture.h>
#include <stb_image.h>

#include "HTTP.h"
#include "RetroAchievements.h"

#include "soh/cvar_prefixes.h"

namespace RetroAchievements::Badges {

namespace {

typedef struct Download {
    std::filesystem::path cachePath;
    std::string key;
    std::string url;
} Download;

typedef struct Decoded {
    std::string key;
    uint8_t* pixels;
    int width;
    int height;
} Decoded;

std::mutex sMutex;
std::filesystem::path sFolderSetting;
std::unordered_set<std::string> sRequested;
std::deque<Download> sQueue;
bool sDownloading = false;
int sBatchDone = 0;
int sBatchTotal = 0;
size_t sQueued = 0;
bool sForce = false;
std::vector<Decoded> sDecoded;
std::unordered_map<std::string, std::string> sTextures;

bool Decode(const std::string& key, const std::string& png) {
    int width = 0;
    int height = 0;
    int channels = 0;
    if (!stbi_info_from_memory((const stbi_uc*)png.data(), (int)png.size(), &width, &height, &channels) ||
        width > 512 || height > 512) {
        return false;
    }
    uint8_t* pixels = stbi_load_from_memory((const stbi_uc*)png.data(), (int)png.size(), &width, &height, &channels, 4);
    if (pixels == nullptr) {
        return false;
    }
    std::lock_guard lock(sMutex);
    sDecoded.push_back({ key, pixels, width, height });
    return true;
}

void StartNext() {
    Download next;
    {
        std::lock_guard lock(sMutex);
        if (sDownloading || sQueue.empty()) {
            return;
        }
        next = std::move(sQueue.front());
        sQueue.pop_front();
        sDownloading = true;
    }
    HTTP::Request(next.url, "", "", [cachePath = next.cachePath, key = next.key](int status, std::string body) {
        const bool downloaded = status == 200 && Decode(key, body);
        if (downloaded) {
            std::error_code error;
            std::filesystem::create_directories(cachePath.parent_path(), error);
            std::ofstream(cachePath, std::ios::binary).write(body.data(), (std::streamsize)body.size());
        }
        {
            std::lock_guard lock(sMutex);
            if (!downloaded) {
                sRequested.erase(key);
            }
            sDownloading = false;
            sBatchDone++;
        }
        StartNext();
    });
}

void Load(const std::string& key, const std::vector<std::filesystem::path>& paths, const char* url) {
    const bool hasUrl = url != nullptr && url[0] != '\0';
    bool again;
    {
        std::lock_guard lock(sMutex);
        if (!sRequested.insert(key).second) {
            return;
        }
        again = sForce && hasUrl;
    }
    for (const std::filesystem::path& path : paths) {
        if (again) {
            break;
        }
        std::ifstream file(path, std::ios::binary);
        if (file.is_open() && Decode(key, std::string(std::istreambuf_iterator<char>(file), {}))) {
            return;
        }
    }
    if (!hasUrl) {
        return;
    }
    {
        std::lock_guard lock(sMutex);
        sQueue.push_back({ paths.front(), key, url });
        sQueued++;
        if (sBatchDone == sBatchTotal) {
            sBatchDone = sBatchTotal = 0;
        }
        sBatchTotal++;
    }
    StartNext();
}

std::string AvatarFolder() {
    return Ship::Context::GetPathRelativeToAppDirectory("retroachievements/avatars");
}

bool SafeName(const std::string& name) {
    return !name.empty() && std::all_of(name.begin(), name.end(),
                                        [](unsigned char c) { return std::isalnum(c) || c == '_' || c == '-'; });
}

} // namespace

std::string DefaultFolder() {
    return Ship::Context::GetPathRelativeToAppDirectory("retroachievements/badges");
}

void CopySettings() {
    std::filesystem::path folder = (const char8_t*)CVarGetString(CVAR_RA("BadgeFolder"), "");
    std::lock_guard lock(sMutex);
    sFolderSetting = std::move(folder);
}

void UploadPending() {
    std::vector<Decoded> decoded;
    {
        std::lock_guard lock(sMutex);
        decoded.swap(sDecoded);
    }
    if (decoded.empty()) {
        return;
    }
    auto gui = std::static_pointer_cast<Fast::Fast3dGui>(Ship::Context::GetRawInstance()->GetWindow()->GetGui());
    for (const Decoded& badge : decoded) {
        const std::string name = "ra:" + badge.key;
        auto initData = std::make_shared<Ship::ResourceInitData>();
        initData->Path = name;
        auto texture = std::make_shared<Ship::GuiTexture>(initData);
        texture->Data = badge.pixels;
        texture->DataSize = (size_t)badge.width * badge.height * 4;
        texture->Metadata.Width = badge.width;
        texture->Metadata.Height = badge.height;
        gui->LoadTextureFromResource(name, texture);
        std::lock_guard lock(sMutex);
        sTextures[badge.key] = name;
    }
}

std::string GameKey(const char* badgeName) {
    return std::string("i") + badgeName;
}

void Request(uint32_t gameId, const std::string& key, const char* url) {
    if (!SafeName(key)) {
        return;
    }
    const std::string file = key + ".png";
    std::filesystem::path folder;
    {
        std::lock_guard lock(sMutex);
        folder = sFolderSetting;
    }
    std::vector<std::filesystem::path> paths;
    if (!folder.empty()) {
        paths.push_back(folder / file);
    }
    paths.push_back(std::filesystem::path(DefaultFolder()) / std::to_string(gameId) / file);
    Load(key, paths, url);
}

void RequestAchievement(uint32_t gameId, const char* badgeName, const char* url, const char* lockedUrl) {
    Request(gameId, badgeName, url);
    Request(gameId, std::string(badgeName) + "_lock", lockedUrl);
}

void RequestAvatar(const std::string& username, const char* url, time_t updated) {
    if (!SafeName(username)) {
        return;
    }
    const std::filesystem::path path =
        std::filesystem::path(AvatarFolder()) / (username + "-" + std::to_string((long long)updated) + ".png");
    Load("avatar_" + username, { path }, url);
}

void ForgetAvatars() {
    {
        std::lock_guard lock(sMutex);
        const size_t queued = std::erase_if(sQueue, [](const Download& download) {
            if (!download.key.starts_with("avatar_")) {
                return false;
            }
            sRequested.erase(download.key);
            return true;
        });
        sBatchTotal -= (int)queued;
    }
    std::error_code error;
    std::filesystem::remove_all(AvatarFolder(), error);
}

const char* Texture(const std::string& key) {
    std::lock_guard lock(sMutex);
    auto it = sTextures.find(key);
    return it != sTextures.end() ? it->second.c_str() : nullptr;
}

const char* AvatarTexture(const std::string& username) {
    return Texture("avatar_" + username);
}

DownloadProgress Downloads() {
    std::lock_guard lock(sMutex);
    if (sBatchDone == sBatchTotal) {
        return {};
    }
    return { sBatchDone, sBatchTotal };
}

size_t QueuedCount() {
    std::lock_guard lock(sMutex);
    return sQueued;
}

void Redownload() {
    std::lock_guard lock(sMutex);
    sForce = true;
    std::erase_if(sRequested, [](const std::string& key) { return !key.starts_with("avatar_"); });
}

} // namespace RetroAchievements::Badges

#endif
