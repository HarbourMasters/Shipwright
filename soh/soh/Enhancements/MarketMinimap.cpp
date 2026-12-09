#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/Enhancements/cosmetics/cosmeticsTypes.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Network/Anchor/Anchor.h"
#include "soh/OTRGlobals.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"
#include "align_asset_macro.h"

extern "C" {
float OTRGetDimensionFromLeftEdge(float v);
float OTRGetDimensionFromRightEdge(float v);
int16_t OTRGetRectDimensionFromLeftEdge(float v);
int16_t OTRGetRectDimensionFromRightEdge(float v);

#include "functions.h"
#include "macros.h"
#include "objects/gameplay_keep/gameplay_keep.h"
#include "variables.h"
extern PlayState* gPlayState;
extern s16 Bottom_MM_Margin;
extern s16 Left_MM_Margin;
extern s16 Right_MM_Margin;
void FrameInterpolation_RecordOpenChild(const void* a, int b);
void FrameInterpolation_RecordCloseChild(void);
}

static const ALIGN_ASSET(2) char kMarketMinimapDayTex[] = "__OTR__textures/map_grand_static/gMarketDayMinimapTex";

static const ALIGN_ASSET(2) char kMarketMinimapNightTex[] = "__OTR__textures/map_grand_static/gMarketNightMinimapTex";

static const ALIGN_ASSET(2) char kMarketRuinsMinimapTex[] = "__OTR__textures/map_grand_static/gMarketRuinsMinimapTex";

static const ALIGN_ASSET(2) char kMarketEntranceDayTex[] =
    "__OTR__textures/map_grand_static/gMarketEntranceDayMinimapTex";

static const ALIGN_ASSET(2) char kMarketEntranceNightTex[] =
    "__OTR__textures/map_grand_static/gMarketEntranceNightMinimapTex";

static const ALIGN_ASSET(2) char kMarketEntranceRuinsTex[] =
    "__OTR__textures/map_grand_static/gMarketEntranceRuinsMinimapTex";

static const ALIGN_ASSET(2) char kToTEntranceDayTex[] = "__OTR__textures/map_grand_static/gToTEntranceDayMinimapTex";

static const ALIGN_ASSET(2) char kToTEntranceNightTex[] =
    "__OTR__textures/map_grand_static/gToTEntranceNightMinimapTex";

static const ALIGN_ASSET(2) char kToTEntranceRuinsTex[] =
    "__OTR__textures/map_grand_static/gToTEntranceRuinsMinimapTex";

static const ALIGN_ASSET(2) char kBackAlleyDayTex[] = "__OTR__textures/map_grand_static/gBackAlleyDayMinimapTex";

static const ALIGN_ASSET(2) char kBackAlleyNightTex[] = "__OTR__textures/map_grand_static/gBackAlleyNightMinimapTex";

struct MinimapConfig {
    const char* texture;
    int16_t width;
    int16_t height;
    int16_t x;
    int16_t y;
    int16_t compassScaleX;
    int16_t compassScaleY;
    int16_t compassOffsetX;
    int16_t compassOffsetY;
    bool rotateCompassClockwise = false;
};

constexpr int16_t kMarketCompassScaleX = 3;
constexpr int16_t kMarketCompassScaleY = 3;
constexpr int16_t kMarketCompassOffsetX = 1065;
constexpr int16_t kMarketCompassOffsetY = -730;

constexpr int16_t kMarketEntranceCompassScaleX = 2;
constexpr int16_t kMarketEntranceCompassScaleY = 2;
constexpr int16_t kMarketEntranceCompassOffsetX = 1145;
constexpr int16_t kMarketEntranceCompassOffsetY = 495;

constexpr int16_t kToTEntranceCompassScaleX = 3;
constexpr int16_t kToTEntranceCompassScaleY = 3;
constexpr int16_t kToTEntranceCompassOffsetX = 725;
constexpr int16_t kToTEntranceCompassOffsetY = -1005;

constexpr int16_t kBackAlleyCompassScaleX = 3;
constexpr int16_t kBackAlleyCompassScaleY = 3;
constexpr int16_t kBackAlleyCompassOffsetX = 1405;
constexpr int16_t kBackAlleyCompassOffsetY = -730;

struct InitialPosition {
    int16_t sceneNum = -1;
    int16_t x = 0;
    int16_t z = 0;
    int16_t direction = 0;
};

InitialPosition sInitialPosition;
bool sCaptureInitialPosition = false;

bool IsMarketScene(int16_t sceneNum) {
    return sceneNum == SCENE_MARKET_DAY || sceneNum == SCENE_MARKET_NIGHT || sceneNum == SCENE_MARKET_RUINS ||
           sceneNum == SCENE_MARKET_ENTRANCE_DAY || sceneNum == SCENE_MARKET_ENTRANCE_NIGHT ||
           sceneNum == SCENE_MARKET_ENTRANCE_RUINS || sceneNum == SCENE_TEMPLE_OF_TIME_EXTERIOR_DAY ||
           sceneNum == SCENE_TEMPLE_OF_TIME_EXTERIOR_NIGHT || sceneNum == SCENE_TEMPLE_OF_TIME_EXTERIOR_RUINS ||
           sceneNum == SCENE_BACK_ALLEY_DAY || sceneNum == SCENE_BACK_ALLEY_NIGHT;
}

bool IsMarketScene() {
    return gPlayState != nullptr && IsMarketScene(gPlayState->sceneNum);
}

bool IsEnabled() {
    return CVarGetInteger(CVAR_ENHANCEMENT("MarketMinimap"), 0) != 0;
}

bool IsAnchorMinimapEnabled() {
    return Anchor::Instance != nullptr && Anchor::Instance->isConnected &&
           CVarGetInteger(CVAR_REMOTE_ANCHOR("ShowOtherPlayersOnMinimap"), 1) &&
           Anchor::Instance->roomState.showLocationsMode != 0;
}

const MinimapConfig& GetMinimapConfig() {
    static const MinimapConfig marketDay = {
        kMarketMinimapDayTex, 64, 59, 234, 162, kMarketCompassScaleX, kMarketCompassScaleY, kMarketCompassOffsetX,
        kMarketCompassOffsetY
    };
    static const MinimapConfig marketNight = {
        kMarketMinimapNightTex, 64, 59, 234, 162, kMarketCompassScaleX, kMarketCompassScaleY, kMarketCompassOffsetX,
        kMarketCompassOffsetY
    };
    static const MinimapConfig marketRuins = {
        kMarketRuinsMinimapTex, 64, 59, 234, 162, kMarketCompassScaleX, kMarketCompassScaleY, kMarketCompassOffsetX,
        kMarketCompassOffsetY
    };
    static const MinimapConfig entranceDay = { kMarketEntranceDayTex,
                                               48,
                                               48,
                                               250,
                                               173,
                                               kMarketEntranceCompassScaleX,
                                               kMarketEntranceCompassScaleY,
                                               kMarketEntranceCompassOffsetX,
                                               kMarketEntranceCompassOffsetY };
    static const MinimapConfig entranceNight = { kMarketEntranceNightTex,
                                                 48,
                                                 48,
                                                 250,
                                                 173,
                                                 kMarketEntranceCompassScaleX,
                                                 kMarketEntranceCompassScaleY,
                                                 kMarketEntranceCompassOffsetX,
                                                 kMarketEntranceCompassOffsetY };
    static const MinimapConfig entranceRuins = { kMarketEntranceRuinsTex,
                                                 48,
                                                 48,
                                                 250,
                                                 173,
                                                 kMarketEntranceCompassScaleX,
                                                 kMarketEntranceCompassScaleY,
                                                 kMarketEntranceCompassOffsetX,
                                                 kMarketEntranceCompassOffsetY };
    static const MinimapConfig totEntranceDay = { kToTEntranceDayTex,
                                                  64,
                                                  59,
                                                  234,
                                                  162,
                                                  kToTEntranceCompassScaleX,
                                                  kToTEntranceCompassScaleY,
                                                  kToTEntranceCompassOffsetX,
                                                  kToTEntranceCompassOffsetY };
    static const MinimapConfig totEntranceNight = { kToTEntranceNightTex,
                                                    64,
                                                    59,
                                                    234,
                                                    162,
                                                    kToTEntranceCompassScaleX,
                                                    kToTEntranceCompassScaleY,
                                                    kToTEntranceCompassOffsetX,
                                                    kToTEntranceCompassOffsetY };
    static const MinimapConfig totEntranceRuins = { kToTEntranceRuinsTex,
                                                    64,
                                                    59,
                                                    234,
                                                    162,
                                                    kToTEntranceCompassScaleX,
                                                    kToTEntranceCompassScaleY,
                                                    kToTEntranceCompassOffsetX,
                                                    kToTEntranceCompassOffsetY };
    static const MinimapConfig backAlleyDay = { kBackAlleyDayTex,
                                                64,
                                                59,
                                                234,
                                                162,
                                                kBackAlleyCompassScaleX,
                                                kBackAlleyCompassScaleY,
                                                kBackAlleyCompassOffsetX,
                                                kBackAlleyCompassOffsetY,
                                                true };
    static const MinimapConfig backAlleyNight = { kBackAlleyNightTex,
                                                  64,
                                                  59,
                                                  234,
                                                  162,
                                                  kBackAlleyCompassScaleX,
                                                  kBackAlleyCompassScaleY,
                                                  kBackAlleyCompassOffsetX,
                                                  kBackAlleyCompassOffsetY,
                                                  true };

    switch (gPlayState->sceneNum) {
        case SCENE_MARKET_NIGHT:
            return marketNight;
        case SCENE_MARKET_RUINS:
            return marketRuins;
        case SCENE_MARKET_ENTRANCE_DAY:
            return entranceDay;
        case SCENE_MARKET_ENTRANCE_NIGHT:
            return entranceNight;
        case SCENE_MARKET_ENTRANCE_RUINS:
            return entranceRuins;
        case SCENE_TEMPLE_OF_TIME_EXTERIOR_DAY:
            return totEntranceDay;
        case SCENE_TEMPLE_OF_TIME_EXTERIOR_NIGHT:
            return totEntranceNight;
        case SCENE_TEMPLE_OF_TIME_EXTERIOR_RUINS:
            return totEntranceRuins;
        case SCENE_BACK_ALLEY_DAY:
            return backAlleyDay;
        case SCENE_BACK_ALLEY_NIGHT:
            return backAlleyNight;
        default:
            return marketDay;
    }
}

bool CanToggleMinimap() {
    return !(CVarGetInteger(CVAR_DEVELOPER_TOOLS("DebugEnabled"), 0) || CVarGetInteger(CVAR_CHEAT("MoonJumpOnL"), 0)) ||
           CVarGetInteger(CVAR_DEVELOPER_TOOLS("EnableMapToggle"), 0);
}

void GetMinimapMargins(int16_t* xMargin, int16_t* yMargin) {
    *xMargin = 0;
    *yMargin = 0;
    if (CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.UseMargins"), 0) != 0) {
        if (CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosType"), ORIGINAL_LOCATION) == ORIGINAL_LOCATION) {
            *xMargin = Right_MM_Margin;
        }
        *yMargin = Bottom_MM_Margin;
    }
}

void GetMinimapPosition(const MinimapConfig& config, int16_t* x, int16_t* y) {
    int16_t xMargin;
    int16_t yMargin;
    GetMinimapMargins(&xMargin, &yMargin);

    const int32_t positionType = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosType"), ORIGINAL_LOCATION);
    if (positionType == ORIGINAL_LOCATION) {
        *x = OTRGetRectDimensionFromRightEdge(static_cast<float>(config.x + xMargin));
        *y = config.y + yMargin;
    } else {
        *y = config.y + CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosY"), 0) + yMargin;
        if (positionType == ANCHOR_LEFT) {
            if (CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.UseMargins"), 0) != 0) {
                xMargin = Left_MM_Margin;
            }
            *x = OTRGetRectDimensionFromLeftEdge(
                static_cast<float>(config.x + CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosX"), 0) + xMargin));
        } else if (positionType == ANCHOR_RIGHT) {
            if (CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.UseMargins"), 0) != 0) {
                xMargin = Right_MM_Margin;
            }
            *x = OTRGetRectDimensionFromRightEdge(
                static_cast<float>(config.x + CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosX"), 0) + xMargin));
        } else {
            *x = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosX"), 0);
        }
    }
}

void DrawCompassArrow(Gfx*& overlayDisp, const MinimapConfig& config, const Vec3f& position, int16_t direction,
                      Color_RGB8 color, float scale = 0.4f) {
    const bool mirrored = CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"), 0) != 0;
    int16_t xMargin;
    int16_t yMargin;
    GetMinimapMargins(&xMargin, &yMargin);

    const float unmirroredX = position.x / config.compassScaleX;
    const float normalizedX = unmirroredX * (mirrored ? -1 : 1);
    const float normalizedZ = position.z / config.compassScaleY;
    const float playerX = config.rotateCompassClockwise ? (mirrored ? normalizedZ : -normalizedZ) : normalizedX;
    const float playerZ = config.rotateCompassClockwise ? unmirroredX : normalizedZ;
    const int16_t mirrorOffset =
        ((config.width / 2) - ((config.compassOffsetX / 10) - (config.x - SCREEN_WIDTH / 2))) * 2 * 10;
    const int16_t xOffset = config.compassOffsetX + (mirrored ? mirrorOffset : 0);
    const int32_t positionType = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosType"), ORIGINAL_LOCATION);
    const int32_t customX = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosX"), 0);
    const int32_t customY = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosY"), 0);

    float compassX;
    float compassY;

    if (positionType == ANCHOR_LEFT) {
        if (CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.UseMargins"), 0) != 0) {
            xMargin = Left_MM_Margin;
        }
        compassX = OTRGetDimensionFromLeftEdge((xOffset + xMargin * 10 + playerX + customX * 10) / 10.0f);
        compassY = (config.compassOffsetY - yMargin * 10 - playerZ - customY * 10) / 10.0f;
    } else if (positionType == ANCHOR_RIGHT) {
        if (CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.UseMargins"), 0) != 0) {
            xMargin = Right_MM_Margin;
        }
        compassX = OTRGetDimensionFromRightEdge((xOffset + xMargin * 10 + playerX + customX * 10) / 10.0f);
        compassY = (config.compassOffsetY - yMargin * 10 - playerZ - customY * 10) / 10.0f;
    } else if (positionType == ANCHOR_NONE) {
        compassX = (xOffset + playerX + customX * 10) / 10.0f;
        compassY = (config.compassOffsetY - yMargin * 10 - playerZ - customY * 10) / 10.0f;
    } else {
        compassX = OTRGetDimensionFromRightEdge((xOffset + xMargin * 10 + playerX) / 10.0f);
        compassY = (config.compassOffsetY - yMargin * 10 - playerZ) / 10.0f;
    }

    gSPMatrix(overlayDisp++, &gMtxClear, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    Matrix_Translate(compassX, compassY, 0.0f, MTXMODE_NEW);
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    Matrix_RotateX(-1.6f, MTXMODE_APPLY);
    const float compassRotation = config.rotateCompassClockwise ? (mirrored ? -1.5707963f : 1.5707963f) : 0.0f;
    Matrix_RotateY((direction * (mirrored ? -1 : 1)) / 10.0f + compassRotation, MTXMODE_APPLY);
    gSPMatrix(overlayDisp++, MATRIX_NEWMTX(gPlayState->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gDPSetPrimColor(overlayDisp++, 0, 0xFF, color.r, color.g, color.b, 255);
    gSPDisplayList(overlayDisp++, (Gfx*)gCompassArrowDL);
}

void DrawAnchorPlayerArrows(Gfx*& overlayDisp, const MinimapConfig& config) {
    if (!IsAnchorMinimapEnabled()) {
        return;
    }

    const std::string teamId = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    for (auto& clientPair : Anchor::Instance->clients) {
        AnchorClient& client = clientPair.second;
        if (!client.self && client.online && client.player && client.sceneNum == gPlayState->sceneNum &&
            (Anchor::Instance->roomState.showLocationsMode == 2 || client.teamId == teamId)) {
            DrawCompassArrow(overlayDisp, config, client.player->actor.world.pos,
                             (0x7FFF - client.player->actor.shape.rot.y) / 0x400, client.color, 0.3f);
        }
    }
}

// functional but hard to read, needs review
void DrawAreaMinimap() {
    if (IsEnabled() && IsMarketScene() && CHECK_BTN_ALL(gPlayState->state.input[0].press.button, BTN_L) &&
        !Play_InCsMode(gPlayState) && CanToggleMinimap()) {
        if (!R_MINIMAP_DISABLED) {
            Audio_PlaySfxGeneral(NA_SE_SY_CAMERA_ZOOM_UP, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        } else {
            Audio_PlaySfxGeneral(NA_SE_SY_CAMERA_ZOOM_DOWN, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                                 &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        }
        R_MINIMAP_DISABLED ^= 1;
    }

    if (!IsEnabled() || !IsMarketScene() || R_MINIMAP_DISABLED || gPlayState->pauseCtx.state >= 4 ||
        gPlayState->interfaceCtx.minimapAlpha < 0xAA ||
        CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosType"), ORIGINAL_LOCATION) == HIDDEN) {
        return;
    }

    Color_RGB8 minimapColor = { 0, 255, 255 };
    if (CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.Changed"), 0)) {
        minimapColor = CVarGetColor24(CVAR_COSMETIC("HUD.Minimap.Value"), minimapColor);
    }

    int16_t minimapX;
    int16_t minimapY;
    const MinimapConfig& config = GetMinimapConfig();
    GetMinimapPosition(config, &minimapX, &minimapY);

    FrameInterpolation_RecordOpenChild(__FILE__, __LINE__);
    GraphicsContext* __gfxCtx = gPlayState->state.gfxCtx;
#ifndef NDEBUG
    Gfx* dispRefs[4];
    Graph_OpenDisps(dispRefs, __gfxCtx, __FILE__, __LINE__);
#endif

    Gfx_SetupDL_39Overlay(gPlayState->state.gfxCtx);
    gDPSetCombineMode(OVERLAY_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(OVERLAY_DISP++, 0, 0, minimapColor.r, minimapColor.g, minimapColor.b,
                    gPlayState->interfaceCtx.minimapAlpha > 170 ? 170 : gPlayState->interfaceCtx.minimapAlpha);

    const bool mirrored = CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"), 0) != 0;
    gDPLoadTextureBlock_4b(OVERLAY_DISP++, config.texture, G_IM_FMT_IA, config.width, config.height, 0,
                           mirrored ? G_TX_MIRROR | G_TX_WRAP : G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP,
                           G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    gSPWideTextureRectangle(OVERLAY_DISP++, minimapX << 2, minimapY << 2, (minimapX + config.width) << 2,
                            (minimapY + config.height) << 2, G_TX_RENDERTILE, mirrored ? config.width << 5 : 0, 0,
                            1 << 10, 1 << 10);

    Gfx_SetupDL_42Overlay(gPlayState->state.gfxCtx);
    gDPSetCombineLERP(OVERLAY_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    gDPSetEnvColor(OVERLAY_DISP++, 0, 0, 0, 255);
    gDPSetCombineMode(OVERLAY_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);

    Color_RGB8 currentPositionColor = { 200, 255, 0 };
    if (CVarGetInteger(CVAR_COSMETIC("HUD.MinimapPosition.Changed"), 0)) {
        currentPositionColor = CVarGetColor24(CVAR_COSMETIC("HUD.MinimapPosition.Value"), currentPositionColor);
    }
    if (IsAnchorMinimapEnabled()) {
        currentPositionColor = CVarGetColor24(CVAR_REMOTE_ANCHOR("Color.Value"), { 100, 255, 100 });
    }
    Player* player = GET_PLAYER(gPlayState);
    DrawAnchorPlayerArrows(OVERLAY_DISP, config);
    DrawCompassArrow(OVERLAY_DISP, config, player->actor.world.pos, (0x7FFF - player->actor.shape.rot.y) / 0x400,
                     currentPositionColor);

    if (sInitialPosition.sceneNum == gPlayState->sceneNum) {
        Color_RGB8 entranceColor = { 200, 0, 0 };
        if (CVarGetInteger(CVAR_COSMETIC("HUD.MinimapEntrance.Changed"), 0)) {
            entranceColor = CVarGetColor24(CVAR_COSMETIC("HUD.MinimapEntrance.Value"), entranceColor);
        }
        const Vec3f initialPosition = { static_cast<float>(sInitialPosition.x), 0.0f,
                                        static_cast<float>(sInitialPosition.z) };
        DrawCompassArrow(OVERLAY_DISP, config, initialPosition, sInitialPosition.direction, entranceColor);
    }

    FrameInterpolation_RecordCloseChild();
#ifndef NDEBUG
    Graph_CloseDisps(dispRefs, __gfxCtx, __FILE__, __LINE__);
#endif
}

void UpdateAreaMinimap() {
    if (!IsEnabled() || !IsMarketScene()) {
        sInitialPosition.sceneNum = -1;
        return;
    }

    Player* player = GET_PLAYER(gPlayState);
    if (sCaptureInitialPosition || sInitialPosition.sceneNum != gPlayState->sceneNum) {
        sInitialPosition.sceneNum = gPlayState->sceneNum;
        sInitialPosition.x = static_cast<int16_t>(player->actor.world.pos.x);
        sInitialPosition.z = static_cast<int16_t>(player->actor.world.pos.z);
        sInitialPosition.direction = (0x7FFF - player->actor.shape.rot.y) / 0x400;
        sCaptureInitialPosition = false;
    }
}

void OnSceneInit(int16_t sceneNum) {
    sCaptureInitialPosition = IsEnabled() && IsMarketScene(sceneNum);
}

void RegisterMarketMinimap() {
    static bool hooksRegistered = false;
    if (hooksRegistered) {
        return;
    }
    hooksRegistered = true;

    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnSceneInit>(OnSceneInit);
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnPlayerUpdate>(UpdateAreaMinimap);
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnMinimapDraw>(DrawAreaMinimap);
}

static RegisterShipInitFunc initFunc(RegisterMarketMinimap);
