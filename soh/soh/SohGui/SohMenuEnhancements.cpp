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
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AutosaveNotification"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("Autosave"), 0); })
        .RaceDisable(false)
        .Options(CheckboxOptions().DefaultValue(true));

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RememberSaveLocation"), WIDGET_CVAR_CHECKBOX);

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterSaveMenu"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Containers Match Contents", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ChestSizeAndTextureMatchContents"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            if (!CVarGetInteger(CVAR_ENHANCEMENT("ChestSizeAndTextureMatchContents"), 0)) {
                CVarSetInteger(CVAR_ENHANCEMENT("ChestSizeDependsStoneOfAgony"), 0);
            }
        })
        .Options(CheckboxOptions().DefaultValue(false));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ChestSizeDependsStoneOfAgony"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("ChestSizeAndTextureMatchContents"), 0);
        });

    AddWidget(path, "Time of Day", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NightGSAlwaysSpawn"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DayGravePull"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DampeAllNight"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MarketSneak"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OpenAllHours"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && OTRGlobals::Instance->gRandoContext->GetOption(RSK_LOCK_OVERWORLD_DOORS).Is(RO_GENERIC_ON);
        })
        .Options(
            CheckboxOptions()
                .DisabledTooltip("This is not compatible with the Locked Overworld Doors Randomizer option."));

    AddWidget(path, "Pause Menu", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PauseAnyCursor"), WIDGET_CVAR_COMBOBOX)
        .Options(
            ComboboxOptions()
                .ComboMap(cursorAnywhereValues)
                .DefaultIndex(PAUSE_ANY_CURSOR_RANDO_ONLY));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PauseWarp"), WIDGET_CVAR_CHECKBOX);

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Controls", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NaviOnL"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NoInputForCredits"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("IncludeHeldInputsBufferWindow"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PauseBufferWindow"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions()
                     .Min(0)
                     .Max(40)
                     .DefaultValue(0)
                     .Format("%d frames"));
    AddWidget(path, "Simulated Input Lag: %d frames", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_SIMULATED_INPUT_LAG)
        .Options(IntSliderOptions()
                     .Min(0)
                     .Max(6)
                     .DefaultValue(0)
                     .Format("%d frames")
                     .Tooltip("Buffers your inputs to be executed a specified amount of frames later."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ReworkedTargeting.Enabled"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ReworkedTargeting.Btn"), WIDGET_CVAR_BTN_SELECTOR)
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("ReworkedTargeting.Enabled"), 0) == 0;
        });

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
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterOwl"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EasyButterflyFairies"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO &&
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_SHUFFLE_BUTTERFLY_FAIRIES).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomizer savefile with "
                                            "\"Butterfly Fairies Shuffle\" is loaded.";
        });

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DropThrowOnlyObjects"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Convenience", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("QuitFishingAtDoor"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantPutaway"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ResetNaviTimer"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CowOfTime"), WIDGET_CVAR_CHECKBOX);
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
                .DefaultIndex(WATERFALL_ALWAYS));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipJabuJabuFish"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO;
            info.options->disabledTooltip =
                "This setting is disabled because a randomizer savefile with \"Jabu-Jabu: Open\" is loaded.";
        });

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
        .Options(CheckboxOptions().DefaultValue(IS_RANDO));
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
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipCutscene.GlitchAiding"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Text", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastBottles"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastDrops"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipForcedDialog"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(skipForcedDialogOptions)
                     .DefaultIndex(FORCED_DIALOG_SKIP_NONE));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipText"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TextSpeed"), WIDGET_CVAR_SLIDER_INT)
        // Top notch (max) fills the whole text box in one frame
        .Callback([](WidgetInfo& info) {
            auto options = std::static_pointer_cast<IntSliderOptions>(info.options);
            options->format = CVarGetInteger(info.cVar, 1) >= options->max ? "Instant" : "%dx";
        })
        .Options(IntSliderOptions().Min(1).Max(6).DefaultValue(1).Format(
            CVarGetInteger(CVAR_ENHANCEMENT("TextSpeed"), 1) >= 6 ? "Instant" : "%dx"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SlowTextSpeed"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx"));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Animations", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterHeavyBlockLift"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterShadowShip"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastChests"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ImprovedRoll"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ImprovedRollSteering"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("ImprovedRoll"), 0); });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipSwimDeepEndAnim"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterBottleEmpty"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ClimbSpeed"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(0).Max(12).DefaultValue(0).Format("+%d"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterBlockPush"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(0).Max(5).DefaultValue(0).Format("+%d"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CrawlSpeed"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GlitchAidingCrawlspaces"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("CrawlSpeed"), 0) == 1; });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MweepSpeed"), WIDGET_CVAR_SLIDER_FLOAT)
        .Options(FloatSliderOptions().Min(0.1f).Max(5.0f).DefaultValue(1.0f).Format("%.2fx").Tooltip(
            "Increase the speed of King Zora's move animation (\"mweep\")"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterPauseMenu"), WIDGET_CVAR_CHECKBOX);

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Misc", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipChildStealth"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeSavers.SkipTowerEscape"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantScarecrow"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && (OTRGlobals::Instance->gRandoContext->GetOption(RSK_STARTING_SCARECROWS_SONG) ||
                             OTRGlobals::Instance->gRandoContext->GetOption(RSK_SHUFFLE_SCARECROWS_SONG));
            info.options->disabledTooltip =
                "This setting is controlled by the randomizer because a randomized save file with the option "
                "\"Start with Scarecrow's Song\" or \"Shuffle Scarecrow's Song\" is currently loaded.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterRupeeAccumulator"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkulltulaFreeze"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip =
                "This setting is disabled because a randomizer savefile is loaded. Please use the "
                "\"Skip Get Item Animation\" option within the randomizer enhancements instead.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OneHitGoldSkulltulas"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipSaveConfirmation"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("LinkDefaultName"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FasterBeanSkull"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ForgeTime"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(0).Max(3).DefaultValue(3).Format("%d days"));

    // Graphics
    path.sidebarName = "Graphics";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Mods", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableBombBillboarding"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableGrottoRotation"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableLinkSwordTrail"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("3DSceneRender"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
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
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TextSpacing"), WIDGET_CVAR_SLIDER_INT)
        .RaceDisable(false)
        .Options(IntSliderOptions().Min(4).Max(6).DefaultValue(6));
    AddWidget(path, "Models & Textures", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableLOD"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EnemyHealthBar"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NewDrops"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PauseMenuAnimatedLink"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EquipmentAlwaysVisible"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ScaleAdultEquipmentAsChild"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc([](WidgetInfo& info) {
            info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("EquipmentAlwaysVisible"), 0) == 0;
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FirstPersonGauntlets"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShowDoorLocksOnBothSides"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ToTMedallionsColors"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "UI", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MinimalUI"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableTunicWarningText"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RememberMapToggleState"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MarketMinimap"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("VisualAgony"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NoHUDHeartAnimation"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DrawLineupTick"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableBlackBars"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DynamicWalletIcon"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AlwaysShowDungeonMinimapIcon"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterAmmoRendering"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);

    AddWidget(path, "File Select", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.MoreInfo"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.TimeFlow"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideNormalQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_NORMAL));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideMasterQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_MASTER));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideRandomizerQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_RANDOMIZER));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideBossRushQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_BOSSRUSH));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideSpeedrunQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_SPEEDRUN));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FileSelect.HideSpeedrunMasterQuest"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(HideQuestPreFunc(QUEST_SPEEDRUN_MASTER));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Misc.", WIDGET_SEPARATOR_TEXT);
    AddWidget(path, "N64 Mode", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_LOW_RES_MODE)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RemoveSpinAttackDarkness"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableLinkSpinWithGoronPot"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidget(path, "Draw Distance", WIDGET_SEPARATOR_TEXT).RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableDrawDistance"), WIDGET_CVAR_SLIDER_INT)
        .RaceDisable(false)
        .Callback([](WidgetInfo& info) {
            if (CVarGetInteger(CVAR_ENHANCEMENT("DisableDrawDistance"), 1) <= 1) {
                CVarSetInteger(CVAR_ENHANCEMENT("DisableKokiriDrawDistance"), 0);
            }
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableKokiriDrawDistance"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false)
        .PreFunc(
            [](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("DisableDrawDistance"), 1) <= 1; });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("WidescreenActorCulling"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ExtendedCullingExcludeGlitchActors"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = !CVarGetInteger(CVAR_ENHANCEMENT("WidescreenActorCulling"), 0) &&
                                     CVarGetInteger(CVAR_ENHANCEMENT("DisableDrawDistance"), 1) <= 1;
            info.options->disabledTooltip =
                "Requires Actor Draw Distance to be increased or Widescreen Actor Culling to be enabled.";
        });

    path.sidebarName = "Items";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Equipment", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DpadEquips"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ItemUnequip"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AssignableTunicsAndBoots"), WIDGET_CVAR_CHECKBOX);
    // TODO: Revist strength toggle, it's currently separate but should probably be locked behind the
    // Equipment toggle settings or be absorbed by it completely.
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EquipmentCanBeRemoved"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ToggleStrength"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            if (!CVarGetInteger(CVAR_ENHANCEMENT("ToggleStrength"), 0)) {
                CVarSetInteger(CVAR_ENHANCEMENT("StrengthDisabled"), 0);
            }
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("UnsheatheWithoutSlashing"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SwordToggle"), WIDGET_CVAR_COMBOBOX)
        .PreFunc(
            [](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("EquipmentCanBeRemoved"), 0) == 0; })
        .Options(ComboboxOptions()
                     .ComboMap(swordToggleModes)
                     .DefaultIndex(SWORD_TOGGLE_NONE));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AskToEquip"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Ocarina", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DpadNoDropOcarinaInput"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastOcarinaPlayback"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TimeTravel"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(timeTravelOptions)
                     .DefaultIndex(0));

    AddWidget(path, "Masks", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_BUNNY_HOOD_NAME, WIDGET_CVAR_COMBOBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && OTRGlobals::Instance->gRandoContext->GetOption(RSK_BUNNY_HOOD).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Bunny Hood Effect\" is currently loaded.";
        })
        .Options(ComboboxOptions()
                     .ComboMap(bunnyHoodEffectMap));
    AddWidgetFromCVar(path, CVAR_ADULT_MASKS_NAME, WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && OTRGlobals::Instance->gRandoContext->GetOption(RSK_MASKS_AS_ADULT).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Masks as Adult\" is currently loaded.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PersistentMasks"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HideBunnyHood"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MaskSelect"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO;
            info.options->disabledTooltip = "This setting is forcefully enabled in randomizer.";
        });

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Explosives", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RemoteBombchu"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NutsExplodeBombs"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RemoveExplosiveLimit"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("StaticExplosionRadius"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DisableFirstPersonChus"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterBombchuShopping"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is forcefully enabled when you are playing a randomizer.";
        });

    AddWidget(path, "Bow / Slingshot", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SeparateArrows"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipArrowAnimation"), WIDGET_CVAR_CHECKBOX);
    // TODO: See if a Callback could be registered to avoid the need to reload scenes for the next two options.
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BlueFireArrows"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_BLUE_FIRE_ARROWS).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Blue Fire Arrows\" is currently loaded.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SunlightArrows"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_SUNLIGHT_ARROWS).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Sunlight Arrows\" enabled is currently loaded.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BowSlingshotAmmoFix"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BowReticle"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BowArrowCycle"), WIDGET_CVAR_CHECKBOX);

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Hookshot", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HookshotableReticle"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Boomerang", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastBoomerang"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BoomerangFirstPerson"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            if (!CVarGetInteger(CVAR_ENHANCEMENT("BoomerangFirstPerson"), 0)) {
                CVarSetInteger(CVAR_ENHANCEMENT("BoomerangReticle"), 0);
            }
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BoomerangReticle"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = !CVarGetInteger(CVAR_ENHANCEMENT("BoomerangFirstPerson"), 0); });

    AddWidget(path, "Magic Spells", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BetterFarore"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FastFarores"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Bottles", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RebottleBlueFire"), WIDGET_CVAR_CHECKBOX);

    // Fixes
    path.sidebarName = "Fixes";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;
    AddWidget(path, "Gameplay Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GravediggingTourFix"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is always enabled in randomized save files.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixDampeGoingBackwards"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixKokiriForestQuestState"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixFloorSwitches"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixZoraHintDialogue"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixVineFall"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BushDropFix"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixFlexDrops"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EnemySpawnsOverWaterboxes"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixSawSoftlock"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("SkipText"), 0) == 1;
            info.options->disabledTooltip = "This option is forced on when Skip Text is enabled.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AnubisFix"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GCDoorsAfterFireFix"), WIDGET_CVAR_CHECKBOX);

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MQWaterLockFix"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is forcefully enabled when you are playing a Randomizer.";
        });

    AddWidget(path, "Item-related Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DekuNutUpgradeFix"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CrouchStabHammerFix"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) {
            if (!CVarGetInteger(CVAR_ENHANCEMENT("CrouchStabHammerFix"), 0)) {
                CVarClear(CVAR_ENHANCEMENT("CrouchStabFix"));
            }
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CrouchStabFix"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(
            [](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("CrouchStabHammerFix"), 0) == 0; });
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
        });

    AddWidget(path, "Camera Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixCameraDrift"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixCameraSwing"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixHangingLedgeSwingRate"), WIDGET_CVAR_CHECKBOX);

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Graphical Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixMenuLR"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixDungeonMinimapIcon"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TwoHandedIdle"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NaviTextFix"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GerudoWarriorClothingFix"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixTexturesOOB"), WIDGET_CVAR_CHECKBOX)
        .Callback([](WidgetInfo& info) { ApplyAuthenticGfxPatches(); });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixEyesOpenWhileSleeping"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixHammerHand"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SceneSpecificDirtPathFix"), WIDGET_CVAR_COMBOBOX)
        .RaceDisable(false)
        .Options(
            ComboboxOptions()
                .ComboMap(zFightingOptions)
                .DefaultIndex(ZFIGHT_FIX_DISABLED));

    AddWidget(path, "Audio Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SilverRupeeJingleExtend"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);

    AddWidget(path, "Desync Fixes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FixDaruniaDanceSpeed"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CreditsFix"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Graphical Restorations", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RedGanonBlood"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GSCutscene"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PulsateBossIcon"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SariaGestureFriendsForever"), WIDGET_CVAR_CHECKBOX)
        .RaceDisable(false);

    AddWidget(path, "Glitch Restorations", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HoverFishing"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("N64WeirdFrames"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchusOOB"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("QuickPutaway"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("QuickBongoKill"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EarlyEyeballFrog"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ChildHookshotSoftlock"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GetItemManipulation"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(getItemManipulationOptions)
                     .DefaultIndex(GIM_DISABLED));

    AddWidget(path, "Misc Restorations", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NGCKaleidoSwitcher"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("WideShutterDoorRange"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GraveHoles"), WIDGET_CVAR_CHECKBOX);

    // Difficulty Options
    path.sidebarName = "Difficulty";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Health", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("PermanentHeartLoss"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShieldingDealsDamage"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DamageMult"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions().ComboMap(allPowers).DefaultIndex(0));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FallDamageMult"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions().ComboMap(subPowers));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("VoidDamageMult"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(subSubPowers)
                     .DefaultIndex(0));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BonkDamageMult"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(bonkDamageValues)
                     .DefaultIndex(BONK_DAMAGE_NONE));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FullHealthSpawn"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NoHeartDrops"), WIDGET_CVAR_CHECKBOX);

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Drops", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NoRandomDrops"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("EnableBombchuDrops"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled =
                IS_RANDO && GameInteractor::IsSaveLoaded(true) &&
                OTRGlobals::Instance->gRandoContext->GetOption(RSK_ENABLE_BOMBCHU_DROPS).Is(RO_GENERIC_ON);
            info.options->disabledTooltip = "This setting is forcefully enabled because a randomized savefile with "
                                            "\"Enable Bombchu Drops\" is loaded.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("TreesDropSticks"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DampeDropRate"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(dampeDropRates)
                     .DefaultIndex(DAMPE_NORMAL));

    AddWidget(path, "Miscellaneous", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DeleteFileOnDeath"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SwitchTimerMultiplier"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(-5).Max(5).DefaultValue(0).Format("%+d"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HazardTimerMin"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions()
                     .Min(0)
                     .Max(150)
                     .DefaultValue(0)
                     .Format("%d seconds"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GoronPot"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DampeWin"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AllDogsRichard"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CuccoStayDurationMult"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CuccosToReturn"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(0).Max(7).DefaultValue(7).Format("%d"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("NayrusLoveDuration"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions()
                     .Min(5)
                     .Max(120)
                     .DefaultValue(60)
                     .Format("%d seconds"));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Enemies", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HyperBosses"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HyperEnemies"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GuardVision"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("LeeverSpawnRate"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions()
                     .Min(0)
                     .Max(10)
                     .DefaultValue(0)
                     .Format("%d seconds"));

    // Minigames
    path.sidebarName = "Minigames";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidget(path, "Shooting Gallery", WIDGET_SEPARATOR_TEXT);
    auto shootingGalleryDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = !CVarGetInteger(CVAR_ENHANCEMENT("CustomizeShootingGallery"), 0);
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeShootingGallery"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantShootingGalleryWin"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(shootingGalleryDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ConstantAdultGallery"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(shootingGalleryDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShootingGalleryAmmoChild"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(shootingGalleryDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(10)
                     .Max(30)
                     .DefaultValue(15)
                     .Format("%d seeds"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShootingGalleryAmmoAdult"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(shootingGalleryDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(10)
                     .Max(30)
                     .DefaultValue(15)
                     .Format("%d arrows"));

    AddWidget(path, "Bombchu Bowling", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeBombchuBowling"), WIDGET_CVAR_CHECKBOX);
    auto bombchuBowlingDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeBombchuBowling"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchuBowlingNoSmallCucco"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(bombchuBowlingDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchuBowlingNoBigCucco"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(bombchuBowlingDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchuBowlingAmmo"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(bombchuBowlingDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(3)
                     .Max(20)
                     .DefaultValue(10)
                     .Format("%d bombchus"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BombchuBowlingFirstPrize"), WIDGET_CVAR_COMBOBOX)
        .PreFunc(bombchuBowlingDisabledFunc)
        .Options(ComboboxOptions()
                     .ComboMap(bombchuBowlingFirstPrizeOptions)
                     .DefaultIndex(BOWLING_FIRST_PRIZE_RANDOM));
    AddWidget(path, "Horseback Archery", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeHorsebackArchery"), WIDGET_CVAR_CHECKBOX);
    auto hbaDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeHorsebackArchery"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantHorsebackArcheryWin"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(hbaDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HorsebackArcheryAlwaysScore"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(hbaDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HorsebackArcheryAmmo"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(hbaDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(15)
                     .Max(40)
                     .DefaultValue(20)
                     .Format("%d arrows"));

    AddWidget(path, "Frogs' Ocarina Game", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeFrogsOcarinaGame"), WIDGET_CVAR_CHECKBOX);
    auto frogsOcarinaGameDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeFrogsOcarinaGame"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantFrogsGameWin"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(frogsOcarinaGameDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FrogsUnlimitedFailTime"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(frogsOcarinaGameDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FrogsModifyFailTime"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = !CVarGetInteger(CVAR_ENHANCEMENT("CustomizeFrogsOcarinaGame"), 0) ||
                                     CVarGetInteger(CVAR_ENHANCEMENT("FrogsUnlimitedFailTime"), 0);
            info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off or "
                                            "\"Unlimited Playback Time\" is on.";
        })
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx"));

    path.column = SECTION_COLUMN_2;
    AddWidget(path, "Lost Woods Ocarina Game", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeOcarinaGame"), WIDGET_CVAR_CHECKBOX);
    auto ocarinaMemoryGameDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeOcarinaGame"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantOcarinaGameWin"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(ocarinaMemoryGameDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.NoteSpeed"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions().Min(1).Max(5).DefaultValue(1).Format("%dx"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaUnlimitedFailTime"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(ocarinaMemoryGameDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.StartingNotes"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(1)
                     .Max(8)
                     .DefaultValue(3)
                     .Format("%d notes"));
    int roundMin = CVarGetInteger(CVAR_ENHANCEMENT("OcarinaGame.StartingNotes"), 3);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.RoundOneNotes"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(roundMin)
                     .Max(8)
                     .DefaultValue(5)
                     .Format("%d notes"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.RoundTwoNotes"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(roundMin)
                     .Max(8)
                     .DefaultValue(6)
                     .Format("%d notes"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("OcarinaGame.RoundThreeNotes"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(ocarinaMemoryGameDisabledFunc)
        .Options(IntSliderOptions()
                     .Min(roundMin)
                     .Max(8)
                     .DefaultValue(8)
                     .Format("%d notes"));

    AddWidget(path, "Forest Temple", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipAmyPuzzle"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Ingo's Race", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("IngoRaceOnce"), WIDGET_CVAR_COMBOBOX)
        .Options(ComboboxOptions()
                     .ComboMap(ingoRaceOptions)
                     .DefaultIndex(INGO_RACE_TWICE));

    path.column = SECTION_COLUMN_3;
    AddWidget(path, "Rupee Diving Game", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DivingGame.TimeLimit"), WIDGET_CVAR_SLIDER_INT)
        .Options(IntSliderOptions().Min(30).Max(120).DefaultValue(50).Format("%d seconds"));

    AddWidget(path, "Fishing", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("CustomizeFishing"), WIDGET_CVAR_CHECKBOX);
    auto fishingDisabledFunc = [](WidgetInfo& info) {
        info.options->disabled = CVarGetInteger(CVAR_ENHANCEMENT("CustomizeFishing"), 0) == 0;
        info.options->disabledTooltip = "This option is disabled because \"Customize Behavior\" is turned off.";
    };
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("InstantFishing"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("GuaranteeFishingBite"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FishNeverEscape"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("LoachesAlwaysAppear"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("SkipKeepConfirmation"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("AllHyruleLoaches"), WIDGET_CVAR_CHECKBOX)
        .PreFunc(fishingDisabledFunc);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MinimumFishWeightChild"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(fishingDisabledFunc)
        .Options(IntSliderOptions().Min(3).Max(10).DefaultValue(10).Format("%d lbs."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MinimumFishWeightAdult"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc(fishingDisabledFunc)
        .Options(IntSliderOptions().Min(6).Max(13).DefaultValue(13).Format("%d lbs."));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("FishingBlankB"), WIDGET_CVAR_CHECKBOX);

    AddWidget(path, "Multiple Prizes", WIDGET_SEPARATOR_TEXT);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DampeBothPrizes"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) {
            info.options->disabled = IS_RANDO && GameInteractor::IsSaveLoaded(true);
            info.options->disabledTooltip = "This setting is forcefully enabled when you are playing a Randomizer.";
        });
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HorsebackArcheryBothPrizes"), WIDGET_CVAR_CHECKBOX);

    // Extra Modes
    path.sidebarName = "Extra Modes";
    AddSidebarEntry("Enhancements", path.sidebarName, 3);
    path.column = SECTION_COLUMN_1;

    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("BounceOffWalls"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("MirroredWorldMode"), WIDGET_CVAR_COMBOBOX)
        .Options(
            ComboboxOptions()
                .DefaultIndex(MIRRORED_WORLD_OFF)
                .ComboMap(mirroredWorldModes));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("IvanCoopModeEnabled"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("DogFollowsEverywhere"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RupeeDash"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RupeeDashScaling"), WIDGET_CVAR_CHECKBOX)
        .PreFunc([](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("RupeeDash"), 0) == 0; })
        .Options(CheckboxOptions().DefaultValue(true));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("RupeeDashInterval"), WIDGET_CVAR_SLIDER_INT)
        .PreFunc([](WidgetInfo& info) { info.isHidden = CVarGetInteger(CVAR_ENHANCEMENT("RupeeDash"), 0) == 0; })
        .Options(IntSliderOptions()
                     .Min(1)
                     .Max(10)
                     .DefaultValue(5)
                     .Format("%d seconds"));
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ShadowTag"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("HurtContainer"), WIDGET_CVAR_CHECKBOX);
    AddWidgetFromCVar(path, CVAR_ENHANCEMENT("ExtraTraps.Enabled"), WIDGET_CVAR_CHECKBOX);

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
