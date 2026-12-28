#include "MTATerrain.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace mta
{
namespace
{
struct FOreGen
{
    int Item;
    int Count;
    double MinDepth;
    double RMin;
    double RMax;
};

// Counts, depth bands and vein radii from terrain.js (ORE_TYPES).
constexpr FOreGen OreGen[] = {
    {ItemIce, 34, 1.0, 1.9, 3.0},
    {ItemIron, 34, 1.0, 1.8, 2.9},
    {ItemGold, 24, 1.8, 1.5, 2.4},
    {ItemCrystal, 14, 5.0, 1.3, 2.1},
    {ItemPlasmit, 5, 9.0, 1.2, 1.9},
    {ItemCobalt, 28, 1.2, 1.7, 2.8},
    {ItemAmethyst, 18, 2.6, 1.3, 2.1},
    {ItemEmerald, 10, 6.0, 1.3, 2.1},
    {ItemRuby, 7, 7.5, 1.2, 1.9},
};

struct FRng
{
    uint32_t State;
    explicit FRng(uint32_t Seed) : State(Seed ? Seed : 0x9e3779b9u) {}
    double Next()
    {
        State = State * 1664525u + 1013904223u;
        return double(State) / 4294967296.0;
    }
};

constexpr double MaxVeinDepth = 53.0;

int DominantFace(const Vec3& Dir)
{
    const double Ax = std::fabs(Dir.X);
    const double Ay = std::fabs(Dir.Y);
    const double Az = std::fabs(Dir.Z);
    if (Ax >= Ay && Ax >= Az)
    {
        return Dir.X >= 0.0 ? 0 : 1;
    }
    if (Ay >= Az)
    {
        return Dir.Y >= 0.0 ? 2 : 3;
    }
    return Dir.Z >= 0.0 ? 4 : 5;
}
}

Terrain::Terrain()
{
    Dirs.resize(TerrainTotalVerts);
    BaseRadii.resize(TerrainTotalVerts);
    Areas.resize(TerrainTotalVerts);
    Deltas.resize(TerrainTotalVerts);
    Reset(2037u);
}

uint32_t Terrain::SeedForLevel(int AsteroidLevel)
{
    return 2037u + uint32_t(std::max(0, AsteroidLevel)) * 7919u;
}

void Terrain::FaceFrame(int Face, Vec3& OutAxis, Vec3& OutU, Vec3& OutV)
{
    switch (Face)
    {
    case 0: OutAxis = Vec3(1, 0, 0); OutU = Vec3(0, 1, 0); OutV = Vec3(0, 0, 1); break;
    case 1: OutAxis = Vec3(-1, 0, 0); OutU = Vec3(0, 1, 0); OutV = Vec3(0, 0, 1); break;
    case 2: OutAxis = Vec3(0, 1, 0); OutU = Vec3(1, 0, 0); OutV = Vec3(0, 0, 1); break;
    case 3: OutAxis = Vec3(0, -1, 0); OutU = Vec3(1, 0, 0); OutV = Vec3(0, 0, 1); break;
    case 4: OutAxis = Vec3(0, 0, 1); OutU = Vec3(1, 0, 0); OutV = Vec3(0, 1, 0); break;
    default: OutAxis = Vec3(0, 0, -1); OutU = Vec3(1, 0, 0); OutV = Vec3(0, 1, 0); break;
    }
}

Vec3 Terrain::FaceDir(int Face, double U, double V)
{
    Vec3 Axis, UAxis, VAxis;
    FaceFrame(Face, Axis, UAxis, VAxis);
    return Normalize(Axis + UAxis * U + VAxis * V);
}

double Terrain::BaseRadius(const Vec3& InDir) const
{
    const Vec3 D = Normalize(InDir);
    const double ArcToPole = AstRadius * std::acos(Clamp(D.Z, -1.0, 1.0));
    const double Proc = 1.9 * std::sin(6.3 * D.X + 0.8) * std::cos(5.1 * D.Y + 0.4) * std::sin(5.9 * D.Z + 1.3)
        + 1.0 * std::sin(12.7 * D.X + 10.3 * D.Z + 2.1)
        + 0.55 * std::cos(16.3 * D.Z + 8.9 * D.X + 0.6);
    // Flatten the north pole into a landing pad while keeping a rocky ring.
    const double Flatten = SmoothStep(5.0, 10.5, ArcToPole);
    return AstRadius + Proc * Flatten * 0.9;
}

void Terrain::Reset(uint32_t InSeed)
{
    CurrentSeed = InSeed ? InSeed : 2037u;
    Deltas.assign(TerrainTotalVerts, 0.0);

    for (int Face = 0; Face < TerrainFaces; ++Face)
    {
        for (int J = 0; J <= TerrainN; ++J)
        {
            const double V = -1.0 + 2.0 * double(J) / double(TerrainN);
            for (int I = 0; I <= TerrainN; ++I)
            {
                const double U = -1.0 + 2.0 * double(I) / double(TerrainN);
                const int Index = VertIndex(Face, I, J);
                Dirs[Index] = FaceDir(Face, U, V);
                BaseRadii[Index] = BaseRadius(Dirs[Index]);
            }
        }
    }

    // Vertex areas: distribute each triangle's area equally to its three corners.
    Areas.assign(TerrainTotalVerts, 0.0);
    for (int Face = 0; Face < TerrainFaces; ++Face)
    {
        for (int J = 0; J < TerrainN; ++J)
        {
            for (int I = 0; I < TerrainN; ++I)
            {
                const int I00 = VertIndex(Face, I, J);
                const int I10 = VertIndex(Face, I + 1, J);
                const int I01 = VertIndex(Face, I, J + 1);
                const int I11 = VertIndex(Face, I + 1, J + 1);
                const Vec3 P00 = Dirs[I00] * BaseRadii[I00];
                const Vec3 P10 = Dirs[I10] * BaseRadii[I10];
                const Vec3 P01 = Dirs[I01] * BaseRadii[I01];
                const Vec3 P11 = Dirs[I11] * BaseRadii[I11];
                const double A1 = 0.5 * Length(Cross(P10 - P00, P11 - P00));
                const double A2 = 0.5 * Length(Cross(P11 - P00, P01 - P00));
                // Triangles are (00,10,11) and (00,11,01). The diagonal
                // corners 00 and 11 belong to both triangles, 10 and 01 to one.
                Areas[I00] += (A1 + A2) / 3.0;
                Areas[I11] += (A1 + A2) / 3.0;
                Areas[I10] += A1 / 3.0;
                Areas[I01] += A2 / 3.0;
            }
        }
    }

    InitialDiggable = 0.0;
    for (int V = 0; V < TerrainTotalVerts; ++V)
    {
        InitialDiggable += Areas[V] * (BaseRadii[V] * BaseRadii[V] * BaseRadii[V] - AstCoreRadius * AstCoreRadius * AstCoreRadius)
            / (3.0 * BaseRadii[V] * BaseRadii[V]);
    }
    Dug = 0.0;
    // Keep a sensible difference to the browser's ~817,000 m3 diggable shell.
    if (!(InitialDiggable > 1000.0))
    {
        InitialDiggable = 1.0;
    }
    GenerateVeins();
}

void Terrain::GenerateVeins()
{
    VeinList.clear();
    FRng Rng(CurrentSeed ^ 0x5bd1e995u);
    for (const FOreGen& Gen : OreGen)
    {
        for (int N = 0; N < Gen.Count; ++N)
        {
            Vec3 Dir;
            double Radius = 1.0;
            double Depth = Gen.MinDepth;
            bool bPlaced = false;
            for (int Try = 0; Try < 24 && !bPlaced; ++Try)
            {
                const double Z = 2.0 * Rng.Next() - 1.0;
                const double Phi = 2.0 * Pi * Rng.Next();
                const double S = std::sqrt(std::max(0.0, 1.0 - Z * Z));
                Dir = Normalize(Vec3(S * std::cos(Phi), S * std::sin(Phi), Z));
                Radius = Lerp(Gen.RMin, Gen.RMax, Rng.Next());
                const double Surf = BaseRadius(Dir);
                const double MaxAllowed = Surf - AstCoreRadius - Radius - 0.2;
                const double Hi = std::min(MaxVeinDepth, MaxAllowed);
                if (Hi < Gen.MinDepth)
                {
                    continue;
                }
                Depth = Lerp(Gen.MinDepth, Hi, Rng.Next());
                // Keep shallow veins clear of the landing platform footprint.
                const double ArcToPole = AstRadius * std::acos(Clamp(Dir.Z, -1.0, 1.0));
                if (Depth < 7.0 + Radius && ArcToPole < PlatformHalf + Radius + 2.0)
                {
                    continue;
                }
                bPlaced = true;
            }
            if (!bPlaced)
            {
                // Deterministic fallback: push the vein deeper instead of dropping it.
                const double Surf = BaseRadius(Dir);
                Radius = std::min(Radius, 1.6);
                Depth = Clamp(Gen.MinDepth + 4.0, Gen.MinDepth, std::max(Gen.MinDepth, Surf - AstCoreRadius - Radius - 0.5));
            }
            const double Surf = BaseRadius(Dir);
            const double CenterRadial = Surf - Depth;
            FVein V;
            V.Item = Gen.Item;
            V.Dir = Dir;
            V.Center = Dir * CenterRadial;
            V.Depth = Depth;
            V.Radius = Radius;
            V.Total = (4.0 / 3.0) * Pi * Radius * Radius * Radius;
            V.Remaining = V.Total;
            VeinList.push_back(V);
        }
    }
}

// ---------------------------------------------------------------------------
// Surface queries
// ---------------------------------------------------------------------------
double Terrain::SurfaceDelta(const Vec3& InDir) const
{
    const Vec3 D = Normalize(InDir);
    const int Face = DominantFace(D);
    Vec3 Axis, UAxis, VAxis;
    FaceFrame(Face, Axis, UAxis, VAxis);
    const double AbsAxis = std::max(1e-9, std::fabs(Dot(D, Axis)));
    const double U = Clamp(Dot(D, UAxis) / AbsAxis, -1.0, 1.0);
    const double V = Clamp(Dot(D, VAxis) / AbsAxis, -1.0, 1.0);
    const double Gx = (U + 1.0) * 0.5 * double(TerrainN);
    const double Gy = (V + 1.0) * 0.5 * double(TerrainN);
    const int I0 = std::max(0, std::min(TerrainN - 1, int(std::floor(Gx))));
    const int J0 = std::max(0, std::min(TerrainN - 1, int(std::floor(Gy))));
    const double Tx = Clamp(Gx - double(I0), 0.0, 1.0);
    const double Ty = Clamp(Gy - double(J0), 0.0, 1.0);
    const double D00 = Deltas[VertIndex(Face, I0, J0)];
    const double D10 = Deltas[VertIndex(Face, I0 + 1, J0)];
    const double D01 = Deltas[VertIndex(Face, I0, J0 + 1)];
    const double D11 = Deltas[VertIndex(Face, I0 + 1, J0 + 1)];
    const double Bottom = Lerp(D00, D10, Tx);
    const double Top = Lerp(D01, D11, Tx);
    return Lerp(Bottom, Top, Ty);
}

double Terrain::SurfaceRadius(const Vec3& InDir) const
{
    const Vec3 D = Normalize(InDir);
    return std::max(AstCoreRadius, BaseRadius(D) + SurfaceDelta(D));
}

Vec3 Terrain::SurfacePointFromRadius(const Vec3& Dir, double Radius) const
{
    return Dir * Radius;
}

Vec3 Terrain::SurfacePoint(const Vec3& InDir) const
{
    const Vec3 D = Normalize(InDir);
    return D * SurfaceRadius(D);
}

Vec3 Terrain::SurfaceNormal(const Vec3& InDir) const
{
    const Vec3 D = Normalize(InDir);
    const Vec3 Ref = std::fabs(D.Z) < 0.9 ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
    const Vec3 T1 = Normalize(Cross(Ref, D));
    const Vec3 T2 = Cross(D, T1);
    const double Eps = 0.012;
    const Vec3 P0 = SurfacePoint(D);
    const Vec3 P1 = SurfacePoint(Normalize(D + T1 * Eps));
    const Vec3 P2 = SurfacePoint(Normalize(D + T2 * Eps));
    Vec3 N = Normalize(Cross(P1 - P0, P2 - P0));
    if (Dot(N, D) < 0.0)
    {
        N = -N;
    }
    return N;
}

Vec3 Terrain::GroundPointFromRadial(const Vec3& Point) const
{
    const Vec3 Dir = Normalize(Point);
    return Dir * SurfaceRadius(Dir);
}

const Vec3& Terrain::VertexDir(int Face, int I, int J) const
{
    return Dirs[VertIndex(Face, I, J)];
}

double Terrain::VertexBaseRadius(int Face, int I, int J) const
{
    return BaseRadii[VertIndex(Face, I, J)];
}

double Terrain::VertexDelta(int Face, int I, int J) const
{
    return Deltas[VertIndex(Face, I, J)];
}

double Terrain::VertexArea(int Face, int I, int J) const
{
    return Areas[VertIndex(Face, I, J)];
}

Vec3 Terrain::VertexPosition(int Face, int I, int J) const
{
    const int Index = VertIndex(Face, I, J);
    return Dirs[Index] * (BaseRadii[Index] + Deltas[Index]);
}

double Terrain::VertexColumnVolume(int Index, double Radius) const
{
    const double B = BaseRadii[Index];
    const double R = std::max(AstCoreRadius, Radius);
    return Areas[Index] * (B * B * B - R * R * R) / (3.0 * B * B);
}

void Terrain::RecomputeDugVolume()
{
    // VertexColumnVolume returns the removed part of a column (current radius
    // up to the original base radius), so summing it gives the dug volume.
    double Removed = 0.0;
    for (int V = 0; V < TerrainTotalVerts; ++V)
    {
        Removed += VertexColumnVolume(V, BaseRadii[V] + Deltas[V]);
    }
    Dug = Clamp(Removed, 0.0, InitialDiggable);
}

// ---------------------------------------------------------------------------
// Raycast
// ---------------------------------------------------------------------------
bool Terrain::Raycast(const Vec3& Origin, const Vec3& InDir, double MaxDistance, FRayHit& OutHit) const
{
    OutHit = FRayHit{};
    const Vec3 D = Normalize(InDir);
    if (MaxDistance <= 0.0)
    {
        return false;
    }

    // Only the part of the ray inside the bounding sphere can hit the rock.
    const double C = LengthSq(Origin) - TerrainMaxSurfaceRadius * TerrainMaxSurfaceRadius;
    double TStart = 0.0;
    double TEnd = MaxDistance;
    if (C > 0.0)
    {
        const double B = Dot(Origin, D);
        const double Disc = B * B - C;
        if (Disc < 0.0)
        {
            return false;
        }
        const double SqrtDisc = std::sqrt(Disc);
        const double T0 = -B - SqrtDisc;
        const double T1 = -B + SqrtDisc;
        if (T1 < 0.0)
        {
            return false;
        }
        TStart = std::max(0.0, T0);
        TEnd = std::min(MaxDistance, T1);
        if (TEnd <= TStart)
        {
            return false;
        }
    }

    auto Field = [this, &Origin, &D](double T) -> double
    {
        const Vec3 P = Origin + D * T;
        const double Len = Length(P);
        if (Len < 1e-9)
        {
            return -TerrainMaxSurfaceRadius;
        }
        const double Surf = SurfaceRadius(P / Len);
        return Len - Surf;
    };

    const double FStart = Field(TStart);
    if (FStart <= 0.0)
    {
        // The ray starts inside (or exactly on) the rock. Treat the origin as
        // the hit; the player camera is normally always above the surface.
        const Vec3 HitDir = Normalize(Origin + D * TStart);
        OutHit.bHit = true;
        OutHit.Distance = TStart;
        OutHit.Point = Origin + D * TStart;
        OutHit.Dir = HitDir;
        OutHit.Normal = SurfaceNormal(HitDir);
        return true;
    }

    const double Step = 0.25;
    double TPrev = TStart;
    while (TPrev < TEnd - 1e-9)
    {
        const double TCur = std::min(TEnd, TPrev + Step);
        const double FCur = Field(TCur);
        if (FCur <= 0.0)
        {
            double Lo = TPrev;
            double Hi = TCur;
            for (int Iter = 0; Iter < 14; ++Iter)
            {
                const double Mid = 0.5 * (Lo + Hi);
                if (Field(Mid) > 0.0)
                {
                    Lo = Mid;
                }
                else
                {
                    Hi = Mid;
                }
            }
            const double THit = 0.5 * (Lo + Hi);
            const Vec3 P = Origin + D * THit;
            const Vec3 HitDir = Normalize(P);
            OutHit.bHit = true;
            OutHit.Distance = THit;
            OutHit.Point = P;
            OutHit.Dir = HitDir;
            OutHit.Normal = SurfaceNormal(HitDir);
            double BestVeinDist = 1e9;
            for (size_t V = 0; V < VeinList.size(); ++V)
            {
                if (VeinList[V].Remaining <= 1e-6)
                {
                    continue;
                }
                const double Dist = Distance(P, VeinList[V].Center);
                if (Dist <= VeinList[V].Radius && Dist < BestVeinDist)
                {
                    BestVeinDist = Dist;
                    OutHit.VeinIndex = int(V);
                }
            }
            return true;
        }
        TPrev = TCur;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Digging
// ---------------------------------------------------------------------------
FDigResult Terrain::Dig(const Vec3& Point, double Radius, double Depth)
{
    FDigResult Result;
    if (Radius <= 0.0 || Depth <= 0.0)
    {
        return Result;
    }
    const Vec3 HitDir = Normalize(Point);
    const double HitSurfR = SurfaceRadius(HitDir);
    const double ROut = Radius * 1.20;
    const double AngularLimit = ROut / std::max(1.0, HitSurfR);
    const double CosLimit = std::cos(std::min(Pi, AngularLimit));
    const double HalfPi = Pi * 0.5;

    auto ApplyToVertex = [&](int Index, double Drop)
    {
        const double OldDelta = Deltas[Index];
        const double MinDelta = AstCoreRadius - BaseRadii[Index];
        const double Lowered = std::max(MinDelta, OldDelta - Drop);
        const double EffDrop = OldDelta - Lowered;
        if (EffDrop <= 1e-7)
        {
            return;
        }
        const double OldR = BaseRadii[Index] + OldDelta;
        const double NewR = BaseRadii[Index] + Lowered;
        const Vec3 Dir = Dirs[Index];
        const double Slab = OldR - NewR;
        const double Vol = Areas[Index] * (OldR * OldR * OldR - NewR * NewR * NewR) / (3.0 * BaseRadii[Index] * BaseRadii[Index]);
        Deltas[Index] = Lowered;
        ++Result.ChangedVertices;

        // Assign the slab to the veins it intersects; everything else is rock.
        double UsedFrac = 0.0;
        double RockVol = 0.0;
        if (Vol > 0.0)
        {
            for (FVein& Vein : VeinList)
            {
                if (Vein.Remaining <= 1e-6)
                {
                    continue;
                }
                const double CenterR = Dot(Vein.Center, Dir);
                const double CenterLenSq = LengthSq(Vein.Center);
                const double PerpSq = CenterLenSq - CenterR * CenterR;
                const double RSq = Vein.Radius * Vein.Radius;
                if (PerpSq >= RSq)
                {
                    continue;
                }
                const double Half = std::sqrt(std::max(0.0, RSq - PerpSq));
                const double Overlap = std::max(0.0, std::min(OldR, CenterR + Half) - std::max(NewR, CenterR - Half));
                if (Overlap <= 1e-9)
                {
                    continue;
                }
                const double Frac = std::min(1.0, Overlap / Slab);
                const double TakeFrac = std::min(Frac, 1.0 - UsedFrac);
                if (TakeFrac <= 1e-9)
                {
                    continue;
                }
                const double OreVol = Vol * TakeFrac;
                const double Extract = std::min(OreVol, Vein.Remaining);
                Vein.Remaining -= Extract;
                Result.OreM3[Vein.Item] += Extract;
                RockVol += OreVol - Extract;
                UsedFrac += TakeFrac;
                if (UsedFrac >= 1.0 - 1e-9)
                {
                    break;
                }
            }
            RockVol += Vol * std::max(0.0, 1.0 - UsedFrac);
        }
        Result.RockM3 += RockVol;
        Result.DugM3 += Vol;
        Result.bDug = Result.bDug || Vol > 0.0;
    };

    for (int V = 0; V < TerrainTotalVerts; ++V)
    {
        const double CosA = Dot(Dirs[V], HitDir);
        if (CosA < CosLimit)
        {
            continue;
        }
        const double Arc = HitSurfR * std::acos(Clamp(CosA, -1.0, 1.0));
        if (Arc >= ROut)
        {
            continue;
        }
        const double Drop = Depth * std::cos((Arc / ROut) * HalfPi);
        if (Drop > 1e-6)
        {
            ApplyToVertex(V, Drop);
        }
    }

    // The height grid is coarse compared to small tool circles. If no vertex
    // fell inside the circle, cut the nearest one so every hit has an effect.
    if (Result.ChangedVertices == 0)
    {
        int Best = 0;
        double BestDot = -2.0;
        for (int V = 0; V < TerrainTotalVerts; ++V)
        {
            const double CosA = Dot(Dirs[V], HitDir);
            if (CosA > BestDot)
            {
                BestDot = CosA;
                Best = V;
            }
        }
        ApplyToVertex(Best, Depth * 0.85);
    }

    Dug = Clamp(Dug + Result.DugM3, 0.0, InitialDiggable);
    return Result;
}

// ---------------------------------------------------------------------------
// Veins / ship targeting
// ---------------------------------------------------------------------------
FNearestVein Terrain::NearestVein(const Vec3& Position, double MaxDistance) const
{
    FNearestVein Out;
    double BestDist = MaxDistance;
    const Vec3 Up = Normalize(Position);
    for (size_t I = 0; I < VeinList.size(); ++I)
    {
        const FVein& V = VeinList[I];
        if (V.Remaining <= 1e-6)
        {
            continue;
        }
        const double Dist = Distance(Position, V.Center);
        if (Dist < BestDist)
        {
            BestDist = Dist;
            Out.bValid = true;
            Out.VeinIndex = int(I);
            Out.Item = V.Item;
            Out.Distance = Dist;
            Out.Height = Dot(V.Center - Position, Up);
            Out.RemainingFrac = V.Total > 1e-9 ? Clamp(V.Remaining / V.Total, 0.0, 1.0) : 0.0;
            Out.Point = V.Center;
        }
    }
    return Out;
}

bool Terrain::PickGunTarget(const Vec3& Around, uint32_t Attempt, Vec3& OutPoint) const
{
    const Vec3 AroundDir = Normalize(Around, Vec3(0, 0, 1));
    const Vec3 Pole(0, 0, 1);
    const double MinPlayerAngle = 10.0 * Pi / 180.0;
    const double PlatformAngle = (PlatformHalf + 1.2) / AstRadius;
    FRng Rng(CurrentSeed * 747796405u + Attempt * 2891336453u + 12345u);
    for (int Try = 0; Try < 24; ++Try)
    {
        const double Z = 2.0 * Rng.Next() - 1.0;
        const double Phi = 2.0 * Pi * Rng.Next();
        const double S = std::sqrt(std::max(0.0, 1.0 - Z * Z));
        const Vec3 Dir = Normalize(Vec3(S * std::cos(Phi), S * std::sin(Phi), Z));
        const double AngleFromPlayer = AngleBetween(Dir, AroundDir);
        if (AngleFromPlayer < MinPlayerAngle)
        {
            continue;
        }
        const double AngleFromPole = std::acos(Clamp(Dot(Dir, Pole), -1.0, 1.0));
        if (AngleFromPole < PlatformAngle)
        {
            continue;
        }
        const double Surf = SurfaceRadius(Dir);
        if (Surf <= AstCoreRadius + 0.3)
        {
            continue;
        }
        OutPoint = Dir * (Surf + 0.05);
        return true;
    }
    return false;
}

int Terrain::MarkAffectedChunks(const Vec3& Point, double Radius, std::array<uint8_t, TerrainMaxChunks>& OutFlags) const
{
    OutFlags.fill(0);
    const Vec3 HitDir = Normalize(Point);
    const double HitAngle = (Radius * 1.20) / AstRadius + 0.02;
    int Count = 0;
    for (int Face = 0; Face < TerrainFaces; ++Face)
    {
        for (int Cy = 0; Cy < TerrainChunks; ++Cy)
        {
            for (int Cx = 0; Cx < TerrainChunks; ++Cx)
            {
                const int I0 = Cx * TerrainChunkCells;
                const int J0 = Cy * TerrainChunkCells;
                const Vec3 CenterDir = VertexDir(Face, I0 + TerrainChunkCells / 2, J0 + TerrainChunkCells / 2);
                double HalfAngle = 0.0;
                HalfAngle = std::max(HalfAngle, AngleBetween(CenterDir, VertexDir(Face, I0, J0)));
                HalfAngle = std::max(HalfAngle, AngleBetween(CenterDir, VertexDir(Face, I0 + TerrainChunkCells, J0)));
                HalfAngle = std::max(HalfAngle, AngleBetween(CenterDir, VertexDir(Face, I0, J0 + TerrainChunkCells)));
                HalfAngle = std::max(HalfAngle, AngleBetween(CenterDir, VertexDir(Face, I0 + TerrainChunkCells, J0 + TerrainChunkCells)));
                const double Dist = AngleBetween(CenterDir, HitDir);
                if (Dist <= HitAngle + HalfAngle)
                {
                    OutFlags[ChunkIndex(Face, Cx, Cy)] = 1;
                    ++Count;
                }
            }
        }
    }
    return Count;
}

// ---------------------------------------------------------------------------
// Save / restore
// ---------------------------------------------------------------------------
std::string Terrain::Serialize() const
{
    std::vector<uint8_t> Bytes;
    Bytes.reserve(256 * 6);
    for (int V = 0; V < TerrainTotalVerts; ++V)
    {
        const double Delta = Deltas[V];
        if (Delta > -0.005)
        {
            continue;
        }
        int Cm = int(std::floor(Delta * 100.0 + 0.5)); // negative value, nearest centimetre
        Cm = std::max(-32000, std::min(0, Cm));
        Bytes.push_back(uint8_t(uint32_t(V) & 0xFF));
        Bytes.push_back(uint8_t((uint32_t(V) >> 8) & 0xFF));
        Bytes.push_back(uint8_t((uint32_t(V) >> 16) & 0xFF));
        Bytes.push_back(uint8_t((uint32_t(V) >> 24) & 0xFF));
        const uint16_t U = uint16_t(int16_t(Cm));
        Bytes.push_back(uint8_t(U & 0xFF));
        Bytes.push_back(uint8_t((U >> 8) & 0xFF));
    }
    std::vector<uint8_t> VeinBytes;
    VeinBytes.reserve(VeinList.size() * 2);
    for (const FVein& Vein : VeinList)
    {
        const double Frac = Vein.Total > 1e-9 ? Clamp(Vein.Remaining / Vein.Total, 0.0, 1.0) : 0.0;
        const uint16_t Q = uint16_t(std::lround(Frac * 65535.0));
        VeinBytes.push_back(uint8_t(Q & 0xFF));
        VeinBytes.push_back(uint8_t((Q >> 8) & 0xFF));
    }
    static const char Hex[] = "0123456789abcdef";
    std::string SeedText;
    for (int Shift = 28; Shift >= 0; Shift -= 4)
    {
        SeedText.push_back(Hex[(CurrentSeed >> Shift) & 0xFu]);
    }
    return "v2:" + SeedText + ":" + Base64Encode(VeinBytes) + ":" + Base64Encode(Bytes);
}

bool Terrain::Restore(const std::string& Data)
{
    auto Fail = [this]() -> bool
    {
        Reset(CurrentSeed);
        return false;
    };
    if (Data.rfind("v2:", 0) != 0)
    {
        return Fail();
    }
    const size_t P1 = Data.find(':', 3);
    if (P1 == std::string::npos)
    {
        return Fail();
    }
    const size_t P2 = Data.find(':', P1 + 1);
    if (P2 == std::string::npos)
    {
        return Fail();
    }
    const std::string SeedText = Data.substr(3, P1 - 3);
    if (SeedText.size() != 8)
    {
        return Fail();
    }
    uint32_t Seed = 0;
    for (char C : SeedText)
    {
        Seed <<= 4;
        if (C >= '0' && C <= '9')
        {
            Seed |= uint32_t(C - '0');
        }
        else if (C >= 'a' && C <= 'f')
        {
            Seed |= uint32_t(C - 'a' + 10);
        }
        else
        {
            return Fail();
        }
    }
    if (Seed == 0)
    {
        return Fail();
    }

    std::vector<uint8_t> VeinBytes;
    if (!Base64Decode(Data.substr(P1 + 1, P2 - P1 - 1), VeinBytes))
    {
        return Fail();
    }
    size_t ExpectedVeins = 0;
    for (const FOreGen& Gen : OreGen)
    {
        ExpectedVeins += size_t(Gen.Count);
    }
    if (VeinBytes.size() != ExpectedVeins * 2)
    {
        return Fail();
    }

    std::vector<uint8_t> Bytes;
    if (!Base64Decode(Data.substr(P2 + 1), Bytes))
    {
        return Fail();
    }
    if (Bytes.size() % 6 != 0)
    {
        return Fail();
    }
    std::vector<double> Parsed(TerrainTotalVerts, 0.0);
    for (size_t I = 0; I < Bytes.size(); I += 6)
    {
        const uint32_t Index = uint32_t(Bytes[I]) | (uint32_t(Bytes[I + 1]) << 8) | (uint32_t(Bytes[I + 2]) << 16) | (uint32_t(Bytes[I + 3]) << 24);
        if (Index >= uint32_t(TerrainTotalVerts))
        {
            return Fail();
        }
        const uint16_t Raw = uint16_t(Bytes[I + 4]) | (uint16_t(Bytes[I + 5]) << 8);
        double Delta = double(int16_t(Raw)) / 100.0;
        if (Delta > 0.0)
        {
            Delta = 0.0;
        }
        const double MinDelta = AstCoreRadius - BaseRadii[Index];
        Parsed[Index] = std::min(0.0, std::max(MinDelta, Delta));
    }

    Reset(Seed);
    for (size_t I = 0; I < VeinList.size() && I < ExpectedVeins; ++I)
    {
        const uint16_t Q = uint16_t(VeinBytes[I * 2]) | (uint16_t(VeinBytes[I * 2 + 1]) << 8);
        VeinList[I].Remaining = VeinList[I].Total * (double(Q) / 65535.0);
    }
    Deltas.swap(Parsed);
    RecomputeDugVolume();
    return true;
}
}
