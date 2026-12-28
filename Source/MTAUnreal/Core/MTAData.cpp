#include "MTAData.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace mta
{
namespace
{
constexpr double ToolTankPct[ToolCount] = {10.0, 15.0, 20.0, 25.0, 30.0, 40.0};
constexpr double ToolTankCost[ToolCount] = {420.0, 650.0, 950.0, 1400.0, 2100.0, 3200.0};

// Permanently owned strings for the generated per-tool tank entries.
std::vector<std::string>& TankKeyStorage()
{
    static std::vector<std::string> Storage;
    return Storage;
}
std::vector<std::string>& TankNameStorage()
{
    static std::vector<std::string> Storage;
    return Storage;
}
std::vector<std::string>& TankDescStorage()
{
    static std::vector<std::string> Storage;
    return Storage;
}

int JSFloorToInt(double V)
{
    return int(std::floor(V));
}

int JSRoundToInt(double V)
{
    return int(std::floor(V + 0.5));
}

std::string ReplaceDotWithComma(std::string S)
{
    std::replace(S.begin(), S.end(), '.', ',');
    return S;
}

std::string GunLine(const FGunDef& Gun, int Level)
{
    const int L = std::max(0, std::min(Gun.Max, Level));
    return "Schaden " + FormatNumberDE(Gun.Powers[L], 2) + " | Radius " + FormatNumberDE(Gun.Radii[L], 2)
        + " m | alle " + FormatNumberDE(Gun.Intervals[L], 2) + " s";
}

std::string GunNow(const FGunDef& Gun, int Level)
{
    if (Level <= 0)
    {
        return "Nicht montiert";
    }
    return GunLine(Gun, Level);
}

FUpgradeDef MakeUpgrade(
    EUpgrade Id, const char* Key, const char* Name, EUpgradeCategory Cat, int Max,
    double BaseCost, double CostMul, const char* Desc, const char* Icon)
{
    FUpgradeDef D;
    D.Id = Id;
    D.Key = Key;
    D.Name = Name;
    D.Category = Cat;
    D.Max = Max;
    D.BaseCost = BaseCost;
    D.CostMul = CostMul;
    D.Desc = Desc;
    D.Icon = Icon;
    return D;
}

std::vector<FUpgradeDef> BuildUpgrades()
{
    std::vector<FUpgradeDef> V;
    V.reserve(NumUpgrades);
    const auto& T = Tools();
    const auto& G = Guns();

    // --- Tools: unlock chain ------------------------------------------------
    for (int I = 1; I < ToolCount; ++I)
    {
        const double Cost = I == 1 ? 1200.0 : I == 2 ? 3200.0 : I == 3 ? 7800.0 : I == 4 ? 22000.0 : 58000.0;
        FUpgradeDef D = MakeUpgrade(UpgradeForTool(I), T[I].Key, T[I].Name, EUpgradeCategory::Tools, 1, Cost, 1.0, T[I].Desc, T[I].Icon);
        D.bIsTool = true;
        if (I > 1)
        {
            D.bHasReq = true;
            D.Req = UpgradeForTool(I - 1);
            D.ReqLevel = 1;
        }
        V.push_back(D);
    }

    // --- Shared tool tanks --------------------------------------------------
    {
        FUpgradeDef D = MakeUpgrade(EUpgrade::ToolTanks, "werkzeugtanks", "Werkzeugtanks", EUpgradeCategory::Tools, 5, 900.0, 2.0,
            "Ein Satz groesserer Werkzeugtanks fuer alle Werkzeuge. Der Tank des aktiven Werkzeugs kommt zur Frachtkapazitaet des Anzugs (46,4 kg) hinzu. Stufe 1 bringt 60 kg Tank, jede weitere +25 kg bis 160 kg.",
            "tank");
        D.bIsTank = true;
        D.TankTool = -1;
        V.push_back(D);
    }

    // --- Per-tool percentage tanks ------------------------------------------
    // The strings are built once and kept in static storage, so the const char*
    // pointers in the definitions stay valid for the whole program lifetime.
    auto& Keys = TankKeyStorage();
    auto& Names = TankNameStorage();
    auto& Descs = TankDescStorage();
    Keys.clear();
    Names.clear();
    Descs.clear();
    Keys.reserve(ToolCount);
    Names.reserve(ToolCount);
    Descs.reserve(ToolCount);
    for (int I = 0; I < ToolCount; ++I)
    {
        Keys.push_back("tank_" + std::string(T[I].Key));
        Names.push_back(std::string(T[I].Name) + "-Tank");
        Descs.push_back(std::string("Ein groesserer Zusatztank fuer ") + T[I].Name + ": Jede Stufe erhoeht das Tankvolumen um "
            + FormatNumberDE(ToolTankPct[I]) + " % - zusaetzlich zu den gemeinsamen Werkzeugtanks. Mehr Tankvolumen heisst mehr Frachtkapazitaet.");
        FUpgradeDef D = MakeUpgrade(TankUpgradeForTool(I), Keys[I].c_str(), Names[I].c_str(),
            EUpgradeCategory::Tools, 5, ToolTankCost[I], 1.75, Descs[I].c_str(), "tank");
        D.ReqTool = I;
        D.bIsTank = true;
        D.TankTool = I;
        D.TankPct = ToolTankPct[I];
        V.push_back(D);
    }

    // --- General tool upgrades ----------------------------------------------
    {
        FUpgradeDef D = MakeUpgrade(EUpgrade::Schlagkraft, "schlagkraft", "Schlagkraft", EUpgradeCategory::Tools, 5, 320.0, 1.85,
            "Haertere Schlaege und staerkere Strahlen. Jede Stufe bringt 15 % mehr Abbaulleistung - tiefere Hiebe und ein etwas groesserer Zielkreis.", "hammer");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Tempo, "tempo", "Tempo", EUpgradeCategory::Tools, 5, 300.0, 1.85,
            "Schnellere Schwuenge, Bohrer-Runden und Strahlen. Jede Stufe bringt 12 % mehr Abbaurate.", "bolt");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Reichweite, "reichweite", "Reichweite", EUpgradeCategory::Tools, 3, 400.0, 2.0,
            "Laengere Arme und staerkere Fokussierung. Jede Stufe reicht 2,5 m weiter.", "range");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Glueck, "glueck", "Glueck", EUpgradeCategory::Tools, 3, 650.0, 2.2,
            "Du triffst die ergiebigen Stellen. Jede Stufe bringt 10 % mehr Erz pro Abbau.", "sort");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Tiefenbohrer, "tiefenbohrer", "Tiefenbohrer", EUpgradeCategory::Tools, 5, 18000.0, 2.25,
            "Verlaengerte Bohrstangen und starke Fokussierlinsen fuer tiefe Schaechte bis zum Kern. Jede Stufe graebt 20 % tiefer pro Hieb.", "drill");
        D.bHasReq = true;
        D.Req = EUpgrade::Schlagkraft;
        D.ReqLevel = 3;
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Feinabsiebung, "feinabsiebung", "Feinabsiebung", EUpgradeCategory::Tools, 5, 26000.0, 2.3,
            "Siebtrommeln trennen auch feine Erzkoerner aus dem Staub. Jede Stufe bringt 15 % mehr Erz pro Abbau.", "sort");
        D.bHasReq = true;
        D.Req = EUpgrade::Glueck;
        D.ReqLevel = 3;
        V.push_back(D);
    }

    // --- Suit ----------------------------------------------------------------
    {
        FUpgradeDef D = MakeUpgrade(EUpgrade::Scanner, "scanner", "Mineralienscanner", EUpgradeCategory::Suit, 6, 300.0, 1.55,
            "Ein staerkerer Scanner vergroessert den Radarradius. Jede Stufe reicht 10 % weiter ueber den Fels.", "scanner");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Sauerstofftank, "sauerstofftank", "Sauerstofftank", EUpgradeCategory::Suit, 4, 450.0, 2.1,
            "Ein groesserer Tank haelt mehr Luft bereit. So bleibst du laenger draussen, bevor du zum Lander zurueckkehrst.", "tank");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Sauerstofffilter, "sauerstofffilter", "Sauerstofffilter", EUpgradeCategory::Suit, 3, 650.0, 2.2,
            "Die Rueckgewinnung im Helm spart Luft. Jede Stufe senkt den Verbrauch um 20 %.", "filter");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Anzugmotor, "anzugmotor", "Anzugmotor", EUpgradeCategory::Suit, 4, 380.0, 2.0,
            "Beinservos in den Stiefeln. Du gehst und laeufst schneller ueber das Gestein.", "boot");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Jetpack, "jetpack", "Jetpack-Duesen", EUpgradeCategory::Suit, 4, 520.0, 2.0,
            "Staerkere Duesen und ein groesserer Treibstofftank. So kommst du aus tiefen Kratern wieder heraus.", "jetpack");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Magnetstiefel, "magnetstiefel", "Magnetstiefel", EUpgradeCategory::Suit, 3, 480.0, 2.0,
            "Haftsohlen fuer loses Gestein. Du springst hoeher und landest weicher.", "shield");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Sauerstoffkompressor, "sauerstoffkompressor", "Sauerstoffkompressor", EUpgradeCategory::Suit, 4, 12000.0, 2.2,
            "Ein Hochdruckkompressor presst die Atemluft zusammen. Jede Stufe senkt den Verbrauch um weitere 15 %.", "o2");
        D.bHasReq = true;
        D.Req = EUpgrade::Sauerstofffilter;
        D.ReqLevel = 3;
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Schubduesen, "schubduesen", "Schubduesen", EUpgradeCategory::Suit, 4, 16000.0, 2.2,
            "Grosse Hauptduesen fuer den Jetpack. Jede Stufe bringt 25 % mehr Schub, um aus tiefen Schaechten zu steigen.", "jetpack");
        D.bHasReq = true;
        D.Req = EUpgrade::Jetpack;
        D.ReqLevel = 3;
        V.push_back(D);
    }

    // --- Cargo / warehouse ---------------------------------------------------
    {
        FUpgradeDef D = MakeUpgrade(EUpgrade::Schiffslager, "schiffslager", "Lagertanks", EUpgradeCategory::Cargo, 5, 900.0, 1.8,
            "Zusaetzliche Lagertanks fuer das Schiff. Die Geschuetze koennen viel mehr Erz lagern, bevor das Schiffslager voll ist - und grosse Posten bringen beim Verkauf viele Credits.", "tank");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Verdichter, "verdichter", "Verdichter", EUpgradeCategory::Cargo, 4, 600.0, 2.0,
            "Presst das Erz in kompakte Ballen. Die Handelsrakete zahlt fuer jede Ladung einen hoeheren Preis.", "sort");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Sicherungsnetz, "sicherungsnetz", "Sicherungsnetz", EUpgradeCategory::Cargo, 4, 420.0, 2.0,
            "Netze im Frachtraum halten die Ladung fest. Bei Luftmangel verlierst du weniger Fracht.", "shield");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Frachtkran, "frachtkran", "Frachtkran", EUpgradeCategory::Cargo, 5, 22000.0, 2.3,
            "Ein Schwerlastkran stapelt die Erzbloecke dichter im Schiff. Jede Stufe bringt 2.400 kg mehr Schiffslager.", "crate");
        D.bHasReq = true;
        D.Req = EUpgrade::Schiffslager;
        D.ReqLevel = 3;
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Handelslizenz, "handelslizenz", "Handelslizenz", EUpgradeCategory::Cargo, 5, 30000.0, 2.35,
            "Eine feste Lizenz der Erde mit besseren Tageskursen. Jede Stufe bringt 10 % mehr Verkaufserloes auf alle Waren.", "sell");
        D.bHasReq = true;
        D.Req = EUpgrade::Verdichter;
        D.ReqLevel = 4;
        V.push_back(D);
    }

    // --- Ship guns: unlock chain, 0..3 copies each --------------------------
    for (int I = 0; I < GunCount; ++I)
    {
        const FGunDef& Gun = G[I];
        FUpgradeDef D = MakeUpgrade(UpgradeForGun(I), Gun.Key, Gun.Name, EUpgradeCategory::Ship, Gun.Max, Gun.BaseCost, Gun.CostMul, Gun.Desc, Gun.Icon);
        D.bIsGun = true;
        D.Gun = EGun(I);
        if (I > 0)
        {
            D.bHasReq = true;
            D.Req = UpgradeForGun(I - 1);
            D.ReqLevel = 1;
        }
        V.push_back(D);
    }

    // --- Ship upgrades -------------------------------------------------------
    {
        FUpgradeDef D = MakeUpgrade(EUpgrade::Feuerkraft, "feuerkraft", "Feuerkraft", EUpgradeCategory::Ship, 5, 600.0, 1.85,
            "Staerkere Munition fuer alle Geschuetze der Raumstation. Jede Stufe bringt 12 % mehr Schaden.", "hammer");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Kaliber, "kaliber", "Kaliber", EUpgradeCategory::Ship, 5, 700.0, 1.85,
            "Groessere Sprengwirkung fuer alle Geschuetze. Jede Stufe bringt 8 % mehr Radius.", "range");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Feuerrate, "feuerrate", "Feuerrate", EUpgradeCategory::Ship, 5, 650.0, 1.85,
            "Schnellere Nachladung fuer alle Geschuetze. Jede Stufe bringt 8 % mehr Schussrate.", "bolt");
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Reaktorkern, "reaktorkern", "Reaktorkern", EUpgradeCategory::Ship, 5, 32000.0, 2.3,
            "Ein zweiter Reaktorkern versorgt alle Geschuetze mit mehr Energie. Jede Stufe bringt 15 % mehr Schaden und 10 % mehr Schussrate.", "gear");
        D.bHasReq = true;
        D.Req = EUpgrade::Feuerkraft;
        D.ReqLevel = 3;
        V.push_back(D);
        D = MakeUpgrade(EUpgrade::Zielcomputer, "zielcomputer", "Zielcomputer", EUpgradeCategory::Ship, 4, 28000.0, 2.3,
            "Ein Rechner lenkt die Einschlaege der Geschuetze. Jede Stufe bringt 10 % mehr Wirkungsradius.", "target");
        D.bHasReq = true;
        D.Req = EUpgrade::Kaliber;
        D.ReqLevel = 3;
        V.push_back(D);
    }

    return V;
}

std::string TextForLevel(const FUpgradeDef& Def, int Level, bool bNext)
{
    int L = std::max(0, Level);
    if (bNext)
    {
        L = std::min(Def.Max, Level + 1);
    }
    if (Def.bIsTool)
    {
        return bNext || Level > 0 ? "Im Besitz" : "Nicht im Besitz";
    }
    if (Def.bIsGun)
    {
        const FGunDef& Gun = Guns()[int(Def.Gun)];
        if (bNext)
        {
            return GunLine(Gun, std::max(1, L));
        }
        return GunNow(Gun, Level);
    }
    switch (Def.Id)
    {
    case EUpgrade::ToolTanks:
        return FormatNumberDE(ToolTankKg(L)) + " kg Tank";
    case EUpgrade::TankPickaxe:
    case EUpgrade::TankSledge:
    case EUpgrade::TankDrill:
    case EUpgrade::TankLaser:
    case EUpgrade::TankPlasma:
    case EUpgrade::TankSwarm:
        return "+" + FormatNumberDE(Def.TankPct * L) + " % Tank";
    case EUpgrade::Schlagkraft:
        return "+" + FormatNumberDE(15.0 * L) + " % Abbaulleistung";
    case EUpgrade::Tempo:
        return "+" + FormatNumberDE(12.0 * L) + " % Abbaurate";
    case EUpgrade::Reichweite:
        return "+" + ReplaceDotWithComma(FormatPlain(2.5 * L, 1)) + " m Reichweite";
    case EUpgrade::Glueck:
    case EUpgrade::Feinabsiebung:
    {
        const double Pct = Def.Id == EUpgrade::Glueck ? 10.0 : 15.0;
        return "+" + FormatNumberDE(Pct * L) + " % Ausbeute";
    }
    case EUpgrade::Tiefenbohrer:
        return "+" + FormatNumberDE(20.0 * L) + " % Grabtiefe";
    case EUpgrade::Scanner:
        return "Radar +" + FormatNumberDE(10.0 * L) + " % Reichweite";
    case EUpgrade::Sauerstofftank:
        return FormatNumberDE(100.0 + 25.0 * L) + " O2";
    case EUpgrade::Sauerstofffilter:
        return "-" + FormatNumberDE(std::floor((1.0 - std::pow(0.8, double(L))) * 100.0 + 0.5)) + " % Verbrauch";
    case EUpgrade::Anzugmotor:
        return "+" + FormatNumberDE(15.0 * L) + " % Tempo";
    case EUpgrade::Jetpack:
        return FormatNumberDE(100.0 + 25.0 * L) + " Treibstoff | +" + FormatNumberDE(15.0 * L) + " % Schub";
    case EUpgrade::Magnetstiefel:
        return "+" + FormatNumberDE(15.0 * L) + " % Sprungkraft";
    case EUpgrade::Sauerstoffkompressor:
        return "-" + FormatNumberDE(std::floor((1.0 - std::pow(0.85, double(L))) * 100.0 + 0.5)) + " % Verbrauch";
    case EUpgrade::Schubduesen:
        return "+" + FormatNumberDE(25.0 * L) + " % Schub";
    case EUpgrade::Schiffslager:
        return FormatNumberDE(ShipHoldBaseKg + ShipHoldStepKg * L) + " kg";
    case EUpgrade::Verdichter:
        return "+" + FormatNumberDE(8.0 * L) + " % Verkaufserloes";
    case EUpgrade::Sicherungsnetz:
        return "Frachtverlust " + FormatNumberDE(std::floor((0.5 - 0.05 * L) * 100.0 + 0.5)) + " %";
    case EUpgrade::Frachtkran:
        return "+" + FormatNumberDE(CraneStepKg * L) + " kg Schiffslager";
    case EUpgrade::Handelslizenz:
        return "+" + FormatNumberDE(10.0 * L) + " % Verkaufserloes";
    case EUpgrade::Feuerkraft:
        return "+" + FormatNumberDE(12.0 * L) + " % Geschuetzschaden";
    case EUpgrade::Kaliber:
    case EUpgrade::Zielcomputer:
        return "+" + FormatNumberDE((Def.Id == EUpgrade::Kaliber ? 8.0 : 10.0) * L) + " % Wirkungsradius";
    case EUpgrade::Feuerrate:
        return "+" + FormatNumberDE(8.0 * L) + " % Schussrate";
    case EUpgrade::Reaktorkern:
        return "+" + FormatNumberDE(15.0 * L) + " % Schaden | +" + FormatNumberDE(10.0 * L) + " % Schussrate";
    default:
        return "";
    }
}
} // namespace

// ---------------------------------------------------------------------------
// Static data
// ---------------------------------------------------------------------------
const std::array<FItemDef, ItemCount>& Items()
{
    static const std::array<FItemDef, ItemCount> Data = {{
        {ItemRock, "gestein", "Gestein", "Gestein", 2.0, 2.0, 48.0, 0xb3ada3, "rock"},
        {ItemIce, "eis", "Raumeis", "Eis", 5.0, 0.9, 12.0, 0xbfe6ff, "ice"},
        {ItemIron, "eisen", "Meteoreisen", "Eisen", 14.0, 2.2, 30.0, 0xd09a72, "iron"},
        {ItemCobalt, "kobalt", "Kobaltblau", "Kobalt", 38.0, 1.2, 72.0, 0x5fa8ff, "cobalt"},
        {ItemGold, "gold", "Sternengold", "Gold", 55.0, 1.0, 110.0, 0xffc94a, "gold"},
        {ItemAmethyst, "amethyst", "Amethyst", "Amethyst", 85.0, 0.55, 160.0, 0xb65cff, "amethyst"},
        {ItemCrystal, "kryo", "Raumkristall", "Kristall", 130.0, 0.5, 230.0, 0xc39bff, "crystal"},
        {ItemEmerald, "smaragd", "Sternensmaragd", "Smaragd", 170.0, 0.5, 300.0, 0x4fe08a, "emerald"},
        {ItemRuby, "rubin", "Rubin", "Rubin", 240.0, 0.4, 400.0, 0xff4d6a, "ruby"},
        {ItemPlasmit, "plasmit", "Plasmit", "Plasmit", 280.0, 0.6, 480.0, 0xff9448, "plasma"},
    }};
    return Data;
}

const std::array<FToolDef, ToolCount>& Tools()
{
    static const std::array<FToolDef, ToolCount> Data = {{
        {ToolPickaxe, "pickaxe", "Spitzhacke", "melee", 3.0, 0.85, 0.45, 0.34, 0.30, 0.5, 0.0, 0.0,
            "Die Hacke, die du mitgebracht hast. Jeder Hieb loest nur eine kleine Schicht Fels aus dem Zielkreis - nach einem kurzen Cooldown folgt der naechste Hieb.", "pickaxe"},
        {ToolSledge, "sledge", "Vorschlaghammer", "melee", 3.4, 1.05, 0.65, 0.52, 0.42, 0.46, 0.0, 0.0,
            "Schwerer Hammer mit groesserem Kreis. Jeder Schlag bricht eine dickere Schicht heraus - danach braucht der Hammer kurz Ruhe.", "sledge"},
        {ToolDrill, "drill", "Bohrer", "drill", 3.8, 0.9, 0.42, 0.0, 0.0, 0.0, 0.55, 0.0,
            "Motorisierter Bohrhammer. Jede Runde fraest eine flache Mulde in den Zielkreis. Haeltst du die Maustaste gedrueckt, wird der Cooldown zwischen den Runden immer kuerzer - bis zu 40 % schneller.", "drill"},
        {ToolLaser, "laser", "Laser", "beam", 12.0, 0.95, 0.5, 0.0, 0.0, 0.0, 0.65, 0.0,
            "Laserstrahl mit grosser Reichweite. Jede Runde traegt eine duenne Schicht ab und erreicht Adern aus der Entfernung. Dauerfeuer verkuerzt den Cooldown bis auf 60 %.", "laser"},
        {ToolPlasma, "plasma", "Plasmaschneider", "beam", 14.0, 1.15, 0.65, 0.0, 0.0, 0.0, 0.85, 0.0,
            "Breiter Plasmastrom. Schneidet Schicht fuer Schicht in den Asteroiden - mit dem groessten Zielkreis. Haeltst du die Maustaste gedrueckt, verkuerzt sich der Cooldown bis auf 60 %.", "plasma"},
        {ToolSwarm, "swarm", "Raketenschwarm", "swarm", 16.0, 1.25, 0.8, 0.0, 0.0, 0.0, 0.0, 0.9,
            "Zielsuchende Mini-Raketen. Jeder Einschlag sprengt eine flache Mulde in den Zielkreis. Im Dauerfeuer startet der Schwarm schneller.", "missile"},
    }};
    return Data;
}

const std::array<FGunDef, GunCount>& Guns()
{
    static const std::array<FGunDef, GunCount> Data = {{
        {GunKanone, "kanone", "Turret", "Das erste Geschuetz der Raumstation. Es feuert von allein auf den Asteroiden, waehrend du graebst. Jedes weitere Exemplar wird an einer freien Montage angebaut.", "cannon",
            500.0, 2.1, 3, {0.0, 4.2, 3.6, 3.0}, {0.0, 1.7, 1.9, 2.1}, {0.0, 0.4, 0.5, 0.6}, 0xffb14a},
        {GunAutocannon, "autocannon", "Autokanone", "Schnellfeuer-Doppellauf. Kleine Einschlaege, aber ein dichter Hagel, der die Turret-Flanken sauber nachzieht.", "autocannon",
            1600.0, 2.0, 3, {0.0, 2.6, 2.2, 1.8}, {0.0, 1.3, 1.45, 1.6}, {0.0, 0.3, 0.38, 0.46}, 0xffd27a},
        {GunSeismic, "seismic", "Seismisches Geschuetz", "Schwere Ramme, die den Fels in Schwingung versetzt. Grosser Wirkungsradius fuer breite Krater.", "seismic",
            4200.0, 2.0, 3, {0.0, 8.5, 7.5, 6.5}, {0.0, 2.8, 3.2, 3.6}, {0.0, 0.6, 0.72, 0.85}, 0xff8a5a},
        {GunRaketen, "raketen", "Raketenwerfer", "Vierfach-Raketenwerfer mit grossem Sprengradius. Jeder Treffer bricht ein Stueck Asteroid heraus.", "missile",
            9000.0, 2.0, 3, {0.0, 7.5, 6.2, 5.2}, {0.0, 2.6, 2.9, 3.2}, {0.0, 0.62, 0.76, 0.9}, 0xff7a4a},
        {GunRailgun, "railgun", "Railgun", "Ein Wolframstab aus der Raumstation. Schlaegt tiefe Schaechte in den Fels und trifft fast immer.", "railgun",
            22000.0, 2.0, 3, {0.0, 10.0, 8.5, 7.0}, {0.0, 2.2, 2.5, 2.8}, {0.0, 0.85, 1.0, 1.15}, 0x7fe3ff},
        {GunMassdriver, "massdriver", "Massenbeschleuniger", "Ein langes Rohr, das schwere Brocken im Dauerfeuer in die Oberflaeche rammt. Extrem tiefe, schmale Schaechte.", "massdriver",
            48000.0, 2.0, 3, {0.0, 12.0, 10.0, 8.5}, {0.0, 1.6, 1.8, 2.0}, {0.0, 1.1, 1.3, 1.5}, 0xc7d2e0},
        {GunLaserbeam, "laserbeam", "Laserstrahl", "Ein gebuendelter Dauerstrahl, der den Fels verdampft. Schnelle, saubere Schnitte ueber die ganze Oberflaeche.", "laserbeam",
            95000.0, 2.0, 3, {0.0, 3.4, 2.8, 2.3}, {0.0, 1.8, 2.0, 2.2}, {0.0, 0.5, 0.62, 0.74}, 0xff6ac8},
        {GunOrbital, "orbital", "Orbitalschlag", "Goldene Lichtlanzen aus der Umlaufbahn. Ein einzelner Schlag reisst einen gewaltigen Krater in den Asteroiden.", "orbital",
            180000.0, 2.0, 3, {0.0, 16.0, 13.5, 11.0}, {0.0, 3.4, 3.9, 4.4}, {0.0, 1.4, 1.65, 1.9}, 0xffe08a},
        {GunCollapsar, "collapsar", "Kollapsar", "Ein kuenstliches schwarzes Loch. Seine Spiralen saugen Fels und Truemmer in einem riesigen Radius ein.", "blackhole",
            380000.0, 2.0, 3, {0.0, 24.0, 20.0, 16.0}, {0.0, 4.2, 4.8, 5.4}, {0.0, 2.0, 2.4, 2.8}, 0xb39bff},
    }};
    return Data;
}

const std::array<FDifficultyDef, 4>& Difficulties()
{
    static const std::array<FDifficultyDef, 4> Data = {{
        {"leicht", "Leicht", 1.3, 0.75, "Mehr Erz pro Abbau, langsamerer Luftverbrauch."},
        {"normal", "Normal", 1.0, 1.0, "Die Standardwerte des Asteroiden."},
        {"schwer", "Schwer", 0.85, 1.25, "Weniger Ausbeute, schnellerer Luftverbrauch."},
        {"extrem", "Extrem", 0.7, 1.5, "Zaeher Fels, knappe Luft. Nur fuer Profis."},
    }};
    return Data;
}

const std::vector<FUpgradeDef>& Upgrades()
{
    static const std::vector<FUpgradeDef> Data = BuildUpgrades();
    return Data;
}

const FUpgradeDef* FindUpgrade(EUpgrade Id)
{
    const auto& All = Upgrades();
    const int Index = int(Id);
    if (Index < 0 || Index >= int(All.size()))
    {
        return nullptr;
    }
    return &All[Index];
}

int FindUpgradeIndexByKey(std::string_view Key)
{
    const auto& All = Upgrades();
    for (size_t I = 0; I < All.size(); ++I)
    {
        if (Key == All[I].Key)
        {
            return int(I);
        }
    }
    return -1;
}

const FUpgradeDef* FindUpgradeByKey(std::string_view Key)
{
    const int Index = FindUpgradeIndexByKey(Key);
    return Index >= 0 ? &Upgrades()[Index] : nullptr;
}

int FindItemByKey(std::string_view Key)
{
    const auto& All = Items();
    for (int I = 0; I < ItemCount; ++I)
    {
        if (Key == All[I].Key)
        {
            return I;
        }
    }
    return -1;
}

const FDifficultyDef* FindDifficulty(std::string_view Id)
{
    for (const FDifficultyDef& D : Difficulties())
    {
        if (Id == D.Id)
        {
            return &D;
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Rules
// ---------------------------------------------------------------------------
int UpgradeLevel(const FState& State, EUpgrade Id)
{
    const int Index = int(Id);
    return Index >= 0 && Index < NumUpgrades ? State.Upgrades[Index] : 0;
}

bool ToolOwned(const FState& State, int ToolIndex)
{
    if (ToolIndex <= 0)
    {
        return ToolIndex == 0;
    }
    if (ToolIndex >= ToolCount)
    {
        return false;
    }
    return UpgradeLevel(State, UpgradeForTool(ToolIndex)) > 0;
}

bool IsUnlocked(const FUpgradeDef& Def, const FState& State)
{
    if (UpgradeLevel(State, Def.Id) > 0)
    {
        return true;
    }
    if (Def.bHasReq)
    {
        const int Lv = UpgradeLevel(State, Def.Req);
        if (Def.ReqLevel > 1 ? Lv < Def.ReqLevel : Lv <= 0)
        {
            return false;
        }
    }
    if (Def.ReqTool >= 0 && !ToolOwned(State, Def.ReqTool))
    {
        return false;
    }
    return true;
}

bool IsVisible(const FUpgradeDef& Def, const FState& State)
{
    if (UpgradeLevel(State, Def.Id) > 0)
    {
        return true;
    }
    if (!Def.bHasReq && Def.ReqTool < 0)
    {
        return true;
    }
    if (Def.ReqTool >= 0)
    {
        return ToolOwned(State, Def.ReqTool);
    }
    return !Def.bHasReq || UpgradeLevel(State, Def.Req) >= Def.ReqLevel;
}

double UpgradeCost(const FUpgradeDef& Def, int CurrentLevel)
{
    const double Raw = Def.BaseCost * std::pow(Def.CostMul, double(std::max(0, CurrentLevel)));
    return std::floor(Raw / 10.0 + 0.5) * 10.0;
}

double ToolTankKg(int Level)
{
    const int L = std::max(0, Level);
    return L <= 0 ? ToolTankBaseKg : ToolTankFirstKg + ToolTankStepKg * double(L - 1);
}

double CargoMaxFor(const FLevelStats& Stats, int ToolIndex)
{
    if (ToolIndex < 0 || ToolIndex >= ToolCount)
    {
        ToolIndex = 0;
    }
    return CargoBaseKg + Stats.ToolTanks[ToolIndex];
}

double DayPriceMul(int Day, std::string_view Key)
{
    const std::string Text = std::to_string(std::max(1, Day)) + ":" + std::string(Key);
    uint32_t H = 2166136261u;
    for (unsigned char C : Text)
    {
        H ^= uint32_t(C);
        H *= 16777619u;
    }
    return (70 + int(H % 71u)) / 100.0;
}

double DayPrice(int ItemIndex, int Day)
{
    if (ItemIndex < 0 || ItemIndex >= ItemCount)
    {
        return 1.0;
    }
    const FItemDef& I = Items()[ItemIndex];
    return std::max(1.0, double(JSRoundToInt(I.Value * DayPriceMul(Day, I.Key))));
}

double ShipDayPrice(int ItemIndex, int Day, double Mul)
{
    if (ItemIndex < 0 || ItemIndex >= ItemCount)
    {
        return 1.0;
    }
    const FItemDef& I = Items()[ItemIndex];
    const std::string Key = std::string("schiff-") + I.Key;
    return std::max(1.0, double(JSRoundToInt(I.ShipValue * DayPriceMul(Day, Key) * Mul)));
}

double CargoWeight(const FState& State, bool bShipCargo)
{
    double W = 0.0;
    const auto& Arr = bShipCargo ? State.ShipCargo : State.Cargo;
    const auto& Defs = Items();
    for (int I = 0; I < ItemCount; ++I)
    {
        W += double(Arr[I]) * Defs[I].Weight;
    }
    return W;
}

double CargoValueOf(const FState& State, double SellMul, int Day)
{
    double Value = 0.0;
    for (int I = 0; I < ItemCount; ++I)
    {
        if (State.Cargo[I] > 0)
        {
            Value += double(State.Cargo[I]) * double(JSRoundToInt(DayPrice(I, Day) * SellMul));
        }
    }
    return Value;
}

double ShipCargoKg(const FState& State)
{
    return CargoWeight(State, true);
}

double ShipCargoValue(const FState& State, int Day, double Mul)
{
    double V = 0.0;
    for (int I = 0; I < ItemCount; ++I)
    {
        V += double(State.ShipCargo[I]) * ShipDayPrice(I, Day, Mul);
    }
    return V;
}

double UnitsPerM3(int ItemIndex)
{
    if (ItemIndex < 0 || ItemIndex >= ItemCount)
    {
        return 0.0;
    }
    return 1.0 / Items()[ItemIndex].Weight;
}

FLevelStats GetStats(const FState& State)
{
    FLevelStats S;
    auto Lv = [&State](EUpgrade Id) { return UpgradeLevel(State, Id); };

    const FDifficultyDef* Diff = State.Custom ? FindDifficulty(State.Custom->Difficulty) : nullptr;
    S.Difficulty = Diff ? *Diff : Difficulties()[1];

    S.ContractMul = MoneyMultiplier(State.AsteroidLevel);
    S.O2Max = 100.0 + 25.0 * Lv(EUpgrade::Sauerstofftank);
    S.O2DrainMul = std::pow(0.8, Lv(EUpgrade::Sauerstofffilter)) * std::pow(0.85, Lv(EUpgrade::Sauerstoffkompressor)) * S.Difficulty.O2Mul;
    S.SpeedMul = 1.0 + 0.15 * Lv(EUpgrade::Anzugmotor);
    S.PowerMul = 1.0 + 0.15 * Lv(EUpgrade::Schlagkraft);
    S.PowerLv = Lv(EUpgrade::Schlagkraft);
    S.DepthMul = 1.0 + 0.20 * Lv(EUpgrade::Tiefenbohrer);
    S.RateMul = 1.0 + 0.12 * Lv(EUpgrade::Tempo);
    S.RangeBonus = 2.5 * Lv(EUpgrade::Reichweite);
    S.YieldMul = (1.0 + 0.1 * Lv(EUpgrade::Glueck) + 0.15 * Lv(EUpgrade::Feinabsiebung)) * S.Difficulty.YieldMul;
    S.ScannerMul = 1.0 + 0.10 * Lv(EUpgrade::Scanner);
    S.SellMul = (1.0 + 0.08 * Lv(EUpgrade::Verdichter) + 0.10 * Lv(EUpgrade::Handelslizenz)) * S.ContractMul;
    S.CargoLossFrac = std::max(0.15, 0.5 - 0.05 * Lv(EUpgrade::Sicherungsnetz));
    S.JetFuelMax = 100.0 + 25.0 * Lv(EUpgrade::Jetpack);
    S.JetThrustMul = (1.0 + 0.15 * Lv(EUpgrade::Jetpack)) * (1.0 + 0.25 * Lv(EUpgrade::Schubduesen));
    S.JumpMul = 1.0 + 0.15 * Lv(EUpgrade::Magnetstiefel);

    for (int T = 0; T < ToolCount; ++T)
    {
        S.Tools[T] = T == 0 || Lv(UpgradeForTool(T)) > 0;
    }
    const double TankBase = ToolTankKg(Lv(EUpgrade::ToolTanks));
    for (int T = 0; T < ToolCount; ++T)
    {
        const double Pct = UpgradePct(TankUpgradeForTool(T)) * Lv(TankUpgradeForTool(T));
        S.ToolTanks[T] = TankBase * (1.0 + Pct / 100.0);
    }

    S.ShipPowerMul = (1.0 + 0.12 * Lv(EUpgrade::Feuerkraft)) * (1.0 + 0.15 * Lv(EUpgrade::Reaktorkern));
    S.ShipRadiusMul = (1.0 + 0.08 * Lv(EUpgrade::Kaliber)) * (1.0 + 0.10 * Lv(EUpgrade::Zielcomputer));
    S.ShipRateMul = (1.0 + 0.08 * Lv(EUpgrade::Feuerrate)) * (1.0 + 0.10 * Lv(EUpgrade::Reaktorkern));
    S.ShipLevels = 0;
    S.ShipMax = 0;
    const auto& GunDefs = Guns();
    for (int G = 0; G < GunCount; ++G)
    {
        const FGunDef& Def = GunDefs[G];
        const int L = std::max(0, std::min(Def.Max, Lv(UpgradeForGun(G))));
        S.ShipMax += Def.Max;
        S.ShipLevels += L;
        FGunRuntime& Rt = S.Ship[G];
        Rt.Level = L;
        if (L <= 0)
        {
            Rt.Interval = Rt.Radius = Rt.Power = 0.0;
        }
        else
        {
            Rt.Interval = Def.Intervals[L] / S.ShipRateMul;
            Rt.Radius = Def.Radii[L] * S.ShipRadiusMul;
            Rt.Power = Def.Powers[L] * S.ShipPowerMul;
        }
    }

    S.ShipHoldLevel = Lv(EUpgrade::Schiffslager);
    S.ShipHoldKg = ShipHoldBaseKg + ShipHoldStepKg * S.ShipHoldLevel + CraneStepKg * Lv(EUpgrade::Frachtkran);
    S.ShipUpgrades = Lv(EUpgrade::Feuerkraft) + Lv(EUpgrade::Kaliber) + Lv(EUpgrade::Feuerrate);
    return S;
}

FToolStats ToolStatsFor(const FToolDef& Tool, const FLevelStats& Stats)
{
    FToolStats T;
    T.Range = Tool.Range + Stats.RangeBonus;
    T.Radius = Tool.Radius * (1.0 + 0.04 * double(Stats.PowerLv));
    T.Depth = Tool.Depth * Stats.PowerMul * Stats.DepthMul;
    T.Rate = Stats.RateMul;
    return T;
}

int RunTotal(const FState& State)
{
    const int Base = State.Custom && State.Custom->SizeM3 >= 10000 ? State.Custom->SizeM3 : int(AsteroidTotal);
    const int Level = std::max(0, State.AsteroidLevel);
    return int(std::floor(double(Base) * (1.0 + 0.5 * double(Level)) + 0.5));
}

std::optional<int> RunDeadline(const FState& State)
{
    if (!State.Custom)
    {
        return std::max(0, State.AsteroidLevel) > 0 ? ContractDays : ImpactDays;
    }
    if (!State.Custom->bDeadlineOn)
    {
        return std::nullopt;
    }
    return std::max(1, State.Custom->Days > 0 ? State.Custom->Days : ContractDays);
}

bool RunIsImpact(const FState& State)
{
    return !State.Custom && std::max(0, State.AsteroidLevel) == 0;
}

FClock RunClock(const FState& State)
{
    FClock C;
    const double Total = double(std::max(1, RunTotal(State)));
    C.Frac = Clamp(State.Progress / Total, 0.0, 1.0);
    const int Away = std::max(0, State.RestDays);
    const std::optional<int> Deadline = RunDeadline(State);
    if (!Deadline || *Deadline <= 0)
    {
        C.Day = 1 + Away;
        C.ImpactIn.reset();
        return C;
    }
    const int Imp = *Deadline;
    const int DigDay = JSFloorToInt(C.Frac * double(std::max(1, Imp - 1)));
    C.Day = 1 + std::min(Imp - 1, DigDay + Away);
    C.ImpactIn = std::max(0, Imp - C.Day);
    return C;
}

double ProgressPerM3(const FState& State, double DiggableM3)
{
    const double Total = double(RunTotal(State));
    return DiggableM3 > 1.0 ? Total / DiggableM3 : ProgressPerM3Fallback;
}

double UpgradePct(EUpgrade Id)
{
    const FUpgradeDef* Def = FindUpgrade(Id);
    return Def && Def->bIsTank ? Def->TankPct : 0.0;
}

std::string UpgradeNowText(const FUpgradeDef& Def, int Level)
{
    return TextForLevel(Def, Level, false);
}

std::string UpgradeNextText(const FUpgradeDef& Def, int Level)
{
    return TextForLevel(Def, Level, true);
}

std::string FormatPlain(double Value, int MaxDecimals)
{
    if (!std::isfinite(Value))
    {
        return "0";
    }
    std::ostringstream Out;
    Out.setf(std::ios::fixed);
    Out.precision(std::max(0, MaxDecimals));
    Out << Value;
    std::string S = Out.str();
    if (MaxDecimals > 0)
    {
        while (!S.empty() && S.back() == '0')
        {
            S.pop_back();
        }
        if (!S.empty() && S.back() == '.')
        {
            S.pop_back();
        }
    }
    if (S == "-0")
    {
        S = "0";
    }
    return S;
}

std::string FormatNumberDE(double Value, int Decimals)
{
    if (!std::isfinite(Value))
    {
        Value = 0.0;
    }
    const bool bNeg = Value < 0.0;
    const double Abs = std::fabs(Value);
    const double Scale = std::pow(10.0, double(std::max(0, Decimals)));
    const double Rounded = std::floor(Abs * Scale + 0.5) / Scale;

    std::ostringstream Out;
    Out.setf(std::ios::fixed);
    Out.precision(std::max(0, Decimals));
    Out << Rounded;
    std::string S = Out.str();

    std::string IntPart = S;
    std::string FracPart;
    const size_t DotPos = S.find('.');
    if (DotPos != std::string::npos)
    {
        IntPart = S.substr(0, DotPos);
        FracPart = S.substr(DotPos);
    }
    std::string Grouped;
    for (size_t I = 0; I < IntPart.size(); ++I)
    {
        if (I > 0 && (IntPart.size() - I) % 3 == 0)
        {
            Grouped.push_back('.');
        }
        Grouped.push_back(IntPart[I]);
    }
    if (DotPos != std::string::npos)
    {
        Grouped += FracPart;
        std::replace(Grouped.begin() + (Grouped.size() - FracPart.size()), Grouped.end(), '.', ',');
    }
    return (bNeg && Rounded > 0.0 ? "-" : "") + Grouped;
}

FState NewState()
{
    return FState{};
}

FSettings SanitizedSettings(FSettings Loaded)
{
    FSettings S = Loaded;
    S.Quality = std::max(0, std::min(3, S.Quality));
    if (S.RenderScale != 50 && S.RenderScale != 75 && S.RenderScale != 100)
    {
        S.RenderScale = 100;
    }
    const int FpsOptions[] = {0, 30, 60, 120, 144};
    if (std::find(std::begin(FpsOptions), std::end(FpsOptions), S.FpsLimit) == std::end(FpsOptions))
    {
        S.FpsLimit = 0;
    }
    S.Fov = int(Clamp(double(S.Fov), 60.0, 110.0));
    S.Sensitivity = Clamp(S.Sensitivity, 0.4, 2.0);
    S.Volume = int(Clamp(double(S.Volume), 0.0, 100.0));
    return S;
}

FState SanitizedState(FState Loaded)
{
    FState Out = Loaded;
    Out.Credits = std::isfinite(Out.Credits) ? std::max(0.0, Out.Credits) : 0.0;
    Out.AsteroidLevel = std::max(0, std::min(MaxAsteroidLevel, Out.AsteroidLevel));
    if (Out.Custom)
    {
        FCustomRules C = *Out.Custom;
        C.Days = std::max(1, std::min(3650, C.Days > 0 ? C.Days : 90));
        C.SizeM3 = std::max(10000, std::min(100000000, C.SizeM3 > 0 ? C.SizeM3 : 5000000));
        if (!FindDifficulty(C.Difficulty))
        {
            C.Difficulty = "normal";
        }
        Out.Custom = C;
    }
    const auto& UpDefs = Upgrades();
    for (size_t I = 0; I < UpDefs.size(); ++I)
    {
        Out.Upgrades[I] = std::max(0, std::min(UpDefs[I].Max, Out.Upgrades[I]));
    }
    for (int I = 0; I < ItemCount; ++I)
    {
        Out.Cargo[I] = std::max(0, Out.Cargo[I]);
        Out.ShipCargo[I] = std::max(0, Out.ShipCargo[I]);
    }
    if (!std::isfinite(Out.Stats.Playtime)) Out.Stats.Playtime = 0.0;
    if (!std::isfinite(Out.Stats.Sold)) Out.Stats.Sold = 0.0;
    if (!std::isfinite(Out.Stats.Mined)) Out.Stats.Mined = 0.0;
    if (!std::isfinite(Out.Stats.Dug)) Out.Stats.Dug = 0.0;
    if (!std::isfinite(Out.Stats.ShipDug)) Out.Stats.ShipDug = 0.0;
    if (!std::isfinite(Out.Stats.LostCargo)) Out.Stats.LostCargo = 0.0;
    if (!std::isfinite(Out.Stats.Earned)) Out.Stats.Earned = 0.0;
    Out.Stats.Playtime = std::max(0.0, Out.Stats.Playtime);
    Out.Stats.Sold = std::max(0.0, Out.Stats.Sold);
    Out.Stats.Mined = std::max(0.0, Out.Stats.Mined);
    Out.Stats.Dug = std::max(0.0, Out.Stats.Dug);
    Out.Stats.ShipDug = std::max(0.0, Out.Stats.ShipDug);
    Out.Stats.LostCargo = std::max(0.0, Out.Stats.LostCargo);
    Out.Stats.Deaths = std::max(0, Out.Stats.Deaths);
    Out.Stats.Earned = std::max(0.0, Out.Stats.Earned);

    const double Total = double(RunTotal(Out));
    Out.Progress = std::isfinite(Out.Progress) ? Clamp(Out.Progress, 0.0, Total) : 0.0;

    const std::optional<int> Deadline = RunDeadline(Out);
    if (Deadline)
    {
        const int Imp = std::max(1, *Deadline);
        const int DigDay = JSFloorToInt(std::min(1.0, Out.Progress / std::max(1.0, Total)) * double(std::max(1, Imp - 1)));
        const int MaxRestDays = std::max(0, Imp - 2 - DigDay);
        Out.RestDays = std::max(0, std::min(MaxRestDays, Out.RestDays));
    }
    else
    {
        Out.RestDays = std::max(0, std::min(100000, Out.RestDays));
    }

    Out.ToolIndex = std::max(0, std::min(ToolCount - 1, Out.ToolIndex));
    if (!ToolOwned(Out, Out.ToolIndex))
    {
        Out.ToolIndex = 0;
    }
    return Out;
}

void ResetForNextAsteroid(FState& State)
{
    State.AsteroidLevel = std::max(0, State.AsteroidLevel) + 1;
    State.Credits = 0.0;
    State.Upgrades.fill(0);
    State.Cargo.fill(0);
    State.ShipCargo.fill(0);
    State.Progress = 0.0;
    State.RestDays = 0;
    State.ToolIndex = 0;
}

void AdvanceRestDay(FState& State)
{
    const FClock Before = RunClock(State);
    const std::optional<int> Deadline = RunDeadline(State);
    if (!Deadline || Before.Day < *Deadline)
    {
        const int Cap = Deadline ? std::max(0, *Deadline - 1) : 100000;
        State.RestDays = std::min(Cap, std::max(0, State.RestDays) + 1);
    }
}
}
