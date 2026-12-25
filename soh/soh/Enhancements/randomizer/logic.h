#pragma once

#include <array>
#include <stdint.h>

#include "SeedContext.h"

namespace Rando {

class Logic {
  public:
    uint8_t Bottles = 0;
    uint8_t NumBottles = 0;
    bool IsChild = false;
    bool IsAdult = false;
    uint8_t BigPoes = 0;
    // hearts we start the seed with, health itself lives in the save context
    uint8_t BaseHearts = 0;
    bool AtDay = false;
    bool AtNight = false;
    RandomizerRegion CurrentRegionKey = RR_NONE;
    RandomizerCheck CurrentCheckKey = RC_UNKNOWN_CHECK;

    bool CalculatingAvailableChecks = false;
    bool ACProcessUndiscoveredExits = false;

    SaveContext* mSaveContext = nullptr;
    Logic();
    bool HasItem(RandomizerGet itemName);
    bool ItemUseAllowed(RandomizerGet itemName);
    bool BAllowed();
    bool SmallKeys(SceneID scene, uint8_t requiredAmount);
    bool CanOpenLargeChest();
    bool BeanPlanted(LogicVal beanEvent);
    uint8_t BottleCount();
    uint8_t OcarinaButtons();
    bool BombchusEnabled();
    bool ShopItemNotForSale(RandomizerCheck loc);
    uint16_t Health();
    uint16_t EffectiveHealth();
    uint8_t StoneCount();
    uint8_t MedallionCount();
    uint8_t DungeonCount();
    uint16_t FireTimer();
    uint16_t WaterTimer();
    bool CanVoid();
    bool CanBuildRainbowBridge();
    bool CanTriggerGBK();
    bool CanTriggerGanonsSoul();
    bool CanTriggerWincon();
    void Reset(bool resetSaveContext = true);
    void SetContext(std::shared_ptr<Context> _ctx);
    bool Get(LogicVal logicVal);
    void Set(LogicVal logicVal, bool remove);
    void ApplyItemEffect(Item& item, bool state);
    uint8_t InventorySlot(uint32_t item);
    void SetUpgrade(uint32_t upgrade, uint8_t level);
    uint32_t CurrentUpgrade(uint32_t upgrade);
    uint32_t CurrentInventory(uint32_t item);
    bool CheckInventory(uint32_t item, bool exact);
    void SetInventory(uint32_t itemSlot, uint32_t item);
    bool CheckEquipment(uint32_t item);
    bool CheckQuestItem(uint32_t item);
    void SetQuestItem(uint32_t item, bool state);
    int8_t GetSmallKeyCount(SceneID sceneId);
    void SetSmallKeyCount(uint32_t dungeonIndex, uint8_t count);
    bool CheckDungeonItem(uint32_t item, uint32_t dungeonIndex);
    void SetDungeonItem(uint32_t item, uint32_t dungeonIndex, bool state);
    bool CheckRandoInf(uint32_t flag);
    void SetRandoInf(uint32_t flag, bool state);
    bool CheckEventChkInf(int32_t flag);
    uint8_t GetGSCount();
    uint8_t GetTriforcePieceCount();
    void SetEventChkInf(int32_t flag, bool state);
    uint8_t GetAmmo(uint32_t item);
    void SetAmmo(uint32_t item, uint8_t count);
    SaveContext* GetSaveContext();
    void SetSaveContext(SaveContext* context);
    void InitSaveContext();
    void NewSaveContext();
    static const std::array<uint32_t, RG_MAX> RandoGetToQuestItem;
    static const std::array<SceneID, RG_MAX> RandoGetToDungeonScene;
    static const std::array<uint32_t, RG_MAX> RandoGetToEquipFlag;

  private:
    std::shared_ptr<Context> ctx;
    bool inLogic[LOGIC_MAX];
}; // class Logic
} // namespace Rando