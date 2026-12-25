#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <libultraship/bridge/consolevariablebridge.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/randomizer/randomizer_check_tracker.h"
#include "soh/Network/Anchor/Anchor.h"
#include "soh/Network/Discord/DiscordRichPresence.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"
#include "soh/util.h"

extern "C" {
#include "variables.h"
extern PlayState* gPlayState;
}

#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__)

#ifdef _WIN32
#include <Windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif

#define CVAR_DISCORD_PRESENCE_NAME CVAR_SETTING("DiscordRichPresence")
#define CVAR_DISCORD_PRESENCE_SHOW_RANDO_CHECK_COUNT CVAR_SETTING("DiscordRandoChecks")
#endif

namespace DiscordRichPresence {
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__)
constexpr char DiscordApplicationId[] = "1582073733143728180";
constexpr char DiscordLogoAssetKey[] = "soh_logo";
typedef enum class DiscordOpcode : uint32_t {
    Handshake,
    Frame,
    Close,
    Ping,
    Pong,
} DiscordOpcode;

struct PresenceState {
    std::string details;
    std::string state;

    bool operator==(const PresenceState&) const = default;
};

class DiscordPresenceClient {
  public:
    static DiscordPresenceClient& GetInstance() {
        static DiscordPresenceClient instance;
        return instance;
    }

    ~DiscordPresenceClient() {
        Shutdown();
    }

    void Start() {
        std::lock_guard<std::mutex> lock(mutex);
        if (worker.joinable()) {
            return;
        }
        stopRequested = false;
        worker = std::thread(&DiscordPresenceClient::Run, this);
    }

    void Update(bool allowSpeedrunUpdate = false) {
        if (IS_SPEEDRUN) {
            if (!allowSpeedrunUpdate || speedrunPresenceSent) {
                return;
            }
            speedrunPresenceSent = true;
        } else {
            speedrunPresenceSent = false;
        }

        std::lock_guard<std::mutex> lock(mutex);
        pendingPresence = GetPresenceState();
        updatePending = true;
        condition.notify_one();
    }

    void Shutdown() {
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!worker.joinable()) {
                return;
            }
            stopRequested = true;
        }
        condition.notify_one();
        worker.join();
    }

    void ResetSession() {
        std::lock_guard<std::mutex> lock(mutex);
        resetSession = true;
        condition.notify_one();
    }

  private:
#ifdef _WIN32
    HANDLE pipe = INVALID_HANDLE_VALUE;
#else
    int socket = -1;
#endif
    std::condition_variable condition;
    std::mutex mutex;
    std::thread worker;
    std::optional<PresenceState> pendingPresence;
    bool updatePending = false;
    bool resetSession = false;
    bool stopRequested = false;
    std::optional<PresenceState> lastPresence;
    std::time_t sessionStart = std::time(nullptr);
    uint64_t nextNonce = 0;
    bool ready = false;
    bool speedrunPresenceSent = false;
    std::vector<uint8_t> receivedData;

    [[nodiscard]] bool IsConnected() const {
#ifdef _WIN32
        return pipe != INVALID_HANDLE_VALUE;
#else
        return socket >= 0;
#endif
    }

    [[nodiscard]] static PresenceState GetPresenceState() {
        if (gSaveContext.gameMode == GAMEMODE_TITLE_SCREEN) {
            return { .details = "Title Screen" };
        }
        if (gSaveContext.gameMode == GAMEMODE_FILE_SELECT) {
            return { .details = "File Select" };
        }
        if (IS_SPEEDRUN) {
            return { .details = "Playing Speedrun Mode" };
        }
        const std::string sceneName =
            (gPlayState != nullptr) ? "In " + SohUtils::GetSceneName(gPlayState->sceneNum) : "";
        if ((Anchor::Instance != nullptr) && Anchor::Instance->isConnected) {
            if (std::string("soh-global") == CVarGetString(CVAR_REMOTE_ANCHOR("RoomId"), "")) {
                return { .details = "In Anchor Global Room", .state = sceneName };
            }

            const std::string teamId = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
            const size_t playerCount =
                std::max<size_t>(std::count_if(Anchor::Instance->clients.begin(), Anchor::Instance->clients.end(),
                                               [&teamId](const auto& client) {
                                                   return client.second.online && (client.second.teamId == teamId);
                                               }),
                                 1);
            const char* playerLabel = (playerCount == 1) ? "Player" : "Players";
            return { .details = "Playing Anchor (" + std::to_string(playerCount) + " " + playerLabel + ")",
                     .state = sceneName };
        }
        if (gSaveContext.ship.quest.id == QUEST_MASTER) {
            return { .details = "Playing Vanilla Master Quest", .state = sceneName };
        }
        if (IS_BOSS_RUSH) {
            return { .details = "Playing Boss Rush", .state = sceneName };
        }
        if (IS_RANDO) {
            if (CVarGetInteger(CVAR_DISCORD_PRESENCE_SHOW_RANDO_CHECK_COUNT, 1)) {
                const std::string randoDetails = "Playing Randomizer (" +
                                                 std::to_string(CheckTracker::GetTotalChecksGotten()) + "/" +
                                                 std::to_string(CheckTracker::GetTotalChecks()) + " Checks)";
                return { .details = randoDetails, .state = sceneName };
            }
            return { .details = "Playing Randomizer", .state = sceneName };
        }
        return { .details = "Playing Vanilla", .state = sceneName };
    }

    void Run() {
        auto nextRetry = std::chrono::steady_clock::now();
        while (true) {
            std::optional<PresenceState> presence;
            bool shouldResetSession = false;
            {
                std::unique_lock<std::mutex> lock(mutex);
                condition.wait_until(lock, nextRetry,
                                     [this] { return stopRequested || updatePending || resetSession; });
                if (stopRequested) {
                    break;
                }
                shouldResetSession = resetSession;
                resetSession = false;
                if (updatePending) {
                    updatePending = false;
                }
                presence = pendingPresence;
            }

            if (shouldResetSession) {
                sessionStart = std::time(nullptr);
                lastPresence.reset();
            }
            if (!presence.has_value()) {
                nextRetry = std::chrono::steady_clock::now() + std::chrono::seconds(5);
                continue;
            }

            if (!IsConnected() && !Connect()) {
                SPDLOG_DEBUG("[Discord] Failed to connect to Discord IPC; retrying in 5 seconds.");
                nextRetry = std::chrono::steady_clock::now() + std::chrono::seconds(5);
                continue;
            }
            if (!ready) {
                if (!ReadAvailable()) {
                    Disconnect();
                    nextRetry = std::chrono::steady_clock::now() + std::chrono::seconds(5);
                    continue;
                }
                nextRetry = std::chrono::steady_clock::now() + std::chrono::milliseconds(100);
                continue;
            }
            if (!lastPresence.has_value() || *lastPresence != *presence) {
                if (!SetActivity(*presence)) {
                    Disconnect();
                    nextRetry = std::chrono::steady_clock::now() + std::chrono::seconds(5);
                    continue;
                }
                lastPresence = presence;
            }
            if (!ReadAvailable()) {
                Disconnect();
                lastPresence.reset();
            }
            nextRetry = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        }

        if (IsConnected()) {
            ClearActivity();
        }
        Disconnect();
        lastPresence.reset();
        receivedData.clear();
    }

    [[nodiscard]] bool Connect() {
#ifdef _WIN32
        for (uint32_t index = 0; index < 10; index++) {
            const std::wstring pipeName = L"\\\\?\\pipe\\discord-ipc-" + std::to_wstring(index);
            pipe = CreateFileW(pipeName.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            if (pipe != INVALID_HANDLE_VALUE) {
                break;
            }
        }
#else
        for (const std::string& directory : GetIpcDirectories()) {
            for (uint32_t index = 0; index < 10; index++) {
                const std::string path = directory + "/discord-ipc-" + std::to_string(index);
                if (path.size() >= sizeof(sockaddr_un{}.sun_path)) {
                    continue;
                }

                const int candidateSocket = ::socket(AF_UNIX, SOCK_STREAM, 0);
                if (candidateSocket < 0) {
                    continue;
                }

#ifdef __APPLE__
                const int disableSigPipe = 1;
                if (setsockopt(candidateSocket, SOL_SOCKET, SO_NOSIGPIPE, &disableSigPipe, sizeof(disableSigPipe)) <
                    0) {
                    close(candidateSocket);
                    continue;
                }
#endif

                sockaddr_un address{};
                address.sun_family = AF_UNIX;
                std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
                const socklen_t addressLength =
                    static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + path.size() + 1);
                if (::connect(candidateSocket, reinterpret_cast<sockaddr*>(&address), addressLength) == 0) {
                    socket = candidateSocket;
                    break;
                }
                close(candidateSocket);
            }
            if (IsConnected()) {
                break;
            }
        }

        if (IsConnected()) {
            const int flags = fcntl(socket, F_GETFL);
            if (flags < 0 || fcntl(socket, F_SETFL, flags | O_NONBLOCK) < 0) {
                Disconnect();
                return false;
            }
        }
#endif

        if (!IsConnected()) {
            return false;
        }

        const nlohmann::json handshake = {
            { "v", 1 },
            { "client_id", DiscordApplicationId },
        };
        if (!SendFrame(DiscordOpcode::Handshake, handshake)) {
            Disconnect();
            return false;
        }
        return true;
    }

    [[nodiscard]] bool SetActivity(const PresenceState& presence) {
        nlohmann::json activity = {
            { "details", presence.details },
            { "assets",
              {
                  { "large_image", DiscordLogoAssetKey },
                  { "large_text", "Ship of Harkinian" },
              } },
            { "timestamps", { { "start", sessionStart } } },
        };
        if (!presence.state.empty()) {
            activity["state"] = presence.state;
        }
        const nlohmann::json payload = {
            { "cmd", "SET_ACTIVITY" },
            { "nonce", GetNextNonce() },
            { "args",
              {
                  { "pid", GetCurrentProcessId() },
                  { "activity", activity },
              } },
        };
        return SendFrame(DiscordOpcode::Frame, payload);
    }

    void ClearActivity() {
        const nlohmann::json payload = {
            { "cmd", "SET_ACTIVITY" },
            { "nonce", GetNextNonce() },
            { "args",
              {
                  { "pid", GetCurrentProcessId() },
                  { "activity", nullptr },
              } },
        };
        static_cast<void>(SendFrame(DiscordOpcode::Frame, payload));
    }

    [[nodiscard]] bool SendFrame(DiscordOpcode opcode, const nlohmann::json& payload) {
        const std::string serializedPayload = payload.dump();
        std::vector<uint8_t> frame(8 + serializedPayload.size());
        WriteUint32(frame.data(), static_cast<uint32_t>(opcode));
        WriteUint32(frame.data() + 4, static_cast<uint32_t>(serializedPayload.size()));
        std::memcpy(frame.data() + 8, serializedPayload.data(), serializedPayload.size());
        return WriteAll(frame.data(), frame.size());
    }

    [[nodiscard]] bool ReadAvailable() {
#ifdef _WIN32
        while (true) {
            DWORD bytesAvailable = 0;
            if (!PeekNamedPipe(pipe, nullptr, 0, nullptr, &bytesAvailable, nullptr)) {
                return false;
            }
            if (bytesAvailable == 0) {
                break;
            }
            std::vector<uint8_t> buffer(bytesAvailable);
            DWORD bytesRead = 0;
            if (!ReadFile(pipe, buffer.data(), bytesAvailable, &bytesRead, nullptr)) {
                return false;
            }
            receivedData.insert(receivedData.end(), buffer.begin(), buffer.begin() + bytesRead);
        }
#else
        while (true) {
            uint8_t buffer[4096];
            const ssize_t bytesRead = recv(socket, buffer, sizeof(buffer), 0);
            if (bytesRead > 0) {
                receivedData.insert(receivedData.end(), buffer, buffer + bytesRead);
                continue;
            }
            if (bytesRead == 0) {
                return false;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            return false;
        }
#endif
        return ProcessReceivedFrames();
    }

    [[nodiscard]] bool ProcessReceivedFrames() {
        while (receivedData.size() >= 8) {
            const DiscordOpcode opcode = static_cast<DiscordOpcode>(ReadUint32(receivedData.data()));
            const uint32_t payloadSize = ReadUint32(receivedData.data() + 4);
            if (payloadSize > 1024 * 1024) {
                return false;
            }
            if (receivedData.size() < 8 + payloadSize) {
                break;
            }

            if (opcode == DiscordOpcode::Close) {
                return false;
            }
            const std::string payload(reinterpret_cast<const char*>(receivedData.data() + 8), payloadSize);
            if (opcode == DiscordOpcode::Ping) {
                const nlohmann::json ping = nlohmann::json::parse(payload, nullptr, false);
                if (ping.is_discarded() || !SendFrame(DiscordOpcode::Pong, ping)) {
                    return false;
                }
            } else if (opcode == DiscordOpcode::Frame) {
                const nlohmann::json response = nlohmann::json::parse(payload, nullptr, false);
                if (!response.is_discarded() && response.contains("evt") && response["evt"].is_string() &&
                    response["evt"] == "READY") {
                    ready = true;
                }
            }
            receivedData.erase(receivedData.begin(), receivedData.begin() + 8 + payloadSize);
        }
        return true;
    }

    [[nodiscard]] bool WriteAll(const uint8_t* data, size_t size) {
#ifdef _WIN32
        while (size > 0) {
            DWORD bytesWritten = 0;
            if (!WriteFile(pipe, data, static_cast<DWORD>(size), &bytesWritten, nullptr) || bytesWritten == 0) {
                return false;
            }
            data += bytesWritten;
            size -= bytesWritten;
        }
#else
        while (size > 0) {
            const ssize_t bytesWritten = send(socket, data, size,
#ifdef __linux__
                                              MSG_NOSIGNAL
#else
                                              0
#endif
            );
            if (bytesWritten <= 0) {
                return false;
            }
            data += bytesWritten;
            size -= static_cast<size_t>(bytesWritten);
        }
#endif
        return true;
    }

    void Disconnect() {
#ifdef _WIN32
        if (pipe != INVALID_HANDLE_VALUE) {
            CloseHandle(pipe);
            pipe = INVALID_HANDLE_VALUE;
        }
#else
        if (socket >= 0) {
            close(socket);
            socket = -1;
        }
#endif
        ready = false;
        receivedData.clear();
    }

    static void WriteUint32(uint8_t* buffer, uint32_t value) {
        buffer[0] = static_cast<uint8_t>(value);
        buffer[1] = static_cast<uint8_t>(value >> 8);
        buffer[2] = static_cast<uint8_t>(value >> 16);
        buffer[3] = static_cast<uint8_t>(value >> 24);
    }

    [[nodiscard]] static uint32_t ReadUint32(const uint8_t* buffer) {
        return static_cast<uint32_t>(buffer[0]) | (static_cast<uint32_t>(buffer[1]) << 8) |
               (static_cast<uint32_t>(buffer[2]) << 16) | (static_cast<uint32_t>(buffer[3]) << 24);
    }

    std::string GetNextNonce() {
        return "shipwright-presence-" + std::to_string(nextNonce++);
    }

    [[nodiscard]] static uint32_t GetCurrentProcessId() {
#ifdef _WIN32
        return ::GetCurrentProcessId();
#else
        return static_cast<uint32_t>(getpid());
#endif
    }

#ifndef _WIN32
    [[nodiscard]] static std::vector<std::string> GetIpcDirectories() {
        std::vector<std::string> directories;
        for (const char* environmentVariable : { "XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP" }) {
            const char* value = std::getenv(environmentVariable);
            if (value != nullptr && value[0] != '\0') {
                directories.emplace_back(value);
            }
        }
        directories.emplace_back("/tmp");
        return directories;
    }
#endif
};

void RegisterDiscordPresence() {
    static bool wasEnabled = false;
    static bool initialized = false;
    const bool enabled = CVarGetInteger(CVAR_DISCORD_PRESENCE_NAME, 0);
    if (enabled) {
        DiscordPresenceClient::GetInstance().Start();
    }
    if (initialized && enabled && !wasEnabled) {
        DiscordPresenceClient::GetInstance().ResetSession();
        Update();
    }
    if (!enabled) {
        DiscordPresenceClient::GetInstance().Shutdown();
    }
    wasEnabled = enabled;
    initialized = true;

    COND_HOOK(OnLoadGame, enabled, [](int32_t) {
        if (IS_SPEEDRUN) {
            DiscordPresenceClient::GetInstance().Update(true);
        }
    });
    COND_HOOK(OnSceneInit, enabled, [](int16_t) { Update(); });
    COND_HOOK(OnSceneSpawnActors, enabled, []() {
        if (gSaveContext.gameMode == GAMEMODE_TITLE_SCREEN) {
            DiscordPresenceClient::GetInstance().Update(true);
        }
    });
    COND_HOOK(OnPresentFileSelect, enabled, []() { DiscordPresenceClient::GetInstance().Update(true); });
}

void Update() {
    if (CVarGetInteger(CVAR_DISCORD_PRESENCE_NAME, 0)) {
        auto& client = DiscordPresenceClient::GetInstance();
        client.Start();
        client.Update();
    }
}

static RegisterShipInitFunc initFunc(RegisterDiscordPresence, { CVAR_DISCORD_PRESENCE_NAME });
#else
void Update() {
}
#endif
} // namespace DiscordRichPresence
