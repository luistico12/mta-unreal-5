#include "MTASim.h"

#include <algorithm>
#include <cmath>

namespace mta
{
double TotalCargoPieces(const FState& State)
{
    double Total = 0.0;
    for (int I = 0; I < ItemCount; ++I)
    {
        Total += double(State.Cargo[I]);
    }
    return Total;
}

void ResetRuntimeForRun(FSimRuntime& Runtime)
{
    Runtime.OreAcc.fill(0.0);
    Runtime.ShipAcc.fill(0.0);
    Runtime.RockAcc = 0.0;
    Runtime.CargoFullCooldown = 0.0;
}

FBuyOutcome BuyUpgrade(FState& State, EUpgrade Id)
{
    FBuyOutcome Out;
    const int Index = int(Id);
    const FUpgradeDef* Def = FindUpgrade(Id);
    if (!Def || Index < 0 || Index >= NumUpgrades)
    {
        Out.Fail = EBuyFail::Unknown;
        return Out;
    }
    const int Level = State.Upgrades[Index];
    if (Level >= Def->Max)
    {
        Out.Fail = EBuyFail::Maxed;
        return Out;
    }
    if (!IsUnlocked(*Def, State))
    {
        Out.Fail = EBuyFail::Locked;
        return Out;
    }
    const double Cost = UpgradeCost(*Def, Level);
    if (State.Credits < Cost)
    {
        Out.Fail = EBuyFail::Credits;
        Out.Cost = Cost;
        return Out;
    }
    State.Credits -= Cost;
    State.Upgrades[Index] = Level + 1;
    Out.Fail = EBuyFail::None;
    Out.Cost = Cost;
    Out.NewLevel = Level + 1;
    if (Def->bIsTool)
    {
        // Tool upgrades occupy the first enum slots, in tool order.
        const int ToolIndex = Index + 1;
        if (ToolIndex > 0 && ToolIndex < ToolCount)
        {
            State.ToolIndex = ToolIndex;
            Out.bBoughtTool = true;
            Out.ToolIndex = ToolIndex;
        }
    }
    return Out;
}

void CollectSuit(FState& State, const FLevelStats& Stats, int ActiveToolIndex, const FMiningYield& Yield,
    double GainMul, FSimRuntime& Runtime, FCollectSummary& Out)
{
    const auto& Defs = Items();
    const double CargoMax = CargoMaxFor(Stats, ActiveToolIndex);
    double Weight = CargoWeight(State, false);
    bool bOreLost = false;
    bool bFullWarn = false;

    for (int I = 0; I < ItemCount; ++I)
    {
        const double M3 = Yield.OreM3[I];
        if (M3 <= 0.0)
        {
            continue;
        }
        const FItemDef& It = Defs[I];
        Runtime.OreAcc[I] += M3 * UnitsPerM3(I) * Stats.YieldMul * GainMul;
        int N = int(std::floor(Runtime.OreAcc[I] + 1e-9));
        if (N <= 0)
        {
            continue;
        }
        Runtime.OreAcc[I] -= double(N);
        if (Runtime.OreAcc[I] < 0.0 && Runtime.OreAcc[I] > -1e-7)
        {
            Runtime.OreAcc[I] = 0.0;
        }
        int Added = 0;
        for (int K = 0; K < N; ++K)
        {
            if (Weight + It.Weight <= CargoMax + 0.001)
            {
                Weight += It.Weight;
                ++Added;
            }
            else
            {
                bOreLost = true;
                Out.SuitLostKg += It.Weight;
            }
        }
        if (Added > 0)
        {
            State.Cargo[I] += Added;
            State.Stats.Mined += double(Added);
            Out.SuitAdded[I] += Added;
        }
    }

    if (Yield.RockM3 > 0.0)
    {
        const FItemDef& It = Defs[ItemRock];
        Runtime.RockAcc += Yield.RockM3 * UnitsPerM3(ItemRock);
        const int N = int(std::floor(Runtime.RockAcc + 1e-9));
        if (N > 0)
        {
            Runtime.RockAcc -= double(N);
            if (Runtime.RockAcc < 0.0 && Runtime.RockAcc > -1e-7)
            {
                Runtime.RockAcc = 0.0;
            }
            int Added = 0;
            for (int K = 0; K < N; ++K)
            {
                if (Weight + It.Weight <= CargoMax + 0.001)
                {
                    Weight += It.Weight;
                    ++Added;
                }
                else
                {
                    // The hold is full: this and all following pieces are left behind.
                    bFullWarn = true;
                    Out.SuitLostKg += double(N - K) * It.Weight;
                    break;
                }
            }
            if (Added > 0)
            {
                State.Cargo[ItemRock] += Added;
                State.Stats.Mined += double(Added);
                Out.SuitAdded[ItemRock] += Added;
            }
        }
        if (bFullWarn && Yield.RockM3 > 0.6)
        {
            bOreLost = true;
        }
    }

    if (bOreLost)
    {
        Out.bSuitFull = true;
    }
}

void CollectShip(FState& State, const FLevelStats& Stats, const FMiningYield& Yield,
    FSimRuntime& Runtime, FCollectSummary& Out)
{
    const auto& Defs = Items();
    double Kg = ShipCargoKg(State);
    const double Cap = Stats.ShipHoldKg;

    auto Push = [&](int ItemIndex, double Amount)
    {
        const FItemDef& It = Defs[ItemIndex];
        Runtime.ShipAcc[ItemIndex] += Amount;
        const int N = int(std::floor(Runtime.ShipAcc[ItemIndex] + 1e-9));
        if (N <= 0)
        {
            return;
        }
        Runtime.ShipAcc[ItemIndex] -= double(N);
        if (Runtime.ShipAcc[ItemIndex] < 0.0 && Runtime.ShipAcc[ItemIndex] > -1e-7)
        {
            Runtime.ShipAcc[ItemIndex] = 0.0;
        }
        const int Room = std::max(0, int(std::floor((Cap - Kg + 1e-6) / It.Weight)));
        const int Take = std::min(N, Room);
        if (Take > 0)
        {
            Kg += double(Take) * It.Weight;
            State.ShipCargo[ItemIndex] += Take;
            Out.ShipAdded[ItemIndex] += Take;
        }
        if (Take < N)
        {
            Out.bShipFull = true;
            Out.ShipLostKg += double(N - Take) * It.Weight;
        }
    };

    for (int I = 0; I < ItemCount; ++I)
    {
        if (Yield.OreM3[I] > 0.0)
        {
            Push(I, Yield.OreM3[I] * UnitsPerM3(I) * Stats.YieldMul);
        }
    }
    if (Yield.RockM3 > 0.0)
    {
        Push(ItemRock, Yield.RockM3 * UnitsPerM3(ItemRock));
    }
}

double CargoSuitPrice(const FState& State, const FLevelStats& Stats, int Day, int ItemIndex)
{
    (void)State;
    if (ItemIndex < 0 || ItemIndex >= ItemCount)
    {
        return 0.0;
    }
    return double(int(std::floor(DayPrice(ItemIndex, Day) * Stats.SellMul + 0.5)));
}

FTradeResult SellAll(FState& State, FSimRuntime* Runtime)
{
    FTradeResult Out;
    const FLevelStats Stats = GetStats(State);
    const int Day = RunClock(State).Day;
    double SuitGain = 0.0;
    double ShipGain = 0.0;
    double Pieces = 0.0;

    for (int I = 0; I < ItemCount; ++I)
    {
        const int N = State.Cargo[I];
        if (N > 0)
        {
            SuitGain += double(N) * CargoSuitPrice(State, Stats, Day, I);
            Pieces += double(N);
            State.Stats.Sold += double(N);
            State.Cargo[I] = 0;
        }
    }
    int ShipPieces = 0;
    for (int I = 0; I < ItemCount; ++I)
    {
        ShipPieces += State.ShipCargo[I];
    }
    if (ShipPieces > 0)
    {
        ShipGain = ShipCargoValue(State, Day, Stats.ContractMul);
        State.Stats.Sold += double(ShipPieces);
        State.ShipCargo.fill(0);
        Pieces += double(ShipPieces);
    }
    if (Pieces <= 0.0)
    {
        return Out;
    }
    Out.SuitGain = SuitGain;
    Out.ShipGain = ShipGain;
    Out.Total = SuitGain + ShipGain;
    Out.Pieces = Pieces;
    Out.bAny = true;
    State.Credits += Out.Total;
    State.Stats.Earned += Out.Total;
    if (Runtime)
    {
        Runtime->OreAcc.fill(0.0);
        Runtime->RockAcc = 0.0;
    }
    return Out;
}

FTradeResult SellSuitItem(FState& State, int ItemIndex, FSimRuntime* Runtime)
{
    FTradeResult Out;
    if (ItemIndex < 0 || ItemIndex >= ItemCount)
    {
        return Out;
    }
    const int N = State.Cargo[ItemIndex];
    if (N <= 0)
    {
        return Out;
    }
    const FLevelStats Stats = GetStats(State);
    const int Day = RunClock(State).Day;
    const double Gain = double(N) * CargoSuitPrice(State, Stats, Day, ItemIndex);
    State.Cargo[ItemIndex] = 0;
    State.Stats.Sold += double(N);
    State.Stats.Earned += Gain;
    State.Credits += Gain;
    if (Runtime)
    {
        Runtime->OreAcc[ItemIndex] = 0.0;
        if (ItemIndex == ItemRock)
        {
            Runtime->RockAcc = 0.0;
        }
    }
    Out.SuitGain = Gain;
    Out.Total = Gain;
    Out.Pieces = double(N);
    Out.bAny = true;
    return Out;
}

FTradeResult SellShipLot(FState& State, int ItemIndex)
{
    FTradeResult Out;
    if (ItemIndex < 0 || ItemIndex >= ItemCount)
    {
        return Out;
    }
    const int N = State.ShipCargo[ItemIndex];
    if (N <= 0)
    {
        return Out;
    }
    const FLevelStats Stats = GetStats(State);
    const int Day = RunClock(State).Day;
    const double Gain = double(N) * ShipDayPrice(ItemIndex, Day, Stats.ContractMul);
    State.ShipCargo[ItemIndex] = 0;
    State.Stats.Sold += double(N);
    State.Stats.Earned += Gain;
    State.Credits += Gain;
    Out.ShipGain = Gain;
    Out.Total = Gain;
    Out.Pieces = double(N);
    Out.bAny = true;
    return Out;
}

double LoseCargoOnOxygenEmpty(FState& State, const FLevelStats& Stats)
{
    const auto& Defs = Items();
    double Total = TotalCargoPieces(State);
    int ToLose = int(std::floor(Total * Stats.CargoLossFrac + 1e-9));
    double LostKg = 0.0;
    for (int I = 0; I < ItemCount && ToLose > 0; ++I)
    {
        const int Have = State.Cargo[I];
        const int Take = std::min(Have, ToLose);
        if (Take <= 0)
        {
            continue;
        }
        State.Cargo[I] -= Take;
        LostKg += double(Take) * Defs[I].Weight;
        ToLose -= Take;
    }
    State.Stats.LostCargo += LostKg;
    State.Stats.Deaths += 1;
    return LostKg;
}

double AddProgress(FState& State, double DugM3, double DiggableM3, bool& bOutWon)
{
    bOutWon = false;
    const double Total = double(RunTotal(State));
    if (DugM3 <= 0.0 || State.Progress >= Total)
    {
        bOutWon = State.Progress >= Total;
        return 0.0;
    }
    const double Scale = ProgressPerM3(State, DiggableM3);
    const double Before = State.Progress;
    State.Progress = std::min(Total, State.Progress + DugM3 * Scale);
    if (State.Progress >= Total - 0.5)
    {
        State.Progress = Total;
    }
    bOutWon = State.Progress >= Total;
    return State.Progress - Before;
}

void SyncProgressFromDug(FState& State, double DugVolume, double DiggableM3)
{
    if (!(DiggableM3 > 1.0))
    {
        return;
    }
    const double Total = double(RunTotal(State));
    const double Frac = Clamp(DugVolume / DiggableM3, 0.0, 1.0);
    State.Progress = Frac >= 0.99995 ? Total : Total * Frac;
}
}
