// Host-side verification of the engine-independent game core.
// Build: g++ -std=c++17 -O2 -Wall -Wextra -Werror Tests/test_core.cpp Source/MTAUnreal/Core/*.cpp -o /tmp/mta_core_tests
#include "../Source/MTAUnreal/Core/MTABase64.h"
#include "../Source/MTAUnreal/Core/MTAData.h"
#include "../Source/MTAUnreal/Core/MTASim.h"
#include "../Source/MTAUnreal/Core/MTATerrain.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace mta;

static int GFailures = 0;
static int GChecks = 0;

#define CHECK(Cond) do { ++GChecks; if (!(Cond)) { ++GFailures; std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #Cond << "\n"; } } while (0)
#define CHECK_NEAR(A, B, Eps) do { ++GChecks; const double _a = (A); const double _b = (B); if (std::fabs(_a - _b) > (Eps)) { ++GFailures; std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #A << " = " << _a << " expected " << _b << "\n"; } } while (0)

static FState MakeFixtureState()
{
    FState S;
    auto Set = [&S](EUpgrade Id, int Lv) { S.Upgrades[int(Id)] = Lv; };
    Set(EUpgrade::Schlagkraft, 3);
    Set(EUpgrade::Tempo, 2);
    Set(EUpgrade::Reichweite, 2);
    Set(EUpgrade::Glueck, 2);
    Set(EUpgrade::Tiefenbohrer, 1);
    Set(EUpgrade::Feinabsiebung, 2);
    Set(EUpgrade::Scanner, 3);
    Set(EUpgrade::Sauerstofftank, 2);
    Set(EUpgrade::Sauerstofffilter, 2);
    Set(EUpgrade::Sauerstoffkompressor, 1);
    Set(EUpgrade::Anzugmotor, 2);
    Set(EUpgrade::Jetpack, 2);
    Set(EUpgrade::Schubduesen, 1);
    Set(EUpgrade::Magnetstiefel, 2);
    Set(EUpgrade::Schiffslager, 3);
    Set(EUpgrade::Verdichter, 2);
    Set(EUpgrade::Sicherungsnetz, 2);
    Set(EUpgrade::Frachtkran, 1);
    Set(EUpgrade::Handelslizenz, 2);
    Set(EUpgrade::Kanone, 2);
    Set(EUpgrade::Autocannon, 2);
    Set(EUpgrade::Seismic, 1);
    Set(EUpgrade::Raketen, 1);
    Set(EUpgrade::Railgun, 1);
    Set(EUpgrade::Feuerkraft, 3);
    Set(EUpgrade::Kaliber, 2);
    Set(EUpgrade::Feuerrate, 2);
    Set(EUpgrade::Reaktorkern, 1);
    Set(EUpgrade::Zielcomputer, 1);
    Set(EUpgrade::Sledge, 1);
    Set(EUpgrade::Drill, 1);
    Set(EUpgrade::ToolTanks, 3);
    Set(EUpgrade::TankPickaxe, 2);
    Set(EUpgrade::TankDrill, 1);
    S.AsteroidLevel = 2;
    FCustomRules C;
    C.bDeadlineOn = true;
    C.Days = 150;
    C.SizeM3 = 1000000;
    C.Difficulty = "schwer";
    S.Custom = C;
    return S;
}

static void TestBase64()
{
    const std::vector<std::string> Samples = {"", "f", "fo", "foo", "foob", "fooba", "foobar", "Mine the Asteroids!"};
    for (const std::string& Text : Samples)
    {
        std::vector<uint8_t> Bytes(Text.begin(), Text.end());
        const std::string Enc = Base64Encode(Bytes);
        std::vector<uint8_t> Dec;
        CHECK(Base64Decode(Enc, Dec));
        CHECK(std::string(Dec.begin(), Dec.end()) == Text);
    }
    std::vector<uint8_t> Dummy;
    CHECK(!Base64Decode("A", Dummy));
    CHECK(!Base64Decode("!!!!", Dummy));
    CHECK(!Base64Decode("AA=A", Dummy));
    CHECK(Base64Encode({}) == "");
}

static void TestData()
{
    CHECK(int(Items().size()) == 10);
    CHECK(int(Tools().size()) == 6);
    CHECK(int(Guns().size()) == 9);
    CHECK(int(Upgrades().size()) == 45);
    int SumMax = 0;
    for (const FUpgradeDef& U : Upgrades())
    {
        SumMax += U.Max;
        CHECK(U.Key != nullptr && std::string(U.Key).size() > 0);
        CHECK(FindUpgradeByKey(U.Key) == &U);
    }
    CHECK(SumMax == 172);

    const FUpgradeDef* Schlag = FindUpgrade(EUpgrade::Schlagkraft);
    const FUpgradeDef* Lager = FindUpgrade(EUpgrade::Schiffslager);
    const FUpgradeDef* Raketen = FindUpgrade(EUpgrade::Raketen);
    CHECK(Schlag && Lager && Raketen);
    const double SchlagCosts[] = {320, 590, 1100, 2030, 3750};
    const double LagerCosts[] = {900, 1620, 2920, 5250, 9450};
    const double RaketenCosts[] = {9000, 18000, 36000};
    for (int I = 0; I < 5; ++I) CHECK_NEAR(UpgradeCost(*Schlag, I), SchlagCosts[I], 1e-9);
    for (int I = 0; I < 5; ++I) CHECK_NEAR(UpgradeCost(*Lager, I), LagerCosts[I], 1e-9);
    for (int I = 0; I < 3; ++I) CHECK_NEAR(UpgradeCost(*Raketen, I), RaketenCosts[I], 1e-9);

    const double Tanks[] = {10, 60, 85, 110, 135, 160};
    for (int I = 0; I <= 5; ++I) CHECK_NEAR(ToolTankKg(I), Tanks[I], 1e-9);
    CHECK(FindItemByKey("gestein") == ItemRock);
    CHECK(FindItemByKey("plasmit") == ItemPlasmit);
    CHECK(FindItemByKey("unbekannt") == -1);
    CHECK(std::string(FindUpgradeByKey("tank_swarm")->Name) == "Raketenschwarm-Tank");
    CHECK(std::string(FindUpgradeByKey("tank_swarm")->Key) == "tank_swarm");
    CHECK(FindDifficulty("extrem") != nullptr);
    CHECK(FindDifficulty("quatsch") == nullptr);
}

static void TestStats()
{
    FState S0 = NewState();
    const FLevelStats A = GetStats(S0);
    CHECK_NEAR(A.O2Max, 100, 1e-9);
    CHECK_NEAR(A.O2DrainMul, 1, 1e-9);
    CHECK_NEAR(A.SpeedMul, 1, 1e-9);
    CHECK_NEAR(A.PowerMul, 1, 1e-9);
    CHECK_NEAR(A.CargoLossFrac, 0.5, 1e-9);
    CHECK_NEAR(A.JetFuelMax, 100, 1e-9);
    CHECK_NEAR(A.ShipHoldKg, 800, 1e-9);
    CHECK(A.ShipMax == 27);
    CHECK(A.ShipLevels == 0);
    CHECK(A.Tools[ToolPickaxe]);
    CHECK(!A.Tools[ToolSledge]);
    for (int T = 0; T < ToolCount; ++T) CHECK_NEAR(A.ToolTanks[T], 10, 1e-9);
    for (int G = 0; G < GunCount; ++G) CHECK_NEAR(A.Ship[G].Interval, 0, 1e-9);
    CHECK(std::string(A.Difficulty.Id) == "normal");

    // Exact comparison with getStats() from the original data.js (see fixture).
    FState S1 = MakeFixtureState();
    const FLevelStats B = GetStats(S1);
    CHECK_NEAR(B.O2Max, 150, 1e-9);
    CHECK_NEAR(B.O2DrainMul, 0.68, 1e-12);
    CHECK_NEAR(B.SpeedMul, 1.3, 1e-12);
    CHECK_NEAR(B.PowerMul, 1.45, 1e-12);
    CHECK(B.PowerLv == 3);
    CHECK_NEAR(B.DepthMul, 1.2, 1e-12);
    CHECK_NEAR(B.RateMul, 1.24, 1e-12);
    CHECK_NEAR(B.RangeBonus, 5.0, 1e-12);
    CHECK_NEAR(B.YieldMul, 1.275, 1e-12);
    CHECK_NEAR(B.ScannerMul, 1.3, 1e-12);
    CHECK_NEAR(B.SellMul, 2.04, 1e-12);
    CHECK_NEAR(B.ContractMul, 1.5, 1e-12);
    CHECK_NEAR(B.CargoLossFrac, 0.4, 1e-12);
    CHECK_NEAR(B.JetFuelMax, 150, 1e-12);
    CHECK_NEAR(B.JetThrustMul, 1.625, 1e-12);
    CHECK_NEAR(B.JumpMul, 1.3, 1e-12);
    CHECK(B.Tools[ToolPickaxe] && B.Tools[ToolSledge] && B.Tools[ToolDrill]);
    CHECK(!B.Tools[ToolLaser] && !B.Tools[ToolPlasma] && !B.Tools[ToolSwarm]);
    CHECK_NEAR(B.ToolTanks[ToolPickaxe], 132, 1e-9);
    CHECK_NEAR(B.ToolTanks[ToolSledge], 110, 1e-9);
    CHECK_NEAR(B.ToolTanks[ToolDrill], 132, 1e-9);
    CHECK_NEAR(B.ToolTanks[ToolLaser], 110, 1e-9);
    CHECK_NEAR(B.ToolTanks[ToolPlasma], 110, 1e-9);
    CHECK_NEAR(B.ToolTanks[ToolSwarm], 110, 1e-9);
    CHECK(B.Ship[GunKanone].Level == 2);
    CHECK_NEAR(B.Ship[GunKanone].Interval, 2.8213166144200628, 1e-9);
    CHECK_NEAR(B.Ship[GunKanone].Radius, 2.4244, 1e-9);
    CHECK_NEAR(B.Ship[GunKanone].Power, 0.7819999999999999, 1e-9);
    CHECK_NEAR(B.Ship[GunAutocannon].Interval, 1.7241379310344829, 1e-9);
    CHECK_NEAR(B.Ship[GunAutocannon].Radius, 1.8502, 1e-9);
    CHECK_NEAR(B.Ship[GunAutocannon].Power, 0.59432, 1e-9);
    CHECK_NEAR(B.Ship[GunSeismic].Interval, 6.661442006269592, 1e-9);
    CHECK_NEAR(B.Ship[GunSeismic].Radius, 3.5728, 1e-9);
    CHECK_NEAR(B.Ship[GunSeismic].Power, 0.9383999999999999, 1e-9);
    CHECK_NEAR(B.Ship[GunRaketen].Interval, 5.877742946708464, 1e-9);
    CHECK_NEAR(B.Ship[GunRaketen].Radius, 3.3176, 1e-9);
    CHECK_NEAR(B.Ship[GunRaketen].Power, 0.9696799999999999, 1e-9);
    CHECK_NEAR(B.Ship[GunRailgun].Interval, 7.836990595611285, 1e-9);
    CHECK_NEAR(B.Ship[GunRailgun].Radius, 2.8072000000000004, 1e-9);
    CHECK_NEAR(B.Ship[GunRailgun].Power, 1.3294, 1e-9);
    CHECK(B.Ship[GunMassdriver].Level == 0);
    CHECK(B.ShipLevels == 7);
    CHECK(B.ShipMax == 27);
    CHECK(B.ShipUpgrades == 7);
    CHECK_NEAR(B.ShipHoldKg, 8000, 1e-9);
    CHECK(std::string(B.Difficulty.Id) == "schwer");
    CHECK_NEAR(B.Difficulty.YieldMul, 0.85, 1e-12);

    FState S2;
    S2.Upgrades[int(EUpgrade::ToolTanks)] = 1;
    S2.Upgrades[int(EUpgrade::TankPickaxe)] = 1;
    const FLevelStats C = GetStats(S2);
    CHECK_NEAR(CargoMaxFor(C, ToolPickaxe), 112.4, 1e-9);

    const FToolStats Pick = ToolStatsFor(Tools()[ToolPickaxe], B);
    CHECK_NEAR(Pick.Range, 8.0, 1e-9);
    CHECK_NEAR(Pick.Radius, 0.85 * (1.0 + 0.04 * 3.0), 1e-9);
    CHECK_NEAR(Pick.Depth, 0.45 * 1.45 * 1.2, 1e-9);
    CHECK_NEAR(Pick.Rate, 1.24, 1e-9);
}

static void TestClockAndRun()
{
    FState S;
    CHECK(RunTotal(S) == 5000000);
    CHECK(RunDeadline(S).has_value() && *RunDeadline(S) == 90);
    CHECK(RunIsImpact(S));
    S.AsteroidLevel = 1;
    CHECK(RunTotal(S) == 7500000);
    CHECK(*RunDeadline(S) == 120);
    CHECK(!RunIsImpact(S));
    S.AsteroidLevel = 2;
    CHECK(RunTotal(S) == 10000000);

    FState Custom = MakeFixtureState();
    CHECK(RunTotal(Custom) == 2000000);
    CHECK(*RunDeadline(Custom) == 150);
    CHECK(!RunIsImpact(Custom));

    auto CheckClock = [](double Progress, int RestDays, int Level, std::optional<FCustomRules> C, int ExpDay, std::optional<int> ExpImpact, double ExpFrac)
    {
        FState X = NewState();
        X.Progress = Progress;
        X.RestDays = RestDays;
        X.AsteroidLevel = Level;
        X.Custom = C;
        const FClock K = RunClock(X);
        CHECK(K.Day == ExpDay);
        CHECK(K.ImpactIn.has_value() == ExpImpact.has_value());
        if (ExpImpact) CHECK(*K.ImpactIn == *ExpImpact);
        CHECK_NEAR(K.Frac, ExpFrac, 1e-12);
    };
    CheckClock(0, 0, 0, std::nullopt, 1, 89, 0);
    CheckClock(0.5, 10, 0, std::nullopt, 11, 79, 1e-7);
    CheckClock(0.999999, 88, 0, std::nullopt, 89, 1, 1.999998e-7);
    CheckClock(0.5, 2, 1, std::nullopt, 3, 117, 6.666666666666667e-8);
    CheckClock(0.5, 2, 2, Custom.Custom, 3, 147, 2.5e-7);
    FCustomRules NoDeadline;
    NoDeadline.bDeadlineOn = false;
    NoDeadline.Days = 120;
    NoDeadline.SizeM3 = 250000;
    NoDeadline.Difficulty = "leicht";
    CheckClock(0.3, 9, 0, NoDeadline, 10, std::nullopt, 1.2e-6);

    FState D = NewState();
    D.Custom = NoDeadline;
    CHECK(!RunDeadline(D).has_value());
    CHECK(RunTotal(D) == 250000);
    CHECK(GetStats(D).Difficulty.YieldMul == 1.3);
    CHECK(GetStats(D).Difficulty.O2Mul == 0.75);
}

static void TestPrices()
{
    const double Day1[ItemCount] = {2, 6, 17, 31, 59, 99, 166, 204, 206, 269};
    const double Day37[ItemCount] = {3, 5, 17, 50, 72, 77, 130, 122, 218, 224};
    const double Ship37[ItemCount] = {47, 16, 28, 111, 146, 226, 230, 424, 630, 684};
    for (int I = 0; I < ItemCount; ++I)
    {
        CHECK_NEAR(DayPrice(I, 1), Day1[I], 1e-9);
        CHECK_NEAR(DayPrice(I, 37), Day37[I], 1e-9);
        CHECK_NEAR(ShipDayPrice(I, 37, 1.25), Ship37[I], 1e-9);
    }
    FState S;
    S.Cargo[ItemRock] = 12;
    S.Cargo[ItemIce] = 7;
    S.Cargo[ItemIron] = 3;
    S.Cargo[ItemGold] = 2;
    S.Cargo[ItemPlasmit] = 1;
    CHECK_NEAR(CargoWeight(S), 39.5, 1e-9);
    CHECK_NEAR(CargoValueOf(S, 1.32, 37), 649, 1e-9);
    CHECK_NEAR(DayPriceMul(3, "gold"), DayPriceMul(3, "gold"), 1e-12);
    CHECK(DayPriceMul(1, "gestein") >= 0.70 && DayPriceMul(1, "gestein") <= 1.40);
}

static void TestUnlockAndBuy()
{
    FState Empty;
    auto CheckUV = [&Empty](const char* Key, bool ExpUnlocked, bool ExpVisible)
    {
        const FUpgradeDef* D = FindUpgradeByKey(Key);
        CHECK(D != nullptr);
        if (D)
        {
            CHECK(IsUnlocked(*D, Empty) == ExpUnlocked);
            CHECK(IsVisible(*D, Empty) == ExpVisible);
        }
    };
    CheckUV("sledge", true, true);
    CheckUV("drill", false, false);
    CheckUV("tank_sledge", false, false);
    CheckUV("tiefenbohrer", false, false);
    CheckUV("autocannon", false, false);
    CheckUV("feuerkraft", true, true);

    FState Mid;
    Mid.Upgrades[int(EUpgrade::Sledge)] = 1;
    Mid.Upgrades[int(EUpgrade::Schlagkraft)] = 3;
    Mid.Upgrades[int(EUpgrade::Kanone)] = 1;
    auto CheckMid = [&Mid](const char* Key, bool ExpUnlocked, bool ExpVisible)
    {
        const FUpgradeDef* D = FindUpgradeByKey(Key);
        CHECK(D != nullptr);
        if (D)
        {
            CHECK(IsUnlocked(*D, Mid) == ExpUnlocked);
            CHECK(IsVisible(*D, Mid) == ExpVisible);
        }
    };
    CheckMid("sledge", true, true);
    CheckMid("drill", true, true);
    CheckMid("tank_sledge", true, true);
    CheckMid("tiefenbohrer", true, true);
    CheckMid("autocannon", true, true);
    CheckMid("feuerkraft", true, true);

    FState S;
    S.Credits = 100000;
    FBuyOutcome O = BuyUpgrade(S, EUpgrade::Sledge);
    CHECK(O.Fail == EBuyFail::None);
    CHECK(O.bBoughtTool && O.ToolIndex == ToolSledge);
    CHECK(S.ToolIndex == ToolSledge);
    CHECK(S.Upgrades[int(EUpgrade::Sledge)] == 1);
    CHECK_NEAR(S.Credits, 100000 - 1200, 1e-9);

    O = BuyUpgrade(S, EUpgrade::Sledge);
    CHECK(O.Fail == EBuyFail::Maxed);
    CHECK_NEAR(S.Credits, 98800, 1e-9);

    O = BuyUpgrade(S, EUpgrade::Laser);
    CHECK(O.Fail == EBuyFail::Locked);
    CHECK_NEAR(S.Credits, 98800, 1e-9);
    CHECK(S.Upgrades[int(EUpgrade::Laser)] == 0);

    S.Credits = 100;
    O = BuyUpgrade(S, EUpgrade::Drill);
    CHECK(O.Fail == EBuyFail::Credits);
    CHECK_NEAR(O.Cost, 3200, 1e-9);
    CHECK_NEAR(S.Credits, 100, 1e-9);
    CHECK(S.Upgrades[int(EUpgrade::Drill)] == 0);

    S.Credits = 5000;
    O = BuyUpgrade(S, EUpgrade::Drill);
    CHECK(O.Fail == EBuyFail::None);
    CHECK(S.ToolIndex == ToolDrill);
    CHECK_NEAR(S.Credits, 1800, 1e-9);

    // Unlock a gun and count copies up to max.
    S.Credits = 1000000;
    O = BuyUpgrade(S, EUpgrade::Kanone);
    CHECK(O.Fail == EBuyFail::None);
    CHECK(O.NewLevel == 1 && !O.bBoughtTool);
    CHECK_NEAR(S.Credits, 1000000 - 500, 1e-9);
    O = BuyUpgrade(S, EUpgrade::Autocannon);
    CHECK(O.Fail == EBuyFail::None);
    CHECK_NEAR(O.Cost, 1600, 1e-9);
}

static void TestCollectAndTrade()
{
    // Suit collection: ore uses yield, rock does not; 1 m3 = 1 kg before yield.
    FState S;
    FSimRuntime Rt;
    FCollectSummary Sum;
    const FLevelStats St = GetStats(S);
    FMiningYield Y;
    Y.DugM3 = 6.0;
    Y.OreM3[ItemGold] = 1.0;
    Y.RockM3 = 5.0;
    CollectSuit(S, St, ToolPickaxe, Y, 1.0, Rt, Sum);
    CHECK(S.Cargo[ItemGold] == 1);
    CHECK(S.Cargo[ItemRock] == 2);
    CHECK_NEAR(CargoWeight(S), 5.0, 1e-9);
    CHECK_NEAR(S.Stats.Mined, 3, 1e-9);
    CHECK_NEAR(Sum.SuitAdded[ItemGold], 1, 1e-9);
    CHECK(!Sum.bSuitFull);

    // Acc/number handling with piece weights: 0.9 kg/m3 ice => 2.3 m3 -> 2.555 -> 2 pieces.
    FMiningYield Ice;
    Ice.DugM3 = 2.3;
    Ice.OreM3[ItemIce] = 2.3;
    FSimRuntime Rt2;
    FCollectSummary Sum2;
    CollectSuit(S, St, ToolPickaxe, Ice, 1.0, Rt2, Sum2);
    CHECK(S.Cargo[ItemIce] == 2);
    CHECK_NEAR(Rt2.OreAcc[ItemIce], 2.3 / 0.9 - 2.0, 1e-9);

    // Fill the hold completely with rock: 56.4 kg / 2 kg = 28 pieces.
    FState Full;
    FSimRuntime Rt3;
    FCollectSummary Sum3;
    const FLevelStats StFull = GetStats(Full);
    FMiningYield BigRock;
    BigRock.DugM3 = 100.0;
    BigRock.RockM3 = 100.0;
    CollectSuit(Full, StFull, ToolPickaxe, BigRock, 1.0, Rt3, Sum3);
    CHECK(Full.Cargo[ItemRock] == 28);
    CHECK_NEAR(CargoWeight(Full), 56.0, 1e-9);
    CHECK(Sum3.bSuitFull);
    CHECK_NEAR(Sum3.SuitLostKg, (50 - 28) * 2.0, 1e-9);

    FMiningYield BigGold;
    BigGold.DugM3 = 10.0;
    BigGold.OreM3[ItemGold] = 10.0;
    FCollectSummary Sum4;
    CollectSuit(Full, StFull, ToolPickaxe, BigGold, 1.0, Rt3, Sum4);
    CHECK(Full.Cargo[ItemGold] == 0);
    CHECK(Sum4.bSuitFull);

    // Yield bonus: 1.5x yield gives 15 gold from 10 m3.
    FState YieldState;
    YieldState.Upgrades[int(EUpgrade::Glueck)] = 1; // +10 %
    FSimRuntime RtY;
    FCollectSummary SumY;
    const FLevelStats StY = GetStats(YieldState);
    FMiningYield Ore10;
    Ore10.DugM3 = 10.0;
    Ore10.OreM3[ItemGold] = 10.0;
    CollectSuit(YieldState, StY, ToolPickaxe, Ore10, 1.0, RtY, SumY);
    CHECK_NEAR(StY.YieldMul, 1.1, 1e-12);
    CHECK(YieldState.Cargo[ItemGold] == 11);

    // Ship cargo: 800 kg base, rock counts 2 kg per piece, ore gets yield.
    FState Ship;
    FSimRuntime RtS;
    FCollectSummary SumS;
    const FLevelStats StS = GetStats(Ship);
    FMiningYield ShipY;
    ShipY.DugM3 = 1000.0;
    ShipY.RockM3 = 1000.0;
    CollectShip(Ship, StS, ShipY, RtS, SumS);
    CHECK(Ship.ShipCargo[ItemRock] == 400);
    CHECK_NEAR(ShipCargoKg(Ship), 800.0, 1e-9);
    CHECK(SumS.bShipFull);
    CHECK(SumS.ShipAdded[ItemRock] == 400);
    CHECK(Ship.Cargo[ItemRock] == 0);

    FState ShipOre;
    FSimRuntime RtSO;
    FCollectSummary SumSO;
    ShipOre.Upgrades[int(EUpgrade::Glueck)] = 2; // +20 %
    const FLevelStats StSO = GetStats(ShipOre);
    FMiningYield ShipOreY;
    ShipOreY.DugM3 = 5.0;
    ShipOreY.OreM3[ItemGold] = 5.0;
    CollectShip(ShipOre, StSO, ShipOreY, RtSO, SumSO);
    CHECK(ShipOre.ShipCargo[ItemGold] == 6);
    CHECK_NEAR(ShipCargoKg(ShipOre), 6.0, 1e-9);

    // Selling everything (suit + ship lots) on day 1.
    FState Trade;
    FSimRuntime RtT;
    Trade.Cargo[ItemGold] = 2;
    Trade.Cargo[ItemRock] = 3;
    Trade.ShipCargo[ItemRock] = 10;
    const double ExpectedSuit = 2.0 * DayPrice(ItemGold, 1) + 3.0 * DayPrice(ItemRock, 1);
    const double ExpectedShip = 10.0 * ShipDayPrice(ItemRock, 1, 1.0);
    RtT.OreAcc[ItemGold] = 0.99;
    RtT.RockAcc = 0.5;
    const FTradeResult Tr = SellAll(Trade, &RtT);
    CHECK(Tr.bAny);
    CHECK_NEAR(Tr.SuitGain, 124.0, 1e-9);
    CHECK_NEAR(Tr.Total, ExpectedSuit + ExpectedShip, 1e-9);
    CHECK_NEAR(Trade.Credits, ExpectedSuit + ExpectedShip, 1e-9);
    CHECK_NEAR(Trade.Stats.Earned, ExpectedSuit + ExpectedShip, 1e-9);
    CHECK_NEAR(Trade.Stats.Sold, 15.0, 1e-9);
    CHECK(Trade.Cargo[ItemGold] == 0 && Trade.Cargo[ItemRock] == 0 && Trade.ShipCargo[ItemRock] == 0);
    CHECK(Trade.ShipCargo[ItemGold] == 0);
    CHECK_NEAR(RtT.OreAcc[ItemGold], 0.0, 1e-12);
    CHECK_NEAR(RtT.RockAcc, 0.0, 1e-12);
    CHECK(!SellAll(Trade).bAny);

    // Single lot / single suit item sales.
    Trade.Cargo[ItemIce] = 4;
    RtT.OreAcc[ItemIce] = 0.4;
    const FTradeResult Single = SellSuitItem(Trade, ItemIce, &RtT);
    CHECK(Single.bAny);
    CHECK_NEAR(Single.Total, 4.0 * DayPrice(ItemIce, 1), 1e-9);
    CHECK_NEAR(RtT.OreAcc[ItemIce], 0.0, 1e-12);

    Trade.AsteroidLevel = 2;
    Trade.ShipCargo[ItemGold] = 5;
    const FTradeResult Lot = SellShipLot(Trade, ItemGold);
    CHECK(Lot.bAny);
    CHECK_NEAR(Lot.Total, 5.0 * ShipDayPrice(ItemGold, 1, 1.5), 1e-9);

    // Module multipliers on sale prices.
    FState Boost;
    Boost.Upgrades[int(EUpgrade::Verdichter)] = 2;
    Boost.Upgrades[int(EUpgrade::Handelslizenz)] = 2;
    const FLevelStats StB = GetStats(Boost);
    CHECK_NEAR(StB.SellMul, 1.36, 1e-12);
    CHECK_NEAR(CargoSuitPrice(Boost, StB, 1, ItemGold), std::floor(DayPrice(ItemGold, 1) * 1.36 + 0.5), 1e-9);
}

static void TestOxygenAndProgress()
{
    FState S;
    S.Cargo[ItemRock] = 10;
    S.Cargo[ItemGold] = 5;
    S.Cargo[ItemIce] = 3;
    const FLevelStats St = GetStats(S);
    const double Lost = LoseCargoOnOxygenEmpty(S, St);
    CHECK(S.Cargo[ItemRock] == 1);
    CHECK(S.Cargo[ItemGold] == 5);
    CHECK(S.Cargo[ItemIce] == 3);
    CHECK_NEAR(Lost, 9.0 * 2.0, 1e-9);
    CHECK_NEAR(S.Stats.LostCargo, 18.0, 1e-9);
    CHECK(S.Stats.Deaths == 1);

    FState Net;
    Net.Upgrades[int(EUpgrade::Sicherungsnetz)] = 4;
    Net.Cargo[ItemGold] = 10;
    const FLevelStats StN = GetStats(Net);
    CHECK_NEAR(StN.CargoLossFrac, 0.3, 1e-12);
    const double LostN = LoseCargoOnOxygenEmpty(Net, StN);
    CHECK(Net.Cargo[ItemGold] == 7);
    CHECK_NEAR(LostN, 3.0, 1e-9);

    FState P;
    bool bWon = false;
    const double Diggable = 817000.0;
    const double Delta = AddProgress(P, 100.0, Diggable, bWon);
    CHECK_NEAR(Delta, 100.0 * 5000000.0 / Diggable, 1e-6);
    CHECK_NEAR(P.Progress, Delta, 1e-6);
    CHECK(!bWon);

    SyncProgressFromDug(P, 817000.0, Diggable);
    CHECK_NEAR(P.Progress, 5000000.0, 1e-9);
    P.Progress = 0.0;
    SyncProgressFromDug(P, 817000.0 * 0.5, Diggable);
    CHECK_NEAR(P.Progress, 2500000.0, 1e-6);
    SyncProgressFromDug(P, 0.0, 1.0); // invalid diggable: unchanged
    CHECK_NEAR(P.Progress, 2500000.0, 1e-6);

    P.Progress = 4999999.8;
    P.RestDays = 0;
    AddProgress(P, 1.0, Diggable, bWon);
    CHECK(bWon);
    CHECK_NEAR(P.Progress, 5000000.0, 1e-9);

    // Next asteroid: only the permanent money multiplier survives.
    FState Next = MakeFixtureState();
    Next.Credits = 12345.0;
    Next.Cargo[ItemGold] = 3;
    Next.ShipCargo[ItemRock] = 4;
    Next.Progress = 42.0;
    Next.RestDays = 7;
    Next.ToolIndex = 2;
    ResetForNextAsteroid(Next);
    CHECK(Next.AsteroidLevel == 3);
    CHECK_NEAR(Next.Credits, 0, 1e-12);
    for (int U = 0; U < NumUpgrades; ++U) CHECK(Next.Upgrades[U] == 0);
    for (int I = 0; I < ItemCount; ++I) CHECK(Next.Cargo[I] == 0 && Next.ShipCargo[I] == 0);
    CHECK_NEAR(Next.Progress, 0, 1e-12);
    CHECK(Next.RestDays == 0);
    CHECK(Next.ToolIndex == 0);
    CHECK(Next.Custom.has_value());
    CHECK_NEAR(MoneyMultiplier(Next.AsteroidLevel), 1.75, 1e-12);

    // Sleeping advances rest days and stops at the last contract day.
    FState Sleep;
    AdvanceRestDay(Sleep);
    CHECK(Sleep.RestDays == 1);
    CHECK(RunClock(Sleep).Day == 2);
    CHECK(*RunClock(Sleep).ImpactIn == 88);
    Sleep.RestDays = 87;
    AdvanceRestDay(Sleep); // day 88 -> 89 (restDays 87 -> 88)
    CHECK(Sleep.RestDays == 88);
    CHECK(RunClock(Sleep).Day == 89);
    CHECK(*RunClock(Sleep).ImpactIn == 1);
    AdvanceRestDay(Sleep); // day 89 -> 90 (restDays 88 -> 89)
    CHECK(Sleep.RestDays == 89);
    CHECK(RunClock(Sleep).Day == 90);
    CHECK(*RunClock(Sleep).ImpactIn == 0);
    AdvanceRestDay(Sleep); // deadline day is never left
    CHECK(Sleep.RestDays == 89);
    CHECK(RunClock(Sleep).Day == 90);
}

static void TestSanitize()
{
    FSettings BadSettings;
    BadSettings.Quality = 99;
    BadSettings.RenderScale = 33;
    BadSettings.FpsLimit = 59;
    BadSettings.Fov = 500;
    BadSettings.Sensitivity = 0.0;
    BadSettings.Volume = -5;
    const FSettings CleanSettings = SanitizedSettings(BadSettings);
    CHECK(CleanSettings.Quality == 3);
    CHECK(CleanSettings.RenderScale == 100);
    CHECK(CleanSettings.FpsLimit == 0);
    CHECK(CleanSettings.Fov == 110);
    CHECK_NEAR(CleanSettings.Sensitivity, 0.4, 1e-12);
    CHECK(CleanSettings.Volume == 0);

    FState Bad = MakeFixtureState();
    Bad.Credits = -50;
    Bad.Progress = 1e12;
    Bad.RestDays = 500;
    Bad.AsteroidLevel = 5000;
    Bad.Upgrades[int(EUpgrade::Schlagkraft)] = 99;
    Bad.Upgrades[int(EUpgrade::ToolTanks)] = -4;
    Bad.ToolIndex = 99;
    Bad.Custom->Days = 99999;
    Bad.Custom->SizeM3 = 1;
    Bad.Custom->Difficulty = "unfug";
    const FState Clean = SanitizedState(Bad);
    CHECK_NEAR(Clean.Credits, 0, 1e-12);
    CHECK(Clean.AsteroidLevel == 1000);
    CHECK(Clean.Upgrades[int(EUpgrade::Schlagkraft)] == 5);
    CHECK(Clean.Upgrades[int(EUpgrade::ToolTanks)] == 0);
    CHECK(Clean.ToolIndex == 0);
    CHECK(Clean.Custom.has_value());
    CHECK(Clean.Custom->Days == 3650);
    CHECK(Clean.Custom->SizeM3 == 10000);
    CHECK(Clean.Custom->Difficulty == "normal");
    CHECK_NEAR(Clean.Progress, double(RunTotal(Clean)), 1e-6);
    CHECK(Clean.RestDays >= 0);

    FState Rescue;
    Rescue.RestDays = 500;
    const FState CleanRescue = SanitizedState(Rescue);
    CHECK(CleanRescue.RestDays == 88); // 90-day deadline leaves at least one day
    FState Mid;
    Mid.Progress = 2500000.0;
    Mid.RestDays = 500;
    const FState CleanMid = SanitizedState(Mid);
    CHECK(CleanMid.RestDays == 44); // 90 - 2 - floor(0.5 * 89)

    FState UnlockTool;
    UnlockTool.Upgrades[int(EUpgrade::Sledge)] = 1;
    UnlockTool.ToolIndex = ToolSledge;
    CHECK(SanitizedState(UnlockTool).ToolIndex == ToolSledge);
    UnlockTool.ToolIndex = ToolDrill; // not owned -> reset to pickaxe
    CHECK(SanitizedState(UnlockTool).ToolIndex == ToolPickaxe);
}

static void TestTerrain()
{
    Terrain T;
    T.Reset(2037u);
    CHECK(TerrainTotalVerts == 6 * 193 * 193);
    CHECK(T.DiggableVolume() > 760000.0);
    CHECK(T.DiggableVolume() < 880000.0);
    CHECK_NEAR(T.DugVolume(), 0.0, 1e-9);
    CHECK_NEAR(T.RemainingFraction(), 0.0, 1e-12);

    const Vec3 Pole(0, 0, 1);
    CHECK_NEAR(T.BaseRadius(Pole), AstRadius, 1e-12);
    CHECK_NEAR(T.SurfaceRadius(Pole), AstRadius, 1e-12);
    CHECK_NEAR(T.SurfacePoint(Pole).Z, AstRadius, 1e-12);

    // Vein generation: counts, types, totals.
    const auto& Veins = T.Veins();
    CHECK(Veins.size() == 174);
    int Counts[ItemCount] = {};
    for (const FVein& V : Veins)
    {
        CHECK(V.Item >= ItemIce && V.Item <= ItemPlasmit);
        CHECK(V.Radius > 1.0 && V.Radius < 3.1);
        CHECK(V.Remaining > 0.0);
        CHECK_NEAR(V.Remaining, V.Total, 1e-9);
        CHECK(V.Depth >= 0.9);
        CHECK(Length(V.Center) < T.BaseRadius(V.Dir));
        CHECK(Length(V.Center) - V.Radius > AstCoreRadius - 0.01);
        Counts[V.Item]++;
    }
    CHECK(Counts[ItemIce] == 34);
    CHECK(Counts[ItemIron] == 34);
    CHECK(Counts[ItemGold] == 24);
    CHECK(Counts[ItemCrystal] == 14);
    CHECK(Counts[ItemPlasmit] == 5);
    CHECK(Counts[ItemCobalt] == 28);
    CHECK(Counts[ItemAmethyst] == 18);
    CHECK(Counts[ItemEmerald] == 10);
    CHECK(Counts[ItemRuby] == 7);

    // Raycast straight down onto the north pole.
    FRayHit Hit;
    CHECK(T.Raycast(Vec3(0, 0, 62), Vec3(0, 0, -1), 10.0, Hit));
    CHECK(Hit.bHit);
    CHECK_NEAR(Hit.Distance, 4.0, 0.02);
    CHECK_NEAR(Hit.Point.Z, AstRadius, 0.02);
    CHECK(Hit.Normal.Z > 0.95);

    // A miss into open space.
    FRayHit Miss;
    CHECK(!T.Raycast(Vec3(0, 0, 70), Vec3(0, 0, 1), 50.0, Miss));
    CHECK(!Miss.bHit);

    // Digging lowers the surface around the hit point and leaves the far side alone.
    std::array<uint8_t, TerrainMaxChunks> Flags;
    const int Marked = T.MarkAffectedChunks(Hit.Point, 0.85, Flags);
    CHECK(Marked >= 1 && Marked <= 12);
    const double BeforeSurf = T.SurfaceRadius(Pole);
    const double BeforeDug = T.DugVolume();
    const FDigResult D1 = T.Dig(Hit.Point, 0.85, 0.45);
    CHECK(D1.bDug);
    CHECK(D1.DugM3 > 0.05);
    CHECK(D1.ChangedVertices > 0);
    CHECK_NEAR(D1.RockM3 + D1.OreM3[ItemIce] + D1.OreM3[ItemIron] + D1.OreM3[ItemGold] + D1.OreM3[ItemCrystal]
        + D1.OreM3[ItemPlasmit] + D1.OreM3[ItemCobalt] + D1.OreM3[ItemAmethyst] + D1.OreM3[ItemEmerald] + D1.OreM3[ItemRuby],
        D1.DugM3, 1e-6);
    CHECK(T.SurfaceRadius(Pole) < BeforeSurf - 0.05);
    CHECK_NEAR(T.SurfaceDelta(Vec3(0, 0, -1)), 0.0, 1e-12);
    CHECK_NEAR(T.SurfaceDelta(Vec3(1, 0, 0)), 0.0, 1e-12);
    CHECK(T.DugVolume() > BeforeDug + 0.05);
    CHECK_NEAR(T.DugVolume(), BeforeDug + D1.DugM3, 1e-6);

    FRayHit Hit2;
    CHECK(T.Raycast(Vec3(0, 0, 62), Vec3(0, 0, -1), 10.0, Hit2));
    CHECK(Hit2.Distance > Hit.Distance + 0.1);

    // Mass conservation on a mixed random sample of digs.
    for (int K = 0; K < 8; ++K)
    {
        const double A = 0.9 + 0.37 * K;
        const double Phi = 1.3 * K + 0.2;
        const Vec3 D(Normalize(Vec3(std::cos(Phi) * 0.6, std::sin(Phi) * 0.6, 1.0)));
        const Vec3 P = T.SurfacePoint(D);
        const FDigResult R = T.Dig(P, A, 0.4 + 0.06 * K);
        double Sum = R.RockM3;
        for (double O : R.OreM3) Sum += O;
        CHECK_NEAR(Sum, R.DugM3, 1e-6);
    }

    // Dig directly into a shallow vein and make sure ore is extracted and capped.
    int TargetVein = -1;
    for (size_t I = 0; I < T.Veins().size(); ++I)
    {
        if (T.Veins()[I].Depth < 2.6 && T.Veins()[I].Item != ItemIce)
        {
            TargetVein = int(I);
            break;
        }
    }
    CHECK(TargetVein >= 0);
    if (TargetVein >= 0)
    {
        const FVein VeinBefore = T.Veins()[TargetVein];
        double Extracted = 0.0;
        for (int Try = 0; Try < 12; ++Try)
        {
            const double R = std::max(1.2, VeinBefore.Radius * 0.85);
            const double Depth = VeinBefore.Depth + VeinBefore.Radius + 0.5;
            const FDigResult R2 = T.Dig(Vec3(VeinBefore.Dir * T.SurfaceRadius(VeinBefore.Dir)), R, Depth);
            Extracted += R2.OreM3[VeinBefore.Item];
            if (Try == 0)
            {
                CHECK(R2.OreM3[VeinBefore.Item] > 0.0);
            }
        }
        CHECK(Extracted > 0.0);
        CHECK(Extracted <= VeinBefore.Total + 1e-6);
        CHECK(T.Veins()[TargetVein].Remaining >= -1e-9);
        CHECK(T.Veins()[TargetVein].Remaining < VeinBefore.Total);
        // A fully depleted vein gives no more ore.
        const double Frac = T.Veins()[TargetVein].Remaining / VeinBefore.Total;
        if (Frac <= 1e-6)
        {
            const FDigResult After = T.Dig(Vec3(VeinBefore.Dir * T.SurfaceRadius(VeinBefore.Dir)), 2.0, 2.0);
            CHECK_NEAR(After.OreM3[VeinBefore.Item], 0.0, 1e-9);
        }
    }

    // Nearest vein query.
    const FNearestVein Near = T.NearestVein(Vec3(0, 0, 58));
    CHECK(Near.bValid);
    CHECK(Near.Distance > 0.0);
    CHECK(Near.RemainingFrac >= 0.0 && Near.RemainingFrac <= 1.0);

    // Save / restore round trip (shape, seed and ore state).
    const double DugBefore = T.DugVolume();
    const double PoleBefore = T.SurfaceRadius(Pole);
    const uint32_t SeedBefore = T.Seed();
    const std::string Saved = T.Serialize();
    CHECK(Saved.rfind("v2:", 0) == 0);
    CHECK(Saved.size() > 3);
    Terrain T2;
    T2.Reset(999u);
    CHECK(T2.Restore(Saved));
    CHECK(T2.Seed() == SeedBefore);
    CHECK(T2.Veins().size() == T.Veins().size());
    // Terrain heights are saved to the centimetre, so allow a tiny rounding difference.
    CHECK_NEAR(T2.DugVolume(), DugBefore, std::max(0.1, DugBefore * 1e-4));
    CHECK_NEAR(T2.SurfaceRadius(Pole), PoleBefore, 0.011);
    CHECK(T2.Serialize() == Saved);
    CHECK(!T2.Restore("kaputt"));
    CHECK_NEAR(T2.DugVolume(), 0.0, 1e-9); // failed restore starts fresh
    CHECK(T2.Seed() == SeedBefore);
    CHECK(!T2.Restore("v1:AAAA"));
    CHECK_NEAR(T2.DugVolume(), 0.0, 1e-9);
    CHECK(!T2.Restore("v2:00000000:AAAA:"));
    CHECK_NEAR(T2.DugVolume(), 0.0, 1e-9);
    CHECK(!T2.Restore(Saved.substr(0, Saved.size() - 4)));
    CHECK_NEAR(T2.DugVolume(), 0.0, 1e-9);
    CHECK(T2.Seed() == SeedBefore);

    // A partially mined vein keeps its remaining ore, and the saved asteroid
    // seed also survives a restore into a terrain with a different seed.
    {
        Terrain Dug;
        Dug.Reset(Terrain::SeedForLevel(2));
        size_t Target = 0;
        for (size_t I = 0; I < Dug.Veins().size(); ++I)
        {
            if (Dug.Veins()[I].Radius > 2.0 && Dug.Veins()[I].Depth > 2.5)
            {
                Target = I;
                break;
            }
        }
        const FVein V0 = Dug.Veins()[Target];
        const Vec3 Surface = Vec3(V0.Dir * Dug.SurfaceRadius(V0.Dir));
        const double DigRadius = std::max(0.6, V0.Radius * 0.5);
        const double DigDepth = std::max(0.2, V0.Depth - V0.Radius * 0.9);
        bool bExtracted = false;
        for (int Try = 0; Try < 12; ++Try)
        {
            const FDigResult R = Dug.Dig(Surface, DigRadius, DigDepth);
            if (R.OreM3[V0.Item] > 0.0)
            {
                bExtracted = true;
                break;
            }
        }
        CHECK(bExtracted);
        const FVein Partial = Dug.Veins()[Target];
        CHECK(Partial.Remaining > 0.0);
        CHECK(Partial.Remaining < Partial.Total - 1e-6);
        const std::string SavedDug = Dug.Serialize();
        Terrain Fresh;
        Fresh.Reset(999u);
        CHECK(Fresh.Restore(SavedDug));
        CHECK(Fresh.Seed() == Terrain::SeedForLevel(2));
        CHECK(Fresh.Veins().size() == Dug.Veins().size());
        CHECK(Fresh.Veins()[Target].Item == Partial.Item);
        CHECK_NEAR(Fresh.Veins()[Target].Total, Partial.Total, 1e-6);
        // The remaining fraction is stored with 16 bits of precision.
        CHECK_NEAR(Fresh.Veins()[Target].Remaining, Partial.Remaining, Partial.Total / 65535.0 + 1e-6);
        CHECK(Fresh.Veins()[Target].Remaining < Fresh.Veins()[Target].Total - 1e-6);
        CHECK_NEAR(Fresh.DugVolume(), Dug.DugVolume(), std::max(0.1, Dug.DugVolume() * 1e-4));
        CHECK(Fresh.Serialize() == SavedDug);
    }

    // Different asteroid levels get different vein layouts.
    Terrain A;
    Terrain B;
    A.Reset(Terrain::SeedForLevel(0));
    B.Reset(Terrain::SeedForLevel(1));
    CHECK(A.Veins().size() == B.Veins().size());
    bool bDifferent = false;
    for (size_t I = 0; I < A.Veins().size(); ++I)
    {
        if (Distance(A.Veins()[I].Center, B.Veins()[I].Center) > 1.0)
        {
            bDifferent = true;
            break;
        }
    }
    CHECK(bDifferent);

    // Ship gun targets avoid the player's 10 degree cone and the landing platform.
    for (uint32_t Attempt = 0; Attempt < 40; ++Attempt)
    {
        Vec3 Target;
        CHECK(T.PickGunTarget(Vec3(0.3, -0.4, 0.8), Attempt, Target));
        const Vec3 Dir = Normalize(Target);
        CHECK(AngleBetween(Dir, Vec3(0.3, -0.4, 0.8)) >= 10.0 * Pi / 180.0 - 1e-9);
        CHECK(std::acos(Clamp(Dir.Z, -1.0, 1.0)) > (PlatformHalf + 1.0) / AstRadius);
        CHECK_NEAR(Length(Target), T.SurfaceRadius(Dir) + 0.05, 1e-9);
    }

    // Digging far below the surface clamps at the core radius and never overdrags progress.
    Terrain Deep;
    Deep.Reset(2037u);
    for (int K = 0; K < 6; ++K)
    {
        Deep.Dig(Deep.SurfacePoint(Pole), 5.4, 25.0);
    }
    CHECK(Deep.SurfaceRadius(Pole) >= AstCoreRadius - 1e-9);
    CHECK(Deep.SurfaceRadius(Pole) <= AstCoreRadius + 0.01);
    CHECK(Deep.DugVolume() <= Deep.DiggableVolume() + 1e-6);
    CHECK(Deep.RemainingDiggableVolume() >= -1e-6);
    CHECK(Deep.SurfaceRadius(Vec3(0, 0, -1)) > AstCoreRadius + 40.0);
}

int main()
{
    TestBase64();
    TestData();
    TestStats();
    TestClockAndRun();
    TestPrices();
    TestUnlockAndBuy();
    TestCollectAndTrade();
    TestOxygenAndProgress();
    TestSanitize();
    TestTerrain();
    std::cout << "Checks: " << GChecks << ", failures: " << GFailures << "\n";
    return GFailures == 0 ? 0 : 1;
}
