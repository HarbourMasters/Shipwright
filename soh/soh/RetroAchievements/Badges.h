#pragma once

#ifdef USE_RETROACHIEVEMENTS

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <string>

namespace RetroAchievements::Badges {

typedef struct DownloadProgress {
    int done = 0;
    int total = 0;
} DownloadProgress;

std::string DefaultFolder();
void CopySettings();
void UploadPending();
std::string GameKey(const char* badgeName);
void Request(uint32_t gameId, const std::string& key, const char* url);
void RequestAchievement(uint32_t gameId, const char* badgeName, const char* url, const char* lockedUrl);
void RequestAvatar(const std::string& username, const char* url, time_t updated);
void ForgetAvatars();
const char* Texture(const std::string& key);
const char* AvatarTexture(const std::string& username);
DownloadProgress Downloads();
size_t QueuedCount();
void Redownload();

} // namespace RetroAchievements::Badges

#endif
