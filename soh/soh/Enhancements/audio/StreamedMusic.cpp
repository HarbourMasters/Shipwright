#include "StreamedMusic.h"

#include <unordered_set>

#include <libultraship/libultra.h>
#include "variables.h"

namespace {

std::unordered_set<uint16_t> sStreamedSequences;

} // namespace

extern "C" void SOH_StreamedMusic_SetStreamed(uint16_t seqId, bool isStreamed) {
    if (isStreamed) {
        sStreamedSequences.insert(seqId);
    } else {
        sStreamedSequences.erase(seqId);
    }
}

extern "C" bool SOH_StreamedMusic_ShouldSplitChannels(uint8_t playerIdx) {
    // An empty player is about to receive the enemy sequence, queued a step earlier.
    const SequencePlayer& seqPlayer = gAudioContext.seqPlayers[playerIdx];
    return seqPlayer.enabled && !sStreamedSequences.contains(seqPlayer.seqId);
}
