#pragma once

#ifdef USE_RETROACHIEVEMENTS

#include <cstddef>
#include <cstdint>

namespace RetroAchievements::RdramImage {

void PutByte(uint32_t n64, uint8_t value);
void PutBytes(uint32_t n64, const uint8_t* data, size_t count);
void PutHalf(uint32_t n64, uint16_t value);
void PutWord(uint32_t n64, uint32_t value);
void PutFloat(uint32_t n64, float value);
uint32_t Read(uint32_t address, uint8_t* buffer, uint32_t numBytes);

} // namespace RetroAchievements::RdramImage

#endif
