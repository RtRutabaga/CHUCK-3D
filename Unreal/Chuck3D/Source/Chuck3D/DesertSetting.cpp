// The Collided Desert, slice 1 (Claude, 2026-12-16; DesertSetting.h, DesertLayout.h, docs/regions/COLLIDED-DESERT.md): the region's actor,
// its sand and rock, the hub's ruins, the late-afternoon sun, the slipface slide and the way in through the cabin's portal.
#include "DesertSetting.h"
#include "SandSkate.h"
#include "DesertRaven.h"
#include "DesertTrio.h"
#include "DesertSand.h"
#include "DesertLayout.h"
#include "DesertEastData.h"
#include "FeyMesh.h"
#include "ChuckCharacter.h"
#include "FallCutscene.h"
#include "EngineUtils.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Info.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

namespace
{
    // the sand's grid: 1.5 m squares over the whole opening area and the rock round it, built in chunks
    constexpr float SandX0 = -30000.f;
    constexpr float SandY0 = -29000.f;
    constexpr float Cell = 150.f;
    constexpr int32 ChunkCells = 40;
    constexpr int32 ChunksX = 19;   // (slice 3: out to E1's east rim; 12-17: E2's; 12-19: E3's)
    constexpr int32 ChunksY = 10;
    // the late sun: low in the west-south-west, its light travelling east-north-east
    const FRotator SunRot(-20.f, 22.5f, 0.f);   // (12-20: a little higher, so the open sand catches it and glows)
    constexpr float CapsuleHalf = 34.65f;
}

// ---------------------------------------------------------------- the frame, the spots
FVector DesertOrigin() { return AFallCutscene::LandingSpot() + FVector(0, -7200000, 0); }
FVector DesertWorld(const FVector& L) { return DesertOrigin() + L; }
FVector DesertLocal(const FVector& W) { return W - DesertOrigin(); }
FRotator DesertSunRot() { return SunRot; }
bool InDesert(const FVector& W) { const FVector L = DesertLocal(W); return FMath::Abs(L.X) < 400000.f && FMath::Abs(L.Y) < 400000.f && FMath::Abs(L.Z) < 200000.f; }
int32 DesertSpotOf(const FString& Key) { return Desert::Spots().IndexOfByPredicate([&](const Desert::FSpot& S) { return Key == S.Key; }); }
FVector DesertSpotWorld(int32 I)
{
    const auto& A = Desert::Spots(); const Desert::FSpot& S = A.IsValidIndex(I) ? A[I] : A[1];
    return DesertWorld(FVector(S.At.X, S.At.Y, (S.Z > -1e8f ? S.Z : Desert::SandZ(S.At.X, S.At.Y)) + CapsuleHalf + 4.f));
}
float DesertSpotYaw(int32 I) { const auto& A = Desert::Spots(); return A.IsValidIndex(I) ? A[I].Yaw : 0.f; }
static const ADesertTrio* RunningTrio() { for (TObjectIterator<ADesertTrio> It; It; ++It) if (const UWorld* W = It->GetWorld(); W && W->IsGameWorld() && IsValid(*It)) return ADesertTrio::Get(W); return nullptr; }
FVector DesertRespawn(const FVector& World)
{
    const FVector L = DesertLocal(World); int32 Near = 1; double Best = 1e30;
    // (2026-12-25) the last fight goes on over a death: he is put back in the middle of what is left of its floor
    if (L.X > 172000.f) { const ADesertTrio* Trio = RunningTrio(); FVector At; if (Trio && Trio->RespawnAt(At)) return At; }
    // (2026-12-19) on the road east, the last checkpoint behind him (the nearest could lie ahead, past what killed him)
    if (L.X > 19000.f)
    {
        float Most = -1e9f;
        // (12-22) a death in E5's courtyard (a knight) is not put back up on the battlements over it
        const bool bYard = Desert::InCourt(L.X, L.Y) || (L.X > Desert::E6X0 && L.X < Desert::E6X1 && L.Y < -300.f);   // (E6's long way round: not up onto the glacier)
        for (int32 I = 1; I < Desert::Spots().Num(); ++I) { const float X = Desert::Spots()[I].At.X; if (bYard && Desert::Spots()[I].Z > Desert::E5G + 100.f) continue; if (X > 19000.f && X <= L.X + 300.f && X > Most) { Most = X; Near = I; } }
        if (Most > -1e9f) return DesertSpotWorld(Near);
    }
    for (int32 I = 1; I < Desert::Spots().Num(); ++I) { const double D = FVector2D::DistSquared(Desert::Spots()[I].At, FVector2D(L)); if (D < Best) { Best = D; Near = I; } }
    return DesertSpotWorld(Near);
}

// ---------------------------------------------------------------- the rock: where the buttes and mesas stand
namespace Desert
{
    const TArray<FMesa>& Mesas()
    {
        static const TArray<FMesa> All = []()
        {
            TArray<FMesa> M; FRandomStream R(20261216);
            auto SlotNear = [](float X, float Y) { const FVector2D P(X, Y); float Best = -1e9f; for (int32 I = 3; I < Capsules().Num(); ++I) Best = FMath::Max(Best, CapsuleIn(Capsules()[I], P)); return X > 7600.f && Best > -2600.f; };
            // the faces: buttes along the whole edge of the walkable ground, close enough to overlap (no gap to see or squeeze through)
            for (float Y = -27000.f; Y <= 26000.f; Y += 125.f) for (float X = -27000.f; X <= 27000.f; X += 125.f)
            {
                const float W = Walk(X, Y); const bool bSlot = SlotNear(X, Y); const float Re = bSlot ? 820.f : 1900.f;
                if (FMath::Abs(W + Re + 140.f) > 70.f) continue;
                bool bFar = true; for (const FMesa& O : M) if (FVector2D::DistSquared(O.C, FVector2D(X, Y)) < FMath::Square(.84f * FMath::Min(O.R, Re))) { bFar = false; break; }
                if (!bFar) continue;
                const float East = FMath::SmoothStep(4000.f, 12000.f, X);   // the east wall stands taller: it is what hides the collision
                const float H = bSlot ? 2300.f + 900.f * Noise(X / 2100.f, Y / 2100.f) : 1700.f + 1500.f * Noise(X / 5200.f, Y / 5200.f) + 1900.f * East;
                M.Add({FVector2D(X, Y), Re * (float)R.FRandRange(.97f, 1.04f), H, (float)R.FRandRange(0.f, 360.f), 1.f, (float)R.FRandRange(0.f, 100.f)});
            }
            const int32 Faces = M.Num();
            // behind them, bigger mesas fill the ground out to the far desert, taller as they go, so the skyline layers
            for (float Y = -27000.f; Y <= 26000.f; Y += 3000.f) for (float X = -28000.f; X <= 28000.f; X += 3000.f)
            {
                const float Jx = X + R.FRandRange(-900.f, 900.f), Jy = Y + R.FRandRange(-900.f, 900.f), W = Walk(Jx, Jy);
                if (W > -4300.f || W < -11000.f) continue;
                const float Rad = FMath::Min(R.FRandRange(2300.f, 3200.f), -W - 1500.f), East = FMath::SmoothStep(4000.f, 14000.f, Jx);
                M.Add({FVector2D(Jx, Jy), Rad, 2600.f + 2000.f * Noise(Jx / 7000.f, Jy / 7000.f) + 2200.f * East + 900.f * FMath::Clamp((-W - 4300.f) / 5000.f, 0.f, 1.f), (float)R.FRandRange(0.f, 360.f), (float)R.FRandRange(.65f, 1.f), (float)R.FRandRange(0.f, 100.f)});
            }
            // (slice 2) a third of the big ones tiered (a bench, a narrower upper tier)
            for (int32 I = 0; I < M.Num(); ++I) if (M[I].R > 1500.f && Hash(I, 77) < .34f) M[I].Form = 1;
            // (slice 2) hoodoos in clusters near the rim, clear of the ways out and the arrival dune
            const int32 Before = M.Num();
            const FVector2D Hoodoos[] = {FVector2D(5900.f, -4600.f), FVector2D(6500.f, -3900.f), FVector2D(6900.f, -5000.f), FVector2D(-5600.f, 5600.f), FVector2D(-4900.f, 6300.f),
                                         FVector2D(5300.f, -15300.f), FVector2D(5900.f, -14600.f), FVector2D(-19300.f, 3600.f), FVector2D(6600.f, 4200.f)};
            for (const FVector2D& Hp : Hoodoos) if (Walk(Hp.X, Hp.Y) > 300.f) M.Add({Hp, (float)R.FRandRange(150.f, 230.f), (float)R.FRandRange(650.f, 1250.f), (float)R.FRandRange(0.f, 360.f), (float)R.FRandRange(.75f, 1.f), (float)R.FRandRange(0.f, 100.f), 2});
            // (2026-12-17, slice 3) the road east. Whatever stood on E1's ground or across the way into it is gone (kept in the list
            // with Form -1, so every other mesa keeps its index and so its shape); then E1's own rim, the mesas behind it and the 2D
            // map's rock outcrops are added after all the rest (their own seed: nothing before them moves).
            const int32 Hoods = M.Num() - Before; int32 Gone = 0;
            for (FMesa& O : M)
            {
                const float E = EastWalkE2(O.C.X, O.C.Y); if (E <= -O.R * 1.15f - 200.f) continue;
                // (e1b: gone, the tall ones behind the hub's east wall had hidden the high pieces) a big one only shrinks back off the ground
                const float Rn = (-E - 300.f) / 1.2f;
                if (O.R > 2150.f && Rn >= 1000.f) O.R = Rn; else { O.Form = -1; ++Gone; }
            }
            const int32 East0 = M.Num(); FRandomStream Re(20261217);
            auto Clear = [&](const FVector2D& P, float Rad, float K) { for (const FMesa& O : M) if (O.Form >= 0 && FVector2D::DistSquared(O.C, P) < FMath::Square(K * FMath::Min(O.R, Rad))) return false; return true; };
            for (float Y = -8000.f; Y <= 12500.f; Y += 125.f) for (float X = 19000.f; X <= 42500.f; X += 125.f)
            {
                const float Ew = EastWalkE1(X, Y); if (Ew < -4000.f) continue;
                bool bWay = SlotNear(X, Y); for (const FCapsule& C : EastWays()) bWay |= CapsuleIn(C, FVector2D(X, Y)) > -2600.f;
                const float Rf = bWay ? 820.f : 1900.f, Wc = FMath::Max(Walk(X, Y), Ew);
                if (FMath::Abs(Wc + Rf + 140.f) > 70.f || !Clear(FVector2D(X, Y), Rf, .84f)) continue;
                const float H = bWay ? 4600.f + 1200.f * Noise(X / 2100.f, Y / 2100.f) : 3600.f + 1500.f * Noise(X / 5200.f, Y / 5200.f) + 3000.f * FMath::SmoothStep(34000.f, 38000.f, X);   /* (e1d: E1's east rim taller, like the hub's) */   // (as tall as the east wall they replace: e1a's audit saw the high pieces over them)
                M.Add({FVector2D(X, Y), Rf * (float)Re.FRandRange(.97f, 1.04f), H, (float)Re.FRandRange(0.f, 360.f), 1.f, (float)Re.FRandRange(0.f, 100.f)});
            }
            const int32 EastFaces = M.Num() - East0;
            for (float Y = -13000.f; Y <= 17000.f; Y += 3000.f) for (float X = 20000.f; X <= 47000.f; X += 3000.f)
            {
                const float Jx = X + Re.FRandRange(-900.f, 900.f), Jy = Y + Re.FRandRange(-900.f, 900.f), W = FMath::Max(Walk(Jx, Jy), EastWalkE1(Jx, Jy));
                const float Rad = FMath::Min(Re.FRandRange(2300.f, 3200.f), -W - 1500.f), Ht = 4800.f + 2000.f * Noise(Jx / 7000.f, Jy / 7000.f) + 2500.f * FMath::SmoothStep(36000.f, 40000.f, Jx) + 900.f * FMath::Clamp((-W - 4300.f) / 5000.f, 0.f, 1.f);
                const float Yaw = Re.FRandRange(0.f, 360.f), Sq = Re.FRandRange(.65f, 1.f), Sd = Re.FRandRange(0.f, 100.f);
                if (W > -4300.f || W < -9500.f || !Clear(FVector2D(Jx, Jy), Rad, .9f)) continue;
                M.Add({FVector2D(Jx, Jy), Rad, Ht, Yaw, Sq, Sd});
            }
            const int32 EastFill = M.Num() - East0 - EastFaces;
            {
                using namespace DesertEastData;
                for (int32 Ro = 1; Ro < E1H - 1; ++Ro) for (int32 Co = 1; Co < E1W - 1; ++Co)
                {
                    if (E1Mask[Ro][Co] != 'K' || E1Mask[Ro - 1][Co] == 'K' || E1Mask[Ro][Co - 1] == 'K') continue;   // (each block from its north-west tile)
                    int32 Cw = 0, Rh = 0; while (Co + Cw < E1W - 1 && E1Mask[Ro][Co + Cw] == 'K') ++Cw; while (Ro + Rh < E1H - 1 && E1Mask[Ro + Rh][Co] == 'K') ++Rh;
                    const FVector2D C(E1X0 + (Co + (Cw - 1) * .5f) * Tile, E1Y0 - (Ro + (Rh - 1) * .5f) * Tile);
                    M.Add({C, FMath::Max(Cw, Rh) * Tile * .56f, (float)Re.FRandRange(420.f, 720.f), Cw >= Rh ? 0.f : 90.f, float(FMath::Min(Cw, Rh)) / FMath::Max(Cw, Rh) * .9f + .1f, (float)Re.FRandRange(0.f, 100.f)});
                }
            }
            // (e1e) the slot canyon's old end, opened for the bend: a line along its last straight still ran on into E1 there
            M.Add({FVector2D(21900.f, 2100.f), 700.f, 4600.f, 20.f, 1.f, 41.f}); M.Add({FVector2D(22500.f, 2650.f), 740.f, 4900.f, 70.f, 1.f, 57.f}); M.Add({FVector2D(21600.f, 1480.f), 520.f, 4600.f, 35.f, 1.f, 63.f}); M.Add({FVector2D(22100.f, 1150.f), 260.f, 3800.f, 0.f, 1.f, 71.f});   /* (e1f, e1g: and its dead-end pocket) */
            const int32 E1Count = M.Num() - East0;
            // (2026-12-17, E2) E1's rim where E2 and the gate into it now are: gone (every index kept); then E2's own rim, the mesas
            // behind it and its outcrops, after all the rest (their own seed)
            int32 Gone2 = 0;
            for (int32 I = East0; I < M.Num(); ++I) { FMesa& O = M[I]; if (O.Form >= 0 && E2Walk(O.C.X, O.C.Y) > -O.R * 1.15f - 200.f) { O.Form = -1; ++Gone2; } }
            const int32 E2Start = M.Num(); FRandomStream R2(20261218);
            for (float Y = -8000.f; Y <= 12500.f; Y += 125.f) for (float X = 36000.f; X <= 61000.f; X += 125.f)
            {
                if (E2Walk(X, Y) < -4000.f) continue;
                const float Rf = 1900.f, Wc = FMath::Max(Walk(X, Y), EastWalkE2(X, Y));
                if (FMath::Abs(Wc + Rf + 140.f) > 70.f || !Clear(FVector2D(X, Y), Rf, .84f)) continue;
                const float H = 6600.f + 1500.f * Noise(X / 5200.f + 2.f, Y / 5200.f) + 3200.f * FMath::SmoothStep(50000.f, 58000.f, X);   /* (e2b: the far east's high marks showed over its east rim) */
                M.Add({FVector2D(X, Y), Rf * (float)R2.FRandRange(.97f, 1.04f), H, (float)R2.FRandRange(0.f, 360.f), 1.f, (float)R2.FRandRange(0.f, 100.f)});
            }
            const int32 E2Faces = M.Num() - E2Start;
            for (float Y = -13000.f; Y <= 17000.f; Y += 3000.f) for (float X = 38000.f; X <= 66000.f; X += 3000.f)
            {
                const float Jx = X + R2.FRandRange(-900.f, 900.f), Jy = Y + R2.FRandRange(-900.f, 900.f), W = FMath::Max(Walk(Jx, Jy), EastWalkE2(Jx, Jy));
                const float Rad = FMath::Min(R2.FRandRange(2300.f, 3200.f), -W - 1500.f), Ht = 7300.f + 2000.f * Noise(Jx / 7000.f, Jy / 7000.f + 3.f) + 3500.f * FMath::SmoothStep(52000.f, 60000.f, Jx) + 900.f * FMath::Clamp((-W - 4300.f) / 5000.f, 0.f, 1.f);
                const float Yaw = R2.FRandRange(0.f, 360.f), Sq = R2.FRandRange(.65f, 1.f), Sd = R2.FRandRange(0.f, 100.f);
                if (W > -4300.f || W < -9500.f || !Clear(FVector2D(Jx, Jy), Rad, .9f)) continue;
                M.Add({FVector2D(Jx, Jy), Rad, Ht, Yaw, Sq, Sd});
            }
            const int32 E2Fill = M.Num() - E2Start - E2Faces;
            {
                using namespace DesertEastData;
                for (int32 Ro = 1; Ro < E2H - 1; ++Ro) for (int32 Co = 1; Co < E2W - 1; ++Co)
                {
                    if (E2Mask[Ro][Co] != 'K' || E2Mask[Ro - 1][Co] == 'K' || E2Mask[Ro][Co - 1] == 'K') continue;
                    int32 Cw = 0, Rh = 0; while (Co + Cw < E2W - 1 && E2Mask[Ro][Co + Cw] == 'K') ++Cw; while (Ro + Rh < E2H - 1 && E2Mask[Ro + Rh][Co] == 'K') ++Rh;
                    const FVector2D C(E2X0 + (Co + (Cw - 1) * .5f) * Tile, E2Y0 - (Ro + (Rh - 1) * .5f) * Tile);
                    M.Add({C, FMath::Max(Cw, Rh) * Tile * .56f, (float)R2.FRandRange(420.f, 720.f), Cw >= Rh ? 0.f : 90.f, float(FMath::Min(Cw, Rh)) / FMath::Max(Cw, Rh) * .9f + .1f, (float)R2.FRandRange(0.f, 100.f)});
                }
            }
            M.Add({FVector2D(40000.f, -150.f), 820.f, 7600.f, 15.f, 1.f, 33.f});   // (e2c: the rock band beside the gate, where the hub's line along the slot ran on east)
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_MESAS faces=%d fill=%d hoodoos=%d gone=%d east_faces=%d east_fill=%d outcrops=%d e1_gone_for_e2=%d e2_faces=%d e2_fill=%d e2_outcrops=%d"), Faces, Before - Faces, Hoods, Gone, EastFaces, EastFill, E1Count - EastFaces - EastFill, Gone2, E2Faces, E2Fill, M.Num() - E2Start - E2Faces - E2Fill);
            // (2026-12-19, E3) E2's rim where E3 and the gate into it now are: gone (every index kept); then E3's own rim and the mesas
            // behind it, after all the rest (their own seed). Its east rim tall: what lies past it is not built yet.
            int32 Gone3 = 0;
            for (int32 I = E2Start; I < M.Num(); ++I) { FMesa& O = M[I]; if (O.Form >= 0 && E3Walk(O.C.X, O.C.Y) > -O.R * 1.15f - 200.f) { O.Form = -1; ++Gone3; } }
            const int32 E3Start = M.Num(); FRandomStream R3(20261219);
            for (float Y = -10000.f; Y <= 14000.f; Y += 125.f) for (float X = 56000.f; X <= 85000.f; X += 125.f)
            {
                if (E3Walk(X, Y) < -4000.f) continue;
                const float Rf = 1900.f, Wc = FMath::Max(Walk(X, Y), EastWalk(X, Y));
                if (FMath::Abs(Wc + Rf + 140.f) > 70.f || !Clear(FVector2D(X, Y), Rf, .84f)) continue;
                const float H = 7400.f + 1500.f * Noise(X / 5200.f + 5.f, Y / 5200.f) + 3600.f * FMath::SmoothStep(70000.f, 78000.f, X);
                M.Add({FVector2D(X, Y), Rf * (float)R3.FRandRange(.97f, 1.04f), H, (float)R3.FRandRange(0.f, 360.f), 1.f, (float)R3.FRandRange(0.f, 100.f)});
            }
            const int32 E3Faces = M.Num() - E3Start;
            for (float Y = -16000.f; Y <= 20000.f; Y += 3000.f) for (float X = 58000.f; X <= 88000.f; X += 3000.f)
            {
                const float Jx = X + R3.FRandRange(-900.f, 900.f), Jy = Y + R3.FRandRange(-900.f, 900.f), W = FMath::Max(Walk(Jx, Jy), EastWalk(Jx, Jy));
                const float Rad = FMath::Min(R3.FRandRange(2300.f, 3200.f), -W - 1500.f), Ht = 8200.f + 2000.f * Noise(Jx / 7000.f + 1.f, Jy / 7000.f + 3.f) + 3800.f * FMath::SmoothStep(70000.f, 80000.f, Jx) + 900.f * FMath::Clamp((-W - 4300.f) / 5000.f, 0.f, 1.f);
                const float Yaw = R3.FRandRange(0.f, 360.f), Sq = R3.FRandRange(.65f, 1.f), Sd = R3.FRandRange(0.f, 100.f);
                if (W > -4300.f || W < -9500.f || !Clear(FVector2D(Jx, Jy), Rad, .9f)) continue;
                M.Add({FVector2D(Jx, Jy), Rad, Ht, Yaw, Sq, Sd});
            }
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_MESAS_E3 e2_gone_for_e3=%d e3_faces=%d e3_fill=%d"), Gone3, E3Faces, M.Num() - E3Start - E3Faces);
            // Keep indices stable when opening E3's east wall. The gate walls
            // are built separately so the large back mesas cannot seal the exit.
            for (int32 I = E3Start; I < M.Num(); ++I)
                if (Desert::E4Gate(M[I].C.X, M[I].C.Y) > -M[I].R * 1.38f) M[I].Form = -1;
            return M;
        }();
        return All;
    }
    float RockOut(float X, float Y)
    {
        // a coarse grid of which mesas reach each 40 m square (with their talus)
        constexpr float G = 4000.f; constexpr int32 N = 20; constexpr float G0 = -32000.f;   // (slice 3: out to 48 m east)
        static const TArray<TArray<int32>> Grid = []()
        {
            TArray<TArray<int32>> Out; Out.SetNum(N * N); const TArray<FMesa>& M = Mesas();
            for (int32 I = 0; I < M.Num(); ++I) if (M[I].Form >= 0) for (int32 Gy = 0; Gy < N; ++Gy) for (int32 Gx = 0; Gx < N; ++Gx)
            {
                const FVector2D Lo(G0 + Gx * G, G0 + Gy * G), Hi = Lo + FVector2D(G, G); const FVector2D Q(FMath::Clamp(M[I].C.X, Lo.X, Hi.X), FMath::Clamp(M[I].C.Y, Lo.Y, Hi.Y));
                if (FVector2D::Distance(Q, M[I].C) < M[I].R * 1.15f + 1800.f) Out[Gy * N + Gx].Add(I);
            }
            return Out;
        }();
        const int32 Gx = FMath::FloorToInt((X - G0) / G), Gy = FMath::FloorToInt((Y - G0) / G); if (Gx < 0 || Gy < 0 || Gx >= N || Gy >= N) return 1e6f;
        float Best = 1e6f; const TArray<FMesa>& M = Mesas();
        for (int32 I : Grid[Gy * N + Gx])
        {
            const FVector2D D = (FVector2D(X, Y) - M[I].C).GetRotated(-M[I].Yaw); const float E = (D / FVector2D(M[I].R, M[I].R * M[I].Squash)).Size();
            const float Apron = M[I].Form == 2 ? 1.15f : 1.12f;   // (slice 2: the foot's apron)
            Best = FMath::Min(Best, (E / Apron - 1.f) * M[I].R * M[I].Squash * (M[I].Form == 2 ? 6.f : 1.f));   // (a hoodoo's drift is small: a few metres, not the faces' 24 m)
        }
        return Best;
    }
}

bool ADesertSetting::FindSlipface(const FVector2D& Near, float Reach, FVector& OutAt, FVector& OutDown)
{
    float Best = 1e30f; bool bFound = false;
    for (float Y = -Reach; Y <= Reach; Y += 100.f) for (float X = -Reach; X <= Reach; X += 100.f)
    {
        const FVector2D P = Near + FVector2D(X, Y); if (Desert::Walk(P.X, P.Y) < 1500.f) continue;
        const float Gx = (Desert::SandZ(P.X + 50.f, P.Y) - Desert::SandZ(P.X - 50.f, P.Y)) / 100.f, Gy = (Desert::SandZ(P.X, P.Y + 50.f) - Desert::SandZ(P.X, P.Y - 50.f)) / 100.f;
        const float Slope = FMath::Sqrt(Gx * Gx + Gy * Gy); const FVector2D Down = FVector2D(-Gx, -Gy).GetSafeNormal();
        if (Slope < .5f || Slope > .75f || Down.X < .55f) continue;   // a slipface running down toward the hub's east
        const float Score = FVector2D::DistSquared(P, Near) - 2e5f * FMath::Min(Desert::SandZ(P.X, P.Y), 600.f);
        if (Score < Best) { Best = Score; bFound = true; OutAt = FVector(P.X, P.Y, Desert::SandZ(P.X, P.Y)); OutDown = FVector(Down.X, Down.Y, -Slope).GetSafeNormal(); }
    }
    return bFound;
}

// ---------------------------------------------------------------- the actor
ADesertSetting::ADesertSetting()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
ADesertSetting* ADesertSetting::Get(const UWorld* World)
{
    if (World) for (TActorIterator<ADesertSetting> It(const_cast<UWorld*>(World)); It; ++It) return *It;
    return nullptr;
}
ADesertSetting* ADesertSetting::Ready(UWorld* World)
{
    if (!World) return nullptr;
    if (ADesertSetting* Existing = Get(World)) return Existing;
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Stage = World->SpawnActor<ADesertSetting>(DesertOrigin(), FRotator::ZeroRotator, P);
    Stage->Build();
    return Stage;
}
ADesertSetting* ADesertSetting::Enter(UWorld* World)
{
    ADesertSetting* Stage = Ready(World);
    if (!Stage || Stage->bAwake) return Stage;
    const double T0 = FPlatformTime::Seconds(); const int32 Left = Stage->Steps.Num();
    while (Stage->Steps.Num()) Stage->RunStep();
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)); int32 Hidden = 0;
    for (TActorIterator<AActor> It(World); It; ++It)   // whatever stage stood (the cabin, its show, its portal) goes dark, still and silent
    {
        AActor* A = *It;
        if (A == Stage || A->GetOwner() == Stage || A == Chuck || A->GetAttachParentActor() == Chuck || A->IsA<AController>() || A->IsA<APlayerCameraManager>() || A->IsA<AHUD>()) continue;
        const FString Class = A->GetClass()->GetName();
        if (Class.Contains(TEXT("CameraActor")) || Class.Contains(TEXT("AstralSummon")) || Class.Contains(TEXT("ChuckFlames"))) continue;
        TInlineComponentArray<UActorComponent*> Parts(A);
        auto Dark = [](UActorComponent* Part) { if (Part->IsA<ULightComponentBase>() || Part->IsA<UExponentialHeightFogComponent>() || Part->IsA<USkyAtmosphereComponent>() || Part->IsA<UVolumetricCloudComponent>()) Cast<USceneComponent>(Part)->SetVisibility(false); };
        if (A->IsA<AInfo>()) { for (auto* Part : Parts) Dark(Part); continue; }
        if (auto* Volume = Cast<APostProcessVolume>(A)) Volume->bEnabled = false;
        A->SetActorHiddenInGame(true); A->SetActorEnableCollision(false); A->SetActorTickEnabled(false);
        for (auto* Part : Parts)
        {
            if (auto* Audio = Cast<UAudioComponent>(Part)) Audio->Stop();
            else if (auto* Post = Cast<UPostProcessComponent>(Part)) Post->bEnabled = false;
            else Dark(Part);
            if (Part != A->GetRootComponent()) Part->SetComponentTickEnabled(false);
        }
        ++Hidden;
    }
    Stage->Wake();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ENTER hidden=%d triangles=%d mesas=%d boulders=%d missing=%d steps_left=%d seconds=%.2f"), Hidden, Stage->Triangles, Stage->MesaCount, Stage->Boulders, Stage->Missing, Left, FPlatformTime::Seconds() - T0);
    return Stage;
}
ADesertSetting* ADesertSetting::Arrive(UWorld* World, float Drop, FVector* OutLanding, FVector* OutDown)
{
    ADesertSetting* Stage = Enter(World); auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)); if (!Stage || !Chuck) return Stage;
    const Desert::FSpot& S = Desert::Spots()[0]; FVector At, Down;
    if (!FindSlipface(S.At, 2600.f, At, Down)) { At = FVector(S.At.X, S.At.Y, Desert::SandZ(S.At.X, S.At.Y)); Down = FVector(1, 0, 0); }
    // out of the sky a little up the slope from the spot, so he lands on the slipface and comes down it
    const FVector2D Flat = FVector2D(Down).GetSafeNormal(); const FVector2D From = FVector2D(At) - Flat * 160.f;
    Chuck->ResetAtLocation(DesertWorld(FVector(From.X, From.Y, Desert::SandZ(From.X, From.Y) + Drop)));
    if (OutLanding) *OutLanding = At; if (OutDown) *OutDown = Down;
    const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Flat.Y, Flat.X)); Chuck->SetActorRotation(FRotator(0.f, Yaw, 0.f));
    if (AController* C = Chuck->GetController()) C->SetControlRotation(FRotator(-12.f, Yaw, 0.f));
    Chuck->Recenter(); Chuck->GetCharacterMovement()->Velocity = FVector(Flat.X, Flat.Y, 0.f) * 260.f + FVector(0, 0, -120.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_ARRIVE at=%s down=%s"), *At.ToCompactString(), *Down.ToCompactString());
    return Stage;
}

// (2026-12-30, the user: "some of the transitions have small gaps similar to the floor gaps we formerly fixed in feywild canyons")
// Where one ground ends over another a little lower, the eye went in under its edge, the ground having no thickness. Every open edge of
// a ground now hangs a skirt of its own surface down past the next one, lapping the cliff under it; it is only seen, never touched.
static bool HangSkirts(const FString& Name, const FMapSurf& S, FMapSurf& Out)
{
    static const TCHAR* Grounds[] = {TEXT("DesertSand_"), TEXT("DesertE1Torn"), TEXT("DesertE3FeyFloor"), TEXT("DesertE2Torn"), TEXT("DesertE3Torn"), TEXT("E5Sand"), TEXT("E6Sand"), TEXT("E6Snow"), TEXT("E6Ice"), TEXT("E6Frost"), TEXT("E6BackSnow"), TEXT("E6BackIce"), TEXT("E7Snow"), TEXT("E7Sand"), TEXT("E7Fey"), TEXT("E7Road"), TEXT("E7Deck"), TEXT("E7Yard"), TEXT("E7Street"), TEXT("E7Setts"), TEXT("E7Jungle"), TEXT("E7Chult"), TEXT("E8Ground"), TEXT("E8Ice")};
    bool bGround = false; for (const TCHAR* G : Grounds) bGround |= Name.StartsWith(G); if (!bGround) return false;
    // (the outer worlds stand on cliffs with the Astral's film along their tops: there only a thin lip, to close the slit and leave the film)
    const float Deep = Name.StartsWith(TEXT("E7")) || Name.StartsWith(TEXT("E8")) ? 14.f : Name.EndsWith(TEXT("Torn")) || Name == TEXT("E6Snow") || Name.StartsWith(TEXT("DesertE3")) ? 24.f : 55.f;
    // edges by place, not by index: some of these are laid face by face
    TMap<FIntVector, int32> At; TArray<int32> Id; Id.SetNum(S.V.Num()); for (int32 I = 0; I < S.V.Num(); ++I) { const FIntVector K(FMath::RoundToInt(S.V[I].X * 4.), FMath::RoundToInt(S.V[I].Y * 4.), FMath::RoundToInt(S.V[I].Z * 4.)); Id[I] = At.FindOrAdd(K, I); }
    TMap<uint64, int32> Uses; const auto Key = [](int32 A, int32 B) { return (uint64(uint32(FMath::Min(A, B))) << 32) | uint32(FMath::Max(A, B)); };
    for (int32 I = 0; I + 2 < S.T.Num(); I += 3) for (int32 E = 0; E < 3; ++E) ++Uses.FindOrAdd(Key(Id[S.T[I + E]], Id[S.T[I + (E + 1) % 3]]));
    for (int32 I = 0; I + 2 < S.T.Num(); I += 3)
    {
        const FVector &P0 = S.V[S.T[I]], &P1 = S.V[S.T[I + 1]], &P2 = S.V[S.T[I + 2]]; const FVector Mid = (P0 + P1 + P2) / 3.; if (FMath::Abs(FVector::CrossProduct(P1 - P0, P2 - P0).GetSafeNormal().Z) < .5) continue;   // (the lie of the ground only, not a side already there)
        for (int32 E = 0; E < 3; ++E)
        {
            const int32 A = S.T[I + E], B = S.T[I + (E + 1) % 3]; if (Uses[Key(Id[A], Id[B])] != 1 || FVector::DistSquared2D(S.V[A], S.V[B]) < 1.) continue;
            const FVector D = (S.V[B] - S.V[A]).GetSafeNormal2D(); FVector O(D.Y, -D.X, 0.); if (FVector::DotProduct(O, S.V[A] - Mid) < 0.) O = -O; const FVector Down = FVector(0, 0, -Deep) + O * 3.;
            const auto V = [&](int32 K, bool bLow) { return Out.Vert(S.V[K] + (bLow ? Down : FVector::ZeroVector), S.N.IsValidIndex(K) ? S.N[K] : FVector::UpVector, S.UV.IsValidIndex(K) ? S.UV[K] + (bLow ? FVector2D(.03, Deep / 100.f) : FVector2D::ZeroVector) : FVector2D::ZeroVector, S.C.IsValidIndex(K) ? S.C[K] : FColor::White); };
            const int32 A0 = V(A, false), B0 = V(B, false), B1 = V(B, true), A1 = V(A, true); Out.TriFacing(A0, B0, B1, O); Out.TriFacing(A0, B1, A1, O);
        }
    }
    return Out.T.Num() > 0;
}

UProceduralMeshComponent* ADesertSetting::Emit(const TCHAR* Name, FMapSurf& S, const TCHAR* Material, bool bSolid, bool bShadow)
{
    const FString Path = Material[0] == TEXT('/') ? FString(Material) : FString::Printf(TEXT("/Game/Art/Desert/%s.%s"), Material, Material);   // (slice 3: or a whole path)
    auto* M = LoadObject<UMaterialInterface>(nullptr, *Path); if (!M) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), *Path); }
    auto* Mesh = NewObject<UProceduralMeshComponent>(this, FName(Name)); Mesh->SetupAttachment(RootComponent);
    Mesh->bUseComplexAsSimpleCollision = true; Mesh->bUseAsyncCooking = false; Mesh->RegisterComponent();
    Mesh->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, bSolid); Mesh->SetMaterial(0, M);
    {
        static const bool bSeen = FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertGaps"));   // (for the audit alone they can be struck)
        static const bool bBare = FParse::Param(FCommandLine::Get(), TEXT("ChuckNoSkirts"));   // (to compare)
        FMapSurf Sk; if (!bBare && HangSkirts(Name, S, Sk)) { Mesh->CreateMeshSection(1, Sk.V, Sk.T, Sk.N, Sk.UV, Sk.C, Sk.Tan, bSeen && bSolid); Mesh->SetMaterial(1, M); Triangles += Sk.T.Num() / 3; Skirts += Sk.T.Num() / 6; }
    }
    Mesh->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); if (bSolid) Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Mesh->SetCastShadow(bShadow); Mesh->bNeverDistanceCull = true; Triangles += S.T.Num() / 3;
    return Mesh;
}

void ADesertSetting::RunStep() { if (Steps.Num()) { TFunction<void()> Do = MoveTemp(Steps[0]); Steps.RemoveAt(0); Do(); } }

void ADesertSetting::Build()
{
    for (int32 Cy = 0; Cy < ChunksY; ++Cy) for (int32 Cx = 0; Cx < ChunksX; ++Cx) Steps.Add([this, Cx, Cy]() { BuildSandChunk(Cx, Cy); });
    const int32 N = Desert::Mesas().Num(); constexpr int32 Per = 14;
    for (int32 First = 0; First < N; First += Per)
        Steps.Add([this, First, N]()
        {
            FMapSurf S; for (int32 I = First; I < FMath::Min(First + Per, N); ++I) { BuildMesa(I, S); MesaCount += Desert::Mesas()[I].Form >= 0; }
            if (!S.V.Num()) return;
            Emit(*FString::Printf(TEXT("DesertRock%03d"), First / Per), S, TEXT("M_DesertWeatheredRock"), true, true);
        });
    Steps.Add([this]() { BuildFar(); });
    Steps.Add([this]() { BuildRuins(); });
    // (2026-12-16, slice 2: DesertAreas.cpp) the four opening areas
    Steps.Add([this]() { BuildScrub(); });
    Steps.Add([this]() { BuildArch(); });
    Steps.Add([this]() { BuildCamp(); });
    Steps.Add([this]() { BuildOasis(); });
    Steps.Add([this]() { BuildRuinHouse(); });
    Steps.Add([this]() { BuildEast1(); });   // (2026-12-17, slice 3: DesertEast.cpp) E1, the first tear
    Steps.Add([this]() { BuildEast2(); });   // (2026-12-17) E2, the jungle wedge
    Steps.Add([this]() { BuildEast3(); });   // (2026-12-19) E3, the Feywild mass
    Steps.Add([this]() { BuildTails(); });   // (2026-12-24) behind everything the wind meets, the opening's and E1-E3's
    Steps.Add([this]() { BuildEast4(); });
    Steps.Add([this]() { BuildEast5(); });   // (2026-12-22) E5, the courtyard
    Steps.Add([this]() { BuildEast6(); });   // (2026-12-23) E6, the frozen world
    Steps.Add([this]() { BuildEast7(); });   // (2026-12-24) E7, nine worlds
    Steps.Add([this]() { BuildEast8(); });   // (2026-12-25) E8, the archipelago
    Steps.Add([this]() { SolidCaps(); });   // (2026-12-27: DesertProps.cpp)
    Steps.Add([this]() { ADesertTrio::Spawn(this); });   // (2026-12-25: DesertTrio.cpp) the floor before the rift, the last fight
    Steps.Add([this]() { BuildVeils(); });   // (2026-12-23) the oil slick round all the other worlds' pieces
    Steps.Add([this]() { BuildLight(); });
}

// ---------------------------------------------------------------- the sand
// (2026-12-24, DESERT-SAND-IDEAS 13) what the sand is at a point, for its material; white is plain sand. R falls at a brink, B in a hollow
// or a flat the wind has scoured (its lag gravel); G is the tails' (BuildTails). Heights 3 m to the west, east, south and north.
static FColor SandTone(float Z, float Zw, float Ze, float Zs, float Zn, float Up)
{
    const float K = Z - .5f * (Zw + Ze), Ky = .5f * (Zs + Zn) - Z;
    const float Crest = K > 260.f ? 0.f : FMath::SmoothStep(18.f, 75.f, K);   // (more is a torn edge, not a brink)
    const float Hollow = FMath::SmoothStep(2.f, 14.f, FMath::Max(-K, 0.f) + .5f * FMath::Max(Ky, 0.f)) * FMath::SmoothStep(.93f, .98f, Up) * (K < -260.f ? 0.f : 1.f);
    return FColor(uint8(255.f * (1.f - Crest)), 255, uint8(255.f * (1.f - Hollow)), 255);
}

// (2026-12-24, idea 14) the wind's mark: behind every boulder and bush a tapering tongue of pale sand, laid where the grains drop out of
// the wind. Real relief, a few to 45 cm high, so the low sun draws it; its rim sunk just under the sand (which is met as the mesh has it,
// 1.5 m triangles, not as the function has it).
void ADesertSetting::BuildTails()
{
    TMap<FIntPoint, float> Known;
    auto Node = [&](int32 I, int32 J) { const FIntPoint K(I, J); if (const float* Z = Known.Find(K)) return *Z; return Known.Add(K, Desert::SandZ(SandX0 + I * Cell, SandY0 + J * Cell)); };
    auto Mesh = [&](float X, float Y)
    {
        const float Fx = (X - SandX0) / Cell, Fy = (Y - SandY0) / Cell; const int32 I = FMath::FloorToInt(Fx), J = FMath::FloorToInt(Fy); const float U = Fx - I, V = Fy - J;
        const float A = Node(I, J), C = Node(I + 1, J + 1);
        return U >= V ? A + (Node(I + 1, J) - A) * U + (C - Node(I + 1, J)) * V : A + (C - Node(I, J + 1)) * U + (Node(I, J + 1) - A) * V;
    };
    const FVector2D W = Desert::Wind(), Q(-W.Y, W.X); FRandomStream R(24122026);
    constexpr int32 Nl = 12, Nw = 8; FMapSurf S;
    for (const FVector& T : TailsAt)
    {
        const float Size = T.Z, Len = Size * R.FRandRange(5.f, 8.5f), Half = Size * R.FRandRange(.85f, 1.05f), High = FMath::Min(45.f, Size * R.FRandRange(.34f, .44f)), Bend = R.FRandRange(-.35f, .35f) * Half;
        const FVector2D C(T.X, T.Y), End = C + W * Len;
        bool bBad = false;
        for (float K = 0.f; K <= 1.01f && !bBad; K += .25f)
        {
            const FVector2D P = C + W * Len * K; const float E = 150.f, Z = Mesh(P.X, P.Y);
            const float Gw = (Mesh(P.X + W.X * E, P.Y + W.Y * E) - Z) / E, Gq = (Mesh(P.X + Q.X * E, P.Y + Q.Y * E) - Z) / E;
            bBad = FMath::Abs(Gw) > .3f || FMath::Abs(Gq) > .3f || Desert::PoolBank(P.X, P.Y) > .02f || FMath::Max(Desert::Walk(P.X, P.Y), Desert::EastWalk(P.X, P.Y)) < -900.f
                || (P.X > -2600.f && P.X < 2600.f && P.Y > 8300.f && P.Y < 12900.f)   // (the camp bank's finer triangles)
                || (P.X > 22000.f && (Desert::Tear(P.X, P.Y) > .02f || Desert::SlabTop(P.X, P.Y) > -1e5f || Desert::Jungle(P.X, P.Y) > .05f || Desert::Fey(P.X, P.Y) > .05f));
        }
        if (bBad) continue;
        auto Rise = [&](float L, float V)   // over the sand (cm): L -.12 .. 1 along it, V -1 .. 1 across
        {
            const float Lk = FMath::Max(L, 0.f), Along = FMath::SmoothStep(-.12f, .06f, L) * FMath::Pow(1.f - Lk, 1.35f), Vk = FMath::Abs(V);
            return High * Along * FMath::Pow(FMath::Max(1.f - Vk, 0.f), 1.15f) * (1.f + .25f * Vk) - 2.5f * FMath::SmoothStep(.8f, 1.f, FMath::Max(Vk, FMath::Max(L, L < 0.f ? 1.f + L * .0f - (L + .12f) / .12f : 0.f)));
        };
        auto At = [&](float L, float V)
        {
            const float Wide = Half * (1.f - .8f * FMath::Max(L, 0.f)); const FVector2D P = C + W * (L * Len) + Q * (V * Wide + Bend * FMath::Square(FMath::Max(L, 0.f)) * 2.f + Half * .12f * FMath::Sin(L * 9.f + T.X));
            return FVector(P.X, P.Y, Mesh(P.X, P.Y) + Rise(L, V));
        };
        const int32 First = S.V.Num();
        for (int32 I = 0; I <= Nl; ++I) for (int32 J = 0; J <= Nw; ++J)
        {
            const float L = FMath::Lerp(-.12f, 1.f, float(I) / Nl), V = -1.f + 2.f * J / Nw, El = .02f, Ev = .06f;
            const FVector P = At(L, V); FVector N = FVector::CrossProduct(At(L + El, V) - At(L - El, V), At(L, FMath::Min(V + Ev, 1.f)) - At(L, FMath::Max(V - Ev, -1.f))).GetSafeNormal(); if (N.Z < 0.f) N = -N;
            // the rim takes the sand's own normal, and none of the tail's pallor: no line where they meet
            const float E = Cell; const FVector Ng = FVector(Mesh(P.X - E, P.Y) - Mesh(P.X + E, P.Y), Mesh(P.X, P.Y - E) - Mesh(P.X, P.Y + E), 2.f * E).GetSafeNormal();
            const float In = FMath::SmoothStep(0.f, .45f, 1.f - FMath::Abs(V)) * FMath::SmoothStep(0.f, .25f, 1.f - L) * FMath::SmoothStep(-.12f, 0.f, L);
            S.Vert(P, FMath::Lerp(Ng, N, In).GetSafeNormal(), FVector2D(P.X, P.Y) / 100.f, FColor(255, uint8(255.f * (1.f - In)), 255, 255));
        }
        for (int32 I = 0; I < Nl; ++I) for (int32 J = 0; J < Nw; ++J)
        {
            const int32 A = First + I * (Nw + 1) + J, B = A + 1, D = A + Nw + 1, Cc = D + 1;
            S.TriFacing(A, B, Cc, FVector::UpVector); S.TriFacing(A, Cc, D, FVector::UpVector);
        }
        ++Tails; TailsBuilt.Add(T);
    }
    if (S.T.Num()) Emit(TEXT("DesertTails"), S, TEXT("M_DesertWindSand"), true, false)->ComponentTags.Add(TEXT("Sand"));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_TAILS asked=%d built=%d triangles=%d"), TailsAt.Num(), Tails, S.T.Num() / 3);
    TailsAt.Empty();
}

void ADesertSetting::BuildSandChunk(int32 Cx, int32 Cy)
{
    const int32 I0 = Cx * ChunkCells, J0 = Cy * ChunkCells; const float X0 = SandX0 + I0 * Cell, Y0 = SandY0 + J0 * Cell, Span = ChunkCells * Cell;
    // nothing to build where the whole square lies deep under the rock
    float Most = -1e9f; for (int32 A = 0; A <= 4; ++A) for (int32 B = 0; B <= 4; ++B) { const float Px = X0 + Span * A / 4.f, Py = Y0 + Span * B / 4.f; Most = FMath::Max(Most, FMath::Max(Desert::Walk(Px, Py), Desert::EastWalk(Px, Py))); }
    if (Most < -7500.f) return;
    constexpr int32 Np = ChunkCells + 1; TArray<float> Z; Z.SetNum((Np + 6) * (Np + 6));
    auto At = [&](int32 I, int32 J) -> float& { return Z[(J + 3) * (Np + 6) + (I + 3)]; };
    for (int32 J = -3; J <= Np + 2; ++J) for (int32 I = -3; I <= Np + 2; ++I) At(I, J) = Desert::SandZ(X0 + I * Cell, Y0 + J * Cell);
    FMapSurf S; S.V.Reserve(Np * Np);
    for (int32 J = 0; J < Np; ++J) for (int32 I = 0; I < Np; ++I)
    {
        const FVector P(X0 + I * Cell, Y0 + J * Cell, At(I, J));
        const FVector N = FVector(At(I - 1, J) - At(I + 1, J), At(I, J - 1) - At(I, J + 1), 2.f * Cell).GetSafeNormal();
        S.Vert(P, N, FVector2D(P.X, P.Y) / 100.f, SandTone(At(I, J), At(I - 2, J), At(I + 2, J), At(I, J - 2), At(I, J + 2), N.Z));
    }
    // (slice 3) no sand over the Astral tear: a cell with any corner past its edge is left out (the torn crust's ledge covers the gap)
    TArray<uint8> Torn; Torn.SetNumZeroed(Np * Np);
    if ((X0 + Span > 26000.f && X0 < 36000.f) || (X0 + Span > 61000.f && X0 < 81000.f)) for (int32 J = 0; J < Np; ++J)   /* (12-19: and E3's rift and scars) */ for (int32 I = 0; I < Np; ++I) Torn[J * Np + I] = Desert::Tear(X0 + I * Cell, Y0 + J * Cell) > .6f;
    // The 1.5 m grid made the shadow on the camp bank break into large triangles.
    // Subdivide only here, sharing edge midpoints across cells. Keep the outer
    // edge coarse so it joins the original grid without cracks.
    // (2026-12-24) And wherever he can go near a dune's brink or foot: there the coarse grid cut the dunes' long shadows into corners.
    // (Told from the grid's own heights, so the squares either side of a chunk's edge agree.)
    const auto Bends = [&](int32 I, int32 J)
    {
        const float K = FMath::Abs(At(I, J) - .5f * (At(I - 2, J) + At(I + 2, J))); return K > 22.f && K < 260.f;
    };
    const auto OnBank = [&](float X, float Y)
    {
        return X >= -2400.f && X <= 2400.f && Y >= 8500.f && Y <= 12700.f;
    };
    const auto Fine = [&](int32 I, int32 J)   // a cell cut in sixteen: 37 cm triangles
    {
        const float X = X0 + (I + .5f) * Cell, Y = Y0 + (J + .5f) * Cell;
        return Desert::InBowl(X, Y) || X < 9500.f && !OnBank(X, Y) && (Bends(I, J) || Bends(I + 1, J) || Bends(I, J + 1) || Bends(I + 1, J + 1)) && Desert::Walk(X, Y) > -300.f;
    };
    TMap<FIntPoint, int32> FineVertices;
    // one of its points: its height the sand's own, except along an edge its coarse neighbour shares, which stays straight (no crack)
    auto FineVert = [&](int32 I, int32 J, int32 U, int32 V, bool bStraight)
    {
        const FIntPoint Key(I * 4 + U, J * 4 + V); if (const int32* Had = FineVertices.Find(Key)) return *Had;
        const int32 A = J * Np + I, B = A + 1, C = A + Np + 1, D = A + Np; const float Fu = U * .25f, Fv = V * .25f, W[4] = {(1.f - Fu) * (1.f - Fv), Fu * (1.f - Fv), Fu * Fv, (1.f - Fu) * Fv};
        if ((U == 0 || U == 4) && (V == 0 || V == 4)) return U == 0 ? (V == 0 ? A : D) : (V == 0 ? B : C);
        const int32 K[4] = {A, B, C, D}; FVector P(0.f), N(0.f); float Cr = 0.f, Cb = 0.f;
        for (int32 Q = 0; Q < 4; ++Q) { P += S.V[K[Q]] * W[Q]; N += S.N[K[Q]] * W[Q]; Cr += S.C[K[Q]].R * W[Q]; Cb += S.C[K[Q]].B * W[Q]; }
        if (!bStraight) P.Z = Desert::SandZ(P.X, P.Y);
        // (2026-12-31) E3's half pipe: its own normals, so its banks' shading and their brinks' shadows are not cut to the coarse grid
        if (Desert::InBowl(P.X, P.Y)) { constexpr float E = 45.f; N = FVector(Desert::SandZ(P.X - E, P.Y) - Desert::SandZ(P.X + E, P.Y), Desert::SandZ(P.X, P.Y - E) - Desert::SandZ(P.X, P.Y + E), 2.f * E); }
        const int32 Id = S.Vert(P, N.GetSafeNormal(), FVector2D(P.X, P.Y) / 100.f, FColor(uint8(Cr), 255, uint8(Cb), 255)); FineVertices.Add(Key, Id); return Id;
    };
    TMap<FIntPoint, int32> BankVertices;
    auto BankVert = [&](int32 I, int32 J)
    {
        const FIntPoint Key(I, J);
        if (const int32* Existing = BankVertices.Find(Key)) return *Existing;
        const float H = Cell * .5f, X = X0 + I * H, Y = Y0 + J * H;
        // Match the derivative width used by the parent vertices to avoid a
        // checkerboard of alternating hard and soft normals at grazing angles.
        const FVector N(Desert::SandZ(X-Cell,Y) - Desert::SandZ(X+Cell,Y),
                        Desert::SandZ(X,Y-Cell) - Desert::SandZ(X,Y+Cell), 2.f * Cell);
        const FVector Nn = N.GetSafeNormal(); const float Zc = Desert::SandZ(X,Y);
        const int32 Id = S.Vert(FVector(X,Y,Zc), Nn, FVector2D(X,Y) / 100.f, SandTone(Zc, Desert::SandZ(X-2*Cell,Y), Desert::SandZ(X+2*Cell,Y), Desert::SandZ(X,Y-2*Cell), Desert::SandZ(X,Y+2*Cell), Nn.Z));
        BankVertices.Add(Key, Id);
        return Id;
    };
    for (int32 J = 0; J < ChunkCells; ++J) for (int32 I = 0; I < ChunkCells; ++I)
    {
        const int32 A = J * Np + I, B = A + 1, C = A + Np + 1, D = A + Np;
        if (Torn[A] | Torn[B] | Torn[C] | Torn[D]) continue;
        const float X = X0 + (I + .5f) * Cell, Y = Y0 + (J + .5f) * Cell;
        if (Fine(I, J))
        {
            const bool bBrink = 2.f * (At(I, J) + At(I + 1, J)) > At(I - 2, J) + At(I + 2, J) + At(I - 1, J) + At(I + 3, J);
            const bool Lo[2] = {!Fine(I - 1, J), !Fine(I, J - 1)}, Hi[2] = {!Fine(I + 1, J), !Fine(I, J + 1)}; int32 Q[5][5];
            for (int32 V = 0; V <= 4; ++V) for (int32 U = 0; U <= 4; ++U) Q[V][U] = FineVert(I, J, U, V, (U == 0 && Lo[0]) || (U == 4 && Hi[0]) || (V == 0 && Lo[1]) || (V == 4 && Hi[1]));
            for (int32 V = 0; V < 4; ++V) for (int32 U = 0; U < 4; ++U)
            {
                // cut along the brink (or the foot), not across it: its shadow's edge then runs clean
                const int32 A1 = Q[V][U], B1 = Q[V][U + 1], C1 = Q[V + 1][U + 1], D1 = Q[V + 1][U]; const float K = float(S.V[A1].Z + S.V[C1].Z - S.V[B1].Z - S.V[D1].Z);
                if ((K > 0.f) == bBrink) { S.TriFacing(A1, B1, C1, FVector::UpVector); S.TriFacing(A1, C1, D1, FVector::UpVector); }
                else { S.TriFacing(A1, B1, D1, FVector::UpVector); S.TriFacing(B1, C1, D1, FVector::UpVector); }
            }
            continue;
        }
        if (OnBank(X,Y))
        {
            const int32 U = I * 2 + 1, V = J * 2 + 1, Center = BankVert(U,V);
            auto Edge = [&](int32 From, int32 To, int32 Dx, int32 Dy)
            {
                if (OnBank(X + Dx * Cell, Y + Dy * Cell))
                {
                    const int32 Mid = BankVert(U + Dx, V + Dy);
                    S.TriFacing(From, Mid, Center, FVector::UpVector);
                    S.TriFacing(Mid, To, Center, FVector::UpVector);
                }
                else S.TriFacing(From, To, Center, FVector::UpVector);
            };
            Edge(A,B,0,-1); Edge(B,C,1,0); Edge(C,D,0,1); Edge(D,A,-1,0);
            continue;
        }
        S.TriFacing(A, B, C, FVector::UpVector); S.TriFacing(A, C, D, FVector::UpVector);
    }
    if (!S.T.Num()) return;
    UProceduralMeshComponent* M = Emit(*FString::Printf(TEXT("DesertSand_%d_%d"), Cx, Cy), S, TEXT("M_DesertWindSand"), true, true);
    M->ComponentTags.Add(TEXT("Sand"));
}

// ---------------------------------------------------------------- a butte or mesa: layered sandstone, hard bands sheer, soft ones stepped back
void ADesertSetting::BuildMesa(int32 Index, FMapSurf& S)
{
    const Desert::FMesa& M = Desert::Mesas()[Index]; if (M.Form < 0) return;   // (slice 3: gone, E1's ground)
    FRandomStream R(int32(M.Seed * 1000.f) + Index * 7919);
    // the bands, bottom to top: (thickness share, hard?)
    TArray<float> Tops; TArray<bool> Hard; float Sum = 0.f;
    while (Sum < 1.f) { const bool bHard = (Tops.Num() % 2) == (R.FRand() < .5f ? 0 : 1); const float T = bHard ? R.FRandRange(.14f, .3f) : R.FRandRange(.07f, .16f); Sum += T; Tops.Add(FMath::Min(Sum, 1.f)); Hard.Add(bHard); }
    const float Cap = M.Squash < .99f ? .3f : .32f;
    auto Inset = [&](float U)   // how far the face has stepped back at height share U (of the base radius)
    {
        float In = 0.f, Lo = 0.f;
        for (int32 K = 0; K < Tops.Num(); ++K)
        {
            const float Hi = Tops[K], T = FMath::Clamp((U - Lo) / FMath::Max(Hi - Lo, 1e-4f), 0.f, 1.f), Th = (Hi - Lo) * M.Height / M.R;
            if (Hard[K]) In += .025f * FMath::Square(1.f - T) * (U >= Lo ? 1.f : 0.f) * (U < Hi ? 1.f : 0.f);   // a slight undercut at a hard band's foot
            else In += FMath::Min(.42f * Th, .12f) * T;                                                            // a soft band steps back, steeply (never a ledge to stand on)
            if (U < Hi) break; Lo = Hi;
        }
        return FMath::Min(In, Cap);
    };
    const bool bBack = M.R > 2150.f;   // (the mesas behind the faces: seen only far off and over the faces' tops, so coarser)
    // (2026-12-18, the look pass: "better looking cliffs") the faces finer, so their fins, gullies and beds read close to
    const int32 Segs = bBack ? 40 : 60;   // (12-20: 28 -> 40, the back mesas' bays and fins)
    const int32 Rows = bBack ? 14 : 36;
    // (slice 3) where the Astral tear runs in under a butte its foot goes on down into the deep
    bool bOverTear = false;
    if ((M.C.X > 25000.f && M.C.X < 37000.f) || (M.C.X > 61000.f && M.C.X < 82000.f)) for (int32 K = 0; K < 13 && !bOverTear; ++K) { const float A = UE_TWO_PI * K / 12.f, D = K == 12 ? 0.f : M.R * 1.2f; bOverTear = Desert::Tear(M.C.X + FMath::Cos(A) * D, M.C.Y + FMath::Sin(A) * D) > .05f; }
    const float Base = bOverTear ? -4800.f : -500.f, Top = M.Height;
    const int32 First = S.V.Num(); TArray<FVector> P; P.SetNum((Segs + 1) * (Rows + 1));
    const FQuat Q(FVector::UpVector, FMath::DegreesToRadians(M.Yaw));
    for (int32 J = 0; J <= Rows; ++J) for (int32 I = 0; I <= Segs; ++I)
    {
        const float A = UE_TWO_PI * (I % Segs) / Segs, Ca = FMath::Cos(A), Sa = FMath::Sin(A);
        // (2026-12-20, "even more stunning") the rim no longer level all round: the caprock broken back here and there, so the tops
        // read as eroded plateaus and not stacked drums (front faces only; the back mesas stand behind and over them)
        const float Dip = M.Form == 2 ? 0.f : (bBack ? .7f : 1.f) * .06f * FMath::Pow(Desert::Noise(Ca * 2.2f + M.Seed * 1.9f, Sa * 2.2f + 4.f), 2.f) + .025f * Desert::Noise(A * 5.f + M.Seed, 9.f);
        const float Zl = FMath::Lerp(Base, Top, float(J) / Rows), Z = Zl + ((M.Form == 2 ? 0.f : (bBack ? .7f : 1.f) * .085f) - Dip) * Top * FMath::SmoothStep(.7f, 1.f, FMath::Max(Zl, 0.f) / Top)   /* (the notches never below the old rim: the sightline audit) */, U = FMath::Max(Z, 0.f) / Top;
        float Rad = 1.f + .1f * (Desert::Fbm(Ca * 1.4f + M.Seed, Sa * 1.4f + M.Seed * .3f) - .5f) * 2.f;      // the outline's lobes
        Rad += (bBack ? .05f : .07f) * (Desert::Fbm(Ca * 3.1f + M.Seed * 2.f, Sa * 3.1f + 1.f) - .5f) * 2.f;      // (12-20) and smaller bays and spurs, less round
        Rad -= .055f * FMath::Pow(FMath::Abs(FMath::Sin(A * 7.f + M.Seed + 2.f * Desert::Noise(A * 2.f, Z / 900.f))), 8.f);   // gullies down the faces
        Rad += .035f * (Desert::Noise(A * 9.f + M.Seed, Z / 260.f) - .5f) * 2.f - Inset(U) * (FMath::Lerp(.35f, 1.55f, Desert::Noise(Ca * 1.8f + M.Seed * 3.f, Sa * 1.8f + U * 2.5f)));   // (12-20: the steps deep on one side, faint on another)
        if (bBack) { const float Fin = 1.f - FMath::Abs(FMath::Sin(A * 7.f + M.Seed * 3.f + 1.3f * Desert::Noise(A * 2.f + M.Seed, Z / 1400.f))); Rad += .035f * (FMath::Pow(Fin, 3.f) - .25f); }   // (12-20) coarse buttresses on the back mesas too
        if (!bBack)   // (2026-12-18) fins standing out between narrow, deep-cut gullies, wandering a little as they go up; finer fluting on them
        {
            const float Fin = 1.f - FMath::Abs(FMath::Sin(A * 11.f + M.Seed * 3.f + 1.3f * Desert::Noise(A * 2.f + M.Seed, Z / 1100.f)));
            Rad += .03f * (FMath::Pow(Fin, 3.f) - .25f) + .012f * (Desert::Noise(A * 31.f + M.Seed, Z / 140.f) - .5f) * 2.f;
        }
        // (2026-12-16, slice 2) the silhouettes: a talus apron flaring out at the foot (less in the slot canyon), a narrower upper
        // tier over a bench on the tiered ones, and the hoodoos' thin necks under their caps
        if (M.Form == 2)
        {
            const float Neck = FMath::Lerp(1.15f, .48f, FMath::SmoothStep(0.f, .55f, U)) * (1.f - .1f * FMath::Sin(U * 17.f + M.Seed));
            Rad = (U > .86f ? FMath::Lerp(.5f, 1.f, FMath::SmoothStep(.86f, .9f, U)) : Neck) * (1.f + .06f * (Desert::Noise(A * 3.f + M.Seed, U * 4.f) - .5f));
        }
        else
        {
            const float Tu = .26f + .06f * Desert::Noise(M.Seed, 1.f), Flare = M.R < 1000.f ? .1f : .2f;
            if (Z >= 0.f && U < Tu) Rad *= 1.f + Flare * FMath::Square(1.f - U / Tu) * (.8f + .4f * Desert::Noise(A * 3.f + M.Seed, 2.f));
            if (Z < 0.f) Rad *= 1.f + Flare;
            if (M.Form == 1) { const float Bench = .52f + .14f * Desert::Noise(M.Seed, 5.f); Rad *= FMath::Lerp(1.f, .6f + .1f * FMath::Sin(A * 2.f + M.Seed), FMath::SmoothStep(Bench, Bench + .03f, U)); }
        }
        // Leave the original wall behind the fractures, so the slots between fins
        // cannot open a new view through to the collided worlds.
        float Crown = 0.f;
        if (M.Form != 2 && M.R > 650.f)
        {
            const float Joint = A * (3 + Index % 4) + M.Seed + .85f * FMath::Sin(A * 2.f + M.Seed) + .55f * U;
            const float Spine = FMath::SmoothStep(-.95f, .45f, FMath::Cos(Joint));
            const float Exposure = Desert::Noise(Ca * 1.6f + M.Seed, Sa * 1.6f + 7.f);
            const float Strength = FMath::SmoothStep(.08f, .34f, U) * (.38f + .62f * Exposure);
            // The harder bed projects abruptly above a recessed face, then wears back gradually.
            const float Bed = U - (.32f + .33f * Desert::Noise(M.Seed, 17.f) + .045f * Ca);
            const float Shelf = FMath::SmoothStep(-.045f, .015f, Bed) * (1.f - FMath::SmoothStep(.04f, .25f, Bed));
            const float Lip = FMath::SmoothStep(.83f, .91f, U) * (1.f - .35f * FMath::SmoothStep(.94f, 1.f, U));
            Rad += Strength * (.15f * Spine + (.045f + .12f * Spine) * Shelf + .085f * Lip);
            // On tall, narrow buttes limit relief by the width of the crown.
            Crown = FMath::Min(Top * .11f, M.R * .17f) * Exposure
                * (.45f + .55f * Spine) * FMath::SmoothStep(.72f, 1.f, U);
        }
        const FVector L(Ca * M.R * Rad, Sa * M.R * M.Squash * Rad, Z + Crown);
        P[J * (Segs + 1) + I] = FVector(M.C.X, M.C.Y, 0.f) + Q.RotateVector(L);
    }
    const FColor Tint(uint8(200 + 55 * R.FRand()), uint8(200 + 55 * R.FRand()), uint8(200 + 55 * R.FRand()), 255);
    for (int32 J = 0; J <= Rows; ++J) for (int32 I = 0; I <= Segs; ++I)
    {
        const int32 Il = (I + Segs - 1) % Segs, Ir = (I + 1) % Segs; const int32 Jd = FMath::Max(J - 1, 0), Ju = FMath::Min(J + 1, Rows);
        const FVector Along = P[J * (Segs + 1) + Ir] - P[J * (Segs + 1) + Il], Up = P[Ju * (Segs + 1) + I % Segs] - P[Jd * (Segs + 1) + I % Segs];
        FVector N = FVector::CrossProduct(Up, Along).GetSafeNormal(); const FVector Out = (P[J * (Segs + 1) + I] - FVector(M.C.X, M.C.Y, P[J * (Segs + 1) + I].Z)).GetSafeNormal();
        if (FVector::DotProduct(N, Out) < 0.f) N = -N;
        S.Vert(P[J * (Segs + 1) + I], N, FVector2D::ZeroVector, Tint);
    }
    for (int32 J = 0; J < Rows; ++J) for (int32 I = 0; I < Segs; ++I)
    {
        const int32 A = First + J * (Segs + 1) + I, B = A + 1, C = A + Segs + 2, D = A + Segs + 1;
        const FVector Out = (S.V[A] - FVector(M.C.X, M.C.Y, S.V[A].Z)).GetSafeNormal();
        S.TriFacing(A, B, C, Out); S.TriFacing(A, C, D, Out);
    }
    // Rockfall can spread into the outer eight metres of the broad basins.
    // Keep the connecting passages, eastern crossings and their approaches clear.
    if (!bBack && M.Form != 2 && M.R > 500.f && Base > -1000.f)
    {
        // Sample exposed apron edges. A large tilted slab sheds smaller fragments downhill.
        const int32 Count = FMath::Clamp(int32(M.R / 120.f), 5, 18);
        for (int32 K = 0; K < Count; ++K)
        {
            const float A = UE_TWO_PI * (K + R.FRand()) / Count;
            const FVector2D Arm(Q.RotateVector(FVector(FMath::Cos(A), FMath::Sin(A) * M.Squash, 0.f)));
            const FVector2D Out = Arm.GetSafeNormal(), Side(-Out.Y, Out.X);
            const float Radius = R.FRandRange(.1f, .22f) * M.R;
            const FVector2D Foot = M.C + Arm * (1.14f * M.R) + Out * (.6f * Radius);
            if (Desert::RockOut(Foot.X, Foot.Y) < -.4f * Radius) continue;
            for (int32 Chip = 0; Chip < 5; ++Chip)
            {
                const float Size = Chip ? Radius * R.FRandRange(.13f, .48f) : Radius;
                const FVector2D Loc = Chip ? Foot + Radius * (Out * R.FRandRange(.2f, 1.8f) + Side * R.FRandRange(-1.3f, 1.3f)) : Foot;
                const float Reach = 1.25f * Size;
                if (Desert::EastWalk(Loc.X, Loc.Y) > -80.f - Reach) continue;
                const float Depth = Desert::Walk(Loc.X, Loc.Y);
                if (Depth > -80.f - Reach)
                {
                    if (Depth + Reach > 800.f || Loc.X > 9500.f) continue;
                    bool bPassage = false;
                    for (const auto& Passage : Desert::Capsules())
                        if (Desert::CapsuleIn(Passage, Loc) > -Reach) { bPassage = true; break; }
                    if (bPassage) continue;
                }
                const FVector At(Loc.X, Loc.Y, Desert::SandZ(Loc.X, Loc.Y) - Size * .12f);
                const int32 B0 = S.V.Num();
                const int32 Seg = R.RandRange(5, 7);
                const float Aspect = R.FRandRange(.5f, .87f);
                // Extra worn shoulders only on large slabs. Preserve the placement
                // stream so small chips and neighbouring falls stay where they were.
                const bool bSlab = Size > 145.f;
                if (bSlab)
                {
                    const FVector2D Profile[] = {{0, Size*.72f}, {Size*.46f, Size*.68f}, {Size*.72f, Size*.58f},
                        {Size*.9f, Size*.43f}, {Size, Size*.22f}, {Size*.92f, -Size*.52f}, {0, -Size*.64f}};
                    S.Lathe(At, Profile, Seg + 4, Tint, Aspect);
                }
                else
                {
                    const FVector2D Profile[] = {{0, Size*.72f}, {Size*.74f, Size*.68f}, {Size, Size*.45f},
                        {Size*.92f, -Size*.52f}, {0, -Size*.64f}};
                    S.Lathe(At, Profile, Seg, Tint, Aspect);
                }
                const FQuat Turn(FRotator(R.FRandRange(-33.f, 33.f), R.FRandRange(0.f, 360.f), R.FRandRange(-24.f, 24.f)));
                for (int32 Vi = B0; Vi < S.V.Num(); ++Vi)
                {
                    FVector Offset = S.V[Vi] - At, N = S.N[Vi];
                    if (bSlab)
                    {
                        const float Wear = Desert::Noise(Offset.X / Size * 1.7f + K, Offset.Y / Size * 2.f + M.Seed);
                        Offset *= .84f + .16f * Wear;
                        const FVector Rounded(Offset.X, Offset.Y / (Aspect * Aspect), Offset.Z * 1.8);
                        N = FMath::Lerp(N, Rounded.GetSafeNormal(), .65).GetSafeNormal();
                    }
                    S.V[Vi] = At + Turn.RotateVector(Offset);
                    S.N[Vi] = Turn.RotateVector(N);
                    S.Tan[Vi] = FProcMeshTangent(Turn.RotateVector(FVector::CrossProduct(
                        FMath::Abs(N.Z) > .95 ? FVector::RightVector : FVector::UpVector, N).GetSafeNormal()), false);
                }
                ++Boulders; if (Size > 28.f) AddTail(Loc.X, Loc.Y, FMath::Min(Size, 150.f));
            }
        }
    }
    // the cap: a little domed, weathered flat
    const int32 Mid = S.Vert(FVector(M.C.X, M.C.Y, Top + 40.f + 60.f * Desert::Noise(M.Seed, 3.f)), FVector::UpVector, FVector2D::ZeroVector, Tint);
    const int32 Ring = First + Rows * (Segs + 1); TArray<int32> Rim;
    for (int32 I = 0; I <= Segs; ++I) { const FVector Rp = S.V[Ring + I]; Rim.Add(S.Vert(Rp, FVector::UpVector, FVector2D::ZeroVector, Tint)); }
    for (int32 I = 0; I < Segs; ++I) S.TriFacing(Mid, Rim[I], Rim[I + 1], FVector::UpVector);
}

// ---------------------------------------------------------------- the far desert: dunes and mesas out to the horizon (no collision)
void ADesertSetting::BuildFar()
{
    constexpr int32 Rings = 44, Segs = 144; constexpr float R0 = 29000.f, R1 = 700000.f;
    struct FPlat { FVector2D C; float R, H; };
    TArray<FPlat> Plats; FRandomStream R(9061216);
    for (int32 I = 0; I < 16; ++I) { const float A = (float)R.FRandRange(0.f, UE_TWO_PI), D = (float)R.FRandRange(50000.f, 380000.f); Plats.Add({FVector2D(FMath::Cos(A), FMath::Sin(A)) * D, (float)R.FRandRange(6000.f, 26000.f), (float)R.FRandRange(3000.f, 9000.f) * (D / 120000.f + .4f)}); }
    auto H = [&](float X, float Y)
    {
        float Z = Desert::DuneTrain(X * .35f, Y * .35f, 5600.f, 900.f, 2.f) * 2.6f + 4200.f * (Desert::Fbm(X / 90000.f, Y / 90000.f) - .5f) + 400.f;
        for (const FPlat& P : Plats) { if (FVector2D::Distance(P.C, FVector2D(145000.f, 1800.f)) < 130000.f) continue;   // (12-24: from E7 this grid's triangles made pyramids of them)
            const float D = FVector2D::Distance(P.C, FVector2D(X, Y)) / P.R; if (D < 1.25f) Z = FMath::Max(Z, P.H * (1.f - FMath::SmoothStep(.86f, 1.f, D + .05f * Desert::Noise(X / 4000.f, Y / 4000.f))) + Z * .2f); }
        // (slice 3) sunk deep under E1 and its rim (its own sand is there, and the tear looks down past it into the Astral)
        if (X > 15000.f && X < 86000.f) { const float E = Desert::EastWalk(X, Y); if (E > -9000.f) Z = FMath::Lerp(Z, -4500.f, FMath::SmoothStep(-6500.f, -4500.f, E)); }
        if (X > 77000.f && X < (X > 150000.f && FMath::Abs(Y) < 125000.f ? 410000.f : 166000.f) && FMath::Abs(Y - Desert::E4Lane) < (X > 150000.f ? 125000.f : 21000.f)) Z = -4800.f;   // (12-22: and E5; 12-25: and E8's Sea, out to the horizon)
        return Z;
    };
    FMapSurf S; TArray<int32> Grid;
    for (int32 J = 0; J <= Rings; ++J) for (int32 I = 0; I <= Segs; ++I)
    {
        const float Rr = R0 * FMath::Pow(R1 / R0, float(J) / Rings), A = UE_TWO_PI * (I % Segs) / Segs;
        const float X = FMath::Cos(A) * Rr, Y = FMath::Sin(A) * Rr, E = Rr * .02f;
        const FVector N = FVector(H(X - E, Y) - H(X + E, Y), H(X, Y - E) - H(X, Y + E), 2.f * E).GetSafeNormal();
        Grid.Add(S.Vert(FVector(X, Y, H(X, Y)), N, FVector2D(X, Y) / 100.f, FColor::White));
    }
    for (int32 J = 0; J < Rings; ++J) for (int32 I = 0; I < Segs; ++I)
    {
        const int32 A = Grid[J * (Segs + 1) + I], B = Grid[J * (Segs + 1) + I + 1], C = Grid[(J + 1) * (Segs + 1) + I + 1], D = Grid[(J + 1) * (Segs + 1) + I];
        S.TriFacing(A, B, C, FVector::UpVector); S.TriFacing(A, C, D, FVector::UpVector);
    }
    UProceduralMeshComponent* M = Emit(TEXT("DesertFar"), S, TEXT("M_DesertWindSand"), false, false); M->SetBoundsScale(3.f);
}

// ---------------------------------------------------------------- the hub's ruins (the 2D game's scattered columns and spilled blocks)
void ADesertSetting::BuildRuins()
{
    FMapSurf S; FRandomStream R(1316);
    const FColor Stone(232, 214, 186, 0);   // (vertex alpha 0: dressed stone, M_DesertRock)
    auto Ground = [](float X, float Y) { return Desert::SandZ(X, Y); };
    struct FCol { FVector2D At; float Height; };
    const FCol Cols[] = {{FVector2D(-2600.f, -2100.f), 640.f}, {FVector2D(-1900.f, -2100.f), 420.f}, {FVector2D(-1200.f, -2100.f), 700.f}, {FVector2D(-2600.f, -1100.f), 250.f}, {FVector2D(-500.f, -2100.f), 330.f}, {FVector2D(-2600.f, -300.f), 560.f},
                         {FVector2D(3100.f, 2400.f), 480.f}, {FVector2D(3800.f, 2600.f), 610.f}};
    for (const FCol& C : Cols)
    {
        const float Z = Ground(C.At.X, C.At.Y) - 80.f, Rad = 46.f;
        TArray<FVector2D> Prof = {FVector2D(Rad * .93f, C.Height), FVector2D(Rad, C.Height * .6f), FVector2D(Rad * 1.05f, 60.f), FVector2D(Rad * 1.25f, 40.f), FVector2D(Rad * 1.3f, 0.f)};
        S.Lathe(FVector(C.At.X, C.At.Y, Z), Prof, 18, Stone);
        S.Box(FVector(C.At.X, C.At.Y, Z + C.Height + 2.f), FVector(Rad * .9f, Rad * .9f, 3.f), R.FRandRange(0.f, 90.f), Stone);   // its broken top, flat enough to stand on
    }
    // fallen drums, half in the sand
    for (int32 I = 0; I < 7; ++I)
    {
        const FVector2D At(-2200.f + R.FRandRange(-900.f, 1900.f), -1500.f + R.FRandRange(-900.f, 700.f)); const float Yaw = R.FRandRange(0.f, 180.f), Len = R.FRandRange(70.f, 150.f);
        S.Box(FVector(At.X, At.Y, Ground(At.X, At.Y) + 18.f), FVector(Len * .5f, 44.f, 40.f), Yaw, Stone);
    }
    // a long wall, its top broken in steps, and spilled blocks along it (something to climb)
    for (int32 I = 0; I < 9; ++I)
    {
        const float X = -3400.f + I * 110.f, Y = -3000.f, H = 60.f + 230.f * FMath::Abs(FMath::Sin(I * 1.3f + .4f));
        S.Box(FVector(X, Y, Ground(X, Y) - 40.f + (H + 40.f) * .5f), FVector(55.f, 45.f, (H + 40.f) * .5f), 0.f, Stone);
    }
    for (int32 I = 0; I < 12; ++I)
    {
        const FVector2D At(-3400.f + R.FRandRange(-300.f, 1300.f), -3000.f + R.FRandRange(-500.f, 500.f)); if (FMath::Abs(At.Y + 3000.f) < 90.f) continue;
        const FVector Half(R.FRandRange(35.f, 60.f), R.FRandRange(28.f, 45.f), R.FRandRange(22.f, 34.f));
        S.Box(FVector(At.X, At.Y, Ground(At.X, At.Y) + Half.Z * .6f), Half, R.FRandRange(0.f, 90.f), Stone);
    }
    Emit(TEXT("DesertRuins"), S, TEXT("M_DesertRock"), true, true);
}

// ---------------------------------------------------------------- the late-afternoon light
void ADesertSetting::BuildLight()
{
    auto Attach = [&](USceneComponent* C, const FVector& At = FVector::ZeroVector, const FRotator& Rot = FRotator::ZeroRotator) { C->SetupAttachment(RootComponent); C->SetRelativeLocationAndRotation(At, Rot); C->SetVisibility(false); C->RegisterComponent(); Day.Add(C); };
    {
        FMapSurf Dome; constexpr int32 Segs = 48, Bands = 24; constexpr float Rad = 4000000.f; TArray<TArray<int32>> Grid; Grid.SetNum(Bands + 1);
        for (int32 I = 0; I <= Bands; ++I) for (int32 J = 0; J <= Segs; ++J) { const float Th = FMath::Lerp(-.2f, HALF_PI * .999f, float(I) / Bands), Ph = UE_TWO_PI * J / Segs; const FVector D(FMath::Cos(Ph) * FMath::Cos(Th), FMath::Sin(Ph) * FMath::Cos(Th), FMath::Sin(Th)); Grid[I].Add(Dome.Vert(D * Rad, -D, FVector2D::ZeroVector, FColor::White)); }
        for (int32 I = 0; I < Bands; ++I) for (int32 J = 0; J < Segs; ++J) Dome.Quad(Grid[I][J], Grid[I][J + 1], Grid[I + 1][J + 1], Grid[I + 1][J]);
        UProceduralMeshComponent* M = Emit(TEXT("DesertSky"), Dome, TEXT("M_DesertSky"), false, false); M->SetBoundsScale(4.f); M->SetVisibility(false); Day.Add(M);
        if (UMaterialInterface* Mat = M->GetMaterial(0)) { auto* Mid = UMaterialInstanceDynamic::Create(Mat, this); const FVector To = -SunRot.Vector(); Mid->SetVectorParameterValue(TEXT("SunDir"), FLinearColor(To.X, To.Y, To.Z, 0.f)); M->SetMaterial(0, Mid); }
    }
    auto* Sun = NewObject<UDirectionalLightComponent>(this); Sun->SetMobility(EComponentMobility::Movable); Sun->SetAtmosphereSunLight(false); Sun->SetForwardShadingPriority(1);
    // (2026-12-18, the look pass) a stronger, warmer low sun against a cooler, weaker sky: deeper shadows, the faces glowing;
    // shadows further out, contact shadows for the fins and the ripples' small relief
    Sun->SetIntensity(8.2f); Sun->SetLightColor(FLinearColor(1.f, .7f, .43f)); Sun->DynamicShadowDistanceMovableLight = 24000; Sun->DynamicShadowCascades = 4; Sun->CascadeDistributionExponent = 3.f; Sun->SetVolumetricScatteringIntensity(1.4f);
    Sun->ContactShadowLength = .03f;
    Sun->SetEnableLightShaftBloom(true); Sun->SetBloomScale(.2f); Sun->SetBloomThreshold(.7f); Sun->SetBloomTint(FColor(255, 200, 140)); Sun->bUseInsetShadowsForMovableObjects = true;
    Attach(Sun, FVector::ZeroVector, SunRot);
    auto* Sky = NewObject<USkyLightComponent>(this); Sky->SetMobility(EComponentMobility::Movable); Sky->bRealTimeCapture = false; Sky->SourceType = ESkyLightSourceType::SLS_CapturedScene; Sky->SkyDistanceThreshold = 150000.f;
    Sky->SetIntensity(.95f); Sky->SetLightColor(FLinearColor(.74f, .82f, 1.f));   /* (12-20: the shade less lilac) */ Sky->bLowerHemisphereIsBlack = true; Sky->SetLowerHemisphereColor(FLinearColor(.16f, .1f, .06f)); Attach(Sky); SkyFill = Sky;
    auto* Fog = NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetFogDensity(.008f); Fog->SetFogHeightFalloff(.11f); Fog->SetFogMaxOpacity(.72f); Fog->SetStartDistance(3200.f); Fog->FogCutoffDistance = 3000000.f;
    Fog->SetFogInscatteringColor(FLinearColor(.42f, .36f, .3f)); Fog->SetDirectionalInscatteringExponent(6.f); Fog->SetDirectionalInscatteringStartDistance(4000.f); Fog->SetDirectionalInscatteringColor(FLinearColor(.9f, .56f, .28f));
    Fog->SetVolumetricFog(true); Fog->SetVolumetricFogScatteringDistribution(.6f); Fog->SetVolumetricFogExtinctionScale(.25f); Fog->SetVolumetricFogDistance(6000.f); Fog->SetVolumetricFogAlbedo(FColor(255, 226, 190));
    Attach(Fog, FVector(0, 0, -200.f)); SandHaze = Fog;
    Look = NewObject<UPostProcessComponent>(this); Look->bUnbound = true; Look->bEnabled = false; Look->Priority = 60.f; FPostProcessSettings& P = Look->Settings;
    P.bOverride_AutoExposureMethod = true; P.AutoExposureMethod = AEM_Histogram; P.bOverride_AutoExposureMinBrightness = true; P.AutoExposureMinBrightness = .9f; P.bOverride_AutoExposureMaxBrightness = true; P.AutoExposureMaxBrightness = 1.7f; P.bOverride_AutoExposureBias = true; P.AutoExposureBias = 0.f;
    P.bOverride_BloomIntensity = true; P.BloomIntensity = .8f; P.bOverride_BloomThreshold = true; P.BloomThreshold = 1.1f; P.bOverride_VignetteIntensity = true; P.VignetteIntensity = .36f;
    P.bOverride_ColorSaturation = true; P.ColorSaturation = FVector4(1, 1, 1, 1.16f); P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(1, 1, 1, 1.1f);
    P.bOverride_ColorGainShadows = true; P.ColorGainShadows = FVector4(.94f, .97f, 1.06f, 1.f); P.bOverride_ColorGainHighlights = true; P.ColorGainHighlights = FVector4(1.05f, 1.f, .93f, 1.f);
    P.bOverride_AmbientOcclusionIntensity = true; P.AmbientOcclusionIntensity = .65f;
    Attach(Look); Look->SetVisibility(true);
    // the wind over the sand: (2026-12-18) a recorded open-desert wind (Freesound CC0, Tools/build_desert_sfx.py), rising and falling
    // with the gusts (SetWindGust); the fall's own wind if it is missing
    USoundWave* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_DesertWind_Loop.SFX_DesertWind_Loop"));
    if (!W) W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallWind_00.SFX_FallWind_00"));
    if (W)
    {
        W->bLooping = true; auto* C = NewObject<UAudioComponent>(this); C->SetupAttachment(RootComponent); C->bAutoActivate = false; C->bAutoDestroy = false; C->bAllowSpatialization = false; C->SetSound(W); C->SetVolumeMultiplier(.18f); C->RegisterComponent(); Loops.Add(C); WindLoop = C;
    }
    else ++Missing;
}

void ADesertSetting::Wake()
{
    bAwake = true; for (USceneComponent* C : Day) if (C) C->SetVisibility(true); if (Look) Look->bEnabled = true;
    SpawnLife();
    ASandSkate::SpawnAll(this);   // (2026-12-29) the sand skates he can ride (SandSkate.cpp)
    ADesertRaven::Spawn(this);    // (2027-01-01) a lone raven, seldom, high over the canyons (DesertRaven.cpp)
    ADesertSandFx::Get(GetWorld());   // (2026-12-18) the sand in motion: steps, the slide, the wind (DesertSand.cpp)
    for (UAudioComponent* A : Loops) if (A) A->Play();
    FTimerHandle Capture; TWeakObjectPtr<USkyLightComponent> Sky = SkyFill; GetWorldTimerManager().SetTimer(Capture, [Sky]() { if (Sky.IsValid()) Sky->RecaptureSky(); }, .4f, false);
}

void ADesertSetting::Tick(float Dt)
{
    Super::Tick(Dt);
    if (Steps.Num()) { RunStep(); return; }
    if (!bAwake) return;
    // (never make this wait for Chuck's tick: his movement already waits for the ground he stands on, this actor, and the loop is
    //  logged every frame. AwningBounce takes a test's held stick itself, whichever of the two ticks first)
    TickSlide(Dt);
    TickEastRain(Dt);
    TickEast4();
    TickEast5();
    TickEast6(Dt);
    TickEast7(Dt);
    TickEast8(Dt);
    TickOasis(Dt);
}

// ---------------------------------------------------------------- the slipface: sand that will not hold him
void ADesertSetting::TickSlide(float Dt)
{
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); if (!Chuck) return;
    UCharacterMovementComponent* Move = Chuck->GetCharacterMovement(); const FFindFloorResult& Floor = Move->CurrentFloor;
    const UPrimitiveComponent* On = Floor.bBlockingHit ? Floor.HitResult.GetComponent() : nullptr;
    const FVector N = Floor.HitResult.ImpactNormal; const float Slope = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(N.Z, -1.f, 1.f)));
    const bool bOn = Move->IsMovingOnGround() && On && On->GetOwner() == this && On->ComponentHasTag(TEXT("Sand")) && Slope > 23.f && !Chuck->IsHelpless();
    if (bOn)
    {
        if (!bSaved) { SavedFriction = Move->GroundFriction; SavedBraking = Move->BrakingDecelerationWalking; bSaved = true; }
        const FVector Down = FVector(N.X, N.Y, 0.f).GetSafeNormal(); const float K = FMath::Clamp((Slope - 23.f) / 9.f, 0.f, 1.f);
        // (2026-12-16) heading up the face he wades: the sand gives under him (a third of the pull, a little grip) and he
        // climbs at about half his pace; let go or turn downhill and it carries him
        const FVector Want = Move->GetCurrentAcceleration().GetSafeNormal2D(); const float Up = FMath::Clamp(-FVector::DotProduct(Want, Down) / .5f, 0.f, 1.f);
        Move->GroundFriction = FMath::Lerp(1.5f, 4.f, Up); Move->BrakingDecelerationWalking = 220.f;
        Move->Velocity += Down * 980.f * FMath::Sin(FMath::DegreesToRadians(Slope)) * (.55f + .5f * K) * FMath::Lerp(1.f, .33f, Up) * Dt;
        if (Up > 0.f) { const float Climb = -FVector::DotProduct(Move->Velocity, Down), Cap = .5f * Move->GetMaxSpeed(); if (Climb > Cap) Move->Velocity += Down * (Climb - Cap) * Up; }
        SlideSeconds += Dt;
    }
    else if (bSaved && (!Move->IsMovingOnGround() || !bOn)) { Move->GroundFriction = SavedFriction; Move->BrakingDecelerationWalking = SavedBraking; bSaved = false; }
    if (bOn != bSliding) { bSliding = bOn; UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SLIDE on=%d slope=%.1f total=%.1f"), bOn, Slope, SlideSeconds); }
}

void ADesertSetting::SetWindGust(float Gust)
{
    if (WindLoop)
    {
        WindLoop->SetVolumeMultiplier(FMath::Lerp(.1f, .3f, Gust));
        WindLoop->SetPitchMultiplier(FMath::Lerp(.94f, 1.04f, Gust));
    }
    // (2026-12-19) sand carried in the air: the haze thickens a little and warms with each gust
    if (SandHaze)
    {
        SandHaze->SetFogDensity(FMath::Lerp(.007f, .011f, Gust * Gust));
        SandHaze->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.42f, .36f, .3f), FLinearColor(.5f, .4f, .3f), Gust * Gust));
    }
}

// (2026-12-17, slice 3)
int32 ADesertSetting::GetGoneMesas() const { int32 N = 0; for (const Desert::FMesa& M : Desert::Mesas()) N += M.Form < 0; return N; }
bool ADesertSetting::IsRainHeard() const { return RainSound && RainSound->IsPlaying(); }
