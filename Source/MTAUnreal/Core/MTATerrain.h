// Spherical, diggable asteroid simulation (pure C++).
//
// Geometry: a cube-sphere with six faces, each a (TerrainN+1)^2 height grid.
// Every vertex is a radial column from the core (CoreRadius) to its current
// surface radius. Digging lowers the columns inside the target circle with a
// smooth bowl profile and extracts ore from spherical veins that intersect
// the removed slabs. The game is rendered by rebuilding only the affected
// chunks from this same data, so visuals and save files always agree.
#pragma once

#include "MTABase64.h"
#include "MTAData.h"
#include "MTAMath.h"
#include "MTASim.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mta
{
constexpr double AstRadius = 58.0;
constexpr double AstCoreRadius = 4.0;
constexpr int TerrainFaces = 6;
constexpr int TerrainN = 192;
constexpr int TerrainChunks = 4;
constexpr int TerrainChunkCells = TerrainN / TerrainChunks;
constexpr int TerrainVertsPerFace = (TerrainN + 1) * (TerrainN + 1);
constexpr int TerrainTotalVerts = TerrainFaces * TerrainVertsPerFace;
constexpr int TerrainMaxChunks = TerrainFaces * TerrainChunks * TerrainChunks;
constexpr double TerrainMaxSurfaceRadius = AstRadius + 5.0;

// Landing platform at the north pole (+Z). Values are metres relative to the
// asteroid centre (the pole ground sits at Z = 58 m, deck top at Z = 59.5 m).
constexpr double PlatformHalf = 3.6;
constexpr double PlatformDeckTop = 59.5;
constexpr double PlatformDeckBottom = 58.5;
constexpr double PlatformThickness = 1.0;
constexpr double PlatformAirlockOffset = 1.45;
constexpr double PlatformAirLockHeight = 0.95; // above the deck, used for prompts

struct FVein
{
    int Item = ItemRock; // ore item index (ItemIce .. ItemPlasmit)
    Vec3 Dir;
    Vec3 Center;
    double Depth = 0.0;
    double Radius = 1.0;
    double Total = 0.0;
    double Remaining = 0.0;
};

struct FRayHit
{
    bool bHit = false;
    Vec3 Point;
    Vec3 Normal;
    Vec3 Dir;
    double Distance = 0.0;
    int VeinIndex = -1;
};

struct FDigResult
{
    double DugM3 = 0.0;
    std::array<double, ItemCount> OreM3{};
    double RockM3 = 0.0;
    bool bDug = false;
    int ChangedVertices = 0;

    bool Any() const { return bDug && DugM3 > 1e-9; }
    FMiningYield ToYield() const
    {
        FMiningYield Y;
        Y.DugM3 = DugM3;
        Y.OreM3 = OreM3;
        Y.RockM3 = RockM3;
        return Y;
    }
};

struct FNearestVein
{
    bool bValid = false;
    int VeinIndex = -1;
    int Item = ItemRock;
    double Distance = 0.0;
    double Height = 0.0;
    double RemainingFrac = 0.0;
    Vec3 Point;
};

class Terrain
{
public:
    Terrain();

    static uint32_t SeedForLevel(int AsteroidLevel);

    void Reset(uint32_t InSeed);
    uint32_t Seed() const { return CurrentSeed; }

    // --- Cube-sphere mapping -------------------------------------------------
    static void FaceFrame(int Face, Vec3& OutAxis, Vec3& OutU, Vec3& OutV);
    static Vec3 FaceDir(int Face, double U, double V);
    static int VertIndex(int Face, int I, int J) { return Face * TerrainVertsPerFace + J * (TerrainN + 1) + I; }
    static int ChunkIndex(int Face, int Cx, int Cy) { return (Face * TerrainChunks + Cy) * TerrainChunks + Cx; }

    // --- Surface queries (directions must point away from the centre) --------
    double BaseRadius(const Vec3& Dir) const;
    double SurfaceDelta(const Vec3& Dir) const;
    double SurfaceRadius(const Vec3& Dir) const;
    Vec3 SurfacePoint(const Vec3& Dir) const;
    Vec3 SurfaceNormal(const Vec3& Dir) const;
    Vec3 GroundPointFromRadial(const Vec3& Point) const;

    // --- Vertex data for rendering / physics ---------------------------------
    const Vec3& VertexDir(int Face, int I, int J) const;
    double VertexBaseRadius(int Face, int I, int J) const;
    double VertexDelta(int Face, int I, int J) const;
    double VertexArea(int Face, int I, int J) const;
    Vec3 VertexPosition(int Face, int I, int J) const;

    // --- Gameplay ------------------------------------------------------------
    bool Raycast(const Vec3& Origin, const Vec3& Dir, double MaxDistance, FRayHit& OutHit) const;
    FDigResult Dig(const Vec3& Point, double Radius, double Depth);
    const std::vector<FVein>& Veins() const { return VeinList; }
    FNearestVein NearestVein(const Vec3& Position, double MaxDistance = 1e9) const;
    bool PickGunTarget(const Vec3& Around, uint32_t Attempt, Vec3& OutPoint) const;
    int MarkAffectedChunks(const Vec3& Point, double Radius, std::array<uint8_t, TerrainMaxChunks>& OutFlags) const;

    // --- Volumes / progress --------------------------------------------------
    double DiggableVolume() const { return InitialDiggable; }
    double DugVolume() const { return Dug; }
    double RemainingDiggableVolume() const { return std::max(0.0, InitialDiggable - Dug); }
    double RemainingFraction() const { return InitialDiggable > 1.0 ? Clamp(Dug / InitialDiggable, 0.0, 1.0) : 0.0; }

    // --- Save / restore ------------------------------------------------------
    // Self-contained format:
    // "v2:" + 8 hex digits seed + ":" + base64( [uint16 LE remaining fraction per vein] ) + ":" +
    // base64( [uint32 little-endian vertex index, int16 cm] ... ).
    // Restore resets the terrain to the saved seed before applying vein and height data.
    std::string Serialize() const;
    bool Restore(const std::string& Data);

private:
    Vec3 SurfacePointFromRadius(const Vec3& Dir, double Radius) const;
    double VertexColumnVolume(int Index, double Radius) const;
    void RecomputeDugVolume();
    void GenerateVeins();

    uint32_t CurrentSeed = 2037u;
    std::vector<Vec3> Dirs;
    std::vector<double> BaseRadii;
    std::vector<double> Areas;
    std::vector<double> Deltas;
    std::vector<FVein> VeinList;
    double InitialDiggable = 0.0;
    double Dug = 0.0;
};
}
