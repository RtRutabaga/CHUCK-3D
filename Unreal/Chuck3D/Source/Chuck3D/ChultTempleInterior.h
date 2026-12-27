#pragma once
#include "CoreMinimal.h"
class AActor;
class UWorld;
class AChuckCharacter;

// The temple interior (Claude, 2026-10-20; docs/CHULT-TEMPLE-INTERIOR.md),
// after the 2D game's Phase 6 dungeon: through the sanctuary's doorway, a
// hidden stair inside the masonry, a great well sunk under the temple with a
// stair round its walls, then under the forecourt the Great Hall, the spike
// corridor, the pier hall with its Astral rift and the dart gallery.
// Coordinates are local to Chult's FloorOrigin; S and T the canyon frame, Z
// above the temple plaza.

// The spaces a death returns him to the start of (each has a Dev Checkpoint).
// Since October 22 the trap run's sections too (ChultTempleRun.h): the rubble's foot, the pits,
// the axes, the fire, the saws and the gauntlet.
// Since October 22 the Astral wind's too (ChultTempleWind.h): each leg's and each bend's start, and the
// sanctum's gallery.
enum class ETempleInteriorSpawn : uint8 { Well, Hall, Spikes, Piers, Darts, Snakes, Climb, Pits, Axes, Fire, Saws, Gauntlet,
    Wind1, Wind2, Wind3, Wind4, Wind5, Wind6, Wind7, Sanctum, Rubble };   // (Rubble since 2026-10-26: ChultTempleRubble.h)
constexpr int32 TempleInteriorSpawnCount = 21;
FVector ChultTempleInteriorSpawn(ETempleInteriorSpawn Spawn);   // world, capsule centre
float ChultTempleInteriorSpawnYaw(ETempleInteriorSpawn Spawn);
const TCHAR* ChultTempleInteriorSpawnName(ETempleInteriorSpawn Spawn);
// After a death inside: the start of the space he died in. False elsewhere.
bool ChultTempleInteriorRespawn(const FVector& DeathWorld, FVector& OutWorld);
bool IsChultTempleInteriorSpawn(const FVector& World, float& OutYaw);

// Inside the interior (world), Margin widening every space: the light and fog
// change while the camera is in, and the bird swoops keep out.
bool InChultTempleInterior(const FVector& World, float Margin = 0);
// A sound made at Source inside the interior is heard only while Chuck is in it
// too (user 2026-11-12: skeletons heard from the skull path). True for any
// source outside the interior.
bool ChultTempleSoundAudible(const UWorld* World, const FVector& Source);
// Which of the interior's scores plays where he is (user 2026-10-23): 0 the temple interior's, 1 "temple 2"
// from the trap run's pits (Temple Pits) through the Astral wind, 2 the boss battle's in the sanctum.
// Between spaces it keeps Current.
int32 ChultTempleInteriorMusicPart(const FVector& World, int32 Current);
// In the sanctum (world), down to 3 m under its floor: the one space below the world's fall-death line (world Z -100).
bool InChultTempleSanctum(const FVector& World);
// Inside one of the sanctum's piers (or the rubble map's copy of them): out through its nearest face, clear by his
// radius (user 2026-11-12: the beholder's blast could leave him inside a pier, held in by its walls). World in/out.
bool ChultTempleSanctumPushOutOfPier(FVector& World, float Radius);
// Below the walkway into the well's pit or the pier hall's rift: an Astral death.
bool ChultTempleInteriorSwallows(const FVector& FeetWorld);

// For the exterior's builder: the parts of the horizontal plane Z (above the
// plaza) the interior passes through, as frame rectangles (S in X, T in Y);
// the masonry's faces are left open there.
void ChultTempleInteriorCutsAt(float Z, TArray<FBox2D>& Out);
// For the precinct floor: no ground over the well (frame S,T of a cell's centre).
bool ChultTempleInteriorCutsGround(float S, float T);

// The temple skeletons' posts (Claude, 2026-10-21; docs/CHULT-TEMPLE-SKELETONS.md):
// five in the spike corridor (one to each gap between the bands after the first,
// kept to it), twelve in the pier hall (seven before the rift, five beyond it,
// each kept to its side). Leash: the frame rectangle (S in X, T in Y) its body
// keeps inside: never into a spike band, the rift or another space.
struct FTempleSkeletonPost
{
    FVector Feet = FVector::ZeroVector;   // world
    float Yaw = 0;
    bool bDormant = false;                // lying among the bones until he comes near
    FBox2D Leash = FBox2D(ForceInit);
    const TCHAR* Space = TEXT("");
    // Phlegethos (2026-11-16, PhlegethosCreatures.cpp): 1 a lemure, 2 the Pit Fiend, on this rig and its clips (0: a temple
    // skeleton). Not 0: Leash is in the stage's frame (PhlegLocal), and the sounds are its own.
    uint8 Kind = 0;                       // (2026-12-16: 3 a redcap, 4 a desert orc, 5 a desert ruins skeleton; DesertAreas.cpp)
    bool bAxe = false;                    // (2026-12-27) an orc with the iron axe, not the thighbone
    TArray<FVector> Route;                // the Pit Fiend's patrol (world), walked round and round
};
void ChultTempleSkeletonPosts(TArray<FTempleSkeletonPost>& Out);
// The snake chamber's twenty snakes (October 21; docs/CHULT-TEMPLE-SNAKES.md): each lies coiled at its
// post in the lanes round the piers; some wander their lane. All keep to the chamber (Leash, frame S/T).
struct FTempleSnakePost
{
    FVector Feet = FVector::ZeroVector;   // world, the coil's centre on the floor
    float Yaw = 0;
    bool bWander = false;
    FBox2D Leash = FBox2D(ForceInit);
    // A Phlegethos fire snake (2026-11-16, PhlegethosCreatures.cpp): Leash is in the stage's frame (PhlegLocal), the
    // body follows the ground under it, and it burns.
    bool bFire = false;
    // (2026-12-17) a Chult snake in the Collided Desert's jungle wedge (E2): Leash in the desert's frame (DesertLocal), the body
    // following the ground under it, heard anywhere.
    bool bDesert = false;
};
void ChultTempleSnakePosts(TArray<FTempleSnakePost>& Out);
// Frame (S,T) rectangles of the chamber's piers, idol plinths and brazier (the snakes steer round them).
void ChultTempleSnakeObstacles(TArray<FBox2D>& Out);
// World position to the canyon frame (S, T, Z above the plaza), and its floor height (world Z) in the halls.
FVector ChultTempleInteriorFrameOf(const FVector& World);
FVector ChultTempleInteriorWorldOf(const FVector& Frame);
float ChultTempleInteriorFloorZ();

void BuildChultTempleInterior(AActor* Owner);
int32 CheckChultTempleInterior(AActor* Owner, AChuckCharacter* Chuck);
// -ChuckChultTest -ChuckTempleInteriorReview: cooked views, then the real
// character walks down from the sanctuary to the Great Hall and through each trap.
void ReviewChultTempleInterior(AActor* Owner, AChuckCharacter* Chuck, int32 Failures);
