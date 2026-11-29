// The shambling mound of Dense Wood 2 (Claude, 2026-11-29). See FeyMound.h and docs/regions/FEYWILD-SHAMBLING-MOUND.md.
#include "FeyMound.h"
#include "FeyMap.h"
#include "FeyMesh.h"
#include "FeyLife.h"
#include "FeywildSetting.h"
#include "ChuckCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

int32 AFeyMound::Rises = 0, AFeyMound::Lashes = 0, AFeyMound::LashHits = 0, AFeyMound::Engulfs = 0, AFeyMound::Spits = 0, AFeyMound::GaveUp = 0;
bool AFeyMound::bTestHold = false;

namespace
{
    TArray<TWeakObjectPtr<AFeyMound>> GMounds;
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    FColor Lc(float R, float G, float B) { return FLinearColor(R, G, B, 0.f).ToFColor(false); }
    // M_FeyPlant: RGB albedo (linear). M_FeyRoot: R moss, G light.
    const FColor Core = Lc(.045f, .085f, .03f), Moss = Lc(.1f, .24f, .05f), Strand0 = Lc(.07f, .2f, .05f), Strand1 = Lc(.17f, .36f, .07f), Olive = Lc(.25f, .29f, .09f);
    const FColor LeafC = Lc(.13f, .42f, .05f), LeafD = Lc(.08f, .26f, .04f), CapRed = Lc(.6f, .03f, .02f), CapWhite = Lc(.86f, .83f, .74f), Stem = Lc(.78f, .74f, .62f);
    const FColor Tooth = Lc(.52f, .56f, .2f), Maw = Lc(.1f, .01f, .02f), Gum = Lc(.3f, .05f, .05f);
    const FColor Wood = FLinearColor(.18f, 1.f, 0.f, 1.f).ToFColor(false), WoodMoss = FLinearColor(.6f, 1.f, 0.f, 1.f).ToFColor(false);
    constexpr int32 ArmRings = 16, ArmSides = 6, ArmStrands = 3;

    // A lumpy closed blob (an ellipsoid with noise), smooth-shaded.
    void Blob(FMapSurf& S, const FVector& C, const FVector& R, float Seed, TFunctionRef<FColor(const FVector&)> Col, int32 Rings = 14, int32 Segs = 20, float Lumps = .12f)
    {
        TArray<FVector> P, Out; TArray<FColor> Cs; TArray<int32> Tri;
        for (int32 I = 0; I <= Rings; ++I)
        {
            const float Ph = FMath::Lerp(-PI * .5f + .05f, PI * .5f - .05f, float(I) / Rings);
            for (int32 J = 0; J < Segs; ++J)
            {
                const float Th = 2 * PI * J / Segs; const FVector U(FMath::Cos(Ph) * FMath::Cos(Th), FMath::Cos(Ph) * FMath::Sin(Th), FMath::Sin(Ph));
                const float N = 1.f + Lumps * FMath::PerlinNoise3D(U * 2.3f + FVector(Seed, Seed * .7f, -Seed));
                P.Add(C + U * R * N); Out.Add(U); Cs.Add(Col(U));
                if (I < Rings) { const int32 A = I * Segs + J, B = I * Segs + (J + 1) % Segs; Tri.Append({A, B, B + Segs, A, B + Segs, A + Segs}); }
            }
        }
        S.Closed(P, Out, Tri, Cs);
    }
    void Leaf(FMapSurf& Sf, const FVector& P0, const FVector& Dir, const FVector& Hint, float Len, float Wd, const FColor& Col)
    {
        FVector Sd = FVector::CrossProduct(Hint, Dir).GetSafeNormal(); if (Sd.IsNearlyZero()) Sd = FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal();
        const FVector Nn = FVector::CrossProduct(Sd, Dir).GetSafeNormal();
        for (const float F : {1.f, -1.f})
        {
            const int32 B = Sf.V.Num();
            for (int32 U = 0; U <= 3; ++U) for (int32 J = 0; J <= 2; ++J)
            { const float Uf = U / 3.f, W = Wd * FMath::Sin(PI * FMath::Max(Uf, .1f)) * (J - 1.f); Sf.Vert(P0 + Dir * (Uf * Len) + Sd * W + Nn * (F * .2f + .15f * Len * Uf * Uf), Nn * F, FVector2D(Uf, J * .5f), Col); }
            for (int32 U = 0; U < 3; ++U) for (int32 J = 0; J < 2; ++J) { const int32 Q = B + U * 3 + J; if (F > 0.f) Sf.Quad(Q, Q + 1, Q + 4, Q + 3); else Sf.Quad(Q, Q + 3, Q + 4, Q + 1); }
        }
    }
    void Spike(FMapSurf& Sf, const FVector& Bs, const FVector& Dir, float Len, float Rad, const FColor& Col)
    {
        FVector Ax = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal(); if (Ax.IsNearlyZero()) Ax = FVector::ForwardVector;
        const FVector Ay = FVector::CrossProduct(Dir, Ax).GetSafeNormal(), Tip = Bs + Dir * Len; FVector Q[3];
        for (int32 K = 0; K < 3; ++K) Q[K] = Bs + (Ax * FMath::Cos(2 * PI * K / 3) + Ay * FMath::Sin(2 * PI * K / 3)) * Rad;
        for (int32 K = 0; K < 3; ++K)
        {
            const FVector& A = Q[K]; const FVector& B = Q[(K + 1) % 3]; FVector Nn = FVector::CrossProduct(B - A, Tip - A).GetSafeNormal();
            if (FVector::DotProduct(Nn, (A + B + Tip) / 3.f - Bs) < 0.f) Nn = -Nn;
            Sf.TriFacing(Sf.Vert(A, Nn, FVector2D(0, 0), Col), Sf.Vert(B, Nn, FVector2D(1, 0), Col), Sf.Vert(Tip, Nn, FVector2D(.5f, 1), Col), Nn);
        }
    }
}

const TArray<TWeakObjectPtr<AFeyMound>>& AFeyMound::All() { return GMounds; }

AFeyMound::AFeyMound()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

AFeyMound* AFeyMound::Spawn(UWorld* World, int32 InDistrict, const FVector2D& InHome, const FVector2D& Face)
{
    if (!World) return nullptr;
    const FVector H(InHome.X, InHome.Y, FeyMap::LandZ(InDistrict, InHome.X, InHome.Y));
    const float Y = FMath::RadiansToDegrees(FMath::Atan2(Face.Y, Face.X));
    FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AFeyMound* M = World->SpawnActor<AFeyMound>(FeyWorld(H), FRotator(0.f, Y, 0.f), Sp);
    if (!M) return nullptr;
    M->District = InDistrict; M->Home = H; M->Pos = H; M->Yaw = Y; M->HomeYaw = Y; M->Phase = FMath::Frac(InHome.X * .0113f) * 6.28f;
    M->Build();
    GMounds.Add(M);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND district=%s at=%.0f,%.0f yaw=%.0f"), FeyMap::District(InDistrict).Name, InHome.X, InHome.Y, Y);
    return M;
}

void AFeyMound::EndPlay(const EEndPlayReason::Type Reason)
{
    if (AChuckCharacter* H = Held.Get())
    {
        H->GetMesh()->SetVisibility(true, true);
        if (H->IsLegHeld()) H->ThrowFromLegHold(SpitDir, 200.f, 150.f);
    }
    GMounds.RemoveAll([this](const TWeakObjectPtr<AFeyMound>& P) { return !P.IsValid() || P.Get() == this; });
    Super::EndPlay(Reason);
}

const TCHAR* AFeyMound::GetStateName() const
{
    switch (State)
    {
    case EState::Rise: return TEXT("Rise"); case EState::Chase: return TEXT("Chase"); case EState::Tell: return TEXT("Tell"); case EState::Lash: return TEXT("Lash");
    case EState::Drag: return TEXT("Drag"); case EState::Engulf: return TEXT("Engulf"); case EState::Spit: return TEXT("Spit"); case EState::Recover: return TEXT("Recover");
    case EState::Return: return TEXT("Return"); case EState::Settle: return TEXT("Settle"); default: return TEXT("Lying");
    }
}

void AFeyMound::Build()
{
    UMaterialInterface* Plant = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyPlant.M_FeyPlant"));
    UMaterialInterface* Root = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyRoot.M_FeyRoot"));
    UMaterialInstanceDynamic* Still = Plant ? UMaterialInstanceDynamic::Create(Plant, this) : nullptr;   // (it moves by its parts)
    if (Still) Still->SetScalarParameterValue(TEXT("Sway"), 0.f);
    UMaterialInterface* PlantM = Still ? Still : Plant;
    auto Make = [&](const TCHAR* Name, USceneComponent* Parent, FMapSurf& S, UMaterialInterface* M)
    {
        auto* Pm = NewObject<UProceduralMeshComponent>(this, Name); Pm->SetupAttachment(Parent); Pm->bUseAsyncCooking = false;
        Pm->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
        if (M) Pm->SetMaterial(0, M);
        Pm->SetCollisionEnabled(ECollisionEnabled::NoCollision); Pm->SetCastShadow(true); Pm->RegisterComponent();
        return Pm;
    };
    auto Scene = [&](const TCHAR* Name, USceneComponent* Parent) { auto* C = NewObject<USceneComponent>(this, Name); C->SetupAttachment(Parent); C->RegisterComponent(); return C; };
    FRandomStream R(int32(Home.X * 3.f + Home.Y));
    Torso = Scene(TEXT("Torso"), GetRootComponent());
    // ---- the body (about its core's centre): a dark lumpy core, ropy strands of vine down over it, roots draped across its
    // front and shoulders, leaves stuck all over, moss hanging from its lower edge, a crooked spur of wood on its back.
    {
        FMapSurf P, W; const FVector Rr(70.f, 100.f, 86.f);   // (broad and hunched, wider than tall)
        Blob(P, FVector::ZeroVector, Rr, 3.1f, [](const FVector& U) { return U.Z > .3f ? Moss : Core; }, 16, 24, .16f);
        auto Surf = [&](float Lat, float Lon, float Out) { const FVector U(FMath::Cos(Lat) * FMath::Cos(Lon), FMath::Cos(Lat) * FMath::Sin(Lon), FMath::Sin(Lat)); return U * (Rr + FVector(Out)); };
        for (int32 K = 0; K < 64; ++K)   // strands down over it, some from the crown, some shorter clumps, wandering
        {
            const float Lon = 2 * PI * K / 64 + R.FRandRange(-.1f, .1f), Drift = R.FRandRange(-1.1f, 1.1f), La0 = R.FRandRange(.5f, 1.3f), La1 = K % 3 == 2 ? R.FRandRange(-.4f, .2f) : R.FRandRange(-1.1f, -.7f); TArray<FVector> Pts;
            for (int32 I = 0; I <= 7; ++I) { const float T = I / 7.f; Pts.Add(Surf(FMath::Lerp(La0, La1, T), Lon + Drift * T + .22f * FMath::Sin(T * 5.f + K), 3.f + 7.f * FMath::Abs(FMath::Sin(T * 3.f + K)))); }
            const float Rad = R.FRandRange(3.5f, 9.f); const float Pick = R.FRand();
            P.Pipe(Pts, Rad, Rad * .8f, 6, 2, Pick < .4f ? Strand0 : Pick < .8f ? Strand1 : Olive, R.FRand() * 9.f);
        }
        for (int32 K = 0; K < 7; ++K)   // woody roots draped over the shoulders, sides and back (not across the face)
        {
            const float Lon0 = (K % 2 ? 1.f : -1.f) * R.FRandRange(1.f, 2.9f), Lon1 = Lon0 + R.FRandRange(-.6f, .6f); TArray<FVector> Pts;
            for (int32 I = 0; I <= 6; ++I) { const float T = I / 6.f; Pts.Add(Surf(FMath::Lerp(1.f, -.6f, T), FMath::Lerp(Lon0, Lon1, T), 9.f + 4.f * FMath::Sin(T * 4.f))); }
            W.Pipe(Pts, R.FRandRange(7.f, 10.f), 3.f, 8, 2, Wood, R.FRand() * 9.f);
        }
        for (int32 K = 0; K < 110; ++K)   // leaves
        {
            const float Lat = R.FRandRange(-.9f, 1.2f), Lon = R.FRandRange(0.f, 2 * PI); const FVector B = Surf(Lat, Lon, 9.f), Nrm = B.GetSafeNormal();
            Leaf(P, B, (Nrm * .5f + FVector(0, 0, -.6f) + R.VRand() * .4f).GetSafeNormal(), Nrm, R.FRandRange(12.f, 22.f), R.FRandRange(4.f, 7.f), R.FRand() < .5f ? LeafC : LeafD);
        }
        for (int32 K = 0; K < 46; ++K)   // moss hanging from its lower edge
        {
            const float Lon = R.FRandRange(0.f, 2 * PI); const FVector B = Surf(-.35f, Lon, 6.f);
            Leaf(P, B, FVector(0, 0, -1), B.GetSafeNormal(), R.FRandRange(20.f, 45.f), R.FRandRange(2.5f, 4.5f), K % 3 ? Moss : Olive);
        }
        {   // the spur
            const FVector Sp[] = {FVector(-45.f, 22.f, 62.f), FVector(-62.f, 30.f, 110.f), FVector(-70.f, 26.f, 160.f), FVector(-58.f, 14.f, 196.f), FVector(-36.f, 8.f, 210.f)};
            W.Pipe(Sp, 15.f, 2.f, 9, 3, WoodMoss, 2.f);
        }
        Make(TEXT("BodyPlant"), Torso, P, PlantM); Make(TEXT("BodyWood"), Torso, W, Root);
    }
    // ---- the head, sunk in the shoulders: a lumpy dome wrapped in strands, a woody brow, the maw and its jagged teeth,
    // toadstools on top.
    Head = Scene(TEXT("Head"), Torso); Head->SetRelativeLocation(FVector(56.f, 0.f, 56.f));   // (low and forward, sunk between the shoulders)
    {
        FMapSurf P, W; const FVector Hr(40.f, 48.f, 34.f);
        Blob(P, FVector::ZeroVector, Hr, 7.7f, [](const FVector& U) { return U.Z > 0.f ? Moss : Strand0; }, 12, 18, .14f);
        for (int32 K = 0; K < 16; ++K)
        {
            const float Lon = PI * (K / 15.f - .5f) * 1.6f; TArray<FVector> Pts;
            for (int32 I = 0; I <= 5; ++I) { const float T = I / 5.f, La = FMath::Lerp(-.1f, 1.4f, T); Pts.Add(FVector(FMath::Cos(La) * FMath::Cos(Lon), FMath::Cos(La) * FMath::Sin(Lon), FMath::Sin(La)) * (Hr + FVector(3.f))); }
            P.Pipe(Pts, 4.f, 3.f, 6, 2, K % 2 ? Strand1 : Olive, K * 1.3f);
        }
        // the maw: a dark hollow, gums, and jagged teeth above and below, a little ragged
        const FVector Mc(32.f, 0.f, -12.f);
        Blob(P, Mc, FVector(10.f, 27.f, 12.f), 2.2f, [](const FVector&) { return Maw; }, 8, 14, .05f);
        for (const float Sz : {1.f, -1.f})
        {
            TArray<FVector> Lip; for (int32 I = 0; I <= 8; ++I) { const float A = PI * (I / 8.f - .5f) * .95f; Lip.Add(Mc + FVector(8.f + 4.f * FMath::Cos(A), 28.f * FMath::Sin(A), Sz * (11.f * FMath::Cos(A) * .9f + 2.f))); }
            P.Pipe(Lip, 4.f, 4.f, 6, 2, Gum, Sz > 0.f ? 1.f : 2.f);
            for (int32 I = 0; I < 9; ++I)
            {
                const float A = PI * ((I + .5f) / 9.f - .5f) * .9f; const FVector B = Mc + FVector(11.f + 3.f * FMath::Cos(A), 26.f * FMath::Sin(A), Sz * (10.f * FMath::Cos(A) * .9f + 1.f));
                Spike(P, B, (FVector(.35f, R.FRandRange(-.2f, .2f), -Sz)).GetSafeNormal(), R.FRandRange(7.f, 13.f) * (I == 4 ? .8f : 1.f), 2.4f, Tooth);
            }
        }
        for (int32 K = 0; K < 2; ++K)   // the brow: a heavy ledge of root over the maw, its ends tucked into the head
        {
            const float Off = K * 7.f; const FVector Br[] = {FVector(16.f, -44.f, 4.f + Off), FVector(36.f, -24.f, 13.f + Off), FVector(42.f, 0.f, 15.f + Off), FVector(36.f, 24.f, 13.f + Off), FVector(16.f, 44.f, 4.f + Off)};
            W.Pipe(Br, 8.f - 2.f * K, 4.f, 8, 2, Wood, K * 2.f);
        }
        for (int32 K = 0; K < 8; ++K)   // toadstools: red, white-spotted caps on pale stems
        {
            const float A = R.FRandRange(0.f, 2 * PI), Rr2 = R.FRandRange(0.f, 26.f), S = R.FRandRange(.6f, 1.2f);
            const FVector B(Rr2 * FMath::Cos(A) - 6.f, Rr2 * FMath::Sin(A), 26.f + 6.f * (1.f - Rr2 / 26.f));
            const FVector2D St[] = {{.5f, 14.f * S}, {2.8f * S, 13.f * S}, {3.4f * S, 4.f * S}, {4.2f * S, 0.f}, {.5f, -1.f}};
            P.Lathe(B, St, 8, Stem);
            const FVector Cp = B + FVector(0, 0, 13.f * S);
            const FVector2D Cap[] = {{.5f, 7.f * S}, {5.f * S, 6.2f * S}, {8.f * S, 3.8f * S}, {9.f * S, 1.f * S}, {7.5f * S, -.5f * S}, {.5f, -.2f * S}};
            P.Lathe(Cp, Cap, 12, CapRed);
            for (int32 Sp = 0; Sp < 5; ++Sp)
            {
                const float Sa = R.FRandRange(0.f, 2 * PI), Sr = R.FRandRange(2.f, 6.5f) * S; const float Hz = FMath::Lerp(6.6f, 2.2f, Sr / (8.f * S)) * S;
                Blob(P, Cp + FVector(Sr * FMath::Cos(Sa), Sr * FMath::Sin(Sa), Hz + .5f), FVector(1.1f * S, 1.1f * S, .5f), Sp, [](const FVector&) { return CapWhite; }, 3, 6, 0.f);
            }
        }
        Make(TEXT("HeadPlant"), Head, P, PlantM); Make(TEXT("HeadWood"), Head, W, Root);
    }
    // ---- the legs: stumpy bundles of strands from the hip to a broad foot, woody toes spread on the ground
    for (int32 Lg = 0; Lg < 2; ++Lg)
    {
        const float Sd = Lg ? -1.f : 1.f;
        USceneComponent* L = Scene(Lg ? TEXT("LegR") : TEXT("LegL"), GetRootComponent()); (Lg ? LegR : LegL) = L;
        L->SetRelativeLocation(FVector(-4.f, Sd * 40.f, 64.f));
        FMapSurf P, W;
        for (int32 K = 0; K < 7; ++K)
        {
            const float A = 2 * PI * K / 7.f; TArray<FVector> Pts;
            for (int32 I = 0; I <= 4; ++I) { const float T = I / 4.f, Rr2 = FMath::Lerp(20.f, 27.f, T * T); Pts.Add(FVector(Rr2 * FMath::Cos(A + T * .6f), Rr2 * FMath::Sin(A + T * .6f), -T * 62.f)); }
            P.Pipe(Pts, 8.f, 7.f, 6, 2, K % 2 ? Strand0 : Strand1, K * 1.7f);
        }
        Blob(P, FVector(0, 0, -30.f), FVector(20.f, 20.f, 32.f), Lg + 4.f, [](const FVector&) { return Core; }, 8, 12, .1f);
        for (int32 K = 0; K < 4; ++K)
        {
            const float A = PI * (K / 3.f - .5f) * 1.2f; const FVector D(FMath::Cos(A), FMath::Sin(A) * Sd, 0.f);
            const FVector T[] = {FVector(0, 0, -50.f) + D * 18.f, FVector(0, 0, -58.f) + D * 36.f, FVector(0, 0, -64.f) + D * 52.f};
            W.Pipe(T, 7.f, 2.f, 6, 2, Wood, K * 1.1f);
        }
        Make(Lg ? TEXT("LegRPlant") : TEXT("LegLPlant"), L, P, PlantM); Make(Lg ? TEXT("LegRWood") : TEXT("LegLWood"), L, W, Root);
    }
    // ---- the hands: knots of vine with long hooked root-claws (along the hand's +X, hooking down)
    for (int32 H = 0; H < 2; ++H)
    {
        const float Sd = H ? -1.f : 1.f;
        USceneComponent* Hc = Scene(H ? TEXT("HandR") : TEXT("HandL"), GetRootComponent()); (H ? HandR : HandL) = Hc;
        FMapSurf P, W;
        Blob(P, FVector::ZeroVector, FVector(16.f, 14.f, 12.f), H + 9.f, [](const FVector&) { return Strand0; }, 8, 12, .2f);
        const float Ys[] = {-12.f, 0.f, 12.f, -18.f * Sd, 18.f * Sd};
        for (int32 K = 0; K < 5; ++K)
        {
            const float Y = Ys[K], L = K < 3 ? R.FRandRange(80.f, 100.f) : R.FRandRange(40.f, 55.f);
            const FVector C[] = {FVector(6.f, Y, 0.f), FVector(L * .35f, Y * 1.6f, 6.f), FVector(L * .7f, Y * 2.f, -6.f), FVector(L * .92f, Y * 2.1f, -L * .3f), FVector(L * .85f, Y * 2.f, -L * .55f)};
            W.Pipe(C, K < 3 ? 7.5f : 5.f, .8f, 7, 3, Wood, K * 2.3f);
        }
        Make(H ? TEXT("HandRPlant") : TEXT("HandLPlant"), Hc, P, PlantM); Make(H ? TEXT("HandRWood") : TEXT("HandLWood"), Hc, W, Root);
    }
    // ---- the arms: rebuilt each frame (ShapeArms)
    {
        Arms = NewObject<UProceduralMeshComponent>(this, TEXT("Arms")); Arms->SetupAttachment(GetRootComponent()); Arms->bUseAsyncCooking = false;
        TArray<int32> Tri; const int32 Per = ArmRings * ArmSides;
        for (int32 S = 0; S < 2 * ArmStrands; ++S)
            for (int32 I = 0; I + 1 < ArmRings; ++I)
                for (int32 J = 0; J < ArmSides; ++J)
                {
                    const int32 A0 = S * Per + I * ArmSides + J, A1 = S * Per + I * ArmSides + (J + 1) % ArmSides;
                    Tri.Append({A0, A1 + ArmSides, A1, A0, A0 + ArmSides, A1 + ArmSides});
                }
        AV.SetNumZeroed(2 * ArmStrands * Per); AN.SetNumZeroed(AV.Num()); AUV.SetNumZeroed(AV.Num()); AC.SetNumZeroed(AV.Num()); AT.SetNum(AV.Num());
        for (int32 S = 0; S < 2 * ArmStrands; ++S) for (int32 K = 0; K < Per; ++K) { AC[S * Per + K] = (S % 3 == 0) ? Strand0 : (S % 3 == 1) ? Strand1 : Olive; AUV[S * Per + K] = FVector2D(float(K / ArmSides) / ArmRings * 4.f, float(K % ArmSides) / ArmSides); }
        Pose(0.f); ShapeArms();
        Arms->CreateMeshSection(0, AV, Tri, AN, AUV, AC, AT, false);
        if (PlantM) Arms->SetMaterial(0, PlantM);
        Arms->SetCollisionEnabled(ECollisionEnabled::NoCollision); Arms->SetCastShadow(true); Arms->RegisterComponent();
    }
    // ---- its bulk blocks him, low while it lies
    Body = NewObject<UCapsuleComponent>(this, TEXT("Body")); Body->SetupAttachment(GetRootComponent());
    Body->InitCapsuleSize(72.f, 80.f); Body->SetRelativeLocation(FVector(0, 0, 80.f)); Body->SetCollisionProfileName(TEXT("BlockAll")); Body->SetHiddenInGame(true); Body->RegisterComponent();
    // ---- its sounds
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true; Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(400.f, 0, 0);
    Attenuation->Attenuation.FalloffDistance = 2600.f;
    auto Load = [](const TCHAR* N) { return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), N, N)); };
    for (const TCHAR* N : {TEXT("SFX_FeyMoundStep_00"), TEXT("SFX_FeyMoundStep_01"), TEXT("SFX_FeyMoundStep_02")}) if (USoundBase* S = Load(N)) Steps.Add(S);
    RiseSound = Load(TEXT("SFX_FeyMoundRise")); LashSound = Load(TEXT("SFX_FeyMoundLash")); EngulfSound = Load(TEXT("SFX_FeyMoundEngulf")); SpitSound = Load(TEXT("SFX_FeyMoundSpit")); BreathSound = Load(TEXT("SFX_FeyMoundBreath"));
    Pose(0.f);
}

FVector AFeyMound::ShoulderAt(float Side) const
{
    return Torso ? Torso->GetRelativeTransform().TransformPosition(FVector(6.f, Side * 92.f, 44.f)) : FVector(0, Side * 92.f, 170.f);
}

void AFeyMound::Pose(float Dt)
{
    // The body: slumped and squat while it lies (Up 0), hunched upright as it stands; a sway and bob as it goes, a heave as
    // it squeezes what it holds.
    const float Walk = FMath::Sin(Gait), Bob = FMath::Abs(FMath::Cos(Gait));
    const float Z = FMath::Lerp(62.f, 132.f, Up) + 6.f * Bob * Up + 3.f * FMath::Sin(Clock * 1.1f + Phase);
    if (Torso)
    {
        Torso->SetRelativeLocation(FVector(4.f * Up, 0.f, Z));
        Torso->SetRelativeRotation(FRotator(FMath::Lerp(-30.f, -17.f, Up) + 4.f * Squeeze, 0.f, 5.f * Walk * Up));
        const float Sq = 1.f + .07f * Squeeze;
        Torso->SetRelativeScale3D(FMath::Lerp(FVector(1.08f, 1.12f, .7f), FVector(1.f), Up) * FVector(Sq, Sq, 1.f / Sq));
    }
    if (Head) Head->SetRelativeRotation(FRotator(FMath::Lerp(-28.f, 6.f, Up) + 6.f * FMath::Sin(Clock * .7f + Phase) * Up, 8.f * FMath::Sin(Clock * .5f), 0.f));
    for (int32 Lg = 0; Lg < 2; ++Lg)
        if (USceneComponent* L = Lg ? LegR : LegL)
        {
            const float Sw = (Lg ? -1.f : 1.f) * 20.f * Walk * Up;
            L->SetRelativeLocation(FVector(-4.f, (Lg ? -1.f : 1.f) * FMath::Lerp(52.f, 40.f, Up), FMath::Lerp(30.f, 64.f, Up) + 6.f * FMath::Max(0.f, (Lg ? -1.f : 1.f) * Walk) * Up));
            L->SetRelativeRotation(FRotator(Sw, 0.f, (Lg ? 1.f : -1.f) * 18.f * (1.f - Up)));
            L->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Lerp(.55f, 1.f, Up)));
        }
    if (Body) { Body->SetCapsuleHalfHeight(FMath::Lerp(70.f, 128.f, Up)); Body->SetRelativeLocation(FVector(0, 0, FMath::Lerp(70.f, 128.f, Up))); }
    if (Arms && Arms->GetNumSections() > 0) { ShapeArms(); Arms->UpdateMeshSection(0, AV, AN, AUV, AC, AT); }
}

void AFeyMound::ShapeArms()
{
    // Each arm: a curve from the shoulder to the hand bending at an elbow, three strands of vine twisted round it.
    for (int32 Arm = 0; Arm < 2; ++Arm)
    {
        const float Sd = Arm ? -1.f : 1.f;
        const FVector S = ShoulderAt(Sd), H = Hand[Arm], D = H - S; const float L = FMath::Max(40.f, static_cast<float>(D.Size()));
        const FVector Out(0.f, Sd, 0.f), Elbow = (Out * .8f + FVector(-.2f, 0.f, -.5f)).GetSafeNormal();
        const FVector P1 = S + Out * L * .3f + FVector(0, 0, -L * .1f), P2 = H - D.GetSafeNormal() * L * .3f + FVector(0, 0, L * .12f);
        FVector Pts[ArmRings];
        for (int32 I = 0; I < ArmRings; ++I)
        {
            const float T = float(I) / (ArmRings - 1), U = 1.f - T;
            Pts[I] = S * U * U * U + P1 * 3.f * U * U * T + P2 * 3.f * U * T * T + H * T * T * T + Elbow * (L * .14f * FMath::Sin(PI * T)) + FVector(0, 0, 4.f * FMath::Sin(Clock * 2.f + T * 4.f + Arm));
        }
        FVector Nrm = FVector::CrossProduct((Pts[1] - Pts[0]).GetSafeNormal(), FVector(.2f, .4f, .9f).GetSafeNormal()).GetSafeNormal(), Prev = (Pts[1] - Pts[0]).GetSafeNormal();
        for (int32 I = 0; I < ArmRings; ++I)
        {
            const FVector Tg = (Pts[FMath::Min(I + 1, ArmRings - 1)] - Pts[FMath::Max(I - 1, 0)]).GetSafeNormal();
            Nrm = FQuat::FindBetweenNormals(Prev, Tg).RotateVector(Nrm); Nrm = (Nrm - Tg * FVector::DotProduct(Nrm, Tg)).GetSafeNormal(); Prev = Tg;
            const FVector Bn = FVector::CrossProduct(Tg, Nrm); const float T = float(I) / (ArmRings - 1);
            for (int32 St = 0; St < ArmStrands; ++St)
            {
                const float Tw = 2 * PI * St / ArmStrands + T * 6.5f + Arm, Off = FMath::Lerp(15.f, 8.f, T), Rr = FMath::Lerp(13.f, 7.f, T) * (1.f + .15f * FMath::Sin(T * 17.f + St));
                const FVector C = Pts[I] + (Nrm * FMath::Cos(Tw) + Bn * FMath::Sin(Tw)) * Off;
                const int32 Base = (Arm * ArmStrands + St) * ArmRings * ArmSides + I * ArmSides;
                for (int32 J = 0; J < ArmSides; ++J)
                {
                    const float A = 2 * PI * J / ArmSides; const FVector Dd = Nrm * FMath::Cos(A) + Bn * FMath::Sin(A);
                    AV[Base + J] = C + Dd * Rr; AN[Base + J] = Dd; AT[Base + J] = FProcMeshTangent(Tg, false);
                }
            }
        }
        if (USceneComponent* Hc = Arm ? HandR : HandL)
        {
            const FVector Tg = (Pts[ArmRings - 1] - Pts[ArmRings - 3]).GetSafeNormal();
            Hc->SetRelativeLocationAndRotation(H, FRotationMatrix::MakeFromXZ(Tg, FVector::UpVector).Rotator());
        }
    }
}

bool AFeyMound::TendrilHits(const AChuckCharacter* Chuck) const
{
    if (!Chuck || Chuck->IsRolling()) return false;
    const FVector L = GetActorTransform().InverseTransformPosition(Chuck->GetActorLocation());
    const float Feet = L.Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if (Feet > 55.f) return false;   // (jumped over it)
    const float Sd = LashArm ? -1.f : 1.f; const FVector S = ShoulderAt(Sd), H = Hand[LashArm];
    for (int32 I = 0; I <= 10; ++I)
    {
        const FVector P = FMath::Lerp(S, H, .5f + .05f * I);
        if (FVector::Dist2D(P, L) < 48.f) return true;
    }
    return FVector::Dist2D(H + (H - S).GetSafeNormal2D() * 50.f, L) < 55.f;   // (and its claws)
}

void AFeyMound::Sound(USoundBase* S, float Volume)
{
    if (S) UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation() + FVector(0, 0, 120.f), Volume, FMath::FRandRange(.94f, 1.04f), 0.f, Attenuation);
}

void AFeyMound::Tick(float Dt)
{
    Super::Tick(Dt);
    Clock += Dt; StateT += Dt;
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    FVector Lc = FVector::ZeroVector; float Dist = 1e9f; bool bHere = false;
    if (Chuck)
    {
        Lc = FeyLocal(Chuck->GetActorLocation()); Dist = FVector::Dist2D(Lc, Pos);
        bHere = FeyMap::DistrictAt(Lc.X, Lc.Y) == District && FMath::Abs(Lc.Z - Pos.Z) < 400.f && Chuck->GetSanity() > 0;
    }
    const FVector ToLocal = Chuck ? GetActorTransform().InverseTransformPosition(Chuck->GetActorLocation()) : FVector::ZeroVector;
    auto Turn = [&](const FVector& At, float Rate)
    {
        const float Want = FMath::RadiansToDegrees(FMath::Atan2(At.Y - Pos.Y, At.X - Pos.X));
        Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, Want), -Rate * Dt, Rate * Dt);
        return FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, Want));
    };
    auto Step = [&](const FVector& At, float V)
    {
        const FVector Fwd = FRotator(0.f, Yaw, 0.f).Vector(); FVector N = Pos + Fwd * V * Dt;
        if (FeyMap::DistrictAt(N.X, N.Y) != District) return;
        N.Z = FeyMap::LandZ(District, N.X, N.Y); Moved += V * Dt; Gait += V * Dt / 55.f; Pos = N;
        const int32 S = FMath::FloorToInt(Gait / PI); if (S != StepCount) { StepCount = S; if (Steps.Num()) Sound(Steps[S % Steps.Num()], .8f); }
    };
    // the hands' rest: hanging low in front as it stands, lying on the ground beside it as it lies
    const FVector HangL(58.f, 104.f, 34.f + 8.f * FMath::Sin(Clock * 1.3f)), HangR(58.f, -104.f, 34.f + 8.f * FMath::Sin(Clock * 1.2f + 1.f));
    const FVector LieL(72.f, 118.f, 10.f), LieR(76.f, -112.f, 10.f);
    auto RestHands = [&](float K)
    {
        for (int32 A = 0; A < 2; ++A)
        {
            const FVector Want = FMath::Lerp(A ? LieR : LieL, A ? HangR : HangL, Up);
            Hand[A] = FMath::Lerp(Hand[A], Want, FMath::Clamp(K * Dt, 0.f, 1.f));
        }
    };
    const bool bCalm = AFeyLife::bCalm || bTestHold;
    switch (State)
    {
    case EState::Lying:
    {
        Up = FMath::Max(0.f, Up - Dt); RestHands(4.f);
        if (Clock > NextBreath) { NextBreath = Clock + FMath::FRandRange(5.f, 9.f); Sound(BreathSound, .7f); }
        if (!bCalm && bHere && Dist < Wake && !Chuck->IsLegHeld() && !Chuck->IsJellyHanging())
        { Go(EState::Rise); ++Rises; Sound(RiseSound, 1.f); UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_RISE dist=%.0f"), Dist); }
        break;
    }
    case EState::Rise:   // heaving itself up (1.5 s)
    {
        Up = Ease(StateT / 1.5f); RestHands(5.f); if (Chuck) Turn(Lc, 60.f);
        if (StateT >= 1.5f) Go(EState::Chase);
        break;
    }
    case EState::Chase:   // shambling after him
    {
        Up = 1.f; RestHands(5.f);
        if (bCalm || !bHere || Dist > Leash) { Go(EState::Return); ++GaveUp; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_GAVE_UP dist=%.0f"), Dist); break; }
        const float Off = Turn(Lc, 110.f);
        const float Feet = Lc.Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - Pos.Z;
        if (Dist < Grab + 30.f && Feet < 120.f && !Chuck->IsRolling() && !Chuck->IsLegHeld() && Chuck->BeginLegHeld(this))
        {
            Held = Chuck; SpitDir = FVector(FVector2D(Lc - Pos).GetSafeNormal(), 0.f); if (SpitDir.IsNearlyZero()) SpitDir = -FRotator(0.f, Yaw, 0.f).Vector();
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_GRAB dist=%.0f"), Dist); Go(EState::Engulf); break;
        }
        if (Dist < Reach && Off < 35.f && StateT > .6f) { LashArm = ToLocal.Y >= 0.f ? 0 : 1; Go(EState::Tell); break; }
        if (Dist > Grab && Off < 70.f) Step(Lc, Speed);
        break;
    }
    case EState::Tell:   // the arm drawn back and up (0.5 s)
    {
        if (Chuck) Turn(Lc, 80.f);
        const float Sd = LashArm ? -1.f : 1.f; const FVector Back(-30.f, Sd * 130.f, 200.f);
        Hand[LashArm] = FMath::Lerp(Hand[LashArm], Back, FMath::Clamp(8.f * Dt, 0.f, 1.f));
        Hand[1 - LashArm] = FMath::Lerp(Hand[1 - LashArm], LashArm ? HangL : HangR, FMath::Clamp(4.f * Dt, 0.f, 1.f));
        if (StateT >= .5f)
        {
            LashFrom = Hand[LashArm];
            FVector T = ToLocal; T.Z = 20.f; const FVector S = ShoulderAt(Sd); FVector2D Fl(T - S);
            if (Fl.Size() > Reach + 30.f) Fl = Fl.GetSafeNormal() * (Reach + 30.f);
            LashTo = FVector(S.X + Fl.X, S.Y + Fl.Y, 20.f) + FVector(FVector2D(T - S).GetSafeNormal() * 40.f, 0.f);   // (sweeping on a little past him)
            ++Lashes; Sound(LashSound, 1.f); Go(EState::Lash);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_LASH dist=%.0f arm=%d"), Dist, LashArm);
        }
        break;
    }
    case EState::Lash:   // the lash, low across the ground (0.3 s)
    {
        const float K = FMath::Clamp(StateT / .3f, 0.f, 1.f);
        Hand[LashArm] = FMath::Lerp(LashFrom, LashTo, K * K * (3.f - 2.f * K)) + FVector(0, 0, 60.f * FMath::Sin(PI * K) * (1.f - K));
        if (K > .35f && Chuck && !Held.IsValid() && TendrilHits(Chuck) && Chuck->BeginLegHeld(this))
        {
            Held = Chuck; ++LashHits; SpitDir = FVector(FVector2D(Lc - Pos).GetSafeNormal(), 0.f);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_LASH_HIT dist=%.0f"), Dist); Go(EState::Drag); break;
        }
        if (StateT >= .3f) Go(EState::Recover);
        break;
    }
    case EState::Drag:   // he is dragged in by the leg (0.8 s)
    {
        const FVector In(78.f, 0.f, 70.f);
        Hand[LashArm] = FMath::Lerp(LashTo, In, Ease(StateT / .8f));
        if (AChuckCharacter* H = Held.Get()) H->SetLegHold(GetActorTransform().TransformPosition(Hand[LashArm]), Yaw + 180.f, Dt);
        else { Go(EState::Recover); break; }
        if (StateT >= .8f) Go(EState::Engulf);
        break;
    }
    case EState::Engulf:   // pulled into its mass and hidden there; it heaves and squeezes (1.8 s)
    {
        AChuckCharacter* H = Held.Get(); if (!H) { Go(EState::Recover); break; }
        if (StateT <= Dt + 1e-4f)
        {
            H->SetSanity(FMath::Max(1, H->GetSanity() - 2));   // (2 points; never his last: the dense woods' rule)
            H->GetMesh()->SetVisibility(false, true); ++Engulfs; Sound(EngulfSound, 1.f);
            if (Body) Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_ENGULF sanity=%d"), H->GetSanity());
        }
        Squeeze = FMath::Sin(StateT * 9.f) * FMath::Sin(PI * FMath::Clamp(StateT / 1.8f, 0.f, 1.f));
        for (int32 A = 0; A < 2; ++A) Hand[A] = FMath::Lerp(Hand[A], FVector(46.f, A ? -46.f : 46.f, 110.f), FMath::Clamp(6.f * Dt, 0.f, 1.f));
        H->SetLegHold(Torso ? Torso->GetComponentLocation() : GetActorLocation() + FVector(0, 0, 120.f), Yaw, Dt);
        if (StateT >= 1.8f)
        {
            H->GetMesh()->SetVisibility(true, true);
            H->SetLegHold(GetActorTransform().TransformPosition(FVector(60.f, 0.f, 150.f)) + SpitDir * 90.f, Yaw, Dt);
            H->ThrowFromLegHold(SpitDir, 420.f, 300.f); Held.Reset(); ++Spits; Sound(SpitSound, 1.f); Squeeze = 0.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_MOUND_SPIT dir=%.2f,%.2f"), SpitDir.X, SpitDir.Y);
            Go(EState::Spit);
        }
        break;
    }
    case EState::Spit:   // the heave back (0.4 s)
    {
        Squeeze = -FMath::Sin(PI * FMath::Clamp(StateT / .4f, 0.f, 1.f)); RestHands(3.f);
        if (StateT >= .4f) { Squeeze = 0.f; Go(EState::Recover); }
        break;
    }
    case EState::Recover:   // standing a moment, the arm drawn back in
    {
        RestHands(4.f);
        if (StateT >= 1.1f) { if (Body) Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Go(EState::Chase); }
        break;
    }
    case EState::Return:   // back to its place
    {
        Up = 1.f; RestHands(4.f);
        if (!bCalm && bHere && Dist < Wake * .8f) { Go(EState::Chase); break; }
        const float Off = Turn(Home, 90.f);
        if (FVector::Dist2D(Pos, Home) < 40.f) { Go(EState::Settle); break; }
        if (Off < 60.f) Step(Home, 100.f);
        break;
    }
    case EState::Settle:   // lying down again, turned back the way it lay (1.5 s)
    {
        Up = 1.f - Ease(StateT / 1.5f); RestHands(3.f);
        Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, HomeYaw), -60.f * Dt, 60.f * Dt);
        if (StateT >= 1.5f) { Up = 0.f; Go(EState::Lying); }
        break;
    }
    }
    SetActorLocationAndRotation(FeyWorld(Pos), FRotator(0.f, Yaw, 0.f));
    Pose(Dt);
}
