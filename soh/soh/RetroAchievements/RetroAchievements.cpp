/*
 * This is the RetroAchievements client. It handles logging in, loads the game's set and runs it each frame.
 *
 * Functions are grouped by the thread that calls them. rc_client's callbacks mostly come in on HTTP threads, the game
 * thread does the per-frame work, and the menu runs on the render thread.
 *
 * Don't call into rc_client while holding sMutex. It guards everything the threads share, and rc_client's callbacks
 * take it too. sFrameMutex is held for the whole game frame and around a logout or unload, since rc_client doesn't
 * lock the set or the user while it reads them. The menu's thread takes it too before it reads either.
 *
 * Achievements only run while a RetroAchievements file is in play and its owner is logged in, and rc_client
 * idles otherwise. A session starts with a reset, so progress already in memory doesn't unlock anything.
 */

#ifdef USE_RETROACHIEVEMENTS

#include "RetroAchievements.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <sstream>
#include <utility>
#include <vector>
#ifdef __linux__
#include <fcntl.h>
#include <unistd.h>
#endif
#ifdef _WIN32
#include <windows.h>
#include <dpapi.h>
#endif
#ifdef __APPLE__
#include <Security/Security.h>
#endif

#include <libultraship/libultraship.h>
#include <ship/utils/StringHelper.h>
#include <spdlog/fmt/fmt.h>
#include <spdlog/spdlog.h>

#include "Badges.h"
#include "HTTP.h"
#include "RdramImage.h"
#include "Sounds.h"

#include "soh/cvar_prefixes.h"

namespace RetroAchievements {

namespace {

constexpr uint32_t kClientWarningId = 101000001;
constexpr auto kRetryDelay = std::chrono::minutes(1);
constexpr int kRetries = 5;
constexpr const char* kRetryNote = " Retrying...";
constexpr char kAccountsMagic[4] = { 'R', 'A', 'L', 'G' };

typedef enum class SetState { NotRequested, Unavailable, Loading, Loaded, Failed } SetState;

typedef struct Account {
    std::string username;
    std::string token;
} Account;

typedef struct Retry {
    std::optional<std::chrono::steady_clock::time_point> at;
    int left = 0;
    bool started = false;

    void Start() {
        started = true;
        left = kRetries;
        Next();
    }
    void Next() {
        if (left > 0) {
            at = std::chrono::steady_clock::now() + kRetryDelay;
        }
    }
    bool Due() {
        if (!at || std::chrono::steady_clock::now() < *at) {
            return false;
        }
        at.reset();
        left--;
        return true;
    }
    void Stop() {
        *this = {};
    }
} Retry;

rc_client_t* sClient = nullptr;
bool sDeviceAccount = false;
char sTokenLogin;
std::mutex sFrameMutex;

std::mutex sMutex;
LoginState sLoginState = LoginState::LoggedOut;
std::string sLoginError;
SetState sSetState = SetState::NotRequested;
std::string sSetError;
Retry sSetRetry;
std::string sFileBlocker;
std::string sLockChanges;
std::vector<Account> sAccounts;
std::string sActiveAccount;
std::string sPendingAccount;
std::string sReturnAccount;
bool sReturning = false;
Retry sLoginRetry;
std::string sTokenRejection;

std::mutex sAccountsFileMutex;

std::atomic<bool> sSessionActive = false;
std::atomic<bool> sUnlocksPending = false;
std::atomic<int32_t> sSessionFile = -1;
std::atomic<bool> sFileSelected = false;
std::atomic<bool> sTestMode = false;

std::mutex sRichPresenceMutex;
std::string sRichPresence;

std::mutex sIndicatorMutex;
std::map<uint32_t, std::string> sChallengeBadges;
ProgressIndicator sProgress;

bool sModeWasActive = false;
int sBackstopFrames = 0;
bool sReportPending = false;
std::string sLockNotice;
bool sLockShown = false;

// ---------------------------------------------------------------- Any thread

bool Retryable(int result) {
    return result == RC_NO_RESPONSE || result == RC_INVALID_JSON;
}

#ifdef __APPLE__
CFMutableDictionaryRef KeychainQuery() {
    std::string service = Port::Product();
    service = service.substr(0, service.find('/')) + " RetroAchievements";
    CFStringRef serviceRef = CFStringCreateWithCString(nullptr, service.c_str(), kCFStringEncodingUTF8);
    CFMutableDictionaryRef query =
        CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(query, kSecAttrService, serviceRef);
    CFDictionarySetValue(query, kSecAttrAccount, CFSTR("logins"));
    CFRelease(serviceRef);
    return query;
}
#else
std::filesystem::path AccountsPath() {
    return Ship::Context::GetPathRelativeToAppDirectory("retroachievements/login.bin");
}
#endif

std::string ReadAccountsData() {
#ifdef __APPLE__
    CFMutableDictionaryRef query = KeychainQuery();
    CFDictionarySetValue(query, kSecReturnData, kCFBooleanTrue);
    CFTypeRef data = nullptr;
    std::string bytes;
    if (SecItemCopyMatching(query, &data) == errSecSuccess) {
        bytes.assign((const char*)CFDataGetBytePtr((CFDataRef)data), CFDataGetLength((CFDataRef)data));
        CFRelease(data);
    }
    CFRelease(query);
    return bytes;
#else
    std::ifstream in(AccountsPath(), std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
#endif
}

void WriteAccountsData(const std::string& bytes) {
#ifdef __APPLE__
    CFMutableDictionaryRef query = KeychainQuery();
    SecItemDelete(query);
    if (!bytes.empty()) {
        CFDataRef data = CFDataCreate(nullptr, (const UInt8*)bytes.data(), bytes.size());
        CFDictionarySetValue(query, kSecValueData, data);
        if (const OSStatus status = SecItemAdd(query, nullptr); status != errSecSuccess) {
            SPDLOG_WARN("[RetroAchievements] Couldn't save the login to the Keychain (error {})", status);
        }
        CFRelease(data);
    }
    CFRelease(query);
#else
    const std::filesystem::path path = AccountsPath();
    std::error_code error;
    if (bytes.empty()) {
        std::filesystem::remove(path, error);
        return;
    }
    std::filesystem::create_directories(path.parent_path(), error);
#ifdef __linux__
    close(open(path.c_str(), O_WRONLY | O_CREAT, 0600));
    std::filesystem::permissions(path, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
                                 std::filesystem::perm_options::replace, error);
#endif
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), bytes.size());
#endif
}

bool ReadString(std::istream& in, std::string& value) {
    uint8_t length[2] = {};
    in.read((char*)length, sizeof(length));
    value.resize(length[0] | length[1] << 8);
    in.read(value.data(), value.size());
    return (bool)in;
}

void WriteString(std::ostream& out, const std::string& value) {
    out.put((char)(value.size() & 0xFF));
    out.put((char)(value.size() >> 8));
    out.write(value.data(), value.size());
}

std::string ProtectToken(const std::string& token) {
#ifdef _WIN32
    DATA_BLOB in = { (DWORD)token.size(), (BYTE*)token.data() };
    DATA_BLOB out = {};
    if (!CryptProtectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
        return "";
    }
    std::string blob((const char*)out.pbData, out.cbData);
    LocalFree(out.pbData);
    return blob;
#else
    return token;
#endif
}

std::string UnprotectToken(const std::string& blob) {
#ifdef _WIN32
    DATA_BLOB in = { (DWORD)blob.size(), (BYTE*)blob.data() };
    DATA_BLOB out = {};
    if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
        return "";
    }
    std::string token((const char*)out.pbData, out.cbData);
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    return token;
#else
    return blob;
#endif
}

std::string LoadAccounts() {
    std::lock_guard fileLock(sAccountsFileMutex);
    std::istringstream in(ReadAccountsData());
    char magic[sizeof(kAccountsMagic)] = {};
    std::string active;
    char count = 0;
    in.read(magic, sizeof(magic));
    if (!in || std::memcmp(magic, kAccountsMagic, sizeof(magic)) != 0 || !ReadString(in, active) || !in.get(count)) {
        return "";
    }
    std::vector<Account> accounts((uint8_t)count);
    for (Account& account : accounts) {
        std::string token;
        if (!ReadString(in, account.username) || !ReadString(in, token)) {
            return "";
        }
        account.token = UnprotectToken(token);
    }
    std::erase_if(accounts, [](const Account& account) { return account.token.empty(); });
    std::lock_guard lock(sMutex);
    sAccounts = std::move(accounts);
    sActiveAccount = active;
    return active;
}

void SaveAccounts() {
    if (sDeviceAccount) {
        return;
    }
    std::lock_guard fileLock(sAccountsFileMutex);
    std::vector<Account> accounts;
    std::string active;
    {
        std::lock_guard lock(sMutex);
        accounts = sAccounts;
        active = sActiveAccount;
    }
    if (accounts.empty()) {
        WriteAccountsData("");
        return;
    }
    std::ostringstream out;
    out.write(kAccountsMagic, sizeof(kAccountsMagic));
    WriteString(out, active);
    out.put((char)accounts.size());
    for (const Account& account : accounts) {
        WriteString(out, account.username);
        WriteString(out, ProtectToken(account.token));
    }
    WriteAccountsData(out.str());
}

std::vector<Account>::iterator FindAccount(const std::string& username) {
    return std::find_if(sAccounts.begin(), sAccounts.end(),
                        [&](const Account& account) { return StringHelper::IEquals(account.username, username); });
}

bool EraseAccount(const std::string& username) {
    if (StringHelper::IEquals(sActiveAccount, username)) {
        sActiveAccount.clear();
    }
    const auto account = FindAccount(username);
    if (account == sAccounts.end()) {
        return false;
    }
    sAccounts.erase(account);
    return true;
}

void ClearLogin() {
    std::lock_guard frameLock(sFrameMutex);
    rc_client_logout(sClient);
    std::lock_guard lock(sMutex);
    sLoginState = LoginState::LoggedOut;
    sSetState = SetState::NotRequested;
    sSetRetry.Stop();
    sLoginRetry.Stop();
    sLoginError.clear();
}

void LeaveForLogin(const std::string& username) {
    const std::string previous = GetUsername();
    ClearLogin();
    std::lock_guard lock(sMutex);
    sLoginState = LoginState::LoggingIn;
    sPendingAccount = username;
    sReturnAccount = StringHelper::IEquals(previous, username) ? "" : previous;
    sReturning = false;
}

void LoginCallback(int result, const char* errorMessage, rc_client_t* client, void*);

bool BeginTokenLogin(const std::string& username) {
    std::string token;
    {
        std::lock_guard lock(sMutex);
        auto account = FindAccount(username);
        if (account == sAccounts.end()) {
            return false;
        }
        token = account->token;
    }
    rc_client_begin_login_with_token(sClient, username.c_str(), token.c_str(), LoginCallback, &sTokenLogin);
    return true;
}

std::string GameBadgeKey() {
    return Badges::GameKey(rc_client_get_game_info(sClient)->badge_name);
}

const char* GameBadge() {
    return rc_client_is_game_loaded(sClient) ? Badges::Texture(GameBadgeKey()) : nullptr;
}

void ShowUnlockToast(const char* badge, const std::string& title, uint32_t points) {
    const bool played = Sounds::Play();
    Port::Toast(badge, sTestMode ? "Achievement Triggered" : "Achievement Unlocked", title, fmt::format("({})", points),
                8.0f, played);
}

// No sound here. The last unlock's toast already played it.
void ShowMasteryToast(const char* title) {
    Port::Toast(GameBadge(), "Completed", title, "", 10.0f, Sounds::IsLoaded());
}

void ShowStatusToast(const char* badge, const std::string& status) {
    Port::Toast(badge, "RetroAchievements", status, "", 0.0f, false);
}

// rcheevos and the server don't always end their messages with a period
std::string Sentence(std::string text) {
    if (!text.empty() && text.back() != '.' && text.back() != '!' && text.back() != '?') {
        text += '.';
    }
    return text;
}

std::vector<const rc_client_achievement_t*> CoreAchievements() {
    std::vector<const rc_client_achievement_t*> achievements;
    rc_client_achievement_list_t* list = rc_client_create_achievement_list(
        sClient, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE, RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    for (uint32_t i = 0; i < list->num_buckets; i++) {
        for (uint32_t j = 0; j < list->buckets[i].num_achievements; j++) {
            if (!IsClientWarning(list->buckets[i].achievements[j]->id)) {
                achievements.push_back(list->buckets[i].achievements[j]);
            }
        }
    }
    rc_client_destroy_achievement_list(list);
    return achievements;
}

// ------------------------------------------------------- rc_client callbacks

uint32_t ReadMemory(uint32_t address, uint8_t* buffer, uint32_t numBytes, rc_client_t*) {
    return RdramImage::Read(address, buffer, numBytes);
}

void ServerCall(const rc_api_request_t* request, rc_client_server_callback_t callback, void* callbackData,
                rc_client_t*) {
    HTTP::Send(*request, [callback, callbackData](const rc_api_server_response_t& response) {
        callback(&response, callbackData);
    });
}

void Log(const char* message, const rc_client_t*) {
    SPDLOG_ERROR("[RetroAchievements] {}", message);
}

void HandleEvent(const rc_client_event_t* event, rc_client_t* client) {
    switch (event->type) {
        case RC_CLIENT_EVENT_ACHIEVEMENT_TRIGGERED: {
            const rc_client_achievement_t* achievement = event->achievement;
            if (IsClientWarning(achievement->id)) {
                break;
            }
            SPDLOG_INFO("[RetroAchievements] Unlocked {}: {}{}", achievement->id, achievement->title,
                        sTestMode ? " (test mode)" : "");
            ShowUnlockToast(Badges::Texture(achievement->badge_name), achievement->title, achievement->points);
            // beaten_time is already set when this fires. It only matches unlock_time for the unlock that beat the
            // game.
            rc_client_user_game_summary_t summary;
            rc_client_get_user_game_summary(client, &summary);
            if ((achievement->type == RC_CLIENT_ACHIEVEMENT_TYPE_PROGRESSION ||
                 achievement->type == RC_CLIENT_ACHIEVEMENT_TYPE_WIN) &&
                summary.beaten_time == achievement->unlock_time) {
                Port::Toast(GameBadge(), "Beaten", rc_client_get_game_info(client)->title, "", 10.0f,
                            Sounds::IsLoaded());
            }
        } break;
        case RC_CLIENT_EVENT_ACHIEVEMENT_CHALLENGE_INDICATOR_SHOW: {
            std::lock_guard lock(sIndicatorMutex);
            sChallengeBadges[event->achievement->id] = event->achievement->badge_name;
        } break;
        case RC_CLIENT_EVENT_ACHIEVEMENT_CHALLENGE_INDICATOR_HIDE: {
            std::lock_guard lock(sIndicatorMutex);
            sChallengeBadges.erase(event->achievement->id);
        } break;
        case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_SHOW:
        case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_UPDATE: {
            std::lock_guard lock(sIndicatorMutex);
            sProgress = { event->achievement->badge_name, event->achievement->measured_progress };
        } break;
        case RC_CLIENT_EVENT_ACHIEVEMENT_PROGRESS_INDICATOR_HIDE: {
            std::lock_guard lock(sIndicatorMutex);
            sProgress = {};
        } break;
        case RC_CLIENT_EVENT_GAME_COMPLETED: {
            ShowMasteryToast(rc_client_get_game_info(client)->title);
        } break;
        case RC_CLIENT_EVENT_SERVER_ERROR: {
            // The server rejected our token. We're on an HTTP thread, so the game thread does the logout.
            if (event->server_error->result == RC_INVALID_CREDENTIALS ||
                event->server_error->result == RC_EXPIRED_TOKEN) {
                std::lock_guard lock(sMutex);
                sTokenRejection = Sentence(event->server_error->error_message);
            }
            Port::Notify("RetroAchievements:", event->server_error->error_message);
        } break;
        case RC_CLIENT_EVENT_DISCONNECTED: {
            sUnlocksPending = true;
            SPDLOG_WARN("[RetroAchievements] Went offline. Unlocks will be sent when the connection is back");
            Port::Notify("RetroAchievements:",
                         "You went offline. Keep the game open and your unlocks will be sent when you're back.");
        } break;
        case RC_CLIENT_EVENT_RECONNECTED: {
            sUnlocksPending = false;
            SPDLOG_INFO("[RetroAchievements] Back online");
            Port::Notify("RetroAchievements:", "Back online");
        } break;
        default: {
            break;
        }
    }
}

void LoginCallback(int result, const char* errorMessage, rc_client_t* client, void* userdata) {
    if (result == RC_ABORTED) {
        return;
    }
    if (result != RC_OK) {
        const std::string reason = Sentence(errorMessage ? errorMessage : rc_error_str(result));
        std::string returnTo;
        {
            std::lock_guard lock(sMutex);
            if (sLoginRetry.started && Retryable(result)) {
                sLoginRetry.Next();
                sLoginState = LoginState::LoggedOut;
                return;
            }
            sLoginRetry.Stop();
            if (sReturning) {
                sLoginError += " Couldn't log back in as " + sPendingAccount + ": " + reason;
            } else {
                sLoginError = "Couldn't log in as " + sPendingAccount + ": " + reason;
            }
            if (userdata == &sTokenLogin && (result == RC_INVALID_CREDENTIALS || result == RC_EXPIRED_TOKEN) &&
                EraseAccount(sPendingAccount) && !sDeviceAccount) {
                sLoginError += " Its saved login was forgotten.";
            }
            returnTo = std::exchange(sReturnAccount, {});
            sReturning = !returnTo.empty();
            sLoginState = sReturning ? LoginState::LoggingIn : LoginState::LoggedOut;
            if (!sReturning && Retryable(result) && StringHelper::IEquals(sPendingAccount, sActiveAccount) &&
                FindAccount(sActiveAccount) != sAccounts.end()) {
                sLoginRetry.Start();
            }
            sPendingAccount = returnTo;
        }
        SaveAccounts();
        if (!returnTo.empty() && !BeginTokenLogin(returnTo)) {
            std::lock_guard lock(sMutex);
            sReturning = false;
            sLoginState = LoginState::LoggedOut;
        }
        return;
    }

    rc_client_user_t user;
    {
        std::lock_guard frameLock(sFrameMutex);
        const rc_client_user_t* info = rc_client_get_user_info(client);
        if (info == nullptr) {
            return;
        }
        user = *info;
        std::lock_guard lock(sMutex);
        if (auto account = FindAccount(user.username); account != sAccounts.end()) {
            *account = { user.username, user.token };
        } else {
            sAccounts.push_back({ user.username, user.token });
        }
        sActiveAccount = user.username;
        sLoginState = LoginState::LoggedIn;
        sLoginRetry.Stop();
        if (!sReturning) {
            sLoginError.clear();
        }
        sReturning = false;
        sReturnAccount.clear();
    }
    SaveAccounts();
    SPDLOG_INFO("[RetroAchievements] Logged in as {}", user.username);
    Badges::RequestAvatar(user.username, user.avatar_url, user.avatar_last_updated);
    Port::Notify("RetroAchievements:", std::string("Logged in as ") + user.display_name);
}

void LoadGameCallback(int result, const char* errorMessage, rc_client_t* client, void*) {
    if (result == RC_ABORTED) {
        return;
    }
    if (result != RC_OK) {
        const std::string error = Sentence(errorMessage ? errorMessage : rc_error_str(result));
        std::lock_guard lock(sMutex);
        sSetState = SetState::Failed;
        if (!Retryable(result)) {
            sSetRetry.Stop();
        } else if (sSetRetry.started) {
            sSetRetry.Next();
        } else {
            sSetRetry.Start();
        }
        sSetError = sSetRetry.at ? error + kRetryNote : error;
        return;
    }
    {
        std::lock_guard lock(sMutex);
        sSetState = SetState::Loaded;
        sSetError.clear();
        sSetRetry.Stop();
    }
    const rc_client_game_t* game = rc_client_get_game_info(client);
    const std::vector<const rc_client_achievement_t*> achievements = CoreAchievements();
    auto copy = [](const char* text) { return std::string(text ? text : ""); };
    std::vector<std::array<std::string, 3>> badges; // name, URL, locked URL
    std::vector<std::string> unsupported;
    for (const rc_client_achievement_t* achievement : achievements) {
        badges.push_back(
            { achievement->badge_name, copy(achievement->badge_url), copy(achievement->badge_locked_url) });
        if (achievement->state == RC_CLIENT_ACHIEVEMENT_STATE_DISABLED) {
            unsupported.push_back(std::to_string(achievement->id));
        }
    }
    HTTP::Detach([gameId = game->id, key = GameBadgeKey(), url = copy(game->badge_url), badges = std::move(badges)] {
        Badges::Request(gameId, key, url.c_str());
        for (const auto& [name, badgeUrl, lockedUrl] : badges) {
            Badges::RequestAchievement(gameId, name.c_str(), badgeUrl.c_str(), lockedUrl.c_str());
        }
    });
    SPDLOG_INFO("[RetroAchievements] Loaded set {} \"{}\": {} achievements{}", game->id, game->title,
                achievements.size(),
                unsupported.empty() ? "" : ", unsupported: " + StringHelper::Implode(unsupported, ", "));
}

// --------------------------------------------------------------- Game thread

void RetryLogin() {
    std::string username;
    {
        std::lock_guard lock(sMutex);
        if (!sLoginRetry.Due()) {
            return;
        }
        sLoginState = LoginState::LoggingIn;
        sPendingAccount = username = sActiveAccount;
    }
    BeginTokenLogin(username);
}

void ForgetRejectedToken() {
    std::string reason;
    std::string username;
    {
        std::lock_guard lock(sMutex);
        if (sTokenRejection.empty()) {
            return;
        }
        reason = std::exchange(sTokenRejection, {});
        username = sActiveAccount;
    }
    ClearLogin();
    {
        std::lock_guard lock(sMutex);
        sLoginError = "Logged out of " + username + ": " + reason;
        if (EraseAccount(username) && !sDeviceAccount) {
            sLoginError += " Its saved login was forgotten.";
        }
    }
    SaveAccounts();
    SPDLOG_WARN("[RetroAchievements] Logged out of {}: {}", username, reason);
}

void RequestSet() {
    {
        std::lock_guard lock(sMutex);
        if (sLoginState != LoginState::LoggedIn ||
            (sSetState != SetState::NotRequested && !(sSetState == SetState::Failed && sSetRetry.Due()))) {
            return;
        }
    }
    std::string unavailable;
    const std::string hash = Port::GameHash(unavailable);
    {
        std::lock_guard lock(sMutex);
        sSetState = hash.empty() ? SetState::Unavailable : SetState::Loading;
        sSetError = unavailable;
    }
    if (!hash.empty()) {
        rc_client_begin_load_game(sClient, hash.c_str(), LoadGameCallback, nullptr);
    }
}

void UpdateMode() {
    const bool active = sFileSelected || sSessionFile >= 0;
    if (active && !sModeWasActive) {
        std::vector<std::string> changed = Port::LockSettings();
        {
            std::lock_guard lock(sMutex);
            sLockChanges = StringHelper::Implode(changed, ", ");
        }
        sLockNotice = changed.empty()
                          ? ""
                          : fmt::format("Turned off {} setting{}", changed.size(), changed.size() == 1 ? "" : "s");
        sBackstopFrames = 0;
    } else if (active && (sBackstopFrames += Port::FramesPerTick()) >= 60) {
        sBackstopFrames = 0;
        std::vector<std::string> changed = Port::LockSettings();
        const int32_t file = sSessionFile;
        if (!changed.empty() && file >= 0) {
            Port::RevokeFile(file);
            SPDLOG_WARN("[RetroAchievements] Revoked file {} because {} changed while it was in play", file,
                        StringHelper::Implode(changed, ", "));
            const char* badge = nullptr;
            {
                std::lock_guard frameLock(sFrameMutex);
                badge = GameBadge();
            }
            ShowStatusToast(badge, "A locked setting was changed, so this file no longer plays for achievements.");
        }
    } else if (!active && sModeWasActive) {
        const size_t restored = Port::UnlockSettings();
        {
            std::lock_guard lock(sMutex);
            sLockChanges.clear();
        }
        if (sLockShown && restored > 0) {
            Port::Notify("RetroAchievements Mode:",
                         fmt::format("Restored {} setting{}", restored, restored == 1 ? "" : "s"));
        }
        sLockNotice.clear();
        sLockShown = false;
    }
    if (active && !sLockNotice.empty() && sSessionFile >= 0) {
        Port::Notify("RetroAchievements Mode:", std::exchange(sLockNotice, {}));
        sLockShown = true;
    }
    sModeWasActive = active;
}

void ReportFile(bool active) {
    if (!sReportPending) {
        return;
    }
    if (active) {
        sReportPending = false;
        return;
    }
    {
        std::lock_guard lock(sMutex);
        if (sLoginState == LoginState::LoggingIn ||
            (sLoginState == LoginState::LoggedIn &&
             (sSetState == SetState::NotRequested || sSetState == SetState::Loading))) {
            return;
        }
    }
    sReportPending = false;
    const std::string status = GetSessionStatus();
    SPDLOG_INFO("[RetroAchievements] File {} isn't playing for achievements: {}", sSessionFile.load(), status);
    ShowStatusToast(GameBadge(), status);
}

std::string FileBlocker(int32_t file) {
    if (file < 0) {
        return "";
    }
    if (Port::IsFileRevoked(file)) {
        return "This file no longer plays for achievements. It was edited outside the game, or a locked setting "
               "was changed while it was in play.";
    }
    if (const std::string owner = Port::FileOwner(file); !StringHelper::IEquals(owner, GetUsername())) {
        return "This file belongs to " + owner + ". It only plays for achievements while " + owner + " is logged in.";
    }
    return "";
}

std::string BuildUserAgent() {
#if defined(_WIN32)
    const char* system = "Windows";
#elif defined(__APPLE__)
    const char* system = "macOS";
#else
    const char* system = "Linux";
#endif
    char clause[64] = {};
    rc_client_get_user_agent_clause(sClient, clause, sizeof(clause));
    return fmt::format("{} ({}) {}", Port::Product(), system, clause);
}

} // namespace

void Init() {
    sClient = rc_client_create(ReadMemory, ServerCall);
    rc_client_enable_logging(sClient, RC_CLIENT_LOG_LEVEL_ERROR, Log);
    rc_client_set_event_handler(sClient, HandleEvent);
    rc_client_set_hardcore_enabled(sClient, 0);
    rc_client_set_allow_background_memory_reads(sClient, 0);
    HTTP::Init(BuildUserAgent());
    const char* user = std::getenv("SHIP_RA_USER");
    const char* token = std::getenv("SHIP_RA_TOKEN");
    if (user != nullptr && user[0] != '\0' && token != nullptr && token[0] != '\0') {
        sDeviceAccount = true;
        {
            std::lock_guard lock(sMutex);
            sAccounts = { { user, token } };
            sActiveAccount = user;
        }
        SwitchAccount(user);
    } else if (const std::string active = LoadAccounts(); !active.empty()) {
        SwitchAccount(active);
    }
}

void OnGameFrame() {
    UpdateMode();
    ForgetRejectedToken();
    std::lock_guard frameLock(sFrameMutex);
    Port::UpdateMemory();
    RetryLogin();
    RequestSet();
    const std::string fileBlocker = FileBlocker(sSessionFile);
    {
        std::lock_guard lock(sMutex);
        sFileBlocker = fileBlocker;
    }
    const bool active =
        rc_client_is_game_loaded(sClient) && sSessionFile >= 0 && fileBlocker.empty() && Port::ModeBlocker().empty();
    if (active && !sSessionActive) {
        rc_client_reset(sClient);
        SPDLOG_INFO("[RetroAchievements] File {} is playing for achievements as {}{}", sSessionFile.load(),
                    GetUsername(), sTestMode ? ", in test mode" : "");
        rc_client_user_game_summary_t summary;
        rc_client_get_user_game_summary(sClient, &summary);
        ShowStatusToast(GameBadge(), fmt::format("{} of {} achievements unlocked", summary.num_unlocked_achievements,
                                                 summary.num_core_achievements));
    }
    sSessionActive = active;
    ReportFile(active);

    if (!active) {
        rc_client_idle(sClient);
        return;
    }
    const int frames = Port::FramesPerTick();
    for (int i = 0; i < frames; i++) {
        rc_client_do_frame(sClient);
    }

    char richPresence[256] = {};
    rc_client_get_rich_presence_message(sClient, richPresence, sizeof(richPresence));
    std::lock_guard lock(sRichPresenceMutex);
    sRichPresence = richPresence;
}

void OnFileSelected(int32_t file) {
    sFileSelected = file >= 0 && !Port::FileOwner(file).empty();
    sSessionFile = -1;
    sReportPending = false;
    UpdateMode();
}

void OnFileStarted(int32_t file) {
    const bool retroAchievementsFile = !Port::FileOwner(file).empty();
    sSessionFile = retroAchievementsFile ? file : -1;
    sFileSelected = false;
    sReportPending = retroAchievementsFile;
    if (!retroAchievementsFile) {
        UpdateMode();
        return;
    }
    {
        std::lock_guard lock(sMutex);
        if (sSetState == SetState::Failed && !sSetRetry.at) {
            sSetState = SetState::NotRequested;
            sSetRetry.Stop();
        }
    }
    OnGameFrame();
}

// ------------------------------------------------------------- Render thread

void OnRenderFrame() {
    Badges::CopySettings();
    Sounds::CopySettings();
    Badges::UploadPending();
}

std::unique_lock<std::mutex> LockClient() {
    return std::unique_lock(sFrameMutex);
}

rc_client_t* GetClient() {
    return sClient;
}

LoginState GetLoginState() {
    std::lock_guard lock(sMutex);
    return sLoginState;
}

std::string GetLoginError() {
    std::lock_guard lock(sMutex);
    return sLoginError.empty() || !sLoginRetry.at ? sLoginError : sLoginError + kRetryNote;
}

void DismissLoginError() {
    std::lock_guard lock(sMutex);
    sLoginError.clear();
}

std::string GetUsername() {
    std::lock_guard lock(sMutex);
    return sLoginState == LoginState::LoggedIn ? sActiveAccount : "";
}

User GetUser() {
    std::lock_guard frameLock(sFrameMutex);
    const rc_client_user_t* user = rc_client_get_user_info(sClient);
    if (user == nullptr) {
        return {};
    }
    return { user->username, user->display_name, user->score_softcore, user->score, user->num_unread_messages };
}

std::pair<std::string, std::string> GetUserAndToken() {
    std::lock_guard lock(sMutex);
    const auto account = FindAccount(sActiveAccount);
    if (sLoginState != LoginState::LoggedIn || account == sAccounts.end()) {
        return {};
    }
    return { account->username, account->token };
}

bool IsDeviceAccount() {
    return sDeviceAccount;
}

std::vector<std::string> GetAccounts() {
    std::lock_guard lock(sMutex);
    std::vector<std::string> names;
    for (const Account& account : sAccounts) {
        names.push_back(account.username);
    }
    return names;
}

void Login(const std::string& username, const std::string& password) {
    LeaveForLogin(username);
    rc_client_begin_login_with_password(sClient, username.c_str(), password.c_str(), LoginCallback, nullptr);
}

void SwitchAccount(const std::string& username) {
    {
        std::lock_guard lock(sMutex);
        if (FindAccount(username) == sAccounts.end()) {
            return;
        }
    }
    LeaveForLogin(username);
    BeginTokenLogin(username);
}

void ForgetAccount(const std::string& username) {
    bool active;
    {
        std::lock_guard lock(sMutex);
        active = StringHelper::IEquals(sActiveAccount, username);
    }
    if (active) {
        ClearLogin();
    }
    {
        std::lock_guard lock(sMutex);
        EraseAccount(username);
    }
    SaveAccounts();
}

void Logout() {
    ForgetAccount(GetUsername());
}

void ForgetAllAccounts() {
    ClearLogin();
    {
        std::lock_guard lock(sMutex);
        sAccounts.clear();
        sActiveAccount.clear();
        sPendingAccount.clear();
        sReturnAccount.clear();
    }
    SaveAccounts();
    Badges::ForgetAvatars();
}

bool IsRetroAchievementsFileInPlay() {
    return sSessionFile >= 0;
}

bool AreUnlocksPending() {
    return sUnlocksPending;
}

std::string GetSessionStatus() {
    const std::string blocker = Port::ModeBlocker();
    std::lock_guard lock(sMutex);
    if (sLoginState == LoginState::LoggingIn) {
        return "Logging in...";
    }
    if (sLoginState != LoginState::LoggedIn) {
        if (sLoginRetry.at) {
            return std::string("Couldn't log in.") + kRetryNote;
        }
        if (sDeviceAccount && sAccounts.empty()) {
            return "Log in to RetroAchievements in your device's settings.";
        }
        return "Log in to play for achievements.";
    }
    switch (sSetState) {
        case SetState::NotRequested: {
            return "Waiting for the game to start.";
        }
        case SetState::Unavailable: {
            return sSetError;
        }
        case SetState::Loading: {
            return "Loading achievements...";
        }
        case SetState::Failed: {
            return "Couldn't load the achievements: " + sSetError;
        }
        case SetState::Loaded: {
            break;
        }
    }
    if (sSessionActive) {
        return sTestMode ? "Test mode: unlocks aren't sent to RetroAchievements."
                         : "Playing for achievements (casual).";
    }
    if (!sFileBlocker.empty()) {
        return sFileBlocker;
    }
    if (sSessionFile >= 0 && !blocker.empty()) {
        return blocker;
    }
    return "Load a file that plays for achievements, or start one with RetroAchievements Mode on.";
}

std::string GetRichPresence() {
    if (!sSessionActive) {
        return "";
    }
    std::lock_guard lock(sRichPresenceMutex);
    return sRichPresence;
}

std::string GetLockChanges() {
    std::lock_guard lock(sMutex);
    return sLockChanges;
}

std::vector<std::string> GetChallengeBadges() {
    std::vector<std::string> badges;
    if (!sSessionActive) {
        return badges;
    }
    std::lock_guard lock(sIndicatorMutex);
    for (const auto& [id, badge] : sChallengeBadges) {
        badges.push_back(badge);
    }
    return badges;
}

ProgressIndicator GetProgressIndicator() {
    if (CVarGetInteger(CVAR_RA("ProgressNotifications"), 1) == 0) {
        return {};
    }
    std::lock_guard lock(sIndicatorMutex);
    return sProgress;
}

void TestUnlockToast() {
    const char* badge = nullptr;
    std::string title = "Example Achievement";
    uint32_t points = 10;
    {
        std::lock_guard frameLock(sFrameMutex);
        if (rc_client_is_game_loaded(sClient)) {
            const std::vector<const rc_client_achievement_t*> achievements = CoreAchievements();
            if (!achievements.empty()) {
                const rc_client_achievement_t* achievement = achievements[std::rand() % achievements.size()];
                badge = Badges::Texture(achievement->badge_name);
                title = achievement->title;
                points = achievement->points;
            }
        }
    }
    ShowUnlockToast(badge, title, points);
}

void TestMasteryToast() {
    {
        std::lock_guard frameLock(sFrameMutex);
        ShowMasteryToast(rc_client_is_game_loaded(sClient) ? rc_client_get_game_info(sClient)->title : "Example Game");
    }
    Sounds::Play();
}

bool IsTestMode() {
    return sTestMode;
}

void SetTestMode(bool on) {
    SPDLOG_INFO("[RetroAchievements] Test mode {}", on ? "on" : "off");
    std::lock_guard frameLock(sFrameMutex);
    sTestMode = on;
    rc_client_unload_game(sClient);
    rc_client_set_spectator_mode_enabled(sClient, on);
    rc_client_set_encore_mode_enabled(sClient, on);
    std::lock_guard lock(sMutex);
    if (sSetState != SetState::Unavailable) {
        sSetState = SetState::NotRequested;
    }
    sSetRetry.Stop();
}

bool IsClientWarning(uint32_t achievementId) {
    return achievementId >= kClientWarningId;
}

bool IsClientRecognized() {
    std::lock_guard frameLock(sFrameMutex);
    return rc_client_get_achievement_info(sClient, kClientWarningId) == nullptr;
}

} // namespace RetroAchievements

#endif
