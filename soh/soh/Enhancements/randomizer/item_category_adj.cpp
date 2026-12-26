#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/cvar_prefixes.h"
#include "item_category_adj.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include "z64item.h"
#include "variables.h"
#include "macros.h"
#include "functions.h"

GetItemCategory Randomizer_AdjustItemCategory(GetItemEntry item) {
    GetItemCategory category = item.getItemCategory;

    // Fixed mode: Always show the item category
    if (CVarGetInteger(CVAR_ENHANCEMENT("ChestSizeAndTextureMatchContents"), CSMC_OFF) == CSMC_FIXED) {
        return category;
    }

    // Downgrade bombchus to lesser if the player already has bombchus
    if (INV_CONTENT(ITEM_BOMBCHU) == ITEM_BOMBCHU &&
        ((item.modIndex == MOD_RANDOMIZER && item.getItemId == RG_PROGRESSIVE_BOMBCHU_BAG) ||
         (item.modIndex == MOD_NONE &&
          (item.getItemId == GI_BOMBCHUS_5 || item.getItemId == GI_BOMBCHUS_10 || item.getItemId == GI_BOMBCHUS_20)))) {
        category = ITEM_CATEGORY_LESSER;
    }

    // Downgrade bottles to lesser if the player already has a bottle
    if ((item.modIndex == MOD_RANDOMIZER && item.getItemId >= RG_BOTTLE_WITH_RED_POTION &&
         item.getItemId <= RG_BOTTLE_WITH_POE) ||
        (item.modIndex == MOD_NONE && (item.getItemId == GI_BOTTLE || item.getItemId == GI_MILK_BOTTLE))) {
        if (gSaveContext.inventory.items[SLOT_BOTTLE_1] != ITEM_NONE) {
            category = ITEM_CATEGORY_LESSER;
        }
    }

    // Downgrade keys to junk if the player already has skeleton key
    if (category == ITEM_CATEGORY_SMALL_KEY && Flags_GetRandomizerInf(RAND_INF_HAS_SKELETON_KEY)) {
        category = ITEM_CATEGORY_JUNK;
    }

    // Upgrade shields/tunics to major while locked out in shop
    if (IS_RANDO && item.modIndex == MOD_NONE &&
        RAND_GET_OPTION(RSK_SHOP_SHIELDS_AND_TUNICS_ONLY_REFILL).Is(RO_GENERIC_ON)) {
        RandomizerInf foundInf = RAND_INF_MAX;
        switch (item.itemId) {
            case ITEM_SHIELD_DEKU:
                foundInf = RAND_INF_HAS_FOUND_DEKU_SHIELD;
                break;
            case ITEM_SHIELD_HYLIAN:
                foundInf = RAND_INF_HAS_FOUND_HYLIAN_SHIELD;
                break;
            case ITEM_TUNIC_GORON:
                foundInf = RAND_INF_HAS_FOUND_GORON_TUNIC;
                break;
            case ITEM_TUNIC_ZORA:
                foundInf = RAND_INF_HAS_FOUND_ZORA_TUNIC;
                break;
        }
        if (foundInf != RAND_INF_MAX && !Flags_GetRandomizerInf(foundInf)) {
            category = ITEM_CATEGORY_MAJOR;
        }
    }

    return category;
}
