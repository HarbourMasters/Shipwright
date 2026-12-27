#include "SohMenu.h"
#include <soh/Enhancements/enhancementTypes.h>
#include "soh/Enhancements/SwitchAge.h"
#include "soh/Enhancements/AdultMasks.h"
#include "soh/Enhancements/BunnyHood.h"
#include "soh/Enhancements/FileSelectEnhancements.h"
#include <soh/Enhancements/game-interactor/GameInteractor.h>
#include <soh/OTRGlobals.h>
#include <soh/Enhancements/cosmetics/authenticGfxPatches.h>
#include <soh/Enhancements/TimeDisplay/TimeDisplay.h>
#include "soh/Enhancements/Restorations/GetItemManipulation.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include <ship/Context.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include <soh/ResourceManagerHelpers.h>
#include "soh/ShipInit.hpp"

extern "C" {
#include "functions.h"
#include "variables.h"
#include "macros.h"
extern PlayState* gPlayState;
}

#define CVAR_INT_SHIP_INIT(cvar, val) \
    CVarSetInteger(cvar, val);        \
    ShipInit::Init(cvar);

static std::string comboboxTooltip = "";
bool isBetaQuestEnabled = false;

extern "C" {
void enableBetaQuest() {
    isBetaQuestEnabled = true;
}
void disableBetaQuest() {
    isBetaQuestEnabled = false;
}
}

namespace SohGui {

extern std::shared_ptr<SohMenu> mSohMenu;
using namespace UIWidgets;

static std::map<int32_t, const char*> bunnyHoodEffectMap = {
    { BUNNY_HOOD_VANILLA, "Vanilla" },
    { BUNNY_HOOD_FAST, "Faster Run" },
    { BUNNY_HOOD_FAST_AND_JUMP, "Faster + Longer Jump" },
};

static const std::map<int32_t, const char*> dekuStickCheat = {
    { DEKU_STICK_NORMAL, "Normal" },
    { DEKU_STICK_UNBREAKABLE, "Unbreakable" },
    { DEKU_STICK_UNBREAKABLE_AND_ALWAYS_ON_FIRE, "Unbreakable + Always on Fire" },
};

static const std::map<int32_t, const char*> skipForcedDialogOptions = {
    { FORCED_DIALOG_SKIP_NONE, "None" },
    { FORCED_DIALOG_SKIP_NAVI, "Navi" },
    { FORCED_DIALOG_SKIP_NPC, "NPCs" },
    { FORCED_DIALOG_SKIP_ALL, "All" },
};

static const std::map<int32_t, const char*> ingoRaceOptions = {
    { INGO_RACE_TWICE, "Twice" },
    { INGO_RACE_ONCE, "Once" },
    { INGO_RACE_NONE, "None" },
};

static const std::map<int32_t, const char*> timeTravelOptions = {
    { TIME_TRAVEL_DISABLED, "Disabled" },
    { TIME_TRAVEL_OOT, "Ocarina of Time" },
    { TIME_TRAVEL_OOT_MS, "Ocarina of Time + Master Sword" },
    { TIME_TRAVEL_ANY, "Any Ocarina" },
    { TIME_TRAVEL_ANY_MS, "Any Ocarina + Master Sword" },
};

static const std::map<int32_t, const char*> getItemManipulationOptions = {
    { GIM_DISABLED, "Disabled" },   { GIM_NTSC_1_0, "NTSC 1.0" },
    { GIM_NTSC_1_1, "NTSC 1.1" },   { GIM_NTSC_1_2, "NTSC 1.2" },
    { GIM_PAL_1_0, "PAL 1.0" },     { GIM_PAL_1_1, "PAL 1.1" },
    { GIM_GC_U, "GC U" },           { GIM_GC_E, "GC E" },
    { GIM_GC_J, "GC J" },           { GIM_MQ_U, "MQ U" },
    { GIM_MQ_E, "MQ E" },           { GIM_MQ_J, "MQ J" },
    { GIM_IQUE_CHN, "IQUE CHN" },   { GIM_IQUE_TWN, "IQUE TWN" },
    { GIM_MQ_DEBUG, "MQ DEBUG" },   { GIM_MZX_NTSC, "MZX NTSC 1.0" },
    { GIM_MZX_PAL, "MZX PAL 1.1" },
};

static const std::map<int32_t, const char*> sleeplessWaterfallOptions = {
    { WATERFALL_ALWAYS, "Always" },
    { WATERFALL_ONCE, "Once" },
    { WATERFALL_NEVER, "Never" },
};

static const std::map<int32_t, const char*> bombchuBowlingFirstPrizeOptions = {
    { BOWLING_FIRST_PRIZE_RANDOM, "Random" },
    { BOWLING_FIRST_PRIZE_BOMB_BAG, "Bomb Bag" },
    { BOWLING_FIRST_PRIZE_PURPLE_RUPEE, "Purple Rupee" },
    { BOWLING_FIRST_PRIZE_BOMBCHUS, "Bombchus" },
    { BOWLING_FIRST_PRIZE_HEART_PIECE, "Heart Piece" },
    { BOWLING_FIRST_PRIZE_BOMBS, "Bombs" },
};

static const std::map<int32_t, const char*> allPowers = {
    { DAMAGE_VANILLA, "Vanilla (1x)" },      { DAMAGE_DOUBLE, "Double (2x)" },
    { DAMAGE_QUADRUPLE, "Quadruple (4x)" },  { DAMAGE_OCTUPLE, "Octuple (8x)" },
    { DAMAGE_FOOLISH, "Foolish (16x)" },     { DAMAGE_RIDICULOUS, "Ridiculous (32x)" },
    { DAMAGE_MERCILESS, "Merciless (64x)" }, { DAMAGE_TORTURE, "Pure Torture (128x)" },
    { DAMAGE_OHKO, "OHKO (256x)" },
};

static const std::map<int32_t, const char*> subPowers = {
    { DAMAGE_VANILLA, "Vanilla (1x)" },      { DAMAGE_DOUBLE, "Double (2x)" },
    { DAMAGE_QUADRUPLE, "Quadruple (4x)" },  { DAMAGE_OCTUPLE, "Octuple (8x)" },
    { DAMAGE_FOOLISH, "Foolish (16x)" },     { DAMAGE_RIDICULOUS, "Ridiculous (32x)" },
    { DAMAGE_MERCILESS, "Merciless (64x)" }, { DAMAGE_TORTURE, "Pure Torture (128x)" },
};

static const std::map<int32_t, const char*> subSubPowers = {
    { DAMAGE_VANILLA, "Vanilla (1x)" },      { DAMAGE_DOUBLE, "Double (2x)" },
    { DAMAGE_QUADRUPLE, "Quadruple (4x)" },  { DAMAGE_OCTUPLE, "Octuple (8x)" },
    { DAMAGE_FOOLISH, "Foolish (16x)" },     { DAMAGE_RIDICULOUS, "Ridiculous (32x)" },
    { DAMAGE_MERCILESS, "Merciless (64x)" },
};

static const std::map<int32_t, const char*> bonkDamageValues = {
    { BONK_DAMAGE_NONE, "No Damage" },        { BONK_DAMAGE_QUARTER_HEART, "0.25 Hearts" },
    { BONK_DAMAGE_HALF_HEART, "0.5 Hearts" }, { BONK_DAMAGE_1_HEART, "1 Heart" },
    { BONK_DAMAGE_2_HEARTS, "2 Hearts" },     { BONK_DAMAGE_4_HEARTS, "4 Hearts" },
    { BONK_DAMAGE_8_HEARTS, "8 Hearts" },     { BONK_DAMAGE_OHKO, "OHKO" },
};

static const std::map<int32_t, const char*> dampeDropRates = {
    { DAMPE_NONE, "None" },
    { DAMPE_NORMAL, "Vanilla" },
    { DAMPE_JALAPENO, "Jalapeño" },
    { DAMPE_CHIPOTLE, "Serrano" },
    { DAMPE_SCOTCH_BONNET, "Habanero" },
    { DAMPE_GHOST_PEPPER, "Ghost Pepper" },
    { DAMPE_INFERNO, "Dampe's Inferno" },
};

static const std::map<int32_t, const char*> cursorAnywhereValues = {
    { PAUSE_ANY_CURSOR_RANDO_ONLY, "Only in Rando" },
    { PAUSE_ANY_CURSOR_ALWAYS_ON, "Always" },
    { PAUSE_ANY_CURSOR_ALWAYS_OFF, "Never" },
};

static const std::map<int32_t, const char*> zFightingOptions = {
    { ZFIGHT_FIX_DISABLED, "Disabled" },
    { ZFIGHT_FIX_CONSISTENT_VANISH, "Consistent Vanish" },
    { ZFIGHT_FIX_NO_VANISH, "No Vanish" },
};

static const std::map<int32_t, const char*> teleportTrapModes = {
    { TELEPORT_TRAP_OFF, "Off" },
    { TELEPORT_TRAP_SIMPLE, "Simple" },
    { TELEPORT_TRAP_ADVANCED, "Advanced" },
};

static const std::map<int32_t, const char*> swordToggleModes = {
    { SWORD_TOGGLE_NONE, "None" },
    { SWORD_TOGGLE_CHILD, "Child Toggle" },
    { SWORD_TOGGLE_BOTH_AGES, "Both Ages" },
};

static const std::map<int32_t, const char*> mirroredWorldModes = {
    { MIRRORED_WORLD_OFF, "Disabled" },
    { MIRRORED_WORLD_ALWAYS, "Always" },
    { MIRRORED_WORLD_RANDOM, "Random" },
    { MIRRORED_WORLD_RANDOM_SEEDED, "Random (Seeded)" },
    { MIRRORED_WORLD_DUNGEONS_ALL, "Dungeons" },
    { MIRRORED_WORLD_DUNGEONS_VANILLA, "Dungeons (Vanilla)" },
    { MIRRORED_WORLD_DUNGEONS_MQ, "Dungeons (MQ)" },
    { MIRRORED_WORLD_DUNGEONS_RANDOM, "Dungeons Random" },
    { MIRRORED_WORLD_DUNGEONS_RANDOM_SEEDED, "Dungeons Random (Seeded)" },
};

// Disables a File Select "Hide" checkbox when its O2R is missing, or when it would hide the last visible quest
static WidgetFunc HideQuestPreFunc(Quest quest) {
    return [quest](WidgetInfo& info) {
        if ((quest == QUEST_NORMAL || quest == QUEST_SPEEDRUN) && !ResourceMgr_GameHasOriginal()) {
            info.options->disabled = true;
            info.options->disabledTooltip = "This option requires a loaded original O2R.";
        } else if ((quest == QUEST_MASTER || quest == QUEST_SPEEDRUN_MASTER) && !ResourceMgr_GameHasMasterQuest()) {
            info.options->disabled = true;
            info.options->disabledTooltip = "This option requires a loaded Master Quest O2R.";
        } else if (!SohFileSelect_IsQuestHidden(quest) && SohFileSelect_CountVisibleQuests() <= 1) {
            info.options->disabled = true;
            info.options->disabledTooltip = "At least one quest type must remain visible.";
        }
    };
}

void SohMenu::AddMenuEnhancements() {
    // Add Enhancements Menu
    AddMenuEntry("Enhancements", CVAR_SETTING("Menu.EnhancementsSidebarSection"));

    // Quality of Life
    WidgetPath path = { "Enhancements", "Quality of Life", SECTION_COLUMN_1 };
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Saving", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("Autosave"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Save the game automatically on a 3 minute interval and when soft-resetting the game. The interval "
            "autosave will wait if the game is paused in any way (dialogue, pause screen up, cutscenes, "
            "etc.).\n\n"
            "The soft-reset save will *not* trigger in cutscene maps like the Chamber of Sages!"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AutosaveNotification"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("Autosave"), 0); })
        .RaceDisable(false)
        .Options(CheckboxOptions().DefaultValue(true).Tooltip("Show a notification when the game is autosaved."));

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RememberSaveLocation"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "When loading a save, places Link at the last entrance he went through.\n"
            "This doesn't work if the save was made in grottos, fairy fountains, or dungeons."));

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterSaveMenu"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Replaces the authentic save menu with a textbox that asks Yes or No for saving,\n"
            "then asks if you want to Continue, Reset, or Reset to Spawn."));

    AddWidget(path, "Containers Match Contents", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ChestSizeAndTextureMatchContents"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            if (!CVarGetInteger(CVAR_ENHANCEMENT("ChestSizeAndTextureMatchContents"), 0)) {
                CVarSetInteger(CVAR_ENHANCEMENT("ChestSizeDependsStoneOfAgony"), 0);
            }
        })
        .Options(CheckboxOptions().DefaultValue(false).Tooltip(
            "Toggle to change container textures to match their contents in randomizer games.\n"
            "Categories: Major items, Lesser items, Junk items, Small keys, Boss keys, Skulltula Tokens."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ChestSizeDependsStoneOfAgony"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("ChestSizeAndTextureMatchContents"), 0);
        })
        .Options(CheckboxOptions().Tooltip("Only change the texture of containers if you have the Stone of Agony."));

    AddWidget(path, "Time of Day", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NightGSAlwaysSpawn"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Nighttime Skulltulas will spawn during both day and night."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DayGravePull"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows graves to be pulled when child during the day."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DampeAllNight"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Makes Dampe appear anytime during the night, not just his usual working hours."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MarketSneak"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Allows exiting Hyrule Castle Market Town to Hyrule Field at night by speaking to the guard "
            "next to the gate."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OpenAllHours"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && OTRGlobals::Instance->gRandoContext->GetOption(RSK_LOCK_OVERWORLD_DOORS).Is(RO_GENERIC_ON);
        })
        .Options(
            CheckboxOptions()
                .Tooltip("Shops and Minigames are open both day and night. Requires a scene reload to take effect.")
                .DisabledTooltip("This is not compatible with the Locked Overworld Doors Randomizer option."));

    AddWidget(path, "Pause Menu", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PauseAnyCursor"), WIDGET_CVAR_COMBOBOX)
        .Options(
            ComboboxOptions()
                .ComboMap(cursorAnywhereValues)
                .DefaultIndex(PAUSE_ANY_CURSOR_RANDO_ONLY)
                .Tooltip("Allows the cursor on the pause menu to be over any slot. Sometimes required in Randomizer "
                         "to select certain items."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PauseWarp"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Selection of warp song in pause menu initiates a warp. Disables song playback."));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Controls", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NaviOnL"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Speak to Navi with L but enter First-Person Camera with C-Up."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NoInputForCredits"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Removes the Input Requirement on Text boxes after defeating Ganon, allowing the Credits "
            "Sequence to continue to progress."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("IncludeHeldInputsBufferWindow"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Typically, inputs that are held prior to the buffer window are not included in the buffer. This "
            "setting changes that behavior to include them. This may cause some inputs to be re-triggered "
            "undesireably, for instance Z-Targeting something you might not want to."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PauseBufferWindow"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions()
                     .Min(0)
                     .Max(40)
                     .DefaultValue(0)
                     .Format("%d frames")
                     .Tooltip("Adds back in a delay after unpausing before the game resumes playing again, "
                              "where inputs can be held prematurely to be input immediately after the game resumes. "
                              "This essentially brings back behaviour from console releases which are lost on default "
                              "because SoH isn't limited to N64 hardware."));
    AddWidget(path, "Simulated Input Lag: %d frames", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_SIMULATED_INPUT_LAG)
        .Options(IntSliderOptions()
                     .Min(0)
                     .Max(6)
                     .DefaultValue(0)
                     .Format("%d frames")
                     .Tooltip("Buffers your inputs to be executed a specified amount of frames later."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ReworkedTargeting.Enabled"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Reworks targeting functionality\n"
                                           "- Press Z while locked always untargets (in Toggle mode)\n"
                                           "- Use the configured button combo to switch between targets"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ReworkedTargeting.Btn"), WIDGET_CVAR_BTN_SELECTOR)
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ReworkedTargeting.Enabled"), 0) == 0;
        })
        .Options(BtnSelectorOptions().Tooltip("Buttons to activate target switching."));

    AddWidget(path, "Item Count Messages", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InjectItemCounts.GoldSkulltula"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InjectItemCounts.HeartPiece"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InjectItemCounts.HeartContainer"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Misc", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableCritWiggle"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Disable Random Camera Wiggle at Low Health."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterOwl"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "The default response to Kaepora Gaebora is always that you understood what he said."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EasyButterflyFairies"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO &&
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_SHUFFLE_BUTTERFLY_FAIRIES).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomizer savefile with "
                                            "\"Butterfly Fairies Shuffle\" is loaded.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Butterflies will transform into a fairy as soon as you approach them with a Deku Stick, "
            "skipping the need to stand still and let the butterfly land on your stick."));

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DropThrowOnlyObjects"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows normally throw-only objects (such as Cuccos, pots, grass, and small "
                                           "rocks) to be dropped by pressing A while standing still. Can be toggled "
                                           "while holding an object."));

    AddWidget(path, "Convenience", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("QuitFishingAtDoor"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Fisherman asks if you want to quit at the door if you try to leave the Fishing Pond "
            "while still holding the Fishing Rod."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantPutaway"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allow Link to put items away without having to wait around."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ResetNaviTimer"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Resets the Navi timer on scene change. If you have already talked to her, "
                                      "she will try and talk to you again, instead of needing a save warp or death."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CowOfTime"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Allows the Lon Lon Ranch Obstacle Course reward to be shared across time periods."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SleeplessWaterfall"), WIDGET_CVAR_COMBOBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO &&
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_SLEEPLESS_WATERFALL).Is(RO_WATERFALL_OPEN);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomizer savefile with "
                                            "\"Sleepless Waterfall: Open\" is loaded.";
        })
        .Options(
            ComboboxOptions()
                .ComboMap(sleeplessWaterfallOptions)
                .DefaultIndex(WATERFALL_ALWAYS)
                .Tooltip(
                    "Always: Link must always play Zelda's Lullaby to open the waterfall entrance to Zora's Domain.\n"
                    "Once: Link only needs to play Zelda's Lullaby once to open the waterfall; after that, it stays "
                    "open permanently.\n"
                    "Never: Link never needs to play Zelda's Lullaby to open the waterfall. He only needs to have "
                    "learned it and have an Ocarina."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipJabuJabuFish"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO;
            info.options->disabledTooltip =
                "This setting is disabled because a randomizer savefile with \"Jabu-Jabu: Open\" is loaded.";
        })
        .Options(CheckboxOptions().Tooltip("Allow Link to enter Jabu-Jabu without feeding him a fish."));

    // Skips & Speed-ups
    path.sidebarName = "Skips & Speed-ups";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Cutscenes", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, "All##Skips", WIDGET_BUTTON)
        .Options(ButtonOptions().Size(Sizes::Inline))
        .Callback([](WidgetInfo& info) {
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Intro"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Entrances"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Story"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.LearnSong"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("WarpSongSkipAnimation"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.BossIntro"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.QuickBossDeaths"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.OnePoint"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipOwlInteractions"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipMiscInteractions"), true);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.DisableTitleCard"), true);

            Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
        });
    AddWidget(path, "None##Skips", WIDGET_BUTTON)
        .SameLine(true)
        .Options(ButtonOptions().Size(Sizes::Inline))
        .Callback([](WidgetInfo& info) {
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Intro"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Entrances"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Story"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.LearnSong"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("WarpSongSkipAnimation"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.BossIntro"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.QuickBossDeaths"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.OnePoint"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipOwlInteractions"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.SkipMiscInteractions"), false);
            CVAR_INT_SHIP_INIT(CVAR_ENHANCEMENT("TimeSavers.DisableTitleCard"), false);

            Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Intro"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Entrances"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.Story"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.LearnSong"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("WarpSongSkipAnimation"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO).Tooltip(
            "Warp songs skip the departure and arrival cutscenes, fading immediately to the destination."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.BossIntro"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.QuickBossDeaths"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.OnePoint"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipOwlInteractions"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipMiscInteractions"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.DisableTitleCard"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.GlitchAiding"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Don't skip cutscenes that are associated with useful glitches. Currently, it is "
                                      "only the Fire Temple Darunia CS, Forest Temple Poe Sisters CS, Dodongo Boss "
                                      "Door Switch CS, Water Temple Dragon Switch CS, the Box Skip One Point in Jabu, "
                                      "Early Hammer Switch CS in MQ Spirit, and Cow Switch Chest CS in MQ Jabu."));

    AddWidget(path, "Text", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastBottles"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Skip Pickup Messages for Bottle Swipes."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastDrops"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Skip Pickup Messages for new Consumable Items."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipForcedDialog"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(skipForcedDialogOptions)
                     .DefaultIndex(FORCED_DIALOG_SKIP_NONE)
                     .Tooltip("Prevent forced conversations with Navi and/or other NPCs."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipText"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Holding down B skips text."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TextSpeed"), WIDGET_CVAR_SLIDER_INT)
        // Top notch (max) fills the whole text box in one frame
        .Callback([](WidgetInfo& info) {
            auto options = std::static_pointer_cast<IntSliderOptions>(info.options);
            options->format = CVarGetInteger(info.cVar, 1) >= options->max ? "Instant" : "%dx";
        })
        .Options(IntSliderOptions().Min(1).Max(6).DefaultValue(1).Format(
            CVarGetInteger(CVAR_ENHANCEMENT("TextSpeed"), 1) >= 6 ? "Instant" : "%dx"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SlowTextSpeed"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx").Tooltip(
            "Changes the speed of sections of text that normally are paced slower than the text surrounding it."));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Animations", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterHeavyBlockLift"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Speeds up lifting Silver Rocks and Obelisks."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterShadowShip"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Speeds up ship in Shadow Temple."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastChests"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Makes Link always kick the chest to open it, instead of doing the longer "
                                           "chest opening animation for major items."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ImprovedRoll"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Allows Link to chain a new roll by pressing A during a roll, maintaining maximum roll speed."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ImprovedRollSteering"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("ImprovedRoll"), 0); })
        .Options(CheckboxOptions().Tooltip(
            "Allows slight directional steering with the control stick while rolling. "
            "Steering is automatically disabled while Z is held, preserving Z-target roll glitch setups."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipSwimDeepEndAnim"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Skips Link's taking breath animation after coming up from water. "
                                           "This setting does not interfere with getting items from underwater."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterBottleEmpty"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Speeds up emptying animation when dumping out the contents of a bottle."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ClimbSpeed"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(0).Max(12).DefaultValue(0).Format("+%d"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterBlockPush"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(0).Max(5).DefaultValue(0).Format("+%d"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CrawlSpeed"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GlitchAidingCrawlspaces"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("CrawlSpeed"), 0) == 1; })
        .Options(CheckboxOptions().Tooltip("Don't increase crawl speed when exiting glitch-useful crawlspaces.\n"
                                           "Currently it is only the BOTW crawlspace to a locked door."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MweepSpeed"), WIDGET_CVAR_SLIDER_FLOAT)
        .Options(FloatSliderOptions().Min(0.1f).Max(5.0f).DefaultValue(1.0f).Format("%.2fx").Tooltip(
            "Increase the speed of King Zora's move animation (\"mweep\")"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterPauseMenu"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Speeds up animation of the pause menu, similar to Majora's Mask"));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Misc", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipChildStealth"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "The crawlspace into Hyrule Castle goes straight to Zelda, skipping the guards."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipTowerEscape"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Skip the tower escape sequence between Ganondorf and Ganon."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantScarecrow"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && (OTRGlobals::Instance->gRandoContext->GetOption(RSK_STARTING_SCARECROWS_SONG) ||
                             OTRGlobals::Instance->gRandoContext->GetOption(RSK_SHUFFLE_SCARECROWS_SONG));
            info.options->disabledTooltip =
                "This setting is controlled by the randomizer because a randomized save file with the option "
                "\"Start with Scarecrow's Song\" or \"Shuffle Scarecrow's Song\" is currently loaded.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Pierre appears when an Ocarina is pulled out. Requires learning the Scarecrow's Song first.\n"
            "Without the randomizer option \"Start with Scarecrow's Song\" enabled for a seed, this still requires you "
            "to teach the scarecrow the song as both ages before summoning."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterRupeeAccumulator"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Causes your Wallet to fill and empty faster when you gain or lose money."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkulltulaFreeze"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip =
                "This setting is disabled because a randomizer savefile is loaded. Please use the "
                "\"Skip Get Item Animation\" option within the randomizer enhancements instead.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Stops the game from freezing the player when picking up Gold Skulltula Tokens. Does not "
            "apply in randomizer savefiles."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OneHitGoldSkulltulas"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Gold Skulltulas die in a single hit from any attack."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipSaveConfirmation"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Skip the \"Game Saved\" confirmation screen."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("LinkDefaultName"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows you to have \"Link\" as a premade file name."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterBeanSkull"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Makes Gold Skulltulas come out of bean patches faster after bugs dig into the center."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ForgeTime"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(0).Max(3).DefaultValue(3).Format("%d days").Tooltip(
            "Allows you to change the number of days it takes for "
            "Biggoron to forge the Biggoron's Sword."));

    // Graphics
    path.sidebarName = "Graphics";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Mods", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableBombBillboarding"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Disables bombs always rotating to face the camera. To be used in conjunction with mods that want to "
            "replace bombs with 3D objects."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableGrottoRotation"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Disables Grottos rotating with the Camera. To be used in conjunction with mods that want to "
            "replace grottos with 3D objects."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableLinkSwordTrail"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Disables the sword trail effect when swinging Link's sword. Useful when "
                                           "using mods that replace Link's sword model."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("3DSceneRender"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Disables 2D pre-rendered backgrounds. Enable this when using a mod that "
                                           "implements 3D backdrops for these areas.\n"
                                           "Requires Scene Change to alter."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableFixedCamera"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc([](WidgetInfo& info) {
            if (CVarGetInteger(CVAR_ENHANCEMENT("3DSceneRender"), 0) == 0) {
                CVarSetInteger(CVAR_ENHANCEMENT("DisableFixedCamera"), 0);
                info.options->disabled = true;
            } else {
                info.options->disabled = false;
            }
            info.options->disabledTooltip = "Requires \"Disable 2D Pre-Rendered Scenes\" to be enabled.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Disables the fixed camera in maps that use 2D pre-rendered backgrounds. Enable this when using a mod "
            "that implements 3D backdrops for these areas.\n"
            "Requires Scene Change to alter."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TextSpacing"), WIDGET_CVAR_SLIDER_INT)
        .RaceDisable(false)
        .Options(IntSliderOptions().Min(4).Max(6).DefaultValue(6).Tooltip(
            "Space between text characters (useful for HD font textures)."));
    AddWidget(path, "Models & Textures", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableLOD"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Turns off the Level of Detail setting, making models use their Higher-Poly variants at any distance."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EnemyHealthBar"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Renders a health bar for Enemies when Z-Targeted."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NewDrops"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Replaces most 2D items and projectiles on the overworld with their equivalent 3D models."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PauseMenuAnimatedLink"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Turns the Static Image of Link in the Pause Menu's Equipment Subscreen "
                                           "into a model cycling through his idle animations."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EquipmentAlwaysVisible"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Makes all equipment visible, regardless of age."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ScaleAdultEquipmentAsChild"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("EquipmentAlwaysVisible"), 0) == 0;
        })
        .Options(CheckboxOptions().Tooltip(
            "Scales all of the Adult Equipment, as well as moving some a bit, to fit on Child Link better. May "
            "not work properly with some mods."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FirstPersonGauntlets"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Renders Gauntlets when using the Bow and Hookshot like in OoT3D."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShowDoorLocksOnBothSides"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ToTMedallionsColors"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "When Medallions are collected, the Medallion imprints around the Master Sword Pedestal in the Temple "
            "of Time will become colored-in."));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "UI", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MinimalUI"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Hides most of the UI when not needed.\n"
                                           "NOTE: Doesn't activate until scene transition."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableTunicWarningText"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Disables warning text when you don't have the Goron/Zora Tunic on "
                                           "in Hot/Underwater conditions."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RememberMapToggleState"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Preserve the minimap visibility state when going between areas rather than default it to \"on\" "
            "when going through loading zones."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("VisualAgony"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Displays an icon and plays a sound when Stone of Agony should be activated, for those without rumble."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NoHUDHeartAnimation"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Disables the Beating Animation of the Hearts on the HUD."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DrawLineupTick"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Displays a tick in the top center of the screen to help with glitch line-ups in SoH, since traditional "
            "UI based line-ups do not work outside of 4:3"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableBlackBars"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Disables Black Bar Letterboxes during cutscenes and Z-Targeting. NOTE: There may be minor visual "
            "glitches that were covered up by the black bars. Please disable this setting before reporting a bug."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DynamicWalletIcon"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Changes the Rupee in the Wallet icon to match the wallet size you currently have."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AlwaysShowDungeonMinimapIcon"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Always shows dungeon entrance icons on the Minimap."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterAmmoRendering"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Ammo counts in the pause menu will work correctly regardless of the position of items in the Inventory."));

    AddWidget(path, "File Select", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.MoreInfo"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Shows what items you have collected in the File Select screen, like in N64 Randomizer."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.TimeFlow"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("The skybox in the background of the File Select screen will go through the "
                                           "day and night cycle over time."));

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideNormalQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_NORMAL))
        .Options(CheckboxOptions().Tooltip(
            "Hides the original game when selecting a quest type on the File Select screen."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideMasterQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_MASTER))
        .Options(CheckboxOptions().Tooltip(
            "Hides the Master Quest option when selecting a quest type on the File Select screen."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideRandomizerQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_RANDOMIZER))
        .Options(CheckboxOptions().Tooltip(
            "Hides the Randomizer option when selecting a quest type on the File Select screen."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideBossRushQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_BOSSRUSH))
        .Options(CheckboxOptions().Tooltip(
            "Hides the Boss Rush option when selecting a quest type on the File Select screen."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideSpeedrunQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_SPEEDRUN))
        .Options(CheckboxOptions().Tooltip(
            "Hides the Speedrun option when selecting a quest type on the File Select screen."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideSpeedrunMasterQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_SPEEDRUN_MASTER))
        .Options(CheckboxOptions().Tooltip(
            "Hides the Speedrun Master Quest option when selecting a quest type on the File Select screen."));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Misc.", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, "N64 Mode", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_LOW_RES_MODE)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Sets the aspect ratio to 4:3 and lowers resolution to 240p, the N64's native resolution."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RemoveSpinAttackDarkness"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Remove the Darkness that appears when charging a Spin Attack."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableLinkSpinWithGoronPot"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Link will not spin when the Goron Pot starts to spin."));
    AddWidget(path, "Draw Distance", WIDGET_SEPARATOR_TEXT).RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableDrawDistance"), WIDGET_CVAR_SLIDER_INT)
        .RaceDisable(false)
        .Callback([](WidgetInfo& info) {
            if (CVarGetInteger(CVAR_ENHANCEMENT("DisableDrawDistance"), 1) <= 1) {
                CVarSetInteger(CVAR_ENHANCEMENT("DisableKokiriDrawDistance"), 0);
            }
        })
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx").Tooltip(
            "Increases the range in which Actors/Objects are drawn."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableKokiriDrawDistance"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(
            [](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("DisableDrawDistance"), 1) <= 1; })
        .Options(CheckboxOptions().Tooltip(
            "The Kokiri are mystical beings that fade into view when approached. Enabling this will remove their "
            "draw distance."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("WidescreenActorCulling"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Adjusts the Horizontal Culling Plane to account for Widescreen Resolutions."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ExtendedCullingExcludeGlitchActors"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = !CVarGetInteger(CVAR_ENHANCEMENT("WidescreenActorCulling"), 0) &&
                                     CVarGetInteger(CVAR_ENHANCEMENT("DisableDrawDistance"), 1) <= 1;
            info.options->disabledTooltip =
                "Requires Actor Draw Distance to be increased or Widescreen Actor Culling to be enabled.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Exclude Actors that are useful for Glitches from the extended culling ranges. Some actors may still draw "
            "in the extended ranges, but will not \"update\" so that certain glitches that leverage the original "
            "culling requirements will still work.\n\nThe following actors are excluded:\n"
            " - White Clothed Gerudos\n"
            " - King Zora\n"
            " - Gossip Stones\n"
            " - Boulders\n"
            " - Blue Warps\n"
            " - Darunia\n"
            " - Gold Skulltulas"));

    path.sidebarName = "Items";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Equipment", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DpadEquips"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Equip items and equipment on the D-pad. If used with \"D-pad on Pause Screen\", you must "
            "hold C-Up to equip instead of navigate."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ItemUnequip"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows unequipping items from C-Buttons/D-pad by hovering over an equipped "
                                           "item and pressing the button it's equipped to."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AssignableTunicsAndBoots"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows equipping Shields, Tunics and Boots to C-Buttons/D-pad."));
    // TODO: Revist strength toggle, it's currently separate but should probably be locked behind the
    // Equipment toggle settings or be absorbed by it completely.
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EquipmentCanBeRemoved"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Allows equipment to be removed by toggling it on/off in the equipment subscreen."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ToggleStrength"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            if (!CVarGetInteger(CVAR_ENHANCEMENT("ToggleStrength"), 0)) {
                CVarSetInteger(CVAR_ENHANCEMENT("StrengthDisabled"), 0);
            }
        })
        .Options(CheckboxOptions().Tooltip(
            "Allows Strength to be toggled on and off by pressing A on the Strength Upgrade "
            "in the Equipment Subscreen of the Pause Menu. This allows performing some glitches "
            "that require the player to not have Strength."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("UnsheatheWithoutSlashing"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows Link to unsheathe the sword without slashing automatically."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SwordToggle"), WIDGET_CVAR_COMBOBOX)
        .PreFunc(
            [](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("EquipmentCanBeRemoved"), 0) == 0; })
        .Options(ComboboxOptions()
                     .ComboMap(swordToggleModes)
                     .DefaultIndex(SWORD_TOGGLE_NONE)
                     .Tooltip("Introduces Options for unequipping Link's sword\n\n"
                              "None: Only Biggoron's Sword/Giant's Knife can be toggled. Doing so will equip the "
                              "Master Sword.\n\n"
                              "Child Toggle: This will allow for completely unequipping any sword as Child link.\n\n"
                              "Both Ages: Any sword can be unequipped as either age. This may lead to swordless "
                              "glitches as adult."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AskToEquip"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Adds a prompt to equip newly-obtained Swords, Shields, and Tunics."));

    AddWidget(path, "Ocarina", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DpadNoDropOcarinaInput"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Prevent dropping inputs when playing the Ocarina too quickly."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastOcarinaPlayback"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Skip the part where the Ocarina Playback is called when you play a song."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeTravel"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(timeTravelOptions)
                     .DefaultIndex(0)
                     .Tooltip("Allows Link to freely change age by playing the Song of Time.\n"
                              "Time Blocks can still be used properly.\n\n"
                              "Requirements:\n"
                              " - Obtained the Song of Time\n"
                              " - Obtained the Ocarina of Time (depends on selection)\n"
                              " - Obtained the Master Sword (depends on selection)\n"
                              " - Not within range of a Time Block\n"
                              " - Not within range of Ocarina Playing spots"));

    AddWidget(path, "Masks", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_BUNNY_HOOD_NAME, WIDGET_CVAR_COMBOBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && OTRGlobals::Instance->gRandoContext->GetOption(RSK_BUNNY_HOOD).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Bunny Hood Effect\" is currently loaded.";
        })
        .Options(ComboboxOptions()
                     .ComboMap(bunnyHoodEffectMap)
                     .Tooltip("Wearing the Bunny Hood grants a speed and jump boost like in Majora's Mask.\n"
                              "Can also be limited to only the speed boost.\n"
                              "Randomizer logic only accounts for this when the seed's own \"Bunny Hood Effect\" "
                              "setting is on.\n"
                              "Also disables NPC's reactions to wearing the Bunny Hood."));
    AddWidgetFromCVar(path, CVAR_ADULT_MASKS_NAME, WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && OTRGlobals::Instance->gRandoContext->GetOption(RSK_MASKS_AS_ADULT).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Masks as Adult\" is currently loaded.";
        })
        .Options(CheckboxOptions().Tooltip("Allows masks to be equipped normally from the pause menu as adult.\n"
                                           "Randomizer logic only accounts for this when the seed's own "
                                           "\"Masks as Adult\" setting is on."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PersistentMasks"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Stops masks from automatically unequipping in certain situations:\n"
                                      "- When entering a new scene\n"
                                      "- When not in any C-Button or the D-pad\n"
                                      "- When saving and quitting\n"
                                      "- When dying\n"
                                      "- When traveling through time (if \"Masks Equippable as Adult\" is activated)"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HideBunnyHood"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Turns Bunny Hood Invisible while still maintaining its effects."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MaskSelect"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO;
            info.options->disabledTooltip = "This setting is forcefully enabled in randomizer.";
        })
        .Options(CheckboxOptions().Tooltip(
            "After completing the mask trading sub-quest, press A and any direction on the mask "
            "slot to change masks."));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Explosives", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RemoteBombchu"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows you to control a Bombchu after dropping it.\n"
                                           "Control Stick: Steer\n"
                                           "B: Detonate\n"
                                           "A: Quit Control"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NutsExplodeBombs"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Make Deku Nuts explode Bombs, similar to how they interact with Bombchus. "
                                           "This does not affect Bomb Flowers."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RemoveExplosiveLimit"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Removes the cap of 3 active explosives being deployed at once."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("StaticExplosionRadius"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Explosions are now a static size, like in Majora's Mask and OoT3D. Makes Bombchu "
            "hovering much easier."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableFirstPersonChus"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Prevent Bombchus from forcing the camera into first-person mode when released."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterBombchuShopping"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is forcefully enabled when you are playing a randomizer.";
        })
        .Options(
            CheckboxOptions().Tooltip("Bombchus do not sell out when bought, and a 10 pack of Bombchus costs 99 rupees "
                                      "instead of 100."));

    AddWidget(path, "Bow / Slingshot", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SeparateArrows"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Allow the Bow and Magic Arrows to be equipped at the same time on different slots. "
            "NOTE: This will disable the behavior of the 'Equip Dupe' glitch."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipArrowAnimation"), WIDGET_CVAR_CHECKBOX);
    // TODO: See if a Callback could be registered to avoid the need to reload scenes for the next two options.
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BlueFireArrows"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_BLUE_FIRE_ARROWS).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Blue Fire Arrows\" is currently loaded.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Allows Ice Arrows to melt Red Ice. May require a room reload if toggled during gameplay."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SunlightArrows"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_SUNLIGHT_ARROWS).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Sunlight Arrows\" enabled is currently loaded.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Allows Light Arrows to activate Sun Switches. May require a room reload if toggled during gameplay."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BowSlingshotAmmoFix"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows Child Link to use a Bow with Arrows.\n"
                                           "Allows Adult Link to use a Slingshot with Seeds.\n\n"
                                           "Requires glitches or the 'Timeless Equipment' cheat to equip."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BowReticle"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Aiming with a Bow or Slingshot will display a reticle as with the Hookshot "
                                           "when the projectile is ready to fire."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BowArrowCycle"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Allows cycling between different arrow types (Normal, Fire, Ice, Light) while aiming the bow. "
            "Press the R button to cycle to the next available arrow type. "
            "Only works when aiming and only cycles to arrow types you own with sufficient magic."));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Hookshot", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HookshotableReticle"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Makes the Hookshot Reticle use a different color when aiming at hookshotable collision."));

    AddWidget(path, "Boomerang", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastBoomerang"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Instantly return the Boomerang to Link by pressing its item button while "
                                           "it's in the air."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BoomerangFirstPerson"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            if (!CVarGetInteger(CVAR_ENHANCEMENT("BoomerangFirstPerson"), 0)) {
                CVarSetInteger(CVAR_ENHANCEMENT("BoomerangReticle"), 0);
            }
        })
        .Options(CheckboxOptions().Tooltip(
            "Change aiming for the Boomerang from Third-Person to First-Person to see past Link's head."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BoomerangReticle"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("BoomerangFirstPerson"), 0); })
        .Options(CheckboxOptions().Tooltip("Aiming with the Boomerang will display a reticle as with the Hookshot."));

    AddWidget(path, "Magic Spells", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterFarore"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Helps FW persist between ages, gives Child and Adult separate FW points, and can "
            "be used in more places."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastFarores"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Greatly decreases cast time of Farore's Wind magic spell."));

    AddWidget(path, "Bottles", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RebottleBlueFire"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Blue Fire dropped from a bottle can be bottled."));

    // Fixes
    path.sidebarName = "Fixes";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;
    AddWidget(path, "Gameplay Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GravediggingTourFix"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is always enabled in randomized save files.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Fixes a bug where the Gravedigging Tour Heart Piece disappears if the area reloads."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixDampeGoingBackwards"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Fixes Dampé going backwards in certain circumstances when the player is going backwards."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixKokiriForestQuestState"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Fixes Kokiri animation state to match their text state when getting "
                                           "Zelda's Letter before Kokiri Emerald."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixFloorSwitches"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Fixes the two raised floor switches, the one in the Forest Temple basement "
                                           "and the one at the top of the Fire "
                                           "Temple. This will lower them, making activating them easier."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixZoraHintDialogue"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Fixes one Zora's dialogue giving a hint about bringing Ruto's Letter to King Zora to properly occur "
            "before moving King Zora rather than after."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixVineFall"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Prevents immediately falling off climbable surfaces if climbing on the edges."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BushDropFix"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Fixes the bushes to drop items correctly rather than spawning undefined items."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixFlexDrops"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "The flex drop gives whichever ammo you are lowest on, but doesn't check that you own the item to hold "
            "it, so the drop is lost. This makes it skip ammo you can't carry."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EnemySpawnsOverWaterboxes"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Causes respawning enemies, like Stalchildren, to appear on land near bodies of water. "
            "Fixes an incorrect calculation that acted like water underneath ground was above it."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixSawSoftlock"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("SkipText"), 0) == 1;
            info.options->disabledTooltip = "This option is forced on when Skip Text is enabled.";
        })
        .Options(CheckboxOptions().Tooltip(
            "Prevents the Poacher's Saw softlock from mashing through the text, or with Skip Text enabled."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AnubisFix"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Make Anubis Fireballs do Fire damage when reflected back at them with the Mirror Shield."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GCDoorsAfterFireFix"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Forces Goron City doors open if you somehow complete Fire Temple without talking to Goron Link"
            " and receiving the Goron Tunic."));

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MQWaterLockFix"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is forcefully enabled when you are playing a Randomizer.";
        })
        .Options(CheckboxOptions().Tooltip(
            "The second small key lock in MQ Water Temple is removed before the player can reach it by a shared flag "
            "with some Stalfos on the way to Dark Link.\n"
            "Enabling this will cause that lock to use a different flag, working as intended."));

    AddWidget(path, "Item-related Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DekuNutUpgradeFix"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Prevents the Forest Stage Deku Nut upgrade from becoming unobtainable "
                                           "after receiving the Poacher's Saw."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CrouchStabHammerFix"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            if (!CVarGetInteger(CVAR_ENHANCEMENT("CrouchStabHammerFix"), 0)) {
                CVarClear(CVAR_ENHANCEMENT("CrouchStabFix"));
            }
        })
        .Options(CheckboxOptions().Tooltip(
            "Make the Megaton Hammer's crouch stab able to destroy rocks without first swinging it normally."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CrouchStabFix"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(
            [](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("CrouchStabHammerFix"), 0) == 0; })
        .Options(CheckboxOptions().Tooltip("Make crouch stabbing always do the same damage as a regular slash."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixBrokenGiantsKnife"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is forcefully enabled when you are playing a Randomizer.";
        })
        .Callback([](WidgetInfo& info) {
            bool hasGiantsKnife = CHECK_OWNED_EQUIP(EQUIP_TYPE_SWORD, EQUIP_INV_SWORD_BIGGORON);
            bool hasBrokenKnife = CHECK_OWNED_EQUIP_ALT(EQUIP_TYPE_SWORD, EQUIP_INV_SWORD_BROKENGIANTKNIFE);
            bool knifeIsBroken = gSaveContext.swordHealth == 0.0f;

            if (hasGiantsKnife && (hasBrokenKnife != knifeIsBroken)) {
                func_800849EC(gPlayState);
            }
        })
        .Options(
            CheckboxOptions().Tooltip("Fixes the Broken Giant's Knife flag not being reset when Medigoron fixes it."));

    AddWidget(path, "Camera Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixCameraDrift"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Fixes camera slightly drifting to the left when standing still due to a "
                                           "math error. May impact certain glitches."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixCameraSwing"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Fixes camera getting stuck on collision when standing still. Also fixes slight shift "
            "back in camera when Link stops moving. May impact certain glitches."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixHangingLedgeSwingRate"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Fixes camera swing rate when the player falls off a ledge and the camera "
                                           "swings around. May impact certain glitches."));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Graphical Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixMenuLR"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Makes the L and R buttons in the pause menu the same color."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixDungeonMinimapIcon"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Removes the Dungeon Entrance icon on the top-left corner of the screen when no dungeon is present on the "
            "current map."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TwoHandedIdle"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Re-Enables the two-handed idle animation, a seemingly finished animation that was disabled on accident "
            "in the original game."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NaviTextFix"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip("Correctly centers the Navi text prompt on the HUD's C-Up button."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GerudoWarriorClothingFix"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Prevent the Gerudo Warrior's clothes changing color when changing Link's tunic or "
            "using bombs in front of her."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixTexturesOOB"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) { ApplyAuthenticGfxPatches(); })
        .Options(CheckboxOptions().Tooltip(
            "Fixes authentic out of bounds texture reads, instead loading textures with the correct size."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixEyesOpenWhileSleeping"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Fixes Link's eyes being open in the opening cutscene when he is supposed to be sleeping."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixHammerHand"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Fixes Adult Link having a backwards left hand when holding the Megaton Hammer."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SceneSpecificDirtPathFix"), WIDGET_CVAR_COMBOBOX)
        .RaceDisable(false)
        .Options(
            ComboboxOptions()
                .ComboMap(zFightingOptions)
                .DefaultIndex(ZFIGHT_FIX_DISABLED)
                .Tooltip("Disabled: Paths vanish more the higher the resolution (Z-Fighting is based on resolution).\n"
                         "Consistent: Certain paths vanish the same way in all resolutions.\n"
                         "No Vanish: Paths do not vanish, Link seems to sink in to some paths.\n"
                         "This might affect other decal effects."));

    AddWidget(path, "Audio Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SilverRupeeJingleExtend"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Adds 5 higher pitches for the Silver Rupee Jingle for the rooms with more than 5 Silver Rupees. "
            "Only relevant for playthroughs involving Master Quest Dungeons."));

    AddWidget(path, "Desync Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixDaruniaDanceSpeed"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Fixes Darunia's dancing speed so he dances to the beat of Saria's Song, like in the Original Game."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CreditsFix"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Extend certain credits scenes so the music lines up properly with the visuals. (PAL only)"));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Graphical Restorations", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RedGanonBlood"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(
            CheckboxOptions().Tooltip("Restore the original red blood from NTSC 1.0/1.1. Disable for Green blood."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GSCutscene"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Restore pre-release behavior where defeating a Gold Skulltula will play a cutscene showing it die."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PulsateBossIcon"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Restores an unfinished feature to pulsate the boss room icon when you are in the boss room."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SariaGestureFriendsForever"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .Options(CheckboxOptions().Tooltip(
            "Restores an unused animation of Saria when she says, \"Saria and Link will be friends forever.\""));

    AddWidget(path, "Glitch Restorations", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HoverFishing"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Restore a bug from NTSC 1.0 that allows casting the Fishing Rod while using the Hover Boots."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("N64WeirdFrames"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Restores N64 Weird Frames allowing weirdshots and weirdslides to behave the same as N64."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchusOOB"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Allows Bombchus to explode out of bounds. Similar to GameCube and Wii VC."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("QuickPutaway"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Restore a bug from NTSC 1.0 that allows putting away an item without an animation and performing "
            "Putaway Ocarina Items."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("QuickBongoKill"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Restore a bug from NTSC 1.0 that allows bypassing Bongo Bongo's intro cutscene to quickly kill him."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EarlyEyeballFrog"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Restores King Zora to his NTSC 1.0/1.1 functionality.\n"
                                           "This allows for multiple glitches including \"Early Eyeball Frog\" "
                                           "(which allows you to obtain the eyeball frog from King Zora instead of the "
                                           "Zora Tunic by Holding Shield) and Text Transfer Glitch.\n"
                                           "However this reintroduces harmful glitches with King Zora as well that "
                                           "cause him to temporaraly become non-functional."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ChildHookshotSoftlock"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Using the Hookshot as child softlocks."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GetItemManipulation"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(getItemManipulationOptions)
                     .DefaultIndex(GIM_DISABLED)
                     .Tooltip("Restores Get Item Manipulation.\n"
                              "NTSC and PAL have separate tables."));

    AddWidget(path, "Misc Restorations", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NGCKaleidoSwitcher"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Makes L and R switch pages like on the GameCube. Z opens the Debug Menu instead."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("WideShutterDoorRange"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Restores the wider range of certain shutter doors from NTSC 1.0.\n"
                                           "Notably affects Jabu-Jabu and boss doors."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GraveHoles"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Restores NTSC 1.0 behavior where Link jumps over grave holes and grabs the ledges."));

    // Difficulty Options
    path.sidebarName = "Difficulty";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Health", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PermanentHeartLoss"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "When you lose 4 quarters of a heart you will permanently lose that Heart Container.\n\n"
            "Disabling this after the fact will restore your Heart Containers."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DamageMult"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions().ComboMap(allPowers).DefaultIndex(0).Tooltip(
            "Modifies all sources of damage not affected by other sliders:\n"
            "2x: Can survive all common attacks from the start of the game.\n"
            "4x: Dies in 1 hit to any substantial attack from the start of the game.\n"
            "8x: Can only survive trivial damage from the start of the game.\n"
            "16x: Can survive all common attacks with max health without double defense.\n"
            "32x: Can survive all common attacks with max health and double defense.\n"
            "64x: Can survive trivial damage with max health without double defense.\n"
            "128x: Can survive trivial damage with max health and double defense.\n"
            "256x: Cannot survive damage."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FallDamageMult"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions().ComboMap(subPowers).Tooltip(
            "Modifies all fall damage:\n"
            "2x: Can survive all fall damage from the start of the game.\n"
            "4x: Can only survive short fall damage from the start of the game.\n"
            "8x: Cannot survive any fall damage from the start of the game.\n"
            "16x: Can survive all fall damage with max health without double defense.\n"
            "32x: Can survive all fall damage with max health and double defense.\n"
            "64x: Can survive short fall damage with double defense.\n"
            "128x: Cannot survive fall damage."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("VoidDamageMult"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(subSubPowers)
                     .DefaultIndex(0)
                     .Tooltip("Modifies damage taken after falling into a void:\n"
                              "2x: Can survive void damage from the start of the game.\n"
                              "4x: Cannot survive void damage from the start of the game.\n"
                              "8x: Can survive void damage twice with max health without double defense.\n"
                              "16x: Can survive void damage with max health without double defense.\n"
                              "32x: Can survive void damage with max health and double defense.\n"
                              "64x: Cannot survive void damage."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BonkDamageMult"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(bonkDamageValues)
                     .DefaultIndex(BONK_DAMAGE_NONE)
                     .Tooltip("Modifies Damage taken after Bonking."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FullHealthSpawn"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Respawn with Full Health instead of 3 hearts."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NoHeartDrops"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Disables Heart Drops, but not Heart Placements, like from a Deku Scrub running off.\n"
            "This simulates Hero Mode from other games in the series."));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Drops", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NoRandomDrops"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Disables Random Drops, except from the Goron Pot, Dampe, and Bosses."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EnableBombchuDrops"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && GameInteractor::IsSaveLoaded(true) &&
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_ENABLE_BOMBCHU_DROPS).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Enable Bombchu Drops\" is loaded.";
        })
        .Options(CheckboxOptions().Tooltip("Bombchus will sometimes drop in place of Bombs."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TreesDropSticks"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Bonking into Trees will have a chance to drop up to 3 Sticks. Must have obtained sticks previously."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DampeDropRate"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(dampeDropRates)
                     .DefaultIndex(DAMPE_NORMAL)
                     .Tooltip("Adjusts rate Dampe drops flames during race."));

    AddWidget(path, "Miscellaneous", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DeleteFileOnDeath"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Dying will delete your file.\n\n" ICON_FA_EXCLAMATION_TRIANGLE
                                           " WARNING " ICON_FA_EXCLAMATION_TRIANGLE
                                           "\nTHIS IS IRREVERSIBLE!\nUSE AT YOUR OWN RISK!"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SwitchTimerMultiplier"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(-5).Max(5).DefaultValue(0).Format("%+d").Tooltip(
            "-5 will be half as much time, +5 will be 6x as much time. Affects timed switches, torches, GTG statue "
            "eyes, & doors in race with Dampe."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HazardTimerMin"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions()
                     .Min(0)
                     .Max(150)
                     .DefaultValue(0)
                     .Format("%d seconds")
                     .Tooltip("Limits how low heat timer or underwater timer can start."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GoronPot"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Always get the Heart Piece/Purple Rupee from the Spinning Goron Pot."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DampeWin"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Always win the Heart Piece/Purple Rupee on the first dig in Dampe's Grave Digging game. "
            "In a Randomizer file, this defaults to on if this enhancement has never been changed."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AllDogsRichard"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("All dogs can be traded in and will count as Richard."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CuccoStayDurationMult"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx").Tooltip(
            "Cuccos will stay in place longer after putting them down, by a multiple of the value of the slider."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CuccosToReturn"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(0).Max(7).DefaultValue(7).Format("%d").Tooltip(
            "The amount of cuccos needed to receive the bottle from Anju the Cucco Lady."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NayrusLoveDuration"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions()
                     .Min(5)
                     .Max(120)
                     .DefaultValue(60)
                     .Format("%d seconds")
                     .Tooltip("Adjusts the amount of time Nayru's Love will stay active once used.\n"
                              "Default: 60 seconds"));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Enemies", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HyperBosses"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("All Major Bosses move and act twice as fast."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HyperEnemies"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("All Regular Enemies and Mini-Bosses move and act twice as fast."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GuardVision"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("LeeverSpawnRate"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions()
                     .Min(0)
                     .Max(10)
                     .DefaultValue(0)
                     .Format("%d seconds")
                     .Tooltip("The time between groups of Leevers spawning."));

    // Minigames
    path.sidebarName = "Minigames";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Shooting Gallery", WIDGET_SEPARATOR_TEXT);
    auto shootingGalleryDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = !CVarGetInteger(CVAR_ENHANCEMENT("CustomizeShootingGallery"), 0);
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeShootingGallery"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Turn on/off changes to the shooting gallery behavior."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantShootingGalleryWin"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(shootingGalleryDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Skips the Shooting Gallery minigame."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ConstantAdultGallery"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(shootingGalleryDisabledFunc)
        .Options(CheckboxOptions().Tooltip(
            "Forces the rupee order to not be randomized as adult, making it the same as child."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShootingGalleryAmmoChild"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(shootingGalleryDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(10)
                     .Max(30)
                     .DefaultValue(15)
                     .Format("%d seeds")
                     .Tooltip("The ammunition at the start of the Shooting Gallery minigame as Child."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShootingGalleryAmmoAdult"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(shootingGalleryDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(10)
                     .Max(30)
                     .DefaultValue(15)
                     .Format("%d arrows")
                     .Tooltip("The ammunition at the start of the Shooting Gallery minigame as Adult."));

    AddWidget(path, "Bombchu Bowling", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeBombchuBowling"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Turn on/off changes to the Bombchu Bowling behavior."));
    auto bombchuBowlingDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeBombchuBowling"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchuBowlingNoSmallCucco"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(bombchuBowlingDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Prevents the small Cucco from appearing in the Bombchu Bowling minigame."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchuBowlingNoBigCucco"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(bombchuBowlingDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Prevents the big Cucco from appearing in the Bombchu Bowling minigame."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchuBowlingAmmo"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(bombchuBowlingDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(3)
                     .Max(20)
                     .DefaultValue(10)
                     .Format("%d bombchus")
                     .Tooltip("The number of Bombchus available at the start of the Bombchu Bowling minigame."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchuBowlingFirstPrize"), WIDGET_CVAR_COMBOBOX)
        .PreFunc(bombchuBowlingDisabledFunc)
        .Options(ComboboxOptions()
                     .ComboMap(bombchuBowlingFirstPrizeOptions)
                     .DefaultIndex(BOWLING_FIRST_PRIZE_RANDOM)
                     .Tooltip("The prize the cycle starts on."));
    AddWidget(path, "Horseback Archery", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeHorsebackArchery"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Turn on/off changes to the Horseback Archery minigame behavior."));
    auto hbaDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeHorsebackArchery"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantHorsebackArcheryWin"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(hbaDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Skips the Horseback Archery minigame, automatically awarding the prize."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HorsebackArcheryAlwaysScore"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(hbaDisabledFunc)
        .Options(CheckboxOptions().Tooltip(
            "Every arrow that hits a target scores 100 points (inner ring) regardless of where it lands."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HorsebackArcheryAmmo"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(hbaDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(15)
                     .Max(40)
                     .DefaultValue(20)
                     .Format("%d arrows")
                     .Tooltip("The number of arrows available at the start of the Horseback Archery minigame."));

    AddWidget(path, "Frogs' Ocarina Game", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeFrogsOcarinaGame"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Turn on/off changes to the Frogs' Ocarina Game behavior."));
    auto frogsOcarinaGameDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeFrogsOcarinaGame"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantFrogsGameWin"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(frogsOcarinaGameDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Skips the Frogs' Ocarina Game."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FrogsUnlimitedFailTime"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(frogsOcarinaGameDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Removes the timer to play back the song."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FrogsModifyFailTime"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = !CVarGetInteger(CVAR_ENHANCEMENT("CustomizeFrogsOcarinaGame"), 0) ||
                                     CVarGetInteger(CVAR_ENHANCEMENT("FrogsUnlimitedFailTime"), 0);
            info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off or "
                                            "\"Unlimited Playback Time\" is on.";
        })
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx").Tooltip(
            "Adjusts the time allowed for playback before failing."));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Lost Woods Ocarina Game", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeOcarinaGame"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Turn on/off changes to the Lost Woods Ocarina Game behavior."));
    auto ocarinaMemoryGameDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeOcarinaGame"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantOcarinaGameWin"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Skips the Lost Woods Ocarina Memory Game."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.NoteSpeed"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx").Tooltip(
            "Adjust the speed that the Skull Kids play the notes."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaUnlimitedFailTime"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Removes the timer to play back the song."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.StartingNotes"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(1)
                     .Max(8)
                     .DefaultValue(3)
                     .Format("%d notes")
                     .Tooltip("Adjust the number of notes the Skull Kids play to start the first round."));
    int roundMin = CVarGetInteger(CVAR_ENHANCEMENT("OcarinaGame.StartingNotes"), 3);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.RoundOneNotes"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(roundMin)
                     .Max(8)
                     .DefaultValue(5)
                     .Format("%d notes")
                     .Tooltip("Adjust the number of notes you need to play to end the first round."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.RoundTwoNotes"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(roundMin)
                     .Max(8)
                     .DefaultValue(6)
                     .Format("%d notes")
                     .Tooltip("Adjust the number of notes you need to play to end the second round."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.RoundThreeNotes"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(roundMin)
                     .Max(8)
                     .DefaultValue(8)
                     .Format("%d notes")
                     .Tooltip("Adjust the number of notes you need to play to end the third round."));

    AddWidget(path, "Forest Temple", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipAmyPuzzle"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Amy's block-pushing puzzle is instantly solved."));

    AddWidget(path, "Ingo's Race", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("IngoRaceOnce"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(ingoRaceOptions)
                     .DefaultIndex(INGO_RACE_TWICE)
                     .Tooltip("Number of races Link must win against Ingo to earn Epona. "
                              "Only works if Link is riding Epona, not the other rideable horse."));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Rupee Diving Game", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DivingGame.TimeLimit"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(30).Max(120).DefaultValue(50).Format("%d seconds"));

    AddWidget(path, "Fishing", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeFishing"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Turn on/off changes to the Fishing behavior."));
    auto fishingDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeFishing"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantFishing"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc)
        .Options(CheckboxOptions().Tooltip("All fish will be caught instantly."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GuaranteeFishingBite"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc)
        .Options(CheckboxOptions().Tooltip("When a line is stable, guarantee a bite. Otherwise use Default logic."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FishNeverEscape"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Once a hook has been set, Fish will never let go while being reeled in."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("LoachesAlwaysAppear"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc)
        .Options(
            CheckboxOptions().Tooltip("Loaches will always appear in the fishing pond instead of every four visits."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipKeepConfirmation"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc)
        .Options(
            CheckboxOptions().Tooltip("The Pond Owner will not ask to confirm if you want to keep a smaller Fish."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AllHyruleLoaches"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc)
        .Options(CheckboxOptions().Tooltip("Every fish in the Fishing Pond will always be a Hyrule Loach.\n\n"
                                           "NOTE: This requires reloading the area."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MinimumFishWeightChild"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(fishingDisabledFunc)
        .Options(IntSliderOptions().Min(3).Max(10).DefaultValue(10).Format("%d lbs.").Tooltip(
            "The minimum weight for the unique Fishing Reward as a child."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MinimumFishWeightAdult"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(fishingDisabledFunc)
        .Options(IntSliderOptions().Min(6).Max(13).DefaultValue(13).Format("%d lbs.").Tooltip(
            "The minimum weight for the unique fishing reward as an adult."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FishingBlankB"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allow fishing even when not having any item equipped on the B button, "
                                           "fixing a vanilla bug. Always enabled in randomizer."));

    AddWidget(path, "Multiple Prizes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DampeBothPrizes"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is forcefully enabled when you are playing a Randomizer.";
        })
        .Options(CheckboxOptions().Tooltip("Dampe awards both prizes on the first race, not just the Hookshot."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HorsebackArcheryBothPrizes"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Link can win both Horseback Archery prizes in one attempt"));

    // Extra Modes
    path.sidebarName = "Extra Modes";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BounceOffWalls"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Allows Link to bounce off walls when linear velocity is high enough. This is "
                                      "relevant when frequently being knocked back by traps, CC, or in Anchor."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MirroredWorldMode"), WIDGET_CVAR_COMBOBOX)
        .Options(
            ComboboxOptions()
                .DefaultIndex(MIRRORED_WORLD_OFF)
                .ComboMap(mirroredWorldModes)
                .Tooltip(
                    "Mirrors the world horizontally:\n\n"
                    " - Always: Always mirror the world.\n"
                    " - Random: Randomly decide to mirror the world on each scene change.\n"
                    " - Random (Seeded): Scenes are mirrored based on the current randomizer seed/file.\n"
                    " - Dungeons: Mirror the world in Dungeons.\n"
                    " - Dungeons (Vanilla): Mirror the world in Vanilla Dungeons.\n"
                    " - Dungeons (MQ): Mirror the world in MQ Dungeons.\n"
                    " - Dungeons Random: Randomly decide to mirror the world in Dungeons.\n"
                    " - Dungeons Random (Seeded): Dungeons are mirrored based on the current randomizer seed/file."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("IvanCoopModeEnabled"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Enables Ivan the Fairy. Player 2 can control Ivan and press the C-Buttons to use items and mess with "
            "Player 1!"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DogFollowsEverywhere"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows dogs to follow you anywhere you go, even if you leave the Market."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RupeeDash"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Rupees reduce over time; Link suffers damage when the count hits 0."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RupeeDashScaling"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("RupeeDash"), 0) == 0; })
        .Options(CheckboxOptions().DefaultValue(true).Tooltip("The larger Link's wallet, the faster Rupees reduce."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RupeeDashInterval"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc([](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("RupeeDash"), 0) == 0; })
        .Options(IntSliderOptions()
                     .Min(1)
                     .Max(10)
                     .DefaultValue(5)
                     .Format("%d seconds")
                     .Tooltip("Interval between Rupee reduction in Rupee Dash Mode."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShadowTag"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("A Wallmaster follows Link everywhere, don't get caught!"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HurtContainer"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Changes Heart Piece and Heart Container functionality.\n\n"
                                           " - Each Heart Container or full Heart Piece reduces Link's Hearts by 1.\n"
                                           " - Can be enabled retroactively after a File has already started."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ExtraTraps.Enabled"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Enables additional Trap variants."));

    AddWidget(path, "Trap Options", WIDGET_SEPARATOR_TEXT).PreFunc([](WidgetInfo& info) {
        info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0;
    });

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(
            [](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0; });

    AddWidget(path, "Tier 1 Traps:", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0;
    });
    AddWidget(path, "Freeze Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Ice"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Freeze Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Ice"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Burn Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Burn"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Burn Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Burn"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Shock Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Shock"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Shock Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Shock"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Tier 2 Traps:", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0;
    });

    AddWidget(path, "Knockback Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Knockback"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Knockback Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Knockback"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Speed Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Speed"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Speed Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Speed"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Bomb Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Bomb"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Bomb Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Bomb"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Tier 3 Traps:", WIDGET_TEXT).PreFunc([](WidgetInfo& info) {
        info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0;
    });

    AddWidget(path, "Void Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Void"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Void Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Void"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Ammo Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Ammo"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Ammo Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Ammo"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Death Traps", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Kill"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        });

    AddWidget(path, "Death Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Kill"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    AddWidget(path, "Teleport Traps", WIDGET_CVAR_COMBOBOX)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Teleport"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) != 0;
        })
        .Options(ComboboxOptions()
                     .ComboMap(teleportTrapModes)
                     .DefaultIndex(TELEPORT_TRAP_OFF)
                     .Tooltip("Where a Teleport Trap can send you. Off keeps them out of the trap pool.\n\n"
                              "Simple: Link's House and the six warp song pads.\n"
                              "Advanced: The same pool the randomizer uses when it shuffles spawns and warp songs."));

    AddWidget(path, "Teleport Traps Weight", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_ENHANCEMENT("ExtraTraps.Teleport"))
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.Enabled"), 0) == 0 ||
                            CVarGetInteger(CVAR_ENHANCEMENT("ExtraTraps.WeightedTraps"), 0) == 0;
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(100).Tooltip("Set to zero (0) to disable."));

    // Cheats
    path.sidebarName = "Cheats";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Infinite...", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("InfiniteMoney"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_CHEAT("InfiniteHealth"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_CHEAT("InfiniteAmmo"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_CHEAT("InfiniteMagic"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_CHEAT("InfiniteNayru"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_CHEAT("InfiniteEponaBoost"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Items", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("TimelessEquipment"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows any item to be equipped, regardless of age.\n"
                                           "Also allows child to use adult strength upgrades."));
    AddWidgetFromCVar(path, CVAR_CHEAT("NoRestrictItems"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows you to use any item at any location"));
    AddWidgetFromCVar(path, CVAR_CHEAT("SuperTunic"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Makes every tunic have the effects of every other tunic."));
    AddWidgetFromCVar(path, CVAR_CHEAT("FireproofDekuShield"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Prevents the Deku Shield from burning on contact with fire."));
    AddWidgetFromCVar(path, CVAR_CHEAT("ShieldTwoHanded"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "This allows you to put up your shield with any two-handed weapon in hand except for Deku Sticks."));
    AddWidgetFromCVar(path, CVAR_CHEAT("DekuStick"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions().ComboMap(dekuStickCheat).DefaultIndex(DEKU_STICK_NORMAL));
    AddWidgetFromCVar(path, CVAR_CHEAT("BombTimerMultiplier"), WIDGET_CVAR_SLIDER_FLOAT)
        .Options(FloatSliderOptions().Format("%.2f").Min(0.1f).Max(5.0f).DefaultValue(1.0f));
    AddWidgetFromCVar(path, CVAR_CHEAT("HookshotEverything"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Makes every surface in the game hookshotable."));
    AddWidgetFromCVar(path, CVAR_CHEAT("HookshotReachMultiplier"), WIDGET_CVAR_SLIDER_FLOAT)
        .Options(FloatSliderOptions().Format("%.2f").Min(1.0f).Max(5.0f));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Misc", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("NoClip"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows you to walk through walls."));
    AddWidgetFromCVar(path, CVAR_CHEAT("ClimbEverything"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Makes every surface in the game climbable."));
    AddWidgetFromCVar(path, CVAR_CHEAT("MoonJumpOnL"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Holding L makes you float into the air."));
    AddWidgetFromCVar(path, CVAR_CHEAT("NoRedeadFreeze"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Prevents ReDeads and Gibdos from being able to freeze you with their scream."));
    AddWidgetFromCVar(path, CVAR_CHEAT("NoKeeseGuayTarget"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Keese and Guay no longer target you and simply ignore you as if you were wearing the "
            "Skull Mask."));
    AddWidgetFromCVar(path, CVAR_CHEAT("DisableSandstorm"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Disables sandstorm effect in Haunted Wasteland."));
    AddWidgetFromCVar(path, CVAR_CHEAT("GSTargetable"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Allows Z-Targeting Gold Skulltulas."));

    AddWidget(path, "Glitch Aids", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("EasyFrameAdvance"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip(
            "Continue holding START button when unpausing to only advance a single frame and then re-pause."));
    AddWidgetFromCVar(path, CVAR_CHEAT("EasyISG"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Passive Infinite Sword Glitch\n"
                                           "It makes your sword's swing effect and hitbox stay active indefinitely."));
    AddWidgetFromCVar(path, CVAR_CHEAT("EasyQPA"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Gives you the glitched damage value of the quick put away glitch."));
    AddWidget(path, "Clear Cutscene Pointer", WIDGET_BUTTON)
        .Callback([](WidgetInfo& info) { GameInteractor::RawAction::ClearCutscenePointer(); })
        .Options(ButtonOptions()
                     .Tooltip("Clears the cutscene pointer to a value safe for wrong warps.")
                     .Size(UIWidgets::Sizes::Inline));

    AddWidget(path, "Despawn Timers", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("DropsDontDie"), WIDGET_CVAR_CHECKBOX)
        .Options(
            CheckboxOptions().Tooltip("Drops from enemies, grass, etc. don't disappear after a set amount of time."));
    AddWidgetFromCVar(path, CVAR_CHEAT("NoFishDespawn"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Prevents fish from automatically despawning after a while when dropped."));
    AddWidgetFromCVar(path, CVAR_CHEAT("NoBugsDespawn"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Prevents bugs from automatically despawning after a while when dropped."));

    AddWidget(path, "Time of Day", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("FreezeTime"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Freezes the time of day."));
    AddWidgetFromCVar(path, CVAR_CHEAT("TimeSync"), WIDGET_CVAR_CHECKBOX)
        .Options(CheckboxOptions().Tooltip("Syncs the in-game time with the real world time."));

    AddWidget(path, "Instant Age Change", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, "Change Age", WIDGET_BUTTON)
        .Options(ButtonOptions().Tooltip("Switches Link's age and reloads the area.").Size(UIWidgets::Sizes::Inline))
        .Callback([](WidgetInfo& info) { SwitchAge(); });

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Speed Modifier", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("SpeedModifier.SpeedToggle"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_CHEAT("SpeedModifier.DoesntChangeJump"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_CHEAT("SpeedModifier.Value"), WIDGET_CVAR_SLIDER_FLOAT)
        .Options(FloatSliderOptions().IsPercentage().Min(0.01f).Max(5.0f).DefaultValue(1.0f).ShowButtons(true).Format(
            "%.0f%%"));
    AddWidgetFromCVar(path, CVAR_CHEAT("SpeedModifier.Btn"), WIDGET_CVAR_BTN_SELECTOR)
        .Options(
            BtnSelectorOptions()
                .DefaultValue(BTN_CUSTOM_MODIFIER1)
                .Tooltip("Buttons that activate Speed Modifier 1.\n\n"
                         "If \"Toggle modifier instead of holding\" is off, hold this combo to apply the modifier.\n"
                         "If it is on, tap this combo to toggle the modifier on/off."));

    AddWidget(path, "Save States", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, ICON_FA_EXCLAMATION_TRIANGLE " WARNING!!!! " ICON_FA_EXCLAMATION_TRIANGLE, WIDGET_TEXT)
        .Options(TextOptions().Color(Colors::Orange));
    AddWidget(path,
              "These are NOT like emulator states. They do not save your game progress "
              "and they WILL break across transitions and load zones (like doors). "
              "Support for related issues will not be provided.",
              WIDGET_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("SaveStatePromise"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            CVarSetInteger(CVAR_CHEAT("SaveStatesEnabled"), 0);
            Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
        });
    AddWidget(path, "I understand, enable save states", WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_CHEAT("SaveStatePromise"), 0) == 0; })
        .CVar(CVAR_CHEAT("SaveStatesEnabled"))
        .Options(CheckboxOptions().Tooltip("F5 to save, F6 to change slots, F7 to load"));

    AddWidget(path, "Beta Quest", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_CHEAT("EnableBetaQuest"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.options->disabled = !isBetaQuestEnabled; })
        .Callback([](WidgetInfo& info) {
            if (CVarGetInteger(CVAR_CHEAT("EnableBetaQuest"), 0) == 0) {
                CVarClear(CVAR_CHEAT("BetaQuestWorld"));
            } else {
                CVarSetInteger(CVAR_CHEAT("BetaQuestWorld"), 0);
            }
            std::reinterpret_pointer_cast<Ship::ConsoleWindow>(
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->GetGuiWindow("Console"))
                ->Dispatch("reset");
            Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
        })
        .Options(CheckboxOptions().Tooltip("Turns on OoT Beta Quest. *WARNING*: This will reset your game!"));
    AddWidgetFromCVar(path, CVAR_CHEAT("BetaQuestWorld"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = info.isHidden = CVarGetInteger(CVAR_CHEAT("EnableBetaQuest"), 0) == 0;
        })
        .Callback([](WidgetInfo& info) {
            std::reinterpret_pointer_cast<Ship::ConsoleWindow>(
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->GetGuiWindow("Console"))
                ->Dispatch("reset");
            Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
        })
        .Options(IntSliderOptions().DefaultValue(0).Min(0).Max(8).Tooltip(
            "Set the Beta Quest world to explore. *WARNING*: Changing this will reset your game!\n"
            "Ctrl+Click to type in a value."));

    // Cosmetics Editor
    path.sidebarName = "Cosmetics Editor";
    AddSidebarEntry("Enhancements", path.sidebarName, 1);
    path.column = SECTION_COLUMN_1;
    AddWidget(path, "Popout Cosmetics Editor Window", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("CosmeticsEditor"))
        .RaceDisable(false)
        .WindowName("Cosmetics Editor")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Cosmetics Editor Window."));

    // Audio Editor
    path.sidebarName = "Audio Editor";
    AddSidebarEntry("Enhancements", path.sidebarName, 1);
    AddWidget(path, "Popout Audio Editor Window", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("AudioEditor"))
        .RaceDisable(false)
        .WindowName("Audio Editor")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Audio Editor Window."));

    // Gameplay Stats
    path.sidebarName = "Gameplay Stats";
    AddSidebarEntry("Enhancements", path.sidebarName, 2);
    AddWidget(path, "Popout Gameplay Stats Window", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("GameplayStats"))
        .RaceDisable(false)
        .WindowName("Gameplay Stats")
        .HideInSearch(true)
        .Options(WindowButtonOptions().Tooltip("Enables the separate Gameplay Stats Window."));

    // Time Splits
    path.sidebarName = "Time Splits";
    AddSidebarEntry("Enhancements", path.sidebarName, 1);
    AddWidget(path, "Popout Timesplits Settings", WIDGET_WINDOW_BUTTON)
        .CVar("gWindows.Timesplits.Settings")
        .WindowName("Time Splits Settings Window");

    // Timers
    path.sidebarName = "Timers";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    AddWidget(path, "Toggle Timers Window", WIDGET_WINDOW_BUTTON)
        .CVar(CVAR_WINDOW("TimeDisplayEnabled"))
        .RaceDisable(false)
        .WindowName("Additional Timers")
        .Options(WindowButtonOptions().Tooltip("Enables the separate Additional Timers Window."));
    AddWidget(path, "Font Scale: %.2fx", WIDGET_CVAR_SLIDER_FLOAT)
        .CVar(CVAR_TIME_DISPLAY("FontScale"))
        .RaceDisable(false)
        .Callback([](WidgetInfo& info) { TimeDisplayInitSettings(); })
        .Options(FloatSliderOptions().Min(1.0f).Max(5.0f).DefaultValue(1.0f).Format("%.2fx"));
    AddWidget(path, "Hide Background", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_TIME_DISPLAY("ShowWindowBG"))
        .RaceDisable(false)
        .Callback([](WidgetInfo& info) { TimeDisplayInitSettings(); });
    for (auto& timer : timeDisplayList) {
        AddWidget(path, timer.timeLabel, WIDGET_CVAR_CHECKBOX)
            .RaceDisable(false)
            .CVar(timer.timeEnable)
            .Callback([](WidgetInfo& info) { TimeDisplayUpdateDisplayOptions(); });
    }
}

} // namespace SohGui
