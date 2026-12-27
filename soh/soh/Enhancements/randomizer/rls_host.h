#pragma once

#include "soh/Enhancements/randomizer/location_access.h"
#include "soh/Enhancements/randomizer/entrance.h"
#include "soh/Enhancements/randomizer/dungeon.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include "soh/Enhancements/randomizer/trial.h"
#include <spdlog/spdlog.h>

inline uint8_t setting(const RandomizerSettingKey key) {
    return ctx->GetOption(key).Get();
}

inline bool has(const RandomizerGet item) {
    return logic->HasItem(item);
}

inline bool item_use_allowed(const RandomizerGet item) {
    return logic->ItemUseAllowed(item);
}

inline bool can_open_large_chest() {
    return logic->CanOpenLargeChest();
}

inline bool flag(const LogicVal key) {
    return logic->Get(key);
}

inline bool trick(const RandomizerTrick key) {
    return (bool)ctx->GetTrickOption(key);
}

inline bool is_child() {
    return logic->IsChild;
}

inline bool is_adult() {
    return logic->IsAdult;
}

inline bool at_day() {
    return logic->AtDay;
}

inline bool at_night() {
    return logic->AtNight;
}

inline Rando::DungeonKey GetDungeonKey(SceneID scene) {
    switch (scene) {
        case SCENE_DEKU_TREE:
            return Rando::DEKU_TREE;
        case SCENE_DODONGOS_CAVERN:
            return Rando::DODONGOS_CAVERN;
        case SCENE_JABU_JABU:
            return Rando::JABU_JABUS_BELLY;
        case SCENE_FOREST_TEMPLE:
            return Rando::FOREST_TEMPLE;
        case SCENE_FIRE_TEMPLE:
            return Rando::FIRE_TEMPLE;
        case SCENE_WATER_TEMPLE:
            return Rando::WATER_TEMPLE;
        case SCENE_SPIRIT_TEMPLE:
            return Rando::SPIRIT_TEMPLE;
        case SCENE_SHADOW_TEMPLE:
            return Rando::SHADOW_TEMPLE;
        case SCENE_BOTTOM_OF_THE_WELL:
            return Rando::BOTTOM_OF_THE_WELL;
        case SCENE_ICE_CAVERN:
            return Rando::ICE_CAVERN;
        case SCENE_GERUDO_TRAINING_GROUND:
            return Rando::GERUDO_TRAINING_GROUND;
        case SCENE_INSIDE_GANONS_CASTLE:
            return Rando::GANONS_CASTLE;
        default:
            break;
    }
    SPDLOG_ERROR("Missing case for SceneID of {} in GetDungeonKey.", static_cast<int>(scene));
    assert(false);
    return Rando::DEKU_TREE;
}

inline bool is_vanilla() {
    auto scene = areaTable[logic->CurrentRegionKey].scene;
    auto dungeonKey = GetDungeonKey(scene);
    return ctx->GetDungeon(dungeonKey)->IsVanilla();
}

inline bool is_mq() {
    auto scene = areaTable[logic->CurrentRegionKey].scene;
    auto dungeonKey = GetDungeonKey(scene);
    return ctx->GetDungeon(dungeonKey)->IsMQ();
}

inline bool dungeon_is_vanilla(SceneID scene) {
    auto dungeonKey = GetDungeonKey(scene);
    return ctx->GetDungeon(dungeonKey)->IsVanilla();
}

inline bool dungeon_is_mq(SceneID scene) {
    auto dungeonKey = GetDungeonKey(scene);
    return ctx->GetDungeon(dungeonKey)->IsMQ();
}

inline bool any_age(ConditionFnCap condition) {
    return AnyAgeTime(condition);
}

inline bool region_any_age(RandomizerRegion reg, ConditionFnCap condition) {
    return areaTable[reg].AnyAgeTime(condition);
}

inline bool region_reachable_as_child(RandomizerRegion reg) {
    return areaTable[reg].Child();
}

inline bool region_reachable_as_adult(RandomizerRegion reg) {
    return areaTable[reg].Adult();
}

inline bool can_plant_bean(const RandomizerGet bean) {
    return CanPlantBean(bean);
}

inline bool bean_planted(const LogicVal event) {
    return logic->BeanPlanted(event);
}

inline bool can_void() {
    return logic->CanVoid();
}

inline int bottle_count() {
    return logic->BottleCount();
}

inline int ocarina_buttons() {
    return logic->OcarinaButtons();
}

inline bool bombchus_enabled() {
    return logic->BombchusEnabled();
}

inline int effective_health() {
    return logic->EffectiveHealth();
}

inline int hearts() {
    return logic->Health() / 16;
}

inline int health() {
    return logic->Health();
}

inline int stone_count() {
    return logic->StoneCount();
}

inline int fire_timer() {
    return logic->FireTimer();
}

inline int water_timer() {
    return logic->WaterTimer();
}

inline int get_gs_count() {
    return logic->GetGSCount();
}

inline int get_big_poe_count() {
    return logic->BigPoes;
}

inline int check_price(const RandomizerCheck check = RC_UNKNOWN_CHECK) {
    return GetCheckPrice(check);
}

inline bool trial_skipped(TrialKey key) {
    return ctx->GetTrial(key)->IsSkipped();
}

inline bool can_build_rainbow_bridge() {
    return logic->CanBuildRainbowBridge();
}

inline bool small_keys(SceneID scene, int requiredAmount) {
    return logic->SmallKeys(scene, requiredAmount);
}

inline bool can_trigger_gbk() {
    return logic->CanTriggerGBK();
}

inline bool can_trigger_ganons_soul() {
    return logic->CanTriggerGanonsSoul();
}

inline bool can_trigger_wincon() {
    return logic->CanTriggerWincon();
}

struct LogicGuard {
    bool IsChild, IsAdult, AtDay, AtNight;
    LogicGuard() {
        IsChild = logic->IsChild;
        IsAdult = logic->IsAdult;
        AtDay = logic->AtDay;
        AtNight = logic->AtNight;
    }

    ~LogicGuard() {
        logic->IsChild = IsChild;
        logic->IsAdult = IsAdult;
        logic->AtDay = AtDay;
        logic->AtNight = AtNight;
    }
};

inline bool as_age(bool child, bool adult, ConditionFnCap condition) {
    LogicGuard logicGuard;
    logic->IsChild = child;
    logic->IsAdult = adult;
    return condition();
}
