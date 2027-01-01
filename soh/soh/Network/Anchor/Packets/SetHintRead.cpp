#include <nlohmann/json.hpp>

#include "soh/Network/Anchor/Anchor.h"
#include "soh/Enhancements/randomizer/randomizer_hint_tracker.h"

/**
 * SET_HINT_READ
 *
 * Fired when a hint is read
 */

void Anchor::SendPacket_SetHintRead(RandomizerHint hintKey) {
    if (!IsSaveLoaded() || !roomState.syncItemsAndFlags) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = SET_HINT_READ;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    payload["addToQueue"] = true;
    payload["hintKey"] = hintKey;
    payload["quiet"] = true;

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_SetHintRead(nlohmann::json payload) {
    if (!IsSaveLoaded() || !roomState.syncItemsAndFlags || !IS_RANDO) {
        return;
    }

    RandomizerHint hintKey = payload.at("hintKey").get<RandomizerHint>();
    if (hintKey < 0 || hintKey >= RH_MAX) {
        SPDLOG_ERROR("[Anchor] SET_HINT_READ: {} out of range", static_cast<int>(hintKey));
        return;
    }

    HintTracker::MarkHintAsRead(hintKey);
}
