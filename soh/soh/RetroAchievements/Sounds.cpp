/*
 * Plays the sound for an unlock. Sounds come from sounds/retroachievements/ in the port's archives and from the
 * player's sound folder. The shipped ones are listed first, so one of them plays if the player never picked one.
 *
 * The selected sound is decoded on a background job when it's picked, so Play knows whether there's anything to play.
 * Mix runs on the audio thread and adds it to the game's audio. Settings are copied on the render thread, since the
 * menu can free a string while another thread reads it.
 *
 * dr_wav is built static, since a port may already have its own copy.
 */

#ifdef USE_RETROACHIEVEMENTS

#include "Sounds.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>

#include <libultraship/libultraship.h>
#include <ship/utils/StringHelper.h>
#include <vorbis/vorbisfile.h>
#define DRWAV_API static
#define DRWAV_PRIVATE static
#define DR_WAV_IMPLEMENTATION
#include <dr_wav.h>

#include "HTTP.h"
#include "RetroAchievements.h"

#include "soh/cvar_prefixes.h"

namespace RetroAchievements::Sounds {

namespace {

constexpr const char* kOff = "Off";

typedef struct Source {
    bool shipped;
    std::filesystem::path path;
} Source;

typedef struct MemoryReader {
    const char* data;
    size_t size;
    size_t position;
} MemoryReader;

std::mutex sMutex;
std::map<std::string, Source> sSources;
std::vector<std::string> sNames = { kOff };
bool sScanned = false;
std::filesystem::path sFolderSetting;
std::string sSelectedSetting;
bool sLoadStarted = false;

std::mutex sPlayingMutex;
std::vector<int16_t> sLoaded;
bool sPlaying = false;
size_t sPosition = 0;

std::string Utf8(const std::filesystem::path& path) {
    const std::u8string text = path.u8string();
    return std::string(text.begin(), text.end());
}

bool IsOgg(const std::filesystem::path& path) {
    return StringHelper::IEquals(Utf8(path.extension()), ".ogg");
}

bool IsSoundFile(const std::filesystem::path& path) {
    return IsOgg(path) || StringHelper::IEquals(Utf8(path.extension()), ".wav");
}

size_t VorbisRead(void* out, size_t size, size_t count, void* source) {
    auto* reader = (MemoryReader*)source;
    const size_t bytes = std::min(size * count, reader->size - reader->position);
    std::memcpy(out, reader->data + reader->position, bytes);
    reader->position += bytes;
    return size ? bytes / size : 0;
}

std::vector<int16_t> Decode(const std::vector<char>& bytes, bool ogg) {
    std::vector<int16_t> pcm;
    int channels = 0;
    uint32_t rate = 0;
    if (ogg) {
        MemoryReader reader = { bytes.data(), bytes.size(), 0 };
        const ov_callbacks callbacks = { VorbisRead, nullptr, nullptr, nullptr };
        OggVorbis_File file;
        if (ov_open_callbacks(&reader, &file, nullptr, 0, callbacks) != 0) {
            return {};
        }
        const vorbis_info* info = ov_info(&file, -1);
        channels = info->channels;
        rate = (uint32_t)info->rate;
        char buffer[4096];
        int bitstream = 0;
        long got = 0;
        while ((got = ov_read(&file, buffer, sizeof(buffer), 0, 2, 1, &bitstream)) != 0) {
            if (got == OV_HOLE) {
                continue;
            }
            if (got < 0) {
                break;
            }
            const int16_t* samples = (const int16_t*)buffer;
            pcm.insert(pcm.end(), samples, samples + got / 2);
        }
        ov_clear(&file);
    } else {
        unsigned int wavChannels = 0;
        unsigned int wavRate = 0;
        drwav_uint64 frames = 0;
        drwav_int16* samples = drwav_open_memory_and_read_pcm_frames_s16(bytes.data(), bytes.size(), &wavChannels,
                                                                         &wavRate, &frames, nullptr);
        if (samples == nullptr) {
            return {};
        }
        pcm.assign(samples, samples + frames * wavChannels);
        drwav_free(samples, nullptr);
        channels = (int)wavChannels;
        rate = wavRate;
    }
    if (channels < 1 || rate == 0 || pcm.size() < (size_t)channels) {
        return {};
    }

    const uint32_t outRate = Port::SampleRate();
    const size_t inFrames = pcm.size() / channels;
    const size_t outFrames = (size_t)((double)inFrames * outRate / rate);
    std::vector<int16_t> stereo(outFrames * 2);
    for (size_t i = 0; i < outFrames; i++) {
        const double at = (double)i * rate / outRate;
        const size_t a = std::min((size_t)at, inFrames - 1);
        const size_t b = std::min(a + 1, inFrames - 1);
        const double t = at - (double)a;
        for (int channel = 0; channel < 2; channel++) {
            const int from = std::min(channel, channels - 1);
            stereo[i * 2 + channel] = (int16_t)(pcm[a * channels + from] * (1.0 - t) + pcm[b * channels + from] * t);
        }
    }
    return stereo;
}

std::vector<char> ReadSource(const Source& source) {
    if (source.shipped) {
        auto file =
            Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager()->LoadFile(Utf8(source.path));
        if (file == nullptr || file->Buffer == nullptr) {
            return {};
        }
        return std::vector<char>(file->Buffer->begin() + file->BufferOffset, file->Buffer->end());
    }
    std::ifstream in(source.path, std::ios::binary);
    return std::vector<char>(std::istreambuf_iterator<char>(in), {});
}

void Scan() {
    std::map<std::string, Source> sources;
    auto files = Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager()->ListFiles(
        "sounds/retroachievements/*");
    if (files != nullptr) {
        for (const std::string& path : *files) {
            if (IsSoundFile(path)) {
                sources[Utf8(std::filesystem::path(path).stem())] = { true, path };
            }
        }
    }
    std::error_code error;
    for (std::filesystem::directory_iterator it(CustomFolder(), error), end; !error && it != end; it.increment(error)) {
        const std::filesystem::directory_entry& entry = *it;
        std::error_code fileError;
        if (entry.is_regular_file(fileError) && IsSoundFile(entry.path())) {
            std::string name = Utf8(entry.path().stem());
            if (sources.contains(name) || name == kOff) {
                name += " (custom)";
            }
            sources[name] = { false, entry.path() };
        }
    }

    std::vector<std::string> names = { kOff };
    for (const bool shipped : { true, false }) {
        for (const auto& [name, source] : sources) {
            if (source.shipped == shipped) {
                names.push_back(name);
            }
        }
    }
    std::lock_guard lock(sMutex);
    sSources = std::move(sources);
    sNames = std::move(names);
    sScanned = true;
}

void ScanOnce() {
    {
        std::lock_guard lock(sMutex);
        if (sScanned) {
            return;
        }
    }
    Scan();
}

std::vector<int16_t> Load(const std::string& name) {
    ScanOnce();
    Source source;
    {
        std::lock_guard lock(sMutex);
        auto found = sSources.find(name);
        if (found == sSources.end()) {
            return {};
        }
        source = found->second;
    }
    return Decode(ReadSource(source), IsOgg(source.path));
}

void LoadSelected() {
    HTTP::Detach([] {
        const std::string name = Selected();
        std::vector<int16_t> pcm = Load(name);
        if (Selected() != name) {
            return;
        }
        std::lock_guard lock(sPlayingMutex);
        sLoaded = std::move(pcm);
        sPlaying = false;
    });
}

} // namespace

std::string DefaultFolder() {
    return Ship::Context::GetPathRelativeToAppDirectory("retroachievements/sounds");
}

std::filesystem::path CustomFolder() {
    std::lock_guard lock(sMutex);
    return sFolderSetting.empty() ? std::filesystem::path(DefaultFolder()) : sFolderSetting;
}

void CopySettings() {
    std::filesystem::path folder = (const char8_t*)CVarGetString(CVAR_RA("SoundFolder"), "");
    std::string selected = CVarGetString(CVAR_RA("UnlockSoundName"), "");
    {
        std::lock_guard lock(sMutex);
        sFolderSetting = std::move(folder);
        if (sLoadStarted && selected == sSelectedSetting) {
            return;
        }
        sLoadStarted = true;
        sSelectedSetting = std::move(selected);
    }
    {
        std::lock_guard lock(sPlayingMutex);
        sLoaded.clear();
        sPlaying = false;
    }
    LoadSelected();
}

void Refresh() {
    Scan();
    LoadSelected();
}

std::vector<std::string> List() {
    std::lock_guard lock(sMutex);
    return sNames;
}

std::string Selected() {
    {
        std::lock_guard lock(sMutex);
        if (!sSelectedSetting.empty()) {
            return sSelectedSetting;
        }
    }
    ScanOnce();
    std::lock_guard lock(sMutex);
    return sNames.size() > 1 ? sNames[1] : kOff;
}

bool IsLoaded() {
    std::lock_guard lock(sPlayingMutex);
    return !sLoaded.empty();
}

bool Play() {
    std::lock_guard lock(sPlayingMutex);
    sPlaying = !sLoaded.empty();
    sPosition = 0;
    return sPlaying;
}

void Mix(int16_t* stereo, size_t frames) {
    std::lock_guard lock(sPlayingMutex);
    if (!sPlaying) {
        return;
    }
    const size_t count = std::min(frames * 2, sLoaded.size() - sPosition);
    for (size_t i = 0; i < count; i++) {
        stereo[i] = (int16_t)std::clamp(stereo[i] + sLoaded[sPosition + i], -32768, 32767);
    }
    sPosition += count;
    if (sPosition >= sLoaded.size()) {
        sPlaying = false;
    }
}

} // namespace RetroAchievements::Sounds

#endif
