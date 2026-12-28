// Pure gameplay economy / progression rules (ported from game-actions.js and
// data.js). No engine headers: compiled and verified by Tests/test_core.cpp.
#pragma once

#include "MTAData.h"

#include <array>

namespace mta
{
struct FMiningYield
{
    double DugM3 = 0.0;
    std::array<double, ItemCount> OreM3{};
    double RockM3 = 0.0;

    bool Any() const
    {
        if (DugM3 > 1e-9 || RockM3 > 1e-9)
        {
            return true;
        }
        for (double V : OreM3)
        {
            if (V > 1e-9) return true;
        }
        return false;
    }
};

// Fractional accumulators live outside the save state, exactly like the
// oreAcc / rockAcc / shipAcc maps of the browser version.
struct FSimRuntime
{
    std::array<double, ItemCount> OreAcc{};
    std::array<double, ItemCount> ShipAcc{};
    double RockAcc = 0.0;
    double CargoFullCooldown = 0.0;
};

struct FCollectSummary
{
    std::array<int, ItemCount> SuitAdded{};
    std::array<int, ItemCount> ShipAdded{};
    double SuitLostKg = 0.0;
    double ShipLostKg = 0.0;
    bool bSuitFull = false;
    bool bShipFull = false;
};

enum class EBuyFail : int
{
    None = 0, Unknown, Maxed, Locked, Credits
};

struct FBuyOutcome
{
    EBuyFail Fail = EBuyFail::None;
    double Cost = 0.0;
    int NewLevel = 0;
    bool bBoughtTool = false;
    int ToolIndex = -1;
};

struct FTradeResult
{
    double SuitGain = 0.0;
    double ShipGain = 0.0;
    double Total = 0.0;
    double Pieces = 0.0;
    bool bAny = false;
};

// Runtime helpers
double TotalCargoPieces(const FState& State);
void ResetRuntimeForRun(FSimRuntime& Runtime);

// Progression
FBuyOutcome BuyUpgrade(FState& State, EUpgrade Id);

// Cargo collection (1 m3 = 1 kg; ore gets yield multiplier, rock does not).
void CollectSuit(FState& State, const FLevelStats& Stats, int ActiveToolIndex, const FMiningYield& Yield,
    double GainMul, FSimRuntime& Runtime, FCollectSummary& Out);
void CollectShip(FState& State, const FLevelStats& Stats, const FMiningYield& Yield,
    FSimRuntime& Runtime, FCollectSummary& Out);

// Selling
double CargoSuitPrice(const FState& State, const FLevelStats& Stats, int Day, int ItemIndex);
FTradeResult SellAll(FState& State, FSimRuntime* Runtime = nullptr);
FTradeResult SellSuitItem(FState& State, int ItemIndex, FSimRuntime* Runtime = nullptr);
FTradeResult SellShipLot(FState& State, int ItemIndex);

// Oxygen failure: loses a share (cheapest stacks first) and counts the death.
double LoseCargoOnOxygenEmpty(FState& State, const FLevelStats& Stats);

// Progress: dug cubic metres are mapped to the run's total volume.
double AddProgress(FState& State, double DugM3, double DiggableM3, bool& bOutWon);
void SyncProgressFromDug(FState& State, double DugVolume, double DiggableM3);
}
