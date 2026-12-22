#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void SOH_StreamedMusic_SetStreamed(uint16_t seqId, bool isStreamed);

// A streamed track is one note held for the whole song: once its channel is stopped, nothing
// issues the note again.
bool SOH_StreamedMusic_ShouldSplitChannels(uint8_t playerIdx);

#ifdef __cplusplus
}
#endif
