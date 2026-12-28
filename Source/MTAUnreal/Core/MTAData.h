// Game data and formulas ported 1:1 from the original Mine the Asteroids
// (src/data.js). All numbers, prices, unlock chains and stat formulas match the
// browser version. Text is deliberately ASCII so it compiles on every toolchain.
#pragma once

#include "MTAMath.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mta
{
// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------
constexpr int SaveSlots = 5;
constexpr double AsteroidTotal = 5000000.0;
constexpr double ProgressPerM3Fallback = 500.0;
constexpr int ImpactDays = 90;
constexpr int ContractDays = 120;
constexpr double MoneyMultStep = 0.25;
constexpr int MaxAsteroidLevel = 1000;

constexpr double CargoBaseKg = 46.4;
constexpr double ToolTankBaseKg = 10.0;
constexpr double ToolTankFirstKg = 60.0;
constexpr double ToolTankStepKg = 25.0;
constexpr int ToolTankMaxLevel = 5;

constexpr double ShipHoldBaseKg = 800.0;
constexpr double ShipHoldStepKg = 1600.0;
constexpr double CraneStepKg = 2400.0;

// ---------------------------------------------------------------------------
// Enums (fixed order; the arrays below use the enum values as indices)
// ---------------------------------------------------------------------------
enum EItem : int
{
    ItemRock = 0, ItemIce, ItemIron, ItemCobalt, ItemGold, ItemAmethyst,
    ItemCrystal, ItemEmerald, ItemRuby, ItemPlasmit, ItemCount
};

enum ETool : int
{
    ToolPickaxe = 0, ToolSledge, ToolDrill, ToolLaser, ToolPlasma, ToolSwarm, ToolCount
};

enum EGun : int
{
    GunKanone = 0, GunAutocannon, GunSeismic, GunRaketen, GunRailgun,
    GunMassdriver, GunLaserbeam, GunOrbital, GunCollapsar, GunCount
};

enum class EUpgrade : int
{
    Sledge = 0, Drill, Laser, Plasma, Swarm,
    ToolTanks,
    TankPickaxe, TankSledge, TankDrill, TankLaser, TankPlasma, TankSwarm,
    Schlagkraft, Tempo, Reichweite, Glueck, Tiefenbohrer, Feinabsiebung,
    Scanner, Sauerstofftank, Sauerstofffilter, Anzugmotor, Jetpack, Magnetstiefel,
    Sauerstoffkompressor, Schubduesen,
    Schiffslager, Verdichter, Sicherungsnetz, Frachtkran, Handelslizenz,
    Kanone, Autocannon, Seismic, Raketen, Railgun, Massdriver, Laserbeam, Orbital, Collapsar,
    Feuerkraft, Kaliber, Feuerrate, Reaktorkern, Zielcomputer,
    Count
};

constexpr int NumUpgrades = int(EUpgrade::Count);

constexpr EUpgrade UpgradeForTool(int ToolIndex)
{
    return ToolIndex > 0 ? EUpgrade(ToolIndex - 1) : EUpgrade::Count;
}

constexpr EUpgrade UpgradeForGun(int GunIndex)
{
    return EUpgrade(int(EUpgrade::Kanone) + GunIndex);
}

constexpr EUpgrade TankUpgradeForTool(int ToolIndex)
{
    return EUpgrade(int(EUpgrade::TankPickaxe) + ToolIndex);
}

enum class EUpgradeCategory : int
{
    Tools = 0, Suit, Cargo, Ship
};

// ---------------------------------------------------------------------------
// Definitions
// ---------------------------------------------------------------------------
struct FItemDef
{
    EItem Id;
    const char* Key;
    const char* Name;
    const char* Short;
    double Value;
    double Weight;
    double ShipValue;
    uint32_t Color;
    const char* Icon;
};

struct FToolDef
{
    ETool Id;
    const char* Key;
    const char* Name;
    const char* Kind; // melee, drill, beam, swarm
    double Range;
    double Radius;
    double Depth;
    double Swing;
    double Cooldown;
    double HitAt;
    double Round;
    double Interval;
    const char* Desc;
    const char* Icon;
};

struct FGunDef
{
    EGun Id;
    const char* Key;
    const char* Name;
    const char* Desc;
    const char* Icon;
    double BaseCost;
    double CostMul;
    int Max;
    double Intervals[4];
    double Radii[4];
    double Powers[4];
    uint32_t Color;
};

struct FUpgradeDef
{
    EUpgrade Id = EUpgrade::Count;
    const char* Key = "";
    const char* Name = "";
    EUpgradeCategory Category = EUpgradeCategory::Tools;
    int Max = 1;
    double BaseCost = 0.0;
    double CostMul = 1.0;
    bool bHasReq = false;
    EUpgrade Req = EUpgrade::Count;
    int ReqLevel = 1;
    int ReqTool = -1; // ETool index that must be owned, -1 = none
    bool bIsTool = false;
    bool bIsTank = false;
    int TankTool = -1;
    double TankPct = 0.0;
    bool bIsGun = false;
    EGun Gun = GunCount;
    std::string Desc;
    const char* Icon = "";
};

struct FDifficultyDef
{
    const char* Id;
    const char* Name;
    double YieldMul;
    double O2Mul;
    const char* Desc;
};

// ---------------------------------------------------------------------------
// Mutable game state (serialisable)
// ---------------------------------------------------------------------------
struct FSettings
{
    int Quality = 2;
    int RenderScale = 100;
    int Fov = 85;
    int FpsLimit = 0;
    double Sensitivity = 1.0;
    int Volume = 70;
    bool bSfx = true;
    bool bShake = true;
    bool bBob = true;
    bool bAutosave = true;
};

struct FCustomRules
{
    bool bDeadlineOn = true;
    int Days = ContractDays;
    int SizeM3 = 5000000;
    std::string Difficulty = "normal";
};

struct FGameStats
{
    double Playtime = 0.0;
    double Sold = 0.0;
    double Mined = 0.0;
    double Dug = 0.0;
    double ShipDug = 0.0;
    double LostCargo = 0.0;
    int Deaths = 0;
    double Earned = 0.0;
};

struct FState
{
    double Credits = 0.0;
    std::array<int, NumUpgrades> Upgrades{};
    std::array<int, ItemCount> Cargo{};
    std::array<int, ItemCount> ShipCargo{};
    FGameStats Stats;
    double Progress = 0.0;
    int RestDays = 0;
    int AsteroidLevel = 0;
    int ToolIndex = 0;
    std::optional<FCustomRules> Custom;
    // Runtime-only fields (not part of the save file).
    int Slot = 0;
    int64_t SavedAt = 0;
};

// ---------------------------------------------------------------------------
// Derived stats
// ---------------------------------------------------------------------------
struct FGunRuntime
{
    int Level = 0;
    double Interval = 0.0;
    double Radius = 0.0;
    double Power = 0.0;
};

struct FLevelStats
{
    double O2Max = 100.0;
    double O2DrainMul = 1.0;
    double SpeedMul = 1.0;
    double PowerMul = 1.0;
    int PowerLv = 0;
    double DepthMul = 1.0;
    double RateMul = 1.0;
    double RangeBonus = 0.0;
    double YieldMul = 1.0;
    double ScannerMul = 1.0;
    double SellMul = 1.0;
    double ContractMul = 1.0;
    double CargoLossFrac = 0.5;
    double JetFuelMax = 100.0;
    double JetThrustMul = 1.0;
    double JumpMul = 1.0;
    bool Tools[ToolCount] = {};
    double ToolTanks[ToolCount] = {};
    FGunRuntime Ship[GunCount];
    int ShipLevels = 0;
    int ShipMax = 27;
    int ShipHoldLevel = 0;
    double ShipHoldKg = ShipHoldBaseKg;
    int ShipUpgrades = 0;
    double ShipPowerMul = 1.0;
    double ShipRadiusMul = 1.0;
    double ShipRateMul = 1.0;
    FDifficultyDef Difficulty = {"normal", "Normal", 1.0, 1.0, ""};
};

struct FToolStats
{
    double Range = 3.0;
    double Radius = 0.85;
    double Depth = 0.45;
    double Rate = 1.0;
};

struct FClock
{
    int Day = 1;
    std::optional<int> ImpactIn;
    double Frac = 0.0;
};

// ---------------------------------------------------------------------------
// Data access
// ---------------------------------------------------------------------------
const std::array<FItemDef, ItemCount>& Items();
const std::array<FToolDef, ToolCount>& Tools();
const std::array<FGunDef, GunCount>& Guns();
const std::vector<FUpgradeDef>& Upgrades();
const FUpgradeDef* FindUpgrade(EUpgrade Id);
const FUpgradeDef* FindUpgradeByKey(std::string_view Key);
int FindUpgradeIndexByKey(std::string_view Key);
int FindItemByKey(std::string_view Key);
const FDifficultyDef* FindDifficulty(std::string_view Id);
const std::array<FDifficultyDef, 4>& Difficulties();

constexpr double MoneyMultiplier(int AsteroidLevel)
{
    return 1.0 + MoneyMultStep * (AsteroidLevel > 0 ? AsteroidLevel : 0);
}

// ---------------------------------------------------------------------------
// Rule functions (ported from data.js)
// ---------------------------------------------------------------------------
int UpgradeLevel(const FState& State, EUpgrade Id);
bool ToolOwned(const FState& State, int ToolIndex);
bool IsUnlocked(const FUpgradeDef& Def, const FState& State);
bool IsVisible(const FUpgradeDef& Def, const FState& State);
double UpgradeCost(const FUpgradeDef& Def, int CurrentLevel);
double ToolTankKg(int Level);
double CargoMaxFor(const FLevelStats& Stats, int ToolIndex);

double DayPriceMul(int Day, std::string_view Key);
double DayPrice(int ItemIndex, int Day = 1);
double ShipDayPrice(int ItemIndex, int Day = 1, double Mul = 1.0);
double CargoWeight(const FState& State, bool bShipCargo = false);
double CargoValueOf(const FState& State, double SellMul = 1.0, int Day = 1);
double ShipCargoKg(const FState& State);
double ShipCargoValue(const FState& State, int Day = 1, double Mul = 1.0);
double UnitsPerM3(int ItemIndex);

FLevelStats GetStats(const FState& State);
FToolStats ToolStatsFor(const FToolDef& Tool, const FLevelStats& Stats);

int RunTotal(const FState& State);
std::optional<int> RunDeadline(const FState& State);
bool RunIsImpact(const FState& State);
FClock RunClock(const FState& State);
double ProgressPerM3(const FState& State, double DiggableM3);

double UpgradePct(EUpgrade Id);
std::string UpgradeNowText(const FUpgradeDef& Def, int Level);
std::string UpgradeNextText(const FUpgradeDef& Def, int Level);
std::string FormatNumberDE(double Value, int Decimals = 0);

FState NewState();
FState SanitizedState(FState Loaded);
void ResetForNextAsteroid(FState& State);
void AdvanceRestDay(FState& State);
FSettings SanitizedSettings(FSettings Loaded);

// Serialises a decimal number independent of the current locale.
std::string FormatPlain(double Value, int MaxDecimals = 3);
}
