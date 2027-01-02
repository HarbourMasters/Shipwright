#ifdef USE_RETROACHIEVEMENTS

#include <libultraship/libultraship.h>

#include "soh/RetroAchievements/RetroAchievements.h"
#include "soh/RetroAchievements/RdramImage.h"

#include <cstring>

#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "functions.h"
#include "variables.h"
#include "macros.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "overlays/actors/ovl_Boss_Dodongo/z_boss_dodongo.h"
#include "overlays/actors/ovl_En_Niw/z_en_niw.h"

extern PlayState* gPlayState;
extern u16 D_8011E1C0;
}

// Addresses are for NTSC 1.0
namespace {

using namespace RetroAchievements::RdramImage;

constexpr uint32_t kSaveContext = 0x8011A5D0;
constexpr uint32_t kPlayState = 0x801C84A0;
constexpr uint32_t kPlayer = 0x801DAA30;
constexpr uint32_t kQueenGohma = 0x801E8360;
constexpr uint32_t kKingDodongo = 0x801EC9E0;
constexpr uint32_t kPhantomGanon = 0x801E7150;
constexpr uint32_t kCuccos = 0x801F19A0;
constexpr uint32_t kCuccoStride = 0x7E0;
constexpr uint32_t kCuccoCount = 7;

// gameplay_keep's segmented addresses for the animations sets compare. Any other animation reads as 0.
constexpr std::pair<const char*, uint32_t> kPlayerAnimations[] = {
    { dgPlayerAnim_link_normal_Fclimb_upL, 0x04002D90 },
    { dgPlayerAnim_link_normal_Fclimb_upR, 0x04002D98 },
    { dgPlayerAnim_link_normal_back_downB, 0x04002DB8 },
    { dgPlayerAnim_link_normal_landing, 0x04003020 },
    { dgPlayerAnim_link_normal_landing_wait, 0x04003040 },
    { dgPlayerAnim_link_normal_re_dead_attack_wait, 0x04003128 },
    { dgPlayerAnim_link_swimer_land2swim_wait, 0x040032E0 },
    { dgPlayerAnim_link_swimer_swim, 0x040032F0 },
    { dgPlayerAnim_link_swimer_swim_wait, 0x04003328 },
};

template <typename T, size_t N> void PutHalves(uint32_t n64, const T (&values)[N]) {
    for (size_t i = 0; i < N; i++) {
        PutHalf(n64 + (uint32_t)i * 2, (uint16_t)values[i]);
    }
}

void PutItemEquips(uint32_t n64, const ItemEquips& equips) {
    PutBytes(n64, equips.buttonItems, 4);
    PutBytes(n64 + 0x04, equips.cButtonSlots, 3);
    PutHalf(n64 + 0x08, equips.equipment);
}

void PutSave(uint32_t n64) {
    const SaveContext& save = gSaveContext;

    PutWord(n64 + 0x0000, (uint32_t)save.entranceIndex);
    PutWord(n64 + 0x0004, (uint32_t)save.linkAge);
    PutWord(n64 + 0x0008, (uint32_t)save.cutsceneIndex);
    PutHalf(n64 + 0x000C, save.dayTime);
    PutWord(n64 + 0x0010, (uint32_t)save.nightFlag);
    PutWord(n64 + 0x0014, (uint32_t)save.totalDays);
    PutWord(n64 + 0x0018, (uint32_t)save.bgsDayCount);

    PutBytes(n64 + 0x001C, (const uint8_t*)save.newf, 6);
    PutHalf(n64 + 0x0022, save.deaths);
    PutBytes(n64 + 0x0024, save.playerName, 8);
    PutHalf(n64 + 0x002C, (uint16_t)save.n64ddFlag);
    PutHalf(n64 + 0x002E, (uint16_t)save.healthCapacity);
    PutHalf(n64 + 0x0030, (uint16_t)save.health);
    PutByte(n64 + 0x0032, (uint8_t)save.magicLevel);
    PutByte(n64 + 0x0033, (uint8_t)save.magic);
    PutHalf(n64 + 0x0034, (uint16_t)save.rupees);
    PutHalf(n64 + 0x0036, save.swordHealth);
    PutHalf(n64 + 0x0038, save.naviTimer);
    PutByte(n64 + 0x003A, save.isMagicAcquired);
    PutByte(n64 + 0x003C, save.isDoubleMagicAcquired);
    PutByte(n64 + 0x003D, save.isDoubleDefenseAcquired);
    PutByte(n64 + 0x003E, save.bgsFlag);
    PutByte(n64 + 0x003F, save.ocarinaGameRoundNum);
    PutItemEquips(n64 + 0x0040, save.childEquips);
    PutItemEquips(n64 + 0x004A, save.adultEquips);
    PutHalf(n64 + 0x0066, (uint16_t)save.savedSceneNum);
    PutItemEquips(n64 + 0x0068, save.equips);

    const Inventory& inventory = save.inventory;
    PutBytes(n64 + 0x0074, inventory.items, sizeof(inventory.items));
    PutBytes(n64 + 0x008C, (const uint8_t*)inventory.ammo, sizeof(inventory.ammo));
    PutHalf(n64 + 0x009C, inventory.equipment);
    PutWord(n64 + 0x00A0, inventory.upgrades);
    PutWord(n64 + 0x00A4, inventory.questItems);
    PutBytes(n64 + 0x00A8, inventory.dungeonItems, sizeof(inventory.dungeonItems));
    PutBytes(n64 + 0x00BC, (const uint8_t*)inventory.dungeonKeys, sizeof(inventory.dungeonKeys));
    PutByte(n64 + 0x00CF, (uint8_t)inventory.defenseHearts);
    PutHalf(n64 + 0x00D0, (uint16_t)inventory.gsTokens);

    PutHalves(n64 + 0x0ED4, save.eventChkInf);
    PutHalves(n64 + 0x0EF0, save.itemGetInf);
    PutHalves(n64 + 0x0EF8, save.infTable);

    PutHalf(n64 + 0x13CE, (uint16_t)save.timerState);
    PutHalf(n64 + 0x13D0, (uint16_t)save.timerSeconds);
    PutHalf(n64 + 0x13D2, (uint16_t)save.subTimerState);
    PutHalf(n64 + 0x13D4, (uint16_t)save.subTimerSeconds);
    PutHalves(n64 + 0x13FA, save.eventInf);
    PutHalf(n64 + 0x1402, save.mapIndex);
    PutHalf(n64 + 0x1404, save.minigameState);
    PutHalf(n64 + 0x1406, save.minigameScore);
}

void PutPlayState(uint32_t n64, const PlayState& play) {
    PutWord(n64 + 0x0009C, play.state.frames);
    PutHalf(n64 + 0x000A4, (uint16_t)play.sceneNum);

    const uint32_t actorCtx = n64 + 0x01C24;
    const auto& flags = play.actorCtx.flags;
    PutByte(actorCtx + 0x003, play.actorCtx.lensActive);
    PutWord(actorCtx + 0x104, flags.swch);
    PutWord(actorCtx + 0x108, flags.tempSwch);
    PutWord(actorCtx + 0x10C, flags.unk0);
    PutWord(actorCtx + 0x110, flags.unk1);
    PutWord(actorCtx + 0x114, flags.chest);
    PutWord(actorCtx + 0x118, flags.clear);
    PutWord(actorCtx + 0x11C, flags.tempClear);
    PutWord(actorCtx + 0x120, flags.collect);
    PutWord(actorCtx + 0x124, flags.tempCollect);

    const uint32_t msgCtx = n64 + 0x020D8;
    PutHalf(msgCtx + 0xE2F8, play.msgCtx.textId);
    PutHalf(msgCtx + 0xE2FA, play.msgCtx.choiceTextId);
}

uint32_t AnimationAddress(void* animation) {
    if (animation == nullptr || ResourceMgr_OTRSigCheck((char*)animation) == 0) {
        return 0;
    }
    for (const auto& [path, address] : kPlayerAnimations) {
        if (std::strcmp((const char*)animation, path) == 0) {
            return address;
        }
    }
    return 0;
}

void PutPlayer(uint32_t n64, const Player& player) {
    PutFloat(n64 + 0x028, player.actor.world.pos.y);
    PutByte(n64 + 0x144, (uint8_t)player.itemAction);
    PutWord(n64 + 0x1AC, AnimationAddress(player.skelAnime.animation));
}

void PutQueenGohma(PlayState* play) {
    const Actor* gohma = play != nullptr ? Actor_Find(&play->actorCtx, ACTOR_BOSS_GOMA, ACTORCAT_BOSS) : nullptr;
    PutHalf(kQueenGohma + 0xB4, gohma != nullptr ? (uint16_t)gohma->shape.rot.x : 0);
}

void PutKingDodongo(PlayState* play) {
    const auto* dodongo =
        play != nullptr ? (const BossDodongo*)Actor_Find(&play->actorCtx, ACTOR_BOSS_DODONGO, ACTORCAT_BOSS) : nullptr;
    PutHalf(kKingDodongo + 0x1C8, dodongo != nullptr ? (uint16_t)dodongo->unk_1C8 : 0);
}

void PutPhantomGanon(PlayState* play) {
    const Actor* ganon = play != nullptr ? Actor_Find(&play->actorCtx, ACTOR_BOSS_GANONDROF, ACTORCAT_BOSS) : nullptr;
    PutByte(kPhantomGanon + 0xAF, ganon != nullptr ? ganon->colChkInfo.health : 0);
}

void PutCuccos(PlayState* play) {
    const Actor* actor = play != nullptr ? play->actorCtx.actorLists[ACTORCAT_PROP].head : nullptr;
    for (uint32_t i = 0; i < kCuccoCount; i++) {
        while (actor != nullptr && actor->id != ACTOR_EN_NIW) {
            actor = actor->next;
        }
        const auto* cucco = (const EnNiw*)actor;
        const uint32_t n64 = kCuccos + i * kCuccoStride;
        PutHalf(n64 + 0x2A2, cucco != nullptr ? (uint16_t)cucco->unk_2A2 : 0);
        PutHalf(n64 + 0x2A4, cucco != nullptr ? (uint16_t)cucco->unk_2A4 : 0);
        if (actor != nullptr) {
            actor = actor->next;
        }
    }
}

int16_t sTimerNextSecondTimer = 0;
int16_t sSubTimerNextSecondTimer = 0;

void PutCurrentPlayState() {
    static const PlayState sNoPlay = {};
    static const Player sNoPlayer = {};
    static bool sFilled = false;
    const Player* player = gPlayState != nullptr ? GET_PLAYER(gPlayState) : nullptr;
    if (gPlayState == nullptr && sFilled) {
        return;
    }
    PutPlayState(kPlayState, gPlayState != nullptr ? *gPlayState : sNoPlay);
    if (player != nullptr || !sFilled) {
        PutPlayer(kPlayer, player != nullptr ? *player : sNoPlayer);
    }
    sFilled = true;
}

} // namespace

void RetroAchievements::Port::UpdateMemory() {
    PutWord(0x80000000, 0x3C1A8000);

    PutSave(kSaveContext);
    PutCurrentPlayState();
    PutQueenGohma(gPlayState);
    PutKingDodongo(gPlayState);
    PutPhantomGanon(gPlayState);
    PutCuccos(gPlayState);

    PutHalf(0x800EFCD0, D_8011E1C0); // sCurTextId in z_demo.c
    PutHalf(0x8011BF20, (uint16_t)sTimerNextSecondTimer);
    PutHalf(0x8011BF24, (uint16_t)sSubTimerNextSecondTimer);
    PutHalf(0x80124E56, gActiveSeqs[SEQ_PLAYER_BGM_MAIN].prevSeqId);
}

static void RegisterRetroAchievementsMemory() {
    COND_VB_SHOULD(VB_DRAW_TIMER, true, {
        sTimerNextSecondTimer = (int16_t)va_arg(args, s32);
        sSubTimerNextSecondTimer = (int16_t)va_arg(args, s32);
    });
}

static RegisterShipInitFunc initFunc(RegisterRetroAchievementsMemory);

#endif
