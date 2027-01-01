#include <array>
#include <type_traits>
#include <utility>
#include <spdlog/spdlog.h>

#include "logic.h"
#include "bean_patches.h"
#include "../debugger/performanceTimer.h"
#include "soh/OTRGlobals.h"
#include "randomizer.h"
#include "randomizerEnumStrings.h"
#include "dungeon.h"
#include "SeedContext.h"
#include "randomizer.h"
#include "location_access.h"
#include "logic/generated/soh/functions.gen.h"

extern "C" {
#include "macros.h"
#include "variables.h"
}

extern "C" PlayState* gPlayState;

namespace Rando {

bool Logic::HasItem(RandomizerGet itemName) {
    switch (itemName) {
        case RG_FAIRY_OCARINA:
            return CheckInventory(ITEM_OCARINA_FAIRY, false);
        case RG_OCARINA_OF_TIME:
            return CheckInventory(ITEM_OCARINA_TIME, true);
        case RG_DINS_FIRE:
            return CheckInventory(ITEM_DINS_FIRE, true);
        case RG_FARORES_WIND:
            return CheckInventory(ITEM_FARORES_WIND, true);
        case RG_NAYRUS_LOVE:
            return CheckInventory(ITEM_NAYRUS_LOVE, true);
        case RG_LENS_OF_TRUTH:
            return CheckInventory(ITEM_LENS, true);
        case RG_FAIRY_BOW:
            return CheckInventory(ITEM_BOW, true);
        case RG_MEGATON_HAMMER:
            return CheckInventory(ITEM_HAMMER, true);
        case RG_HOOKSHOT:
            return CheckInventory(ITEM_HOOKSHOT, false);
        case RG_LONGSHOT:
            return CheckInventory(ITEM_LONGSHOT, true);
        case RG_PROGRESSIVE_STICK_UPGRADE:
        case RG_STICKS:
            return CurrentUpgrade(UPG_STICKS);
        case RG_FIRE_ARROWS:
            return CheckInventory(ITEM_ARROW_FIRE, true);
        case RG_ICE_ARROWS:
            return CheckInventory(ITEM_ARROW_ICE, true);
        case RG_LIGHT_ARROWS:
            return CheckInventory(ITEM_ARROW_LIGHT, true);
        case RG_PROGRESSIVE_BOMBCHU_BAG:
        case RG_BOMBCHU_5:
        case RG_BOMBCHU_10:
        case RG_BOMBCHU_20:
            return (BombchusEnabled() &&
                    (Get(LOGIC_BUY_BOMBCHUS) || Get(LOGIC_COULD_PLAY_BOWLING) || Get(LOGIC_CARPET_MERCHANT))) ||
                   CheckInventory(ITEM_BOMBCHU, true);
        case RG_FAIRY_SLINGSHOT:
            return CheckInventory(ITEM_SLINGSHOT, true);
        case RG_BOOMERANG:
            return CheckInventory(ITEM_BOOMERANG, true);
        case RG_PROGRESSIVE_NUT_UPGRADE:
        case RG_NUTS:
            return CurrentUpgrade(UPG_NUTS);
        case RG_MAGIC_BEAN:
            return GetAmmo(ITEM_BEAN) > 0 || CheckInventory(ITEM_BEAN, true);
        case RG_KOKIRI_SWORD:
        case RG_DEKU_SHIELD:
        case RG_GORON_TUNIC:
        case RG_ZORA_TUNIC:
        case RG_HYLIAN_SHIELD:
        case RG_MIRROR_SHIELD:
        case RG_MASTER_SWORD:
        case RG_IRON_BOOTS:
        case RG_HOVER_BOOTS:
            return CheckEquipment(RandoGetToEquipFlag[itemName]);
        case RG_PROGRESSIVE_GORONSWORD:
        case RG_GIANTS_KNIFE:
            // progressive leaves Medigoron replacing broken knives, so the first one has to be found
            return CheckEquipment(EQUIP_FLAG_SWORD_BGS) ||
                   (!ctx->GetOption(RSK_PROGRESSIVE_GORON_SWORD) && Get(LOGIC_MEDIGORON));
        case RG_BIGGORON_SWORD:
            return CheckEquipment(EQUIP_FLAG_SWORD_BGS) && mSaveContext->bgsFlag;
        case RG_GORONS_BRACELET:
            return CurrentUpgrade(UPG_STRENGTH);
        case RG_SILVER_GAUNTLETS:
            return CurrentUpgrade(UPG_STRENGTH) >= 2;
        case RG_GOLDEN_GAUNTLETS:
            return CurrentUpgrade(UPG_STRENGTH) >= 3;
        case RG_PROGRESSIVE_BOMB_BAG:
        case RG_BOMB_BAG:
            return CurrentUpgrade(UPG_BOMB_BAG);
        case RG_MAGIC_SINGLE:
            return GetSaveContext()->magicLevel >= 1 || GetSaveContext()->isMagicAcquired;
            // Songs
        case RG_ZELDAS_LULLABY:
        case RG_EPONAS_SONG:
        case RG_SARIAS_SONG:
        case RG_SUNS_SONG:
        case RG_SONG_OF_TIME:
        case RG_SONG_OF_STORMS:
        case RG_MINUET_OF_FOREST:
        case RG_BOLERO_OF_FIRE:
        case RG_SERENADE_OF_WATER:
        case RG_REQUIEM_OF_SPIRIT:
        case RG_NOCTURNE_OF_SHADOW:
        case RG_PRELUDE_OF_LIGHT:
            // Dungeon Rewards
        case RG_KOKIRI_EMERALD:
        case RG_GORON_RUBY:
        case RG_ZORA_SAPPHIRE:
        case RG_FOREST_MEDALLION:
        case RG_FIRE_MEDALLION:
        case RG_WATER_MEDALLION:
        case RG_SPIRIT_MEDALLION:
        case RG_SHADOW_MEDALLION:
        case RG_LIGHT_MEDALLION:
            // Misc Quest Items
        case RG_STONE_OF_AGONY:
        case RG_GERUDO_MEMBERSHIP_CARD:
            return CheckQuestItem(RandoGetToQuestItem[itemName]);
        case RG_DOUBLE_DEFENSE:
            return GetSaveContext()->isDoubleDefenseAcquired;
            // Masks
        case RG_KEATON_MASK:
            return CheckRandoInf(RAND_INF_CHILD_TRADES_HAS_MASK_KEATON) ||
                   (!ctx->GetOption(RSK_SHUFFLE_MASKS) && Get(LOGIC_CAN_BORROW_MASKS));
        case RG_SKULL_MASK:
            return CheckRandoInf(RAND_INF_CHILD_TRADES_HAS_MASK_SKULL) ||
                   (!ctx->GetOption(RSK_SHUFFLE_MASKS) && Get(LOGIC_CAN_BORROW_MASKS) && Get(LOGIC_SOLD_KEATON_MASK));
        case RG_SPOOKY_MASK:
            return CheckRandoInf(RAND_INF_CHILD_TRADES_HAS_MASK_SPOOKY) ||
                   (!ctx->GetOption(RSK_SHUFFLE_MASKS) && Get(LOGIC_CAN_BORROW_MASKS) && Get(LOGIC_SOLD_SKULL_MASK));
        case RG_BUNNY_HOOD:
            return CheckRandoInf(RAND_INF_CHILD_TRADES_HAS_MASK_BUNNY) ||
                   (!ctx->GetOption(RSK_SHUFFLE_MASKS) && Get(LOGIC_CAN_BORROW_MASKS) && Get(LOGIC_SOLD_SPOOKY_MASK));
        case RG_MASK_OF_TRUTH:
            return CheckRandoInf(RAND_INF_CHILD_TRADES_HAS_MASK_TRUTH) ||
                   (!ctx->GetOption(RSK_SHUFFLE_MASKS) && Get(LOGIC_CAN_BORROW_MASKS) && Get(LOGIC_SOLD_KEATON_MASK) &&
                    Get(LOGIC_SOLD_SKULL_MASK) && Get(LOGIC_SOLD_SPOOKY_MASK) && Get(LOGIC_SOLD_BUNNY_HOOD));
        case RG_POWER_BRACELET:
        case RG_CHILD_WALLET:
        case RG_FISHING_POLE:
        case RG_SCARECROWS_SONG:
        case RG_BRONZE_SCALE:
        case RG_CLIMB:
        case RG_CRAWL:
        case RG_OPEN_CHEST:
        case RG_ZELDAS_LETTER:
        case RG_WEIRD_EGG:
        case RG_GREG_RUPEE:
            // Adult Trade
        case RG_COJIRO:
        case RG_ODD_MUSHROOM:
        case RG_ODD_POTION:
        case RG_POACHERS_SAW:
        case RG_BROKEN_SWORD:
        case RG_PRESCRIPTION:
        case RG_EYEBALL_FROG:
        case RG_EYEDROPS:
        case RG_CLAIM_CHECK:
            // Jabber Nuts
        case RG_SPEAK_DEKU:
        case RG_SPEAK_GERUDO:
        case RG_SPEAK_GORON:
        case RG_SPEAK_HYLIAN:
        case RG_SPEAK_KOKIRI:
        case RG_SPEAK_ZORA:
            // Ocarina Buttons
        case RG_OCARINA_A_BUTTON:
        case RG_OCARINA_C_LEFT_BUTTON:
        case RG_OCARINA_C_RIGHT_BUTTON:
        case RG_OCARINA_C_DOWN_BUTTON:
        case RG_OCARINA_C_UP_BUTTON:
            // Bean Souls
        case RG_DEATH_MOUNTAIN_CRATER_BEAN_SOUL:
        case RG_DEATH_MOUNTAIN_TRAIL_BEAN_SOUL:
        case RG_DESERT_COLOSSUS_BEAN_SOUL:
        case RG_GERUDO_VALLEY_BEAN_SOUL:
        case RG_GRAVEYARD_BEAN_SOUL:
        case RG_KOKIRI_FOREST_BEAN_SOUL:
        case RG_LAKE_HYLIA_BEAN_SOUL:
        case RG_LOST_WOODS_BRIDGE_BEAN_SOUL:
        case RG_LOST_WOODS_BEAN_SOUL:
        case RG_ZORAS_RIVER_BEAN_SOUL:
        case RG_SKELETON_KEY:
        case RG_RUTOS_LETTER:
            return CheckRandoInf(StaticData::RandoGetToRandInf[itemName]);
            // Boss Souls
        case RG_GOHMA_SOUL:
        case RG_KING_DODONGO_SOUL:
        case RG_BARINADE_SOUL:
        case RG_PHANTOM_GANON_SOUL:
        case RG_VOLVAGIA_SOUL:
        case RG_MORPHA_SOUL:
        case RG_BONGO_BONGO_SOUL:
        case RG_TWINROVA_SOUL:
            return !ctx->GetOption(RSK_SHUFFLE_BOSS_SOULS) || CheckRandoInf(StaticData::RandoGetToRandInf[itemName]);
        case RG_GANON_SOUL:
            return ctx->GetOption(RSK_GANONS_SOUL).Is(RO_GANONS_SOUL_STARTWITH) ||
                   CheckRandoInf(StaticData::RandoGetToRandInf[itemName]);
            // Overworld Keys
        case RG_GUARD_HOUSE_KEY:
        case RG_MARKET_BAZAAR_KEY:
        case RG_MARKET_POTION_SHOP_KEY:
        case RG_MASK_SHOP_KEY:
        case RG_MARKET_SHOOTING_GALLERY_KEY:
        case RG_BOMBCHU_BOWLING_KEY:
        case RG_TREASURE_CHEST_GAME_BUILDING_KEY:
        case RG_BOMBCHU_SHOP_KEY:
        case RG_RICHARDS_HOUSE_KEY:
        case RG_ALLEY_HOUSE_KEY:
        case RG_KAK_BAZAAR_KEY:
        case RG_KAK_POTION_SHOP_KEY:
        case RG_BOSS_HOUSE_KEY:
        case RG_GRANNYS_POTION_SHOP_KEY:
        case RG_SKULLTULA_HOUSE_KEY:
        case RG_IMPAS_HOUSE_KEY:
        case RG_WINDMILL_KEY:
        case RG_KAK_SHOOTING_GALLERY_KEY:
        case RG_DAMPES_HUT_KEY:
        case RG_TALONS_HOUSE_KEY:
        case RG_STABLES_KEY:
        case RG_BACK_TOWER_KEY:
        case RG_HYLIA_LAB_KEY:
        case RG_FISHING_HOLE_KEY:
            return !ctx->GetOption(RSK_LOCK_OVERWORLD_DOORS) || HasItem(RG_SKELETON_KEY) ||
                   CheckRandoInf(StaticData::RandoGetToRandInf[itemName]);
            // Boss Keys
        case RG_FOREST_TEMPLE_BOSS_KEY:
        case RG_FIRE_TEMPLE_BOSS_KEY:
        case RG_WATER_TEMPLE_BOSS_KEY:
        case RG_SPIRIT_TEMPLE_BOSS_KEY:
        case RG_SHADOW_TEMPLE_BOSS_KEY:
        case RG_GANONS_CASTLE_BOSS_KEY:
            return CheckDungeonItem(DUNGEON_KEY_BOSS, RandoGetToDungeonScene[itemName]);
            // Maps
        case RG_DEKU_TREE_MAP:
        case RG_DODONGOS_CAVERN_MAP:
        case RG_JABU_JABUS_BELLY_MAP:
        case RG_FOREST_TEMPLE_MAP:
        case RG_FIRE_TEMPLE_MAP:
        case RG_WATER_TEMPLE_MAP:
        case RG_SPIRIT_TEMPLE_MAP:
        case RG_SHADOW_TEMPLE_MAP:
        case RG_BOTTOM_OF_THE_WELL_MAP:
        case RG_ICE_CAVERN_MAP:
            return CheckDungeonItem(DUNGEON_MAP, RandoGetToDungeonScene[itemName]);
            // Compasses
        case RG_DEKU_TREE_COMPASS:
        case RG_DODONGOS_CAVERN_COMPASS:
        case RG_JABU_JABUS_BELLY_COMPASS:
        case RG_FOREST_TEMPLE_COMPASS:
        case RG_FIRE_TEMPLE_COMPASS:
        case RG_WATER_TEMPLE_COMPASS:
        case RG_SPIRIT_TEMPLE_COMPASS:
        case RG_SHADOW_TEMPLE_COMPASS:
        case RG_BOTTOM_OF_THE_WELL_COMPASS:
        case RG_ICE_CAVERN_COMPASS:
            return CheckDungeonItem(DUNGEON_COMPASS, RandoGetToDungeonScene[itemName]);
            // Wallets
        case RG_ADULT_WALLET:
            return CurrentUpgrade(UPG_WALLET) >= 1;
        case RG_GIANT_WALLET:
            return CurrentUpgrade(UPG_WALLET) >= 2;
        case RG_TYCOON_WALLET:
            return CurrentUpgrade(UPG_WALLET) >= 3;
            // Scales
        case RG_SILVER_SCALE:
            return CurrentUpgrade(UPG_SCALE) >= 1;
        case RG_GOLDEN_SCALE:
            return CurrentUpgrade(UPG_SCALE) >= 2;
            // Silver Rupees
        case RG_SHADOW_SILVER_BLADES:
        case RG_SHADOW_SILVER_PIT:
        case RG_SHADOW_SILVER_SPIKES:
        case RG_SPIRIT_SILVER_CHILD:
        case RG_SPIRIT_SILVER_SUN:
        case RG_SPIRIT_SILVER_BOULDERS:
        case RG_BOTW_SILVER:
        case RG_ICE_CAVERN_SILVER_BLADES:
        case RG_ICE_CAVERN_SILVER_BLOCK:
        case RG_GTG_SILVER_SLOPE:
        case RG_GTG_SILVER_LAVA:
        case RG_GTG_SILVER_WATER:
        case RG_GANONS_CASTLE_SILVER_LIGHT:
        case RG_GANONS_CASTLE_SILVER_FOREST:
        case RG_GANONS_CASTLE_SILVER_FIRE:
        case RG_GANONS_CASTLE_SILVER_SPIRIT:
        case RG_DODONGOS_CAVERN_MQ_SILVER:
        case RG_SHADOW_MQ_SILVER_INVISIBLE_BLADES:
        case RG_SPIRIT_MQ_SILVER_LOBBY:
        case RG_SPIRIT_MQ_SILVER_BIG_WALL:
        case RG_GANONS_CASTLE_MQ_SILVER_WATER:
        case RG_GANONS_CASTLE_MQ_SILVER_SHADOW: {
            if (!ctx->GetOption(RSK_SHUFFLE_SILVER)) {
                return Get((LogicVal)(LOGIC_SHADOW_SILVER_BLADES + (itemName - RG_SHADOW_SILVER_BLADES)));
            } else if (ctx->GetOption(RSK_SHUFFLE_SILVER).Is(RO_SHUFFLE_SILVER_STARTWITH)) {
                return true;
            } else {
                s8 field = *Randomizer::SilverFieldFromSaveContext(mSaveContext, itemName);
                return field >= Randomizer::SilverTotal(itemName);
            }
        }
            // Trade Items
        case RG_POCKET_EGG:
            return CheckRandoInf(RAND_INF_ADULT_TRADES_HAS_POCKET_EGG) ||
                   CheckRandoInf(RAND_INF_ADULT_TRADES_HAS_POCKET_CUCCO);
        case RG_BOTTLE_WITH_BIG_POE:
        case RG_BOTTLE_WITH_BLUE_FIRE:
        case RG_BOTTLE_WITH_BLUE_POTION:
        case RG_BOTTLE_WITH_BUGS:
        case RG_BOTTLE_WITH_FAIRY:
        case RG_BOTTLE_WITH_FISH:
        case RG_BOTTLE_WITH_GREEN_POTION:
        case RG_BOTTLE_WITH_MILK:
        case RG_BOTTLE_WITH_POE:
        case RG_BOTTLE_WITH_RED_POTION:
        case RG_EMPTY_BOTTLE:
            return BottleCount() != 0;
        default:
            break;
    }
    SPDLOG_ERROR("HasItem reached `return false;`. Missing case for RandomizerGet of {}", itemName);
    assert(false);
    return false;
}

/* based on sRestrictionFlags in z_parameter.c */
bool Logic::ItemUseAllowed(RandomizerGet itemName) {
    switch (itemName) {
        case RG_KOKIRI_SWORD:
        case RG_MASTER_SWORD:
        case RG_PROGRESSIVE_GORONSWORD:
        case RG_GIANTS_KNIFE:
        case RG_BIGGORON_SWORD:
            return BAllowed();
        case RG_DEKU_SHIELD:
        case RG_HYLIAN_SHIELD:
        case RG_MIRROR_SHIELD:
        case RG_GORON_TUNIC:
        case RG_ZORA_TUNIC:
        case RG_IRON_BOOTS:
        case RG_HOVER_BOOTS:
        case RG_MAGIC_SINGLE:
        case RG_SILVER_GAUNTLETS:
        case RG_GOLDEN_GAUNTLETS:
        case RG_ZELDAS_LULLABY:
        case RG_EPONAS_SONG:
        case RG_PRELUDE_OF_LIGHT:
        case RG_SARIAS_SONG:
        case RG_SONG_OF_TIME:
        case RG_BOLERO_OF_FIRE:
        case RG_REQUIEM_OF_SPIRIT:
        case RG_SONG_OF_STORMS:
        case RG_MINUET_OF_FOREST:
        case RG_SERENADE_OF_WATER:
        case RG_NOCTURNE_OF_SHADOW:
        case RG_CRAWL:
            return true;
        default:
            break;
    }

    // hacky fix for underwater sections TODO this properly with a flag in regions
    if (CurrentRegionKey == RR_LH_LAB_UNDERWATER) {
        return itemName == RG_HOOKSHOT || itemName == RG_LONGSHOT;
    }

    switch (RegionTable(CurrentRegionKey)->scene) {
        case SCENE_DEKU_TREE:
        case SCENE_DODONGOS_CAVERN:
        case SCENE_JABU_JABU:
        case SCENE_FOREST_TEMPLE:
        case SCENE_FIRE_TEMPLE:
        case SCENE_WATER_TEMPLE:
        case SCENE_SPIRIT_TEMPLE:
        case SCENE_SHADOW_TEMPLE:
        case SCENE_BOTTOM_OF_THE_WELL:
        case SCENE_ICE_CAVERN:
        case SCENE_ID_MAX:
            return true;
        case SCENE_HYRULE_FIELD:
        case SCENE_GANONS_TOWER:
        case SCENE_GERUDO_TRAINING_GROUND:
        case SCENE_THIEVES_HIDEOUT:
        case SCENE_INSIDE_GANONS_CASTLE:
        case SCENE_GREAT_FAIRYS_FOUNTAIN_MAGIC:
        case SCENE_FAIRYS_FOUNTAIN:
        case SCENE_GREAT_FAIRYS_FOUNTAIN_SPELLS:
        case SCENE_GROTTOS:
        case SCENE_GRAVE_WITH_FAIRYS_FOUNTAIN:
        case SCENE_REDEAD_GRAVE:
        case SCENE_ROYAL_FAMILYS_TOMB:
        case SCENE_KAKARIKO_VILLAGE:
        case SCENE_GRAVEYARD:
        case SCENE_ZORAS_RIVER:
        case SCENE_KOKIRI_FOREST:
        case SCENE_SACRED_FOREST_MEADOW:
        case SCENE_LAKE_HYLIA:
        case SCENE_ZORAS_DOMAIN:
        case SCENE_ZORAS_FOUNTAIN:
        case SCENE_GERUDO_VALLEY:
        case SCENE_LOST_WOODS:
        case SCENE_DESERT_COLOSSUS:
        case SCENE_GERUDOS_FORTRESS:
        case SCENE_HAUNTED_WASTELAND:
        case SCENE_HYRULE_CASTLE:
        case SCENE_DEATH_MOUNTAIN_TRAIL:
        case SCENE_DEATH_MOUNTAIN_CRATER:
        case SCENE_GORON_CITY:
        case SCENE_LON_LON_RANCH:
        case SCENE_OUTSIDE_GANONS_CASTLE:
            return !(itemName == RG_FARORES_WIND);
        case SCENE_GANONS_TOWER_COLLAPSE_INTERIOR:
        case SCENE_INSIDE_GANONS_CASTLE_COLLAPSE:
        case SCENE_GANONS_TOWER_COLLAPSE_EXTERIOR:
            return !(itemName == RG_FARORES_WIND || itemName == RG_FAIRY_OCARINA || itemName == RG_OCARINA_OF_TIME);
        case SCENE_CASTLE_COURTYARD_ZELDA:
            return !(StaticData::restrictSpells.contains(itemName) || itemName == RG_FAIRY_OCARINA ||
                     itemName == RG_OCARINA_OF_TIME);
        case SCENE_DEKU_TREE_BOSS:
        case SCENE_DODONGOS_CAVERN_BOSS:
        case SCENE_JABU_JABU_BOSS:
        case SCENE_FOREST_TEMPLE_BOSS:
        case SCENE_FIRE_TEMPLE_BOSS:
        case SCENE_WATER_TEMPLE_BOSS:
        case SCENE_SPIRIT_TEMPLE_BOSS:
        case SCENE_SHADOW_TEMPLE_BOSS:
        case SCENE_GANONDORF_BOSS:
        case SCENE_GANON_BOSS:
            return !(StaticData::restrictTrade.contains(itemName) || itemName == RG_FARORES_WIND ||
                     itemName == RG_FAIRY_OCARINA || itemName == RG_OCARINA_OF_TIME);
        case SCENE_WINDMILL_AND_DAMPES_GRAVE:
            return !(StaticData::restrictSpells.contains(itemName));
        case SCENE_MARKET_GUARD_HOUSE:
            return !(StaticData::restrictSpells.contains(itemName) || itemName == RG_HOOKSHOT ||
                     itemName == RG_LONGSHOT);
        case SCENE_MARKET_ENTRANCE_DAY: // test
        case SCENE_MARKET_ENTRANCE_NIGHT:
        case SCENE_MARKET_ENTRANCE_RUINS:
        case SCENE_BACK_ALLEY_DAY:
        case SCENE_BACK_ALLEY_NIGHT:
        case SCENE_MARKET_DAY:
        case SCENE_MARKET_NIGHT:
        case SCENE_MARKET_RUINS:
        case SCENE_TEMPLE_OF_TIME_EXTERIOR_DAY:
        case SCENE_TEMPLE_OF_TIME_EXTERIOR_NIGHT:
        case SCENE_TEMPLE_OF_TIME_EXTERIOR_RUINS:
        case SCENE_KNOW_IT_ALL_BROS_HOUSE:
        case SCENE_TWINS_HOUSE:
        case SCENE_MIDOS_HOUSE:
        case SCENE_SARIAS_HOUSE:
        case SCENE_KAKARIKO_CENTER_GUEST_HOUSE:
        case SCENE_BACK_ALLEY_HOUSE:
        case SCENE_BAZAAR:
        case SCENE_KOKIRI_SHOP:
        case SCENE_GORON_SHOP:
        case SCENE_ZORA_SHOP:
        case SCENE_POTION_SHOP_KAKARIKO:
        case SCENE_BOMBCHU_SHOP:
        case SCENE_HAPPY_MASK_SHOP:
        case SCENE_LINKS_HOUSE:
        case SCENE_DOG_LADY_HOUSE:
        case SCENE_STABLE:
        case SCENE_IMPAS_HOUSE:
        case SCENE_LAKESIDE_LABORATORY:
        case SCENE_CARPENTERS_TENT:
        case SCENE_GRAVEKEEPERS_HUT:
        case SCENE_TEMPLE_OF_TIME:
        case SCENE_LON_LON_BUILDINGS:
        case SCENE_HOUSE_OF_SKULLTULA:
            return StaticData::allowBottleMaskTrade.contains(itemName) || itemName == RG_FAIRY_OCARINA ||
                   itemName == RG_OCARINA_OF_TIME;
        case SCENE_TREASURE_BOX_SHOP:
            return StaticData::allowBottleMaskTrade.contains(itemName) || itemName == RG_LENS_OF_TRUTH;
        case SCENE_POTION_SHOP_GRANNY:
            return StaticData::allowBottleMaskTrade.contains(itemName);
        case SCENE_SHOOTING_GALLERY:
        case SCENE_CASTLE_COURTYARD_GUARDS_DAY:
        case SCENE_CASTLE_COURTYARD_GUARDS_NIGHT:
        case SCENE_BOMBCHU_BOWLING_ALLEY:
            return StaticData::allowMasks.contains(itemName);
        case SCENE_FISHING_POND:
            return itemName == RG_FISHING_POLE;
        default:
            SPDLOG_INFO("ItemUseAllowed reached `default` with item {} in Scene {}.", itemName,
                        static_cast<uint32_t>(RegionTable(CurrentRegionKey)->scene));
            return true;
    }
}

bool Logic::BAllowed() {
    // hacky fix for underwater sections TODO this properly with a flag in regions
    if (CurrentRegionKey == RR_LH_LAB_UNDERWATER) {
        return false;
    }

    switch (RegionTable(CurrentRegionKey)->scene) {
        case SCENE_TREASURE_BOX_SHOP:
        case SCENE_KNOW_IT_ALL_BROS_HOUSE:
        case SCENE_TWINS_HOUSE:
        case SCENE_MIDOS_HOUSE:
        case SCENE_SARIAS_HOUSE:
        case SCENE_KAKARIKO_CENTER_GUEST_HOUSE:
        case SCENE_BACK_ALLEY_HOUSE:
        case SCENE_BAZAAR:
        case SCENE_KOKIRI_SHOP:
        case SCENE_GORON_SHOP:
        case SCENE_ZORA_SHOP:
        case SCENE_POTION_SHOP_KAKARIKO:
        case SCENE_BOMBCHU_SHOP:
        case SCENE_HAPPY_MASK_SHOP:
        case SCENE_LINKS_HOUSE:
        case SCENE_DOG_LADY_HOUSE:
        case SCENE_STABLE:
        case SCENE_IMPAS_HOUSE:
        case SCENE_LAKESIDE_LABORATORY:
        case SCENE_CARPENTERS_TENT:
        case SCENE_GRAVEKEEPERS_HUT:
        case SCENE_SHOOTING_GALLERY:
        case SCENE_BOMBCHU_BOWLING_ALLEY:
        case SCENE_POTION_SHOP_GRANNY:
        case SCENE_CASTLE_COURTYARD_GUARDS_DAY:
        case SCENE_CASTLE_COURTYARD_GUARDS_NIGHT:
        case SCENE_FISHING_POND:
            return false;
        default:
            return true;
    }
}

bool Logic::CanOpenLargeChest() {
    return CheckRandoInf(RAND_INF_CAN_OPEN_LARGE_CHEST);
}

bool Logic::BeanPlanted(LogicVal beanEvent) {
    // rely on Get, rest is to track bean being planted out of logic
    if (Get(beanEvent)) {
        return true;
    }

    // if we don't have the bean soul, the bean isn't really planted.
    if (!HasItem(static_cast<RandomizerGet>(beanEvent - LOGIC_PLANT_DEATH_MOUNTAIN_CRATER_BEAN +
                                            RG_DEATH_MOUNTAIN_CRATER_BEAN_SOUL))) {
        return false;
    }

    const BeanPatch* patch = FindBeanPatch(beanEvent);
    if (patch == nullptr) {
        assert(false);
        return false;
    }

    // Get the swch value for the scene
    uint32_t swch;
    if (gPlayState != nullptr && gPlayState->sceneNum == patch->scene) {
        swch = gPlayState->actorCtx.flags.swch;
    } else {
        swch = GetSaveContext()->sceneFlags[patch->scene].swch;
    }

    return swch >> patch->swchFlag & 1;
}

/* Water level has 7 events that govern its logic.
 * LOGIC_WATER_LOW, LOGIC_WATER_MIDDLE say that the player for sure can set the water to this level
 * the COULD varients of these 2, as well as LOGIC_WATER_HIGH instead check for if using those emblems would be possible
 * if the player had a specific water level and ZL
 * - LOGIC_WATER_COULD_LOW checks if the water level could be set low with water agnostic access
 * - LOGIC_WATER_COULD_MIDDLE checks if the water level could be set mid if it was set to low
 * - LOGIC_WATER_HIGH checks if the water level could be set high with water agnostic access,
 *   HIGH is the default, so we don't need to check if we can really set it, only that we could reset it if it was
 * changed out of logic
 *
 * Extending from these 3, LOGIC_WATER_COULD_LOW_FROM_HIGH and LOGIC_WATER_COULD_HIGH_FROM_MID tell us if we can move
 * from 1 level to the next, without us first having to confirm we can always do the preceding level first. These allow
 * us to check for conditions where we can complete a water level loop and reach any level from any level before we know
 * for sure we have real access. MIDDLE_EMBLEM always requires low water, so FROM_LOW is implied in
 * LOGIC_WATER_COULD_MIDDLE.
 *
 * These exist because we can deduce we have access from knowing we always have access to a water level, and can then
 * change it as needed
 */
Logic::Logic() {
}

uint8_t Logic::BottleCount() {
    uint8_t count = 0;
    for (int i = SLOT_BOTTLE_1; i <= SLOT_BOTTLE_4; i++) {
        uint8_t item = GetSaveContext()->inventory.items[i];
        switch (item) {
            case ITEM_LETTER_RUTO:
                if (Get(LOGIC_DELIVER_RUTOS_LETTER)) {
                    count++;
                }
                break;
            case ITEM_BIG_POE:
                if (Get(LOGIC_CAN_EMPTY_BIG_POES)) {
                    count++;
                }
                break;
            case ITEM_NONE:
                break;
            default:
                count++;
                break;
        }
    }
    return count;
}

uint8_t Logic::OcarinaButtons() {
    return HasItem(RG_OCARINA_A_BUTTON) + HasItem(RG_OCARINA_C_LEFT_BUTTON) + HasItem(RG_OCARINA_C_RIGHT_BUTTON) +
           HasItem(RG_OCARINA_C_UP_BUTTON) + HasItem(RG_OCARINA_C_DOWN_BUTTON);
}

bool Logic::BombchusEnabled() {
    return ctx->GetOption(RSK_BOMBCHU_BAG).IsNot(RO_BOMBCHU_BAG_NONE) ? CheckInventory(ITEM_BOMBCHU, true)
                                                                      : HasItem(RG_BOMB_BAG);
}

// With the shop shield/tunic gate enabled, a shop slot selling a shield/tunic is considered not-for-sale
// in logic until the matching item has been found in the world (which sets its RandomizerInf). Shop slots
// are randomized, so this keys off the item actually placed in the slot rather than a fixed location.
bool Logic::ShopItemNotForSale(RandomizerCheck loc) {
    if (ctx->GetOption(RSK_SHOP_SHIELDS_AND_TUNICS_ONLY_REFILL).IsNot(RO_GENERIC_ON) ||
        StaticData::GetLocation(loc)->GetRCType() != RCTYPE_SHOP) {
        return false;
    }
    switch (ctx->GetItemLocation(loc)->GetPlacedRandomizerGet()) {
        case RG_BUY_DEKU_SHIELD:
            return !CheckRandoInf(RAND_INF_HAS_FOUND_DEKU_SHIELD);
        case RG_BUY_HYLIAN_SHIELD:
            return !CheckRandoInf(RAND_INF_HAS_FOUND_HYLIAN_SHIELD);
        case RG_BUY_GORON_TUNIC:
            return !CheckRandoInf(RAND_INF_HAS_FOUND_GORON_TUNIC);
        case RG_BUY_ZORA_TUNIC:
            return !CheckRandoInf(RAND_INF_HAS_FOUND_ZORA_TUNIC);
        default:
            return false;
    }
}

// Our health pool in OoT health units (16 per heart). Environmental damage, such as the hot/cold and
// underwater timers, is subtracted from health directly, so it ignores the multiplier and double defense
uint16_t Logic::Health() {
    return GetSaveContext()->healthCapacity;
}

// Our health pool in OoT health units (16 per heart), scaled by how much damage taking a hit costs us
uint16_t Logic::EffectiveHealth() {
    uint8_t Multiplier = ctx->GetOption(RSK_DAMAGE_MULTIPLIER).Get();
    // any damage at all is lethal on OHKO
    if (Multiplier >= RO_DAMAGE_MULTIPLIER_OHKO) {
        return 1;
    }
    // Double defense halves the damage we take, which is the same as doubling the health it has to chew through.
    // The extra shift up cancels out the -1 in the multiplier's exponent.
    uint32_t health = Health() << (1 + HasItem(RG_DOUBLE_DEFENSE));
    // round up, as damage that leaves us on exactly 0 health still kills
    return (health + (1 << Multiplier) - 1) >> Multiplier;
}

uint8_t Logic::DungeonCount() {
    if (CalculatingAvailableChecks) {
        return CheckEventChkInf(EVENTCHKINF_USED_DEKU_TREE_BLUE_WARP) +
               CheckEventChkInf(EVENTCHKINF_USED_DODONGOS_CAVERN_BLUE_WARP) +
               CheckEventChkInf(EVENTCHKINF_USED_JABU_JABUS_BELLY_BLUE_WARP) +
               CheckEventChkInf(EVENTCHKINF_USED_FOREST_TEMPLE_BLUE_WARP) +
               CheckEventChkInf(EVENTCHKINF_USED_FIRE_TEMPLE_BLUE_WARP) +
               CheckEventChkInf(EVENTCHKINF_USED_WATER_TEMPLE_BLUE_WARP) +
               CheckRandoInf(RAND_INF_DUNGEONS_DONE_SPIRIT_TEMPLE) +
               CheckRandoInf(RAND_INF_DUNGEONS_DONE_SHADOW_TEMPLE);
    } else {
        return Get(LOGIC_DEKU_TREE_CLEAR) + Get(LOGIC_DODONGOS_CAVERN_CLEAR) + Get(LOGIC_JABU_JABUS_BELLY_CLEAR) +
               Get(LOGIC_FOREST_TEMPLE_CLEAR) + Get(LOGIC_FIRE_TEMPLE_CLEAR) + Get(LOGIC_WATER_TEMPLE_CLEAR) +
               Get(LOGIC_SPIRIT_TEMPLE_CLEAR) + Get(LOGIC_SHADOW_TEMPLE_CLEAR);
    }
}

uint8_t Logic::StoneCount() {
    return HasItem(RG_KOKIRI_EMERALD) + HasItem(RG_GORON_RUBY) + HasItem(RG_ZORA_SAPPHIRE);
}

uint8_t Logic::MedallionCount() {
    return HasItem(RG_FOREST_MEDALLION) + HasItem(RG_FIRE_MEDALLION) + HasItem(RG_WATER_MEDALLION) +
           HasItem(RG_SPIRIT_MEDALLION) + HasItem(RG_SHADOW_MEDALLION) + HasItem(RG_LIGHT_MEDALLION);
}

uint16_t Logic::FireTimer() {
    if (can_use(RG_GORON_TUNIC)) {
        return UINT16_MAX;
    }
    return ctx->GetTrickOption(RT_FEWER_TUNIC_REQUIREMENTS) ? Health() / 2 : 0;
}

// Tunic is not required if you are using irons to do something that a simple gold scale dive could do, and you are not
// in water temple. (ceiling swimming and long walks through water do not count)
uint16_t Logic::WaterTimer() {
    if (can_use(RG_ZORA_TUNIC)) {
        return UINT16_MAX;
    }
    return ctx->GetTrickOption(RT_FEWER_TUNIC_REQUIREMENTS) ? Health() / 2 : 0;
}

// Voiding out, be it swimming too far or falling in a pit, costs a heart.
// Void damage skips damage multiplier, but double defense still halves it & OHKO still kills.
bool Logic::CanVoid() {
    if (HasItem(RG_BOTTLE_WITH_FAIRY)) {
        return true;
    }
    if (ctx->GetOption(RSK_DAMAGE_MULTIPLIER).Is(RO_DAMAGE_MULTIPLIER_OHKO)) {
        return false;
    }
    return Health() > (FULL_HEART_HEALTH >> (HasItem(RG_DOUBLE_DEFENSE) ? 1 : 0));
}

bool Logic::CanBuildRainbowBridge() {
    return ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_ALWAYS_OPEN) ||
           (ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_VANILLA) && HasItem(RG_SHADOW_MEDALLION) &&
            HasItem(RG_SPIRIT_MEDALLION) && can_use(RG_LIGHT_ARROWS)) ||
           (ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_STONES) &&
            StoneCount() + (HasItem(RG_GREG_RUPEE) && ctx->GetOption(RSK_BRIDGE_OPTIONS).Is(RO_BRIDGE_GREG_REWARD)) >=
                ctx->GetOption(RSK_RAINBOW_BRIDGE_STONE_COUNT).Get()) ||
           (ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_MEDALLIONS) &&
            MedallionCount() +
                    (HasItem(RG_GREG_RUPEE) && ctx->GetOption(RSK_BRIDGE_OPTIONS).Is(RO_BRIDGE_GREG_REWARD)) >=
                ctx->GetOption(RSK_RAINBOW_BRIDGE_MEDALLION_COUNT).Get()) ||
           (ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_DUNGEON_REWARDS) &&
            StoneCount() + MedallionCount() +
                    (HasItem(RG_GREG_RUPEE) && ctx->GetOption(RSK_BRIDGE_OPTIONS).Is(RO_BRIDGE_GREG_REWARD)) >=
                ctx->GetOption(RSK_RAINBOW_BRIDGE_REWARD_COUNT).Get()) ||
           (ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_DUNGEONS) &&
            DungeonCount() + (HasItem(RG_GREG_RUPEE) && ctx->GetOption(RSK_BRIDGE_OPTIONS).Is(RO_BRIDGE_GREG_REWARD)) >=
                ctx->GetOption(RSK_RAINBOW_BRIDGE_DUNGEON_COUNT).Get()) ||
           (ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_TOKENS) &&
            GetGSCount() >= ctx->GetOption(RSK_RAINBOW_BRIDGE_TOKEN_COUNT).Get()) ||
           (ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_TRIFORCE_PIECES) &&
            GetTriforcePieceCount() >= ctx->GetOption(RSK_RAINBOW_BRIDGE_TRIFORCE_COUNT).Get()) ||
           (ctx->GetOption(RSK_RAINBOW_BRIDGE).Is(RO_BRIDGE_GREG) && HasItem(RG_GREG_RUPEE));
}

bool Logic::CanTriggerGBK() {
    switch (ctx->GBKCondition()) {
        case RO_CHECK_TRIGGER_STONES:
            return StoneCount() +
                       (HasItem(RG_GREG_RUPEE) && ctx->GetOption(RSK_GBK_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_GBK_STONE_COUNT).Get();
        case RO_CHECK_TRIGGER_MEDALLIONS:
            return MedallionCount() +
                       (HasItem(RG_GREG_RUPEE) && ctx->GetOption(RSK_GBK_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_GBK_MEDALLION_COUNT).Get();
        case RO_CHECK_TRIGGER_REWARDS:
            return StoneCount() + MedallionCount() +
                       (HasItem(RG_GREG_RUPEE) && ctx->GetOption(RSK_GBK_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_GBK_REWARD_COUNT).Get();
        case RO_CHECK_TRIGGER_DUNGEONS:
            return DungeonCount() +
                       (HasItem(RG_GREG_RUPEE) && ctx->GetOption(RSK_GBK_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_GBK_DUNGEON_COUNT).Get();
        case RO_CHECK_TRIGGER_TOKENS:
            return GetGSCount() >= ctx->GetOption(RSK_GBK_TOKEN_COUNT).Get();
        case RO_CHECK_TRIGGER_TRIFORCE_PIECES:
            return GetTriforcePieceCount() >= ctx->GetOption(RSK_GBK_TRIFORCE_COUNT).Get();
        default:
            return false;
    }
}

bool Logic::CanTriggerGanonsSoul() {
    switch (ctx->GanonsSoulCondition()) {
        case RO_CHECK_TRIGGER_STONES:
            return StoneCount() + (HasItem(RG_GREG_RUPEE) &&
                                   ctx->GetOption(RSK_GANONS_SOUL_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_GANONS_SOUL_STONE_COUNT).Get();
        case RO_CHECK_TRIGGER_MEDALLIONS:
            return MedallionCount() + (HasItem(RG_GREG_RUPEE) &&
                                       ctx->GetOption(RSK_GANONS_SOUL_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_GANONS_SOUL_MEDALLION_COUNT).Get();
        case RO_CHECK_TRIGGER_REWARDS:
            return StoneCount() + MedallionCount() +
                       (HasItem(RG_GREG_RUPEE) &&
                        ctx->GetOption(RSK_GANONS_SOUL_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_GANONS_SOUL_REWARD_COUNT).Get();
        case RO_CHECK_TRIGGER_DUNGEONS:
            return DungeonCount() + (HasItem(RG_GREG_RUPEE) &&
                                     ctx->GetOption(RSK_GANONS_SOUL_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_GANONS_SOUL_DUNGEON_COUNT).Get();
        case RO_CHECK_TRIGGER_TOKENS:
            return GetGSCount() >= ctx->GetOption(RSK_GANONS_SOUL_TOKEN_COUNT).Get();
        case RO_CHECK_TRIGGER_TRIFORCE_PIECES:
            return GetTriforcePieceCount() >= ctx->GetOption(RSK_GANONS_SOUL_TRIFORCE_COUNT).Get();
        default:
            return false;
    }
}

bool Logic::CanTriggerWincon() {
    switch (ctx->WinCondition()) {
        case RO_WINCON_STONES:
            return StoneCount() + (HasItem(RG_GREG_RUPEE) &&
                                   ctx->GetOption(RSK_WINCON_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_WINCON_STONE_COUNT).Get();
        case RO_WINCON_MEDALLIONS:
            return MedallionCount() + (HasItem(RG_GREG_RUPEE) &&
                                       ctx->GetOption(RSK_WINCON_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_WINCON_MEDALLION_COUNT).Get();
        case RO_WINCON_REWARDS:
            return StoneCount() + MedallionCount() +
                       (HasItem(RG_GREG_RUPEE) &&
                        ctx->GetOption(RSK_WINCON_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_WINCON_REWARD_COUNT).Get();
        case RO_WINCON_DUNGEONS:
            return DungeonCount() + (HasItem(RG_GREG_RUPEE) &&
                                     ctx->GetOption(RSK_WINCON_OPTIONS).Is(RO_CHECK_TRIGGER_GREG_REWARD)) >=
                   ctx->GetOption(RSK_WINCON_DUNGEON_COUNT).Get();
        case RO_WINCON_TOKENS:
            return GetGSCount() >= ctx->GetOption(RSK_WINCON_TOKEN_COUNT).Get();
        case RO_WINCON_TRIFORCE_PIECES:
            return GetTriforcePieceCount() >= ctx->GetOption(RSK_WINCON_TRIFORCE_COUNT).Get();
        default:
            return false;
    }
}

bool Logic::SmallKeys(SceneID scene, uint8_t requiredAmount) {
    if (HasItem(RG_SKELETON_KEY)) {
        return true;
    }
    return GetSmallKeyCount(scene) >= requiredAmount;
}

// Lookup tables indexed by RandomizerGet. Items not listed get the fill value.
template <typename T, size_t N>
static constexpr std::array<T, RG_MAX> ToRandoGetArray(const std::pair<RandomizerGet, T> (&pairs)[N],
                                                       std::type_identity_t<T> fill = T{}) {
    std::array<T, RG_MAX> array{};
    array.fill(fill);
    for (const auto& [randoGet, value] : pairs) {
        array[randoGet] = value;
    }
    return array;
}

static constexpr std::pair<RandomizerGet, uint32_t> equipFlagTable[] = {
    { RG_KOKIRI_SWORD, EQUIP_FLAG_SWORD_KOKIRI },       { RG_MASTER_SWORD, EQUIP_FLAG_SWORD_MASTER },
    { RG_GIANTS_KNIFE, EQUIP_FLAG_SWORD_BGS },          { RG_BIGGORON_SWORD, EQUIP_FLAG_SWORD_BGS },
    { RG_DEKU_SHIELD, EQUIP_FLAG_SHIELD_DEKU },         { RG_HYLIAN_SHIELD, EQUIP_FLAG_SHIELD_HYLIAN },
    { RG_MIRROR_SHIELD, EQUIP_FLAG_SHIELD_MIRROR },     { RG_GORON_TUNIC, EQUIP_FLAG_TUNIC_GORON },
    { RG_ZORA_TUNIC, EQUIP_FLAG_TUNIC_ZORA },           { RG_BUY_DEKU_SHIELD, EQUIP_FLAG_SHIELD_DEKU },
    { RG_BUY_HYLIAN_SHIELD, EQUIP_FLAG_SHIELD_HYLIAN }, { RG_BUY_GORON_TUNIC, EQUIP_FLAG_TUNIC_GORON },
    { RG_BUY_ZORA_TUNIC, EQUIP_FLAG_TUNIC_ZORA },       { RG_IRON_BOOTS, EQUIP_FLAG_BOOTS_IRON },
    { RG_HOVER_BOOTS, EQUIP_FLAG_BOOTS_HOVER }
};
const std::array<uint32_t, RG_MAX> Logic::RandoGetToEquipFlag = ToRandoGetArray(equipFlagTable);

static constexpr std::pair<RandomizerGet, uint32_t> randInfTable[] = {
    { RG_BRONZE_SCALE, RAND_INF_CAN_SWIM },
    { RG_POWER_BRACELET, RAND_INF_CAN_GRAB },
    { RG_ZELDAS_LETTER, RAND_INF_ZELDAS_LETTER },
    { RG_CLIMB, RAND_INF_CAN_CLIMB },
    { RG_CRAWL, RAND_INF_CAN_CRAWL },
    { RG_OPEN_CHEST, RAND_INF_CAN_OPEN_CHEST },
    { RG_CHILD_WALLET, RAND_INF_HAS_WALLET },
    { RG_QUIVER_INF, RAND_INF_HAS_INFINITE_QUIVER },
    { RG_BOMB_BAG_INF, RAND_INF_HAS_INFINITE_BOMB_BAG },
    { RG_BULLET_BAG_INF, RAND_INF_HAS_INFINITE_BULLET_BAG },
    { RG_STICK_UPGRADE_INF, RAND_INF_HAS_INFINITE_STICK_UPGRADE },
    { RG_NUT_UPGRADE_INF, RAND_INF_HAS_INFINITE_NUT_UPGRADE },
    { RG_MAGIC_INF, RAND_INF_HAS_INFINITE_MAGIC_METER },
    { RG_BOMBCHU_INF, RAND_INF_HAS_INFINITE_BOMBCHUS },
    { RG_WALLET_INF, RAND_INF_HAS_INFINITE_MONEY },
    { RG_WEIRD_EGG, RAND_INF_WEIRD_EGG },
    { RG_COJIRO, RAND_INF_ADULT_TRADES_HAS_COJIRO },
    { RG_ODD_MUSHROOM, RAND_INF_ADULT_TRADES_HAS_ODD_MUSHROOM },
    { RG_ODD_POTION, RAND_INF_ADULT_TRADES_HAS_ODD_POTION },
    { RG_POACHERS_SAW, RAND_INF_ADULT_TRADES_HAS_SAW },
    { RG_BROKEN_SWORD, RAND_INF_ADULT_TRADES_HAS_SWORD_BROKEN },
    { RG_PRESCRIPTION, RAND_INF_ADULT_TRADES_HAS_PRESCRIPTION },
    { RG_EYEBALL_FROG, RAND_INF_ADULT_TRADES_HAS_FROG },
    { RG_EYEDROPS, RAND_INF_ADULT_TRADES_HAS_EYEDROPS },
    { RG_CLAIM_CHECK, RAND_INF_ADULT_TRADES_HAS_CLAIM_CHECK },
    { RG_RUTOS_LETTER, RAND_INF_OBTAINED_RUTOS_LETTER },
    { RG_DEATH_MOUNTAIN_CRATER_BEAN_SOUL, RAND_INF_DEATH_MOUNTAIN_CRATER_BEAN_SOUL },
    { RG_DEATH_MOUNTAIN_TRAIL_BEAN_SOUL, RAND_INF_DEATH_MOUNTAIN_TRAIL_BEAN_SOUL },
    { RG_DESERT_COLOSSUS_BEAN_SOUL, RAND_INF_DESERT_COLOSSUS_BEAN_SOUL },
    { RG_GERUDO_VALLEY_BEAN_SOUL, RAND_INF_GERUDO_VALLEY_BEAN_SOUL },
    { RG_GRAVEYARD_BEAN_SOUL, RAND_INF_GRAVEYARD_BEAN_SOUL },
    { RG_KOKIRI_FOREST_BEAN_SOUL, RAND_INF_KOKIRI_FOREST_BEAN_SOUL },
    { RG_LAKE_HYLIA_BEAN_SOUL, RAND_INF_LAKE_HYLIA_BEAN_SOUL },
    { RG_LOST_WOODS_BRIDGE_BEAN_SOUL, RAND_INF_LOST_WOODS_BRIDGE_BEAN_SOUL },
    { RG_LOST_WOODS_BEAN_SOUL, RAND_INF_LOST_WOODS_BEAN_SOUL },
    { RG_ZORAS_RIVER_BEAN_SOUL, RAND_INF_ZORAS_RIVER_BEAN_SOUL },
    { RG_GOHMA_SOUL, RAND_INF_GOHMA_SOUL },
    { RG_KING_DODONGO_SOUL, RAND_INF_KING_DODONGO_SOUL },
    { RG_BARINADE_SOUL, RAND_INF_BARINADE_SOUL },
    { RG_PHANTOM_GANON_SOUL, RAND_INF_PHANTOM_GANON_SOUL },
    { RG_VOLVAGIA_SOUL, RAND_INF_VOLVAGIA_SOUL },
    { RG_MORPHA_SOUL, RAND_INF_MORPHA_SOUL },
    { RG_BONGO_BONGO_SOUL, RAND_INF_BONGO_BONGO_SOUL },
    { RG_TWINROVA_SOUL, RAND_INF_TWINROVA_SOUL },
    { RG_GANON_SOUL, RAND_INF_GANON_SOUL },
    { RG_OCARINA_A_BUTTON, RAND_INF_HAS_OCARINA_A },
    { RG_OCARINA_C_UP_BUTTON, RAND_INF_HAS_OCARINA_C_UP },
    { RG_OCARINA_C_DOWN_BUTTON, RAND_INF_HAS_OCARINA_C_DOWN },
    { RG_OCARINA_C_LEFT_BUTTON, RAND_INF_HAS_OCARINA_C_LEFT },
    { RG_OCARINA_C_RIGHT_BUTTON, RAND_INF_HAS_OCARINA_C_RIGHT },
    { RG_KEATON_MASK, RAND_INF_CHILD_TRADES_HAS_MASK_KEATON },
    { RG_SKULL_MASK, RAND_INF_CHILD_TRADES_HAS_MASK_SKULL },
    { RG_SPOOKY_MASK, RAND_INF_CHILD_TRADES_HAS_MASK_SPOOKY },
    { RG_BUNNY_HOOD, RAND_INF_CHILD_TRADES_HAS_MASK_BUNNY },
    { RG_GORON_MASK, RAND_INF_CHILD_TRADES_HAS_MASK_GORON },
    { RG_ZORA_MASK, RAND_INF_CHILD_TRADES_HAS_MASK_ZORA },
    { RG_GERUDO_MASK, RAND_INF_CHILD_TRADES_HAS_MASK_GERUDO },
    { RG_MASK_OF_TRUTH, RAND_INF_CHILD_TRADES_HAS_MASK_TRUTH },
    { RG_SKELETON_KEY, RAND_INF_HAS_SKELETON_KEY },
    { RG_GREG_RUPEE, RAND_INF_GREG_FOUND },
    { RG_SPEAK_DEKU, RAND_INF_CAN_SPEAK_DEKU },
    { RG_SPEAK_GERUDO, RAND_INF_CAN_SPEAK_GERUDO },
    { RG_SPEAK_GORON, RAND_INF_CAN_SPEAK_GORON },
    { RG_SPEAK_HYLIAN, RAND_INF_CAN_SPEAK_HYLIAN },
    { RG_SPEAK_KOKIRI, RAND_INF_CAN_SPEAK_KOKIRI },
    { RG_SPEAK_ZORA, RAND_INF_CAN_SPEAK_ZORA },
    { RG_FISHING_POLE, RAND_INF_FISHING_POLE_FOUND },
    { RG_SCARECROWS_SONG, RAND_INF_HAS_SCARECROWS_SONG },
    { RG_GUARD_HOUSE_KEY, RAND_INF_GUARD_HOUSE_KEY_OBTAINED },
    { RG_MARKET_BAZAAR_KEY, RAND_INF_MARKET_BAZAAR_KEY_OBTAINED },
    { RG_MARKET_POTION_SHOP_KEY, RAND_INF_MARKET_POTION_SHOP_KEY_OBTAINED },
    { RG_MASK_SHOP_KEY, RAND_INF_MASK_SHOP_KEY_OBTAINED },
    { RG_MARKET_SHOOTING_GALLERY_KEY, RAND_INF_MARKET_SHOOTING_GALLERY_KEY_OBTAINED },
    { RG_BOMBCHU_BOWLING_KEY, RAND_INF_BOMBCHU_BOWLING_KEY_OBTAINED },
    { RG_TREASURE_CHEST_GAME_BUILDING_KEY, RAND_INF_TREASURE_CHEST_GAME_BUILDING_KEY_OBTAINED },
    { RG_BOMBCHU_SHOP_KEY, RAND_INF_BOMBCHU_SHOP_KEY_OBTAINED },
    { RG_RICHARDS_HOUSE_KEY, RAND_INF_RICHARDS_HOUSE_KEY_OBTAINED },
    { RG_ALLEY_HOUSE_KEY, RAND_INF_ALLEY_HOUSE_KEY_OBTAINED },
    { RG_KAK_BAZAAR_KEY, RAND_INF_KAK_BAZAAR_KEY_OBTAINED },
    { RG_KAK_POTION_SHOP_KEY, RAND_INF_KAK_POTION_SHOP_KEY_OBTAINED },
    { RG_BOSS_HOUSE_KEY, RAND_INF_BOSS_HOUSE_KEY_OBTAINED },
    { RG_GRANNYS_POTION_SHOP_KEY, RAND_INF_GRANNYS_POTION_SHOP_KEY_OBTAINED },
    { RG_SKULLTULA_HOUSE_KEY, RAND_INF_SKULLTULA_HOUSE_KEY_OBTAINED },
    { RG_IMPAS_HOUSE_KEY, RAND_INF_IMPAS_HOUSE_KEY_OBTAINED },
    { RG_WINDMILL_KEY, RAND_INF_WINDMILL_KEY_OBTAINED },
    { RG_KAK_SHOOTING_GALLERY_KEY, RAND_INF_KAK_SHOOTING_GALLERY_KEY_OBTAINED },
    { RG_DAMPES_HUT_KEY, RAND_INF_DAMPES_HUT_KEY_OBTAINED },
    { RG_TALONS_HOUSE_KEY, RAND_INF_TALONS_HOUSE_KEY_OBTAINED },
    { RG_STABLES_KEY, RAND_INF_STABLES_KEY_OBTAINED },
    { RG_BACK_TOWER_KEY, RAND_INF_BACK_TOWER_KEY_OBTAINED },
    { RG_HYLIA_LAB_KEY, RAND_INF_HYLIA_LAB_KEY_OBTAINED },
    { RG_FISHING_HOLE_KEY, RAND_INF_FISHING_HOLE_KEY_OBTAINED },
};
const std::array<uint32_t, RG_MAX> StaticData::RandoGetToRandInf = ToRandoGetArray(randInfTable, RAND_INF_MAX);

static constexpr std::pair<RandomizerGet, SceneID> dungeonSceneTable[] = {
    { RG_FOREST_TEMPLE_SMALL_KEY, SCENE_FOREST_TEMPLE },
    { RG_FIRE_TEMPLE_SMALL_KEY, SCENE_FIRE_TEMPLE },
    { RG_WATER_TEMPLE_SMALL_KEY, SCENE_WATER_TEMPLE },
    { RG_SPIRIT_TEMPLE_SMALL_KEY, SCENE_SPIRIT_TEMPLE },
    { RG_SHADOW_TEMPLE_SMALL_KEY, SCENE_SHADOW_TEMPLE },
    { RG_BOTTOM_OF_THE_WELL_SMALL_KEY, SCENE_BOTTOM_OF_THE_WELL },
    { RG_GERUDO_TRAINING_GROUND_SMALL_KEY, SCENE_GERUDO_TRAINING_GROUND },
    { RG_GERUDO_FORTRESS_SMALL_KEY, SCENE_THIEVES_HIDEOUT },
    { RG_GANONS_CASTLE_SMALL_KEY, SCENE_INSIDE_GANONS_CASTLE },
    { RG_FOREST_TEMPLE_KEY_RING, SCENE_FOREST_TEMPLE },
    { RG_FIRE_TEMPLE_KEY_RING, SCENE_FIRE_TEMPLE },
    { RG_WATER_TEMPLE_KEY_RING, SCENE_WATER_TEMPLE },
    { RG_SPIRIT_TEMPLE_KEY_RING, SCENE_SPIRIT_TEMPLE },
    { RG_SHADOW_TEMPLE_KEY_RING, SCENE_SHADOW_TEMPLE },
    { RG_BOTTOM_OF_THE_WELL_KEY_RING, SCENE_BOTTOM_OF_THE_WELL },
    { RG_GERUDO_TRAINING_GROUND_KEY_RING, SCENE_GERUDO_TRAINING_GROUND },
    { RG_GERUDO_FORTRESS_KEY_RING, SCENE_THIEVES_HIDEOUT },
    { RG_GANONS_CASTLE_KEY_RING, SCENE_INSIDE_GANONS_CASTLE },
    { RG_FOREST_TEMPLE_BOSS_KEY, SCENE_FOREST_TEMPLE },
    { RG_FIRE_TEMPLE_BOSS_KEY, SCENE_FIRE_TEMPLE },
    { RG_WATER_TEMPLE_BOSS_KEY, SCENE_WATER_TEMPLE },
    { RG_SPIRIT_TEMPLE_BOSS_KEY, SCENE_SPIRIT_TEMPLE },
    { RG_SHADOW_TEMPLE_BOSS_KEY, SCENE_SHADOW_TEMPLE },
    { RG_GANONS_CASTLE_BOSS_KEY, SCENE_INSIDE_GANONS_CASTLE },
    { RG_DEKU_TREE_MAP, SCENE_DEKU_TREE },
    { RG_DODONGOS_CAVERN_MAP, SCENE_DODONGOS_CAVERN },
    { RG_JABU_JABUS_BELLY_MAP, SCENE_JABU_JABU },
    { RG_FOREST_TEMPLE_MAP, SCENE_FOREST_TEMPLE },
    { RG_FIRE_TEMPLE_MAP, SCENE_FIRE_TEMPLE },
    { RG_WATER_TEMPLE_MAP, SCENE_WATER_TEMPLE },
    { RG_SPIRIT_TEMPLE_MAP, SCENE_SPIRIT_TEMPLE },
    { RG_SHADOW_TEMPLE_MAP, SCENE_SHADOW_TEMPLE },
    { RG_BOTTOM_OF_THE_WELL_MAP, SCENE_BOTTOM_OF_THE_WELL },
    { RG_ICE_CAVERN_MAP, SCENE_ICE_CAVERN },
    { RG_DEKU_TREE_COMPASS, SCENE_DEKU_TREE },
    { RG_DODONGOS_CAVERN_COMPASS, SCENE_DODONGOS_CAVERN },
    { RG_JABU_JABUS_BELLY_COMPASS, SCENE_JABU_JABU },
    { RG_FOREST_TEMPLE_COMPASS, SCENE_FOREST_TEMPLE },
    { RG_FIRE_TEMPLE_COMPASS, SCENE_FIRE_TEMPLE },
    { RG_WATER_TEMPLE_COMPASS, SCENE_WATER_TEMPLE },
    { RG_SPIRIT_TEMPLE_COMPASS, SCENE_SPIRIT_TEMPLE },
    { RG_SHADOW_TEMPLE_COMPASS, SCENE_SHADOW_TEMPLE },
    { RG_BOTTOM_OF_THE_WELL_COMPASS, SCENE_BOTTOM_OF_THE_WELL },
    { RG_ICE_CAVERN_COMPASS, SCENE_ICE_CAVERN },
    { RG_TREASURE_GAME_SMALL_KEY, SCENE_TREASURE_BOX_SHOP },
    { RG_TREASURE_GAME_KEY_RING, SCENE_TREASURE_BOX_SHOP }
};
const std::array<SceneID, RG_MAX> Logic::RandoGetToDungeonScene = ToRandoGetArray(dungeonSceneTable, SCENE_ID_MAX);

static constexpr std::pair<RandomizerGet, uint32_t> questItemTable[] = {
    { RG_FOREST_MEDALLION, QUEST_MEDALLION_FOREST },
    { RG_FIRE_MEDALLION, QUEST_MEDALLION_FIRE },
    { RG_WATER_MEDALLION, QUEST_MEDALLION_WATER },
    { RG_SPIRIT_MEDALLION, QUEST_MEDALLION_SPIRIT },
    { RG_SHADOW_MEDALLION, QUEST_MEDALLION_SHADOW },
    { RG_LIGHT_MEDALLION, QUEST_MEDALLION_LIGHT },
    { RG_MINUET_OF_FOREST, QUEST_SONG_MINUET },
    { RG_BOLERO_OF_FIRE, QUEST_SONG_BOLERO },
    { RG_SERENADE_OF_WATER, QUEST_SONG_SERENADE },
    { RG_REQUIEM_OF_SPIRIT, QUEST_SONG_REQUIEM },
    { RG_NOCTURNE_OF_SHADOW, QUEST_SONG_NOCTURNE },
    { RG_PRELUDE_OF_LIGHT, QUEST_SONG_PRELUDE },
    { RG_ZELDAS_LULLABY, QUEST_SONG_LULLABY },
    { RG_EPONAS_SONG, QUEST_SONG_EPONA },
    { RG_SARIAS_SONG, QUEST_SONG_SARIA },
    { RG_SUNS_SONG, QUEST_SONG_SUN },
    { RG_SONG_OF_TIME, QUEST_SONG_TIME },
    { RG_SONG_OF_STORMS, QUEST_SONG_STORMS },
    { RG_KOKIRI_EMERALD, QUEST_KOKIRI_EMERALD },
    { RG_GORON_RUBY, QUEST_GORON_RUBY },
    { RG_ZORA_SAPPHIRE, QUEST_ZORA_SAPPHIRE },
    { RG_STONE_OF_AGONY, QUEST_STONE_OF_AGONY },
    { RG_GERUDO_MEMBERSHIP_CARD, QUEST_GERUDO_CARD },
};
const std::array<uint32_t, RG_MAX> Logic::RandoGetToQuestItem = ToRandoGetArray(questItemTable);

std::map<uint32_t, uint32_t> BottleRandomizerGetToItemID = {
    { RG_BOTTLE_WITH_RED_POTION, ITEM_POTION_RED },
    { RG_BOTTLE_WITH_GREEN_POTION, ITEM_POTION_GREEN },
    { RG_BOTTLE_WITH_BLUE_POTION, ITEM_POTION_BLUE },
    { RG_BOTTLE_WITH_FAIRY, ITEM_FAIRY },
    { RG_BOTTLE_WITH_FISH, ITEM_FISH },
    { RG_BOTTLE_WITH_BLUE_FIRE, ITEM_BLUE_FIRE },
    { RG_BOTTLE_WITH_BUGS, ITEM_BUG },
    { RG_BOTTLE_WITH_POE, ITEM_POE },
    { RG_BOTTLE_WITH_BIG_POE, ITEM_BIG_POE },
};

uint32_t HookshotLookup[3] = { ITEM_NONE, ITEM_HOOKSHOT, ITEM_LONGSHOT };
uint32_t OcarinaLookup[3] = { ITEM_NONE, ITEM_OCARINA_FAIRY, ITEM_OCARINA_TIME };

std::set<RandomizerGet> StaticData::restrictFW = { RG_FARORES_WIND };

std::set<RandomizerGet> StaticData::restrictSpells = { RG_FARORES_WIND, RG_DINS_FIRE, RG_NAYRUS_LOVE };

std::set<RandomizerGet> StaticData::restrictTrade = {
    RG_POCKET_EGG,   RG_COJIRO,       RG_ODD_MUSHROOM, RG_ODD_POTION, RG_POACHERS_SAW,
    RG_BROKEN_SWORD, RG_PRESCRIPTION, RG_EYEBALL_FROG, RG_EYEDROPS,   RG_CLAIM_CHECK,
};

std::set<RandomizerGet> StaticData::allowMasks = {
    RG_KEATON_MASK, RG_SKULL_MASK,  RG_SPOOKY_MASK,   RG_BUNNY_HOOD, RG_GORON_MASK,
    RG_ZORA_MASK,   RG_GERUDO_MASK, RG_MASK_OF_TRUTH, RG_WEIRD_EGG,  RG_ZELDAS_LETTER,
};

std::set<RandomizerGet> StaticData::allowBottleMaskTrade = { RG_KEATON_MASK,
                                                             RG_SKULL_MASK,
                                                             RG_SPOOKY_MASK,
                                                             RG_BUNNY_HOOD,
                                                             RG_GORON_MASK,
                                                             RG_ZORA_MASK,
                                                             RG_GERUDO_MASK,
                                                             RG_MASK_OF_TRUTH,
                                                             RG_WEIRD_EGG,
                                                             RG_ZELDAS_LETTER,
                                                             RG_POCKET_EGG,
                                                             RG_COJIRO,
                                                             RG_ODD_MUSHROOM,
                                                             RG_ODD_POTION,
                                                             RG_POACHERS_SAW,
                                                             RG_BROKEN_SWORD,
                                                             RG_PRESCRIPTION,
                                                             RG_EYEBALL_FROG,
                                                             RG_EYEDROPS,
                                                             RG_CLAIM_CHECK,
                                                             RG_EMPTY_BOTTLE,
                                                             RG_BOTTLE_WITH_MILK,
                                                             RG_BOTTLE_WITH_RED_POTION,
                                                             RG_BOTTLE_WITH_GREEN_POTION,
                                                             RG_BOTTLE_WITH_BLUE_POTION,
                                                             RG_BOTTLE_WITH_FAIRY,
                                                             RG_BOTTLE_WITH_FISH,
                                                             RG_BOTTLE_WITH_BLUE_FIRE,
                                                             RG_BOTTLE_WITH_BUGS,
                                                             RG_BOTTLE_WITH_POE,
                                                             RG_RUTOS_LETTER,
                                                             RG_BOTTLE_WITH_BIG_POE };

void Logic::ApplyItemEffect(Item& item, bool state) {
    auto randoGet = item.GetRandomizerGet();
    const uint16_t objectId = item.GetGIEntry()->objectId;
    if (objectId == OBJECT_GI_STICK) {
        SetInventory(ITEM_STICK, (!state ? ITEM_NONE : ITEM_STICK));
    }
    if (objectId == OBJECT_GI_NUTS) {
        SetInventory(ITEM_NUT, (!state ? ITEM_NONE : ITEM_NUT));
    }
    switch (item.GetItemType()) {
        case ITEMTYPE_ITEM: {
            switch (randoGet) {
                case RG_STONE_OF_AGONY:
                case RG_GERUDO_MEMBERSHIP_CARD:
                    SetQuestItem(RandoGetToQuestItem[randoGet], state);
                    break;
                case RG_WEIRD_EGG:
                    SetRandoInf(RAND_INF_WEIRD_EGG, state);
                    break;
                case RG_ZELDAS_LETTER:
                    SetRandoInf(RAND_INF_ZELDAS_LETTER, state);
                    break;
                case RG_DOUBLE_DEFENSE:
                    mSaveContext->isDoubleDefenseAcquired = state;
                    break;
                case RG_POCKET_EGG:
                    SetRandoInf(RAND_INF_ADULT_TRADES_HAS_POCKET_EGG, state);
                    break;
                case RG_COJIRO:
                case RG_ODD_MUSHROOM:
                case RG_ODD_POTION:
                case RG_POACHERS_SAW:
                case RG_BROKEN_SWORD:
                case RG_PRESCRIPTION:
                case RG_EYEBALL_FROG:
                case RG_EYEDROPS:
                case RG_CLAIM_CHECK:
                    SetRandoInf(randoGet - RG_COJIRO + RAND_INF_ADULT_TRADES_HAS_COJIRO, state);
                    break;
                case RG_CLIMB:
                    SetRandoInf(RAND_INF_CAN_CLIMB, state);
                    break;
                case RG_CRAWL:
                    SetRandoInf(RAND_INF_CAN_CRAWL, state);
                    break;
                case RG_OPEN_CHEST:
                    if (ctx->GetOption(RSK_SHUFFLE_OPEN_CHEST).Is(RO_OPEN_CHEST_PROGRESSIVE)) {
                        if (state ? CheckRandoInf(RAND_INF_CAN_OPEN_CHEST)
                                  : CheckRandoInf(RAND_INF_CAN_OPEN_LARGE_CHEST)) {
                            SetRandoInf(RAND_INF_CAN_OPEN_LARGE_CHEST, state);
                        } else {
                            SetRandoInf(RAND_INF_CAN_OPEN_CHEST, state);
                        }
                    } else {
                        SetRandoInf(RAND_INF_CAN_OPEN_CHEST, state);
                        SetRandoInf(RAND_INF_CAN_OPEN_LARGE_CHEST, state);
                    }
                    break;
                case RG_PROGRESSIVE_HOOKSHOT: {
                    uint8_t i;
                    for (i = 0; i < 3; i++) {
                        if (CurrentInventory(ITEM_HOOKSHOT) == HookshotLookup[i]) {
                            break;
                        }
                    }
                    auto newItem = i + (!state ? -1 : 1);
                    if (newItem < 0) {
                        newItem = 0;
                    } else if (newItem > 2) {
                        newItem = 2;
                    }
                    SetInventory(ITEM_HOOKSHOT, HookshotLookup[newItem]);
                } break;
                case RG_PROGRESSIVE_STRENGTH: {
                    auto currentLevel = CurrentUpgrade(UPG_STRENGTH);
                    if (!CheckRandoInf(RAND_INF_CAN_GRAB) && state) {
                        SetRandoInf(RAND_INF_CAN_GRAB, true);
                    } else if (currentLevel == 0 && !state) {
                        SetRandoInf(RAND_INF_CAN_GRAB, false);
                    } else {
                        auto newLevel = currentLevel + (!state ? -1 : 1);
                        SetUpgrade(UPG_STRENGTH, newLevel);
                    }
                } break;
                case RG_PROGRESSIVE_BOMB_BAG: {
                    auto realGI = item.GetGIEntry();
                    if (realGI->itemId == RG_BOMB_BAG_INF && realGI->modIndex == MOD_RANDOMIZER) {
                        SetRandoInf(RAND_INF_HAS_INFINITE_BOMB_BAG, true);
                        break;
                    }
                    auto currentLevel = CurrentUpgrade(UPG_BOMB_BAG);
                    auto newLevel = currentLevel + (!state ? -1 : 1);
                    if (currentLevel == 0 && state || currentLevel == 1 && !state) {
                        SetInventory(ITEM_BOMB, (!state ? ITEM_NONE : ITEM_BOMB));
                    }
                    SetUpgrade(UPG_BOMB_BAG, newLevel);
                } break;
                case RG_PROGRESSIVE_BOW: {
                    auto realGI = item.GetGIEntry();
                    if (realGI->itemId == RG_QUIVER_INF && realGI->modIndex == MOD_RANDOMIZER) {
                        SetRandoInf(RAND_INF_HAS_INFINITE_QUIVER, true);
                        break;
                    }
                    auto currentLevel = CurrentUpgrade(UPG_QUIVER);
                    auto newLevel = currentLevel + (!state ? -1 : 1);
                    if (currentLevel == 0 && state || currentLevel == 1 && !state) {
                        SetInventory(ITEM_BOW, (!state ? ITEM_NONE : ITEM_BOW));
                    }
                    SetUpgrade(UPG_QUIVER, newLevel);
                } break;
                case RG_PROGRESSIVE_SLINGSHOT: {
                    auto realGI = item.GetGIEntry();
                    if (realGI->itemId == RG_BULLET_BAG_INF && realGI->modIndex == MOD_RANDOMIZER) {
                        SetRandoInf(RAND_INF_HAS_INFINITE_BULLET_BAG, true);
                        break;
                    }
                    auto currentLevel = CurrentUpgrade(UPG_BULLET_BAG);
                    auto newLevel = currentLevel + (!state ? -1 : 1);
                    if (currentLevel == 0 && state || currentLevel == 1 && !state) {
                        SetInventory(ITEM_SLINGSHOT, (!state ? ITEM_NONE : ITEM_SLINGSHOT));
                    }
                    SetUpgrade(UPG_BULLET_BAG, newLevel);
                } break;
                case RG_PROGRESSIVE_WALLET: {
                    auto realGI = item.GetGIEntry();
                    if (realGI->itemId == RG_WALLET_INF && realGI->modIndex == MOD_RANDOMIZER) {
                        SetRandoInf(RAND_INF_HAS_INFINITE_MONEY, true);
                        break;
                    }
                    auto currentLevel = CurrentUpgrade(UPG_WALLET);
                    if (!CheckRandoInf(RAND_INF_HAS_WALLET) && state) {
                        SetRandoInf(RAND_INF_HAS_WALLET, true);
                    } else if (currentLevel == 0 && !state) {
                        SetRandoInf(RAND_INF_HAS_WALLET, false);
                    } else {
                        auto newLevel = currentLevel + (!state ? -1 : 1);
                        SetUpgrade(UPG_WALLET, newLevel);
                    }
                } break;
                case RG_PROGRESSIVE_SCALE: {
                    auto currentLevel = CurrentUpgrade(UPG_SCALE);
                    if (!CheckRandoInf(RAND_INF_CAN_SWIM) && state) {
                        SetRandoInf(RAND_INF_CAN_SWIM, true);
                    } else if (currentLevel == 0 && !state) {
                        SetRandoInf(RAND_INF_CAN_SWIM, false);
                    } else {
                        auto newLevel = currentLevel + (!state ? -1 : 1);
                        SetUpgrade(UPG_SCALE, newLevel);
                    }
                } break;
                case RG_PROGRESSIVE_NUT_UPGRADE: {
                    auto realGI = item.GetGIEntry();
                    if (realGI->itemId == RG_NUT_UPGRADE_INF && realGI->modIndex == MOD_RANDOMIZER) {
                        SetRandoInf(RAND_INF_HAS_INFINITE_NUT_UPGRADE, true);
                        break;
                    }
                    auto currentLevel = CurrentUpgrade(UPG_NUTS);
                    auto newLevel = currentLevel + (!state ? -1 : 1);
                    if (currentLevel == 0 && state || currentLevel == 1 && !state) {
                        SetInventory(ITEM_NUT, (!state ? ITEM_NONE : ITEM_NUT));
                    }
                    SetUpgrade(UPG_NUTS, newLevel);
                } break;
                case RG_PROGRESSIVE_STICK_UPGRADE: {
                    auto realGI = item.GetGIEntry();
                    if (realGI->itemId == RG_STICK_UPGRADE_INF && realGI->modIndex == MOD_RANDOMIZER) {
                        SetRandoInf(RAND_INF_HAS_INFINITE_STICK_UPGRADE, true);
                        break;
                    }
                    auto currentLevel = CurrentUpgrade(UPG_STICKS);
                    auto newLevel = currentLevel + (!state ? -1 : 1);
                    if (currentLevel == 0 && state || currentLevel == 1 && !state) {
                        SetInventory(ITEM_STICK, (!state ? ITEM_NONE : ITEM_STICK));
                    }
                    SetUpgrade(UPG_STICKS, newLevel);
                } break;
                case RG_PROGRESSIVE_BOMBCHU_BAG: {
                    auto realGI = item.GetGIEntry();
                    if (realGI->itemId == RG_BOMBCHU_INF && realGI->modIndex == MOD_RANDOMIZER) {
                        SetRandoInf(RAND_INF_HAS_INFINITE_BOMBCHUS, true);
                        break;
                    }
                    SetInventory(ITEM_BOMBCHU, (!state ? ITEM_NONE : ITEM_BOMBCHU));
                } break;
                case RG_PROGRESSIVE_GORONSWORD:
                    if (state ? CheckEquipment(EQUIP_FLAG_SWORD_BGS) : mSaveContext->bgsFlag) {
                        mSaveContext->bgsFlag = state;
                    } else if (state) {
                        mSaveContext->inventory.equipment |= EQUIP_FLAG_SWORD_BGS;
                    } else {
                        mSaveContext->inventory.equipment &= ~EQUIP_FLAG_SWORD_BGS;
                    }
                    break;
                case RG_PROGRESSIVE_MAGIC_METER: {
                    auto realGI = item.GetGIEntry();
                    if (realGI->itemId == RG_MAGIC_INF && realGI->modIndex == MOD_RANDOMIZER) {
                        SetRandoInf(RAND_INF_HAS_INFINITE_MAGIC_METER, true);
                        break;
                    }
                    mSaveContext->magicLevel += (!state ? -1 : 1);
                } break;
                case RG_PROGRESSIVE_OCARINA: {
                    int32_t i;
                    for (i = 0; i < 3; i++) {
                        if (CurrentInventory(ITEM_OCARINA_FAIRY) == OcarinaLookup[i]) {
                            break;
                        }
                    }
                    i += (!state ? -1 : 1);
                    if (i < 0) {
                        i = 0;
                    } else if (i > 2) {
                        i = 2;
                    }
                    SetInventory(ITEM_OCARINA_FAIRY, OcarinaLookup[i]);
                } break;
                case RG_HEART_CONTAINER:
                    mSaveContext->healthCapacity += (!state ? -16 : 16);
                    break;
                case RG_PIECE_OF_HEART:
                    mSaveContext->healthCapacity += (!state ? -4 : 4);
                    break;
                case RG_BOOMERANG:
                case RG_LENS_OF_TRUTH:
                case RG_MEGATON_HAMMER:
                case RG_DINS_FIRE:
                case RG_FARORES_WIND:
                case RG_NAYRUS_LOVE:
                case RG_FIRE_ARROWS:
                case RG_ICE_ARROWS:
                case RG_LIGHT_ARROWS:
                    SetInventory(item.GetGIEntry()->itemId, (!state ? (uint16_t)ITEM_NONE : item.GetGIEntry()->itemId));
                    break;
                case RG_MAGIC_BEAN:
                case RG_MAGIC_BEAN_PACK: {
                    auto change = (item.GetRandomizerGet() == RG_MAGIC_BEAN ? 1 : 10);
                    auto current = GetAmmo(ITEM_BEAN);
                    SetAmmo(ITEM_BEAN, current + (!state ? -change : change));
                } break;
                case RG_EMPTY_BOTTLE:
                case RG_BOTTLE_WITH_MILK:
                case RG_BOTTLE_WITH_RED_POTION:
                case RG_BOTTLE_WITH_GREEN_POTION:
                case RG_BOTTLE_WITH_BLUE_POTION:
                case RG_BOTTLE_WITH_FAIRY:
                case RG_BOTTLE_WITH_FISH:
                case RG_BOTTLE_WITH_BLUE_FIRE:
                case RG_BOTTLE_WITH_BUGS:
                case RG_BOTTLE_WITH_POE:
                case RG_BOTTLE_WITH_BIG_POE: {
                    uint8_t slot = SLOT_BOTTLE_1;
                    while (slot != SLOT_BOTTLE_4) {
                        if (mSaveContext->inventory.items[slot] == ITEM_NONE) {
                            break;
                        }
                        slot++;
                    }
                    uint16_t itemId = item.GetGIEntry()->itemId;
                    if (BottleRandomizerGetToItemID.contains(randoGet)) {
                        itemId = BottleRandomizerGetToItemID[randoGet];
                    }
                    if (randoGet == RG_BOTTLE_WITH_BIG_POE) {
                        BigPoes++;
                    }
                    mSaveContext->inventory.items[slot] = static_cast<uint8_t>(itemId);
                } break;
                case RG_RUTOS_LETTER:
                    SetRandoInf(RAND_INF_OBTAINED_RUTOS_LETTER, state);
                    break;
                case RG_DEATH_MOUNTAIN_CRATER_BEAN_SOUL:
                case RG_DEATH_MOUNTAIN_TRAIL_BEAN_SOUL:
                case RG_DESERT_COLOSSUS_BEAN_SOUL:
                case RG_GERUDO_VALLEY_BEAN_SOUL:
                case RG_GRAVEYARD_BEAN_SOUL:
                case RG_KOKIRI_FOREST_BEAN_SOUL:
                case RG_LAKE_HYLIA_BEAN_SOUL:
                case RG_LOST_WOODS_BRIDGE_BEAN_SOUL:
                case RG_LOST_WOODS_BEAN_SOUL:
                case RG_ZORAS_RIVER_BEAN_SOUL:
                case RG_GOHMA_SOUL:
                case RG_KING_DODONGO_SOUL:
                case RG_BARINADE_SOUL:
                case RG_PHANTOM_GANON_SOUL:
                case RG_VOLVAGIA_SOUL:
                case RG_MORPHA_SOUL:
                case RG_BONGO_BONGO_SOUL:
                case RG_TWINROVA_SOUL:
                case RG_GANON_SOUL:
                case RG_OCARINA_A_BUTTON:
                case RG_OCARINA_C_UP_BUTTON:
                case RG_OCARINA_C_DOWN_BUTTON:
                case RG_OCARINA_C_LEFT_BUTTON:
                case RG_OCARINA_C_RIGHT_BUTTON:
                case RG_KEATON_MASK:
                case RG_SKULL_MASK:
                case RG_SPOOKY_MASK:
                case RG_BUNNY_HOOD:
                case RG_GORON_MASK:
                case RG_ZORA_MASK:
                case RG_GERUDO_MASK:
                case RG_MASK_OF_TRUTH:
                case RG_GREG_RUPEE:
                case RG_SPEAK_DEKU:
                case RG_SPEAK_GERUDO:
                case RG_SPEAK_GORON:
                case RG_SPEAK_HYLIAN:
                case RG_SPEAK_KOKIRI:
                case RG_SPEAK_ZORA:
                case RG_FISHING_POLE:
                case RG_SCARECROWS_SONG:
                case RG_GUARD_HOUSE_KEY:
                case RG_MARKET_BAZAAR_KEY:
                case RG_MARKET_POTION_SHOP_KEY:
                case RG_MASK_SHOP_KEY:
                case RG_MARKET_SHOOTING_GALLERY_KEY:
                case RG_BOMBCHU_BOWLING_KEY:
                case RG_TREASURE_CHEST_GAME_BUILDING_KEY:
                case RG_BOMBCHU_SHOP_KEY:
                case RG_RICHARDS_HOUSE_KEY:
                case RG_ALLEY_HOUSE_KEY:
                case RG_KAK_BAZAAR_KEY:
                case RG_KAK_POTION_SHOP_KEY:
                case RG_BOSS_HOUSE_KEY:
                case RG_GRANNYS_POTION_SHOP_KEY:
                case RG_SKULLTULA_HOUSE_KEY:
                case RG_IMPAS_HOUSE_KEY:
                case RG_WINDMILL_KEY:
                case RG_KAK_SHOOTING_GALLERY_KEY:
                case RG_DAMPES_HUT_KEY:
                case RG_TALONS_HOUSE_KEY:
                case RG_STABLES_KEY:
                case RG_BACK_TOWER_KEY:
                case RG_HYLIA_LAB_KEY:
                case RG_FISHING_HOLE_KEY:
                    SetRandoInf(StaticData::RandoGetToRandInf[randoGet], state);
                    break;
                case RG_TRIFORCE_PIECE:
                    mSaveContext->ship.quest.data.randomizer.triforcePiecesCollected += (!state ? -1 : 1);
                    break;
                case RG_BOMBCHU_5:
                case RG_BOMBCHU_10:
                case RG_BOMBCHU_20:
                    if (ctx->GetOption(RSK_BOMBCHU_BAG).Is(RO_BOMBCHU_BAG_NONE)) {
                        SetInventory(ITEM_BOMBCHU, (!state ? ITEM_NONE : ITEM_BOMBCHU));
                    }
                    break;
                case RG_ROCS_FEATHER:
                    OTRGlobals::Instance->gRandoContext->HandleGetRocsFeather();
                    break;
                default:
                    break;
            }
        } break;
        case ITEMTYPE_EQUIP: {
            RandomizerGet itemRG = item.GetRandomizerGet();
            // Finding a non-shop shield/tunic unlocks its matching shop copy when that gate is enabled.
            switch (itemRG) {
                case RG_DEKU_SHIELD:
                    SetRandoInf(RAND_INF_HAS_FOUND_DEKU_SHIELD, state);
                    break;
                case RG_HYLIAN_SHIELD:
                    SetRandoInf(RAND_INF_HAS_FOUND_HYLIAN_SHIELD, state);
                    break;
                case RG_GORON_TUNIC:
                    SetRandoInf(RAND_INF_HAS_FOUND_GORON_TUNIC, state);
                    break;
                case RG_ZORA_TUNIC:
                    SetRandoInf(RAND_INF_HAS_FOUND_ZORA_TUNIC, state);
                    break;
                default:
                    break;
            }
            if (itemRG == RG_DEKU_SHIELD || itemRG == RG_HYLIAN_SHIELD) {
                return;
            }
            uint32_t equipId = RandoGetToEquipFlag[itemRG];
            if (!state) {
                mSaveContext->inventory.equipment &= ~equipId;
                if (equipId == EQUIP_FLAG_SWORD_BGS && itemRG != RG_GIANTS_KNIFE) {
                    mSaveContext->bgsFlag = false;
                }
            } else {
                mSaveContext->inventory.equipment |= equipId;
                if (equipId == EQUIP_FLAG_SWORD_BGS && itemRG != RG_GIANTS_KNIFE) {
                    mSaveContext->bgsFlag = true;
                }
            }
        } break;
        case ITEMTYPE_DUNGEONREWARD:
        case ITEMTYPE_SONG:
            SetQuestItem(RandoGetToQuestItem[randoGet], state);
            break;
        case ITEMTYPE_MAP:
            SetDungeonItem(DUNGEON_MAP, RandoGetToDungeonScene[randoGet], state);
            break;
        case ITEMTYPE_COMPASS:
            SetDungeonItem(DUNGEON_COMPASS, RandoGetToDungeonScene[randoGet], state);
            break;
        case ITEMTYPE_BOSSKEY:
            SetDungeonItem(DUNGEON_KEY_BOSS, RandoGetToDungeonScene[randoGet], state);
            break;
        case ITEMTYPE_SILVER: {
            auto randoGet = item.GetRandomizerGet();
            s8* field = Randomizer::SilverFieldFromSaveContext(mSaveContext, randoGet);
            bool isWallet = ctx->GetOption(RSK_SHUFFLE_SILVER).Is(RO_SHUFFLE_SILVER_WALLET);
            if (!state) {
                if (isWallet) {
                    *field = 0;
                } else {
                    *field -= 1;
                }
            } else {
                if (isWallet) {
                    *field = 10;
                } else {
                    *field += 1;
                }
            }
            break;
        }
        case ITEMTYPE_FORTRESS_SMALLKEY:
        case ITEMTYPE_SMALLKEY: {
            auto randoGet = item.GetRandomizerGet();
            auto keyring = randoGet >= RG_FOREST_TEMPLE_KEY_RING && randoGet <= RG_TREASURE_GAME_KEY_RING;
            auto dungeonIndex = RandoGetToDungeonScene[randoGet];
            auto count = GetSmallKeyCount(dungeonIndex);
            if (!state) {
                if (keyring) {
                    count = 0;
                } else {
                    count -= 1;
                }
            } else {
                if (keyring) {
                    count = 10;
                } else {
                    count += 1;
                }
            }
            SetSmallKeyCount(dungeonIndex, count);
        } break;
        case ITEMTYPE_TOKEN:
            mSaveContext->inventory.gsTokens += (!state ? -1 : 1);
            break;
        case ITEMTYPE_EVENT:
            break;
        case ITEMTYPE_DROP:
        case ITEMTYPE_REFILL:
        case ITEMTYPE_SHOP: {
            RandomizerGet itemRG = item.GetRandomizerGet();
            if (itemRG == RG_BUY_HYLIAN_SHIELD || itemRG == RG_BUY_DEKU_SHIELD || itemRG == RG_BUY_GORON_TUNIC ||
                itemRG == RG_BUY_ZORA_TUNIC) {
                uint32_t equipId = RandoGetToEquipFlag[itemRG];
                if (!state) {
                    mSaveContext->inventory.equipment &= ~equipId;
                } else {
                    mSaveContext->inventory.equipment |= equipId;
                }
            }
            switch (itemRG) {
                case RG_DEKU_NUTS_5:
                case RG_DEKU_NUTS_10:
                case RG_BUY_DEKU_NUTS_5:
                case RG_BUY_DEKU_NUTS_10:
                    SetInventory(ITEM_NUT, (!state ? ITEM_NONE : ITEM_NUT));
                    break;
                case RG_DEKU_STICK_1:
                case RG_BUY_DEKU_STICK_1:
                    SetInventory(ITEM_STICK, (!state ? ITEM_NONE : ITEM_STICK));
                    break;
                case RG_BUY_BOMBCHUS_10:
                case RG_BUY_BOMBCHUS_20:
                    if (ctx->GetOption(RSK_BOMBCHU_BAG).Is(RO_BOMBCHU_BAG_NONE)) {
                        SetInventory(ITEM_BOMBCHU, (!state ? ITEM_NONE : ITEM_BOMBCHU));
                    }
                    break;
                default:
                    break;
            }
        } break;
    }
}

SaveContext* Logic::GetSaveContext() {
    if (mSaveContext == nullptr) {
        NewSaveContext();
    }
    return mSaveContext;
}

void Logic::SetSaveContext(SaveContext* context) {
    mSaveContext = context;
}

void Logic::InitSaveContext() {
    mSaveContext->totalDays = 0;
    mSaveContext->bgsDayCount = 0;

    mSaveContext->deaths = 0;
    for (int i = 0; i < ARRAY_COUNT(mSaveContext->playerName); i++) {
        mSaveContext->playerName[i] = 0x3E;
    }
    mSaveContext->n64ddFlag = 0;
    mSaveContext->healthCapacity = 0x30;
    mSaveContext->health = 0x30;
    mSaveContext->magicLevel = 0;
    mSaveContext->magic = 0x30;
    mSaveContext->rupees = 0;
    mSaveContext->swordHealth = 0;
    mSaveContext->naviTimer = 0;
    mSaveContext->isMagicAcquired = 0;
    mSaveContext->isDoubleMagicAcquired = 0;
    mSaveContext->isDoubleDefenseAcquired = 0;
    mSaveContext->bgsFlag = 0;
    mSaveContext->ocarinaGameRoundNum = 0;
    for (int button = 0; button < ARRAY_COUNT(mSaveContext->childEquips.buttonItems); button++) {
        mSaveContext->childEquips.buttonItems[button] = ITEM_NONE;
    }
    for (int button = 0; button < ARRAY_COUNT(mSaveContext->childEquips.cButtonSlots); button++) {
        mSaveContext->childEquips.cButtonSlots[button] = SLOT_NONE;
    }
    mSaveContext->childEquips.equipment = 0;
    for (int button = 0; button < ARRAY_COUNT(mSaveContext->adultEquips.buttonItems); button++) {
        mSaveContext->adultEquips.buttonItems[button] = ITEM_NONE;
    }
    for (int button = 0; button < ARRAY_COUNT(mSaveContext->adultEquips.cButtonSlots); button++) {
        mSaveContext->adultEquips.cButtonSlots[button] = SLOT_NONE;
    }
    mSaveContext->adultEquips.equipment = 0;
    mSaveContext->unk_54 = 0;
    mSaveContext->savedSceneNum = SCENE_LINKS_HOUSE;

    // Equipment
    for (int button = 0; button < ARRAY_COUNT(mSaveContext->equips.buttonItems); button++) {
        mSaveContext->equips.buttonItems[button] = ITEM_NONE;
    }
    for (int button = 0; button < ARRAY_COUNT(mSaveContext->equips.cButtonSlots); button++) {
        mSaveContext->equips.cButtonSlots[button] = SLOT_NONE;
    }
    mSaveContext->equips.equipment = 0;

    // Inventory
    for (int item = 0; item < ARRAY_COUNT(mSaveContext->inventory.items); item++) {
        mSaveContext->inventory.items[item] = ITEM_NONE;
    }
    for (int ammo = 0; ammo < ARRAY_COUNT(mSaveContext->inventory.ammo); ammo++) {
        mSaveContext->inventory.ammo[ammo] = 0;
    }
    mSaveContext->inventory.equipment = 0;
    mSaveContext->inventory.upgrades = 0;
    mSaveContext->inventory.questItems = 0;
    for (int dungeon = 0; dungeon < ARRAY_COUNT(mSaveContext->inventory.dungeonItems); dungeon++) {
        mSaveContext->inventory.dungeonItems[dungeon] = 0;
    }
    for (int dungeon = 0; dungeon < ARRAY_COUNT(mSaveContext->inventory.dungeonKeys); dungeon++) {
        mSaveContext->inventory.dungeonKeys[dungeon] = 0x0;
    }
    mSaveContext->inventory.defenseHearts = 0;
    mSaveContext->inventory.gsTokens = 0;
    for (int scene = 0; scene < ARRAY_COUNT(mSaveContext->sceneFlags); scene++) {
        mSaveContext->sceneFlags[scene].chest = 0;
        mSaveContext->sceneFlags[scene].swch = 0;
        mSaveContext->sceneFlags[scene].clear = 0;
        mSaveContext->sceneFlags[scene].collect = 0;
        mSaveContext->sceneFlags[scene].unk = 0;
        mSaveContext->sceneFlags[scene].rooms = 0;
        mSaveContext->sceneFlags[scene].floors = 0;
    }
    mSaveContext->fw.pos.x = 0;
    mSaveContext->fw.pos.y = 0;
    mSaveContext->fw.pos.z = 0;
    mSaveContext->fw.yaw = 0;
    mSaveContext->fw.playerParams = 0;
    mSaveContext->fw.entranceIndex = 0;
    mSaveContext->fw.roomIndex = 0;
    mSaveContext->fw.set = 0;
    mSaveContext->fw.tempSwchFlags = 0;
    mSaveContext->fw.tempCollectFlags = 0;
    for (int flag = 0; flag < ARRAY_COUNT(mSaveContext->gsFlags); flag++) {
        mSaveContext->gsFlags[flag] = 0;
    }
    for (int highscore = 0; highscore < ARRAY_COUNT(mSaveContext->highScores); highscore++) {
        mSaveContext->highScores[highscore] = 0;
    }
    for (int flag = 0; flag < ARRAY_COUNT(mSaveContext->eventChkInf); flag++) {
        mSaveContext->eventChkInf[flag] = 0;
    }
    for (int flag = 0; flag < ARRAY_COUNT(mSaveContext->itemGetInf); flag++) {
        mSaveContext->itemGetInf[flag] = 0;
    }
    for (int flag = 0; flag < ARRAY_COUNT(mSaveContext->infTable); flag++) {
        mSaveContext->infTable[flag] = 0;
    }
    mSaveContext->worldMapAreaData = 0;
    mSaveContext->scarecrowLongSongSet = 0;
    for (int i = 0; i < ARRAY_COUNT(mSaveContext->scarecrowLongSong); i++) {
        mSaveContext->scarecrowLongSong[i].pitch = 0;
        mSaveContext->scarecrowLongSong[i].length = 0;
        mSaveContext->scarecrowLongSong[i].volume = 0;
        mSaveContext->scarecrowLongSong[i].vibrato = 0;
        mSaveContext->scarecrowLongSong[i].bend = 0;
        mSaveContext->scarecrowLongSong[i].bFlat4Flag = 0;
    }
    mSaveContext->scarecrowSpawnSongSet = 0;
    for (int i = 0; i < ARRAY_COUNT(mSaveContext->scarecrowSpawnSong); i++) {
        mSaveContext->scarecrowSpawnSong[i].pitch = 0;
        mSaveContext->scarecrowSpawnSong[i].length = 0;
        mSaveContext->scarecrowSpawnSong[i].volume = 0;
        mSaveContext->scarecrowSpawnSong[i].vibrato = 0;
        mSaveContext->scarecrowSpawnSong[i].bend = 0;
        mSaveContext->scarecrowSpawnSong[i].bFlat4Flag = 0;
    }

    mSaveContext->horseData.scene = SCENE_HYRULE_FIELD;
    mSaveContext->horseData.pos.x = -1840;
    mSaveContext->horseData.pos.y = 72;
    mSaveContext->horseData.pos.z = 5497;
    mSaveContext->horseData.angle = -0x6AD9;
    mSaveContext->magicLevel = 0;
    mSaveContext->infTable[29] = 1;
    mSaveContext->sceneFlags[SCENE_WATER_TEMPLE].swch = 0x40000000;

    // SoH specific
    mSaveContext->ship.backupFW = mSaveContext->fw;
    mSaveContext->ship.pendingSale = ITEM_NONE;
    mSaveContext->ship.pendingSaleMod = MOD_NONE;
    mSaveContext->ship.pendingIceTrapCount = 0;

    // Init with normal quest unless only an MQ rom is provided
    mSaveContext->ship.quest.id = OTRGlobals::Instance->HasOriginal() ? QUEST_NORMAL : QUEST_MASTER;

    // RANDOTODO (ADD ITEMLOCATIONS TO GSAVECONTEXT)
}

void Logic::NewSaveContext() {
    // Reuse save context instead of allocating new one every reset
    if (mSaveContext == nullptr || mSaveContext == &gSaveContext) {
        mSaveContext = new SaveContext();
    } else {
        *mSaveContext = SaveContext();
    }
    InitSaveContext();
}

uint8_t Logic::InventorySlot(uint32_t item) {
    return gItemSlots[item];
}

uint32_t Logic::CurrentUpgrade(uint32_t upgrade) {
    return (mSaveContext->inventory.upgrades & gUpgradeMasks[upgrade]) >> gUpgradeShifts[upgrade];
}

uint32_t Logic::CurrentInventory(uint32_t item) {
    return mSaveContext->inventory.items[InventorySlot(item)];
}

void Logic::SetUpgrade(uint32_t upgrade, uint8_t level) {
    mSaveContext->inventory.upgrades &= gUpgradeNegMasks[upgrade];
    mSaveContext->inventory.upgrades |= level << gUpgradeShifts[upgrade];
}

bool Logic::CheckInventory(uint32_t item, bool exact) {
    auto current = mSaveContext->inventory.items[InventorySlot(item)];
    return exact ? (current == item) : (current != ITEM_NONE);
}

void Logic::SetInventory(uint32_t itemSlot, uint32_t item) {
    mSaveContext->inventory.items[InventorySlot(itemSlot)] = item;
}

bool Logic::CheckEquipment(uint32_t equipFlag) {
    return (equipFlag & mSaveContext->inventory.equipment);
}

bool Logic::CheckQuestItem(uint32_t item) {
    return ((1 << item) & mSaveContext->inventory.questItems);
}

void Logic::SetQuestItem(uint32_t item, bool state) {
    if (!state) {
        mSaveContext->inventory.questItems &= ~(1 << item);
    } else {
        mSaveContext->inventory.questItems |= (1 << item);
    }
}

int8_t Logic::GetSmallKeyCount(SceneID sceneId) {
    return GetSceneTotalSmallKeys(mSaveContext, sceneId);
}

void Logic::SetSmallKeyCount(uint32_t dungeonIndex, uint8_t count) {
    mSaveContext->inventory.dungeonKeys[dungeonIndex] = count;
}

bool Logic::CheckDungeonItem(uint32_t item, uint32_t dungeonIndex) {
    return mSaveContext->inventory.dungeonItems[dungeonIndex] & gBitFlags[item];
}

void Logic::SetDungeonItem(uint32_t item, uint32_t dungeonIndex, bool state) {
    if (!state) {
        mSaveContext->inventory.dungeonItems[dungeonIndex] &= ~gBitFlags[item];
    } else {
        mSaveContext->inventory.dungeonItems[dungeonIndex] |= gBitFlags[item];
    }
}

bool Logic::CheckRandoInf(uint32_t flag) {
    return mSaveContext->ship.randomizerInf[flag >> 4] & (1 << (flag & 0xF));
}

void Logic::SetRandoInf(uint32_t flag, bool state) {
    if (!state) {
        mSaveContext->ship.randomizerInf[flag >> 4] &= ~(1 << (flag & 0xF));
    } else {
        mSaveContext->ship.randomizerInf[flag >> 4] |= (1 << (flag & 0xF));
    }
}

bool Logic::CheckEventChkInf(int32_t flag) {
    return mSaveContext->eventChkInf[flag >> 4] & (1 << (flag & 0xF));
}

void Logic::SetEventChkInf(int32_t flag, bool state) {
    if (!state) {
        mSaveContext->eventChkInf[flag >> 4] &= ~(1 << (flag & 0xF));
    } else {
        mSaveContext->eventChkInf[flag >> 4] |= (1 << (flag & 0xF));
    }
}

uint8_t Logic::GetGSCount() {
    return static_cast<uint8_t>(mSaveContext->inventory.gsTokens);
}

uint8_t Logic::GetTriforcePieceCount() {
    return mSaveContext->ship.quest.data.randomizer.triforcePiecesCollected;
}

uint8_t Logic::GetAmmo(uint32_t item) {
    return mSaveContext->inventory.ammo[gItemSlots[item]];
}

void Logic::SetAmmo(uint32_t item, uint8_t count) {
    mSaveContext->inventory.ammo[gItemSlots[item]] = count;
}

void Logic::SetContext(std::shared_ptr<Context> _ctx) {
    ctx = _ctx;
}

bool Logic::Get(LogicVal logicVal) {
    return inLogic[logicVal];
}

void Logic::Set(LogicVal logicVal, bool value) {
    inLogic[logicVal] = value;
}

void Logic::Reset(bool resetSaveContext /*= true*/) {
    if (resetSaveContext) {
        NewSaveContext();
    }
    StartPerformanceTimer(PT_LOGIC_RESET);
    memset(inLogic, false, sizeof(inLogic));

    if (resetSaveContext) {
        // Ocarina C Buttons
        bool ocBtnShuffle = ctx->GetOption(RSK_SHUFFLE_OCARINA_BUTTONS).Is(true);
        SetRandoInf(RAND_INF_HAS_OCARINA_A, !ocBtnShuffle);
        SetRandoInf(RAND_INF_HAS_OCARINA_C_UP, !ocBtnShuffle);
        SetRandoInf(RAND_INF_HAS_OCARINA_C_DOWN, !ocBtnShuffle);
        SetRandoInf(RAND_INF_HAS_OCARINA_C_LEFT, !ocBtnShuffle);
        SetRandoInf(RAND_INF_HAS_OCARINA_C_RIGHT, !ocBtnShuffle);

        // Progressive Items
        SetUpgrade(UPG_STICKS, ctx->GetOption(RSK_SHUFFLE_DEKU_STICK_BAG).Is(true) ? 0 : 1);
        SetUpgrade(UPG_NUTS, ctx->GetOption(RSK_SHUFFLE_DEKU_NUT_BAG).Is(true) ? 0 : 1);

        if (ctx->GetOption(RSK_SHUFFLE_SWIM).Is(false)) {
            SetRandoInf(RAND_INF_CAN_SWIM, true);
        }

        if (ctx->GetOption(RSK_SHUFFLE_GRAB).Is(false)) {
            SetRandoInf(RAND_INF_CAN_GRAB, true);
        }

        if (ctx->GetOption(RSK_SHUFFLE_CLIMB).Is(false)) {
            SetRandoInf(RAND_INF_CAN_CLIMB, true);
        }

        if (ctx->GetOption(RSK_SHUFFLE_CRAWL).Is(false)) {
            SetRandoInf(RAND_INF_CAN_CRAWL, true);
        }

        if (ctx->GetOption(RSK_SHUFFLE_OPEN_CHEST).Is(false)) {
            SetRandoInf(RAND_INF_CAN_OPEN_CHEST, true);
            SetRandoInf(RAND_INF_CAN_OPEN_LARGE_CHEST, true);
        }

        if (ctx->GetOption(RSK_SHUFFLE_SPEAK).Is(false)) {
            SetRandoInf(RAND_INF_CAN_SPEAK_DEKU, true);
            SetRandoInf(RAND_INF_CAN_SPEAK_GERUDO, true);
            SetRandoInf(RAND_INF_CAN_SPEAK_GORON, true);
            SetRandoInf(RAND_INF_CAN_SPEAK_HYLIAN, true);
            SetRandoInf(RAND_INF_CAN_SPEAK_KOKIRI, true);
            SetRandoInf(RAND_INF_CAN_SPEAK_ZORA, true);
        }

        if (ctx->GetOption(RSK_SHUFFLE_CHILD_WALLET).Is(false)) {
            SetRandoInf(RAND_INF_HAS_WALLET, true);
        }

        // If we're not shuffling fishing pole, we start with it
        if (ctx->GetOption(RSK_SHUFFLE_FISHING_POLE).Is(false)) {
            SetRandoInf(RAND_INF_FISHING_POLE_FOUND, true);
        }

        if (ctx->GetOption(RSK_SHUFFLE_BEAN_SOULS).Is(false)) {
            for (const BeanPatch& patch : beanPatches) {
                SetRandoInf(patch.soulRandInf, true);
            }
        }

        // If not keysanity, start with 1 logical key to account for automatically unlocking the basement door in
        // vanilla FiT
        if (!is_fire_loop_locked() && ctx->GetDungeon(Rando::FIRE_TEMPLE)->IsVanilla()) {
            SetSmallKeyCount(SCENE_FIRE_TEMPLE, 1);
        }
    }

    Bottles = 0;
    NumBottles = 0;

    IsChild = false;
    IsAdult = false;
    BigPoes = 0;

    BaseHearts = ctx->GetOption(RSK_STARTING_HEARTS).Get() + 1;

    AtDay = false;
    AtNight = false;
    if (resetSaveContext) {
        GetSaveContext()->linkAge = !ctx->GetOption(RSK_SELECTED_STARTING_AGE).Get();
        GetSaveContext()->healthCapacity = BaseHearts * FULL_HEART_HEALTH;
        GetSaveContext()->health = GetSaveContext()->healthCapacity;
    }

    CalculatingAvailableChecks = false;

    StopPerformanceTimer(PT_LOGIC_RESET);
}
} // namespace Rando
