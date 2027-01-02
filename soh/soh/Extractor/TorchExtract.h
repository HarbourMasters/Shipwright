#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// No torch types here; TorchExtract.cpp is the only TU that includes Companion.h.
namespace SohTorch {

// Extracts rom into destDir. rom must already be big-endian (.z64 order), since config.yml
// only lists hashes of big-endian dumps. Torch picks both the version directory under srcDir and the
// archive name (oot.o2r, oot-mq.o2r) from config.yml by hashing the ROM, so the name it chose
// is returned rather than assumed. Empty if extraction threw or produced no archive.
// Increments progress once per asset file.
// If ymlFiles isn't empty it is used instead of srcDir, keyed by path relative to the yml root.
std::string Extract(std::vector<uint8_t> rom, const std::string& srcDir, const std::string& destDir,
                    const std::string& portVersion, std::atomic<size_t>* progress,
                    std::unordered_map<std::string, std::string> ymlFiles = {});

} // namespace SohTorch
