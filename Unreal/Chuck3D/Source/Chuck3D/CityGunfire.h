#pragma once
#include "CoreMinimal.h"
#include "CollisionQueryParams.h"

class AChuckCharacter;
class ADockNPC;
class UWorld;
struct FMapSurf;

/**
 * The city police's bullets (Claude, 2026-12-13; out of CityCarnage.cpp, shared by D6's officers and the day streets',
 * CityDayLife.cpp): travelling projectiles swept each frame, stopped by whatever they meet; one that meets Chuck costs him a
 * Sanity (a roll goes under it). Their tracers, sparks, the muzzle's flash and the pistol are drawn by the owner's meshes.
 */
struct FCityGunfire
{
    static constexpr float Speed = 2300.f, Life = 1.6f;
    struct FBullet { FVector P, V; float Age = 0.f; };
    TArray<FBullet> Bullets;
    TArray<FVector4> Sparks;   // (where, age)
    int32 HitsOnChuck = 0, Blocked = 0;
    void Fire(const FVector& Muzzle, const FVector& Dir) { FBullet B; B.P = Muzzle; B.V = Dir * Speed; Bullets.Add(B); }
    /** bSpare: they pass through him (tests). Blocked counts those the street stopped (not a dinosaur). */
    void Tick(UWorld* World, AChuckCharacter* Chuck, bool bSpare, const FCollisionQueryParams& Q, float DeltaSeconds);
    bool Idle() const { return !Bullets.Num() && !Sparks.Num(); }
    /** Tracers and sparks (unlit mesh S, relative to O). */
    void Draw(FMapSurf& S, const FVector& O) const;
    /** A streak crossed by another, so it reads from any side. */
    static void Streak(FMapSurf& S, const FVector& O, const FVector& A, const FVector& B, float W, const FColor& C);
    /** His pistol (lit mesh K) and, for bFlash, the flash at its muzzle (S). */
    static void DrawPistol(FMapSurf& K, FMapSurf& S, const FVector& O, const ADockNPC* Officer, bool bFlash);
};
