// The dense woods' giant flytraps (Claude, 2026-11-28; 2026-11-29 the sideways ones, the bending vine and a finer look).
// See FeyFlytrap.h.
#include "FeyFlytrap.h"
#include "FeyMap.h"
#include "FeyMesh.h"
#include "FeyLife.h"
#include "FeywildSetting.h"
#include "ChuckCharacter.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

int32 AFeyFlytrap::Strikes = 0, AFeyFlytrap::Catches = 0, AFeyFlytrap::Spits = 0, AFeyFlytrap::Misses = 0, AFeyFlytrap::SideStrikes = 0;
bool AFeyFlytrap::bTestHold = false;

namespace
{
    TArray<TWeakObjectPtr<AFeyFlytrap>> GTraps;
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float EaseOutBack(float T) { T = FMath::Clamp(T, 0.f, 1.f); constexpr float C1 = 1.25f, C3 = C1 + 1.f; return 1.f + C3 * FMath::Pow(T - 1.f, 3.f) + C1 * FMath::Square(T - 1.f); }
    FColor Lin(float R, float G, float B) { return FLinearColor(R, G, B, 0.f).ToFColor(false); }
    FColor Mix(const FLinearColor& A, const FLinearColor& B, float K) { return FMath::Lerp(A, B, FMath::Clamp(K, 0.f, 1.f)).ToFColor(false); }
    // Vertex colours for M_FeyPlant (RGB albedo, A glow) and M_FeyRoot (R moss, G light).
    const FLinearColor OuterDeep(.05f, .17f, .03f, 0.f), OuterMid(.16f, .36f, .06f, 0.f), Blush(.42f, .12f, .05f, 0.f);
    const FLinearColor InnerDeep(.36f, .02f, .04f, 0.f), InnerPale(.72f, .2f, .14f, 0.f), Vein(.22f, .01f, .03f, 0.f), LipCol(.58f, .5f, .16f, 0.f);
    const FColor Tooth = Lin(.62f, .62f, .3f), ToothTip = Lin(.5f, .2f, .1f), Hair = Lin(.34f, .03f, .04f);
    const FLinearColor StemDark(.06f, .16f, .04f, 0.f), StemLight(.15f, .32f, .07f, 0.f);
    const FColor LeafCol = Lin(.12f, .3f, .05f), LeafDark = Lin(.07f, .19f, .03f);
    const FColor Wood = FLinearColor(.75f, 1.f, 0.f, 1.f).ToFColor(false);
    constexpr int32 VineRings = 30, VineSides = 9;
    constexpr int32 VineLeaves = 6, LeafU = 4, LeafJ = 3, LeafVerts = LeafU * LeafJ * 2;   // (small leaves along the vine, moving with it)
    const int32 LeafRing[VineLeaves] = {7, 11, 15, 18, 22, 25};
}

const TArray<TWeakObjectPtr<AFeyFlytrap>>& AFeyFlytrap::All() { return GTraps; }

AFeyFlytrap::AFeyFlytrap()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

AFeyFlytrap* AFeyFlytrap::Spawn(UWorld* World, int32 InDistrict, const FVector2D& InSpot, const FVector2D& InAlong, bool bInBeat, float InOffset, float InSide)
{
    if (!World) return nullptr;
    const float Z = FeyMap::LandZ(InDistrict, InSpot.X, InSpot.Y);
    FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AFeyFlytrap* T = World->SpawnActor<AFeyFlytrap>(FeyWorld(FVector(InSpot.X, InSpot.Y, Z)), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(InAlong.Y, InAlong.X)), 0.f), Sp);
    if (!T) return nullptr;
    T->District = InDistrict; T->Spot = FVector(InSpot.X, InSpot.Y, Z); T->Along = InAlong.GetSafeNormal(); T->bBeat = bInBeat; T->Offset = InOffset;
    T->Side = InSide > 0.f ? 1.f : InSide < 0.f ? -1.f : 0.f;
    T->Phase = FMath::Frac(InSpot.X * .0137f + InSpot.Y * .0071f) * 6.28f;
    T->Build();
    GTraps.Add(T);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP district=%s at=%.0f,%.0f beat=%d offset=%.2f side=%.0f"), FeyMap::District(InDistrict).Name, InSpot.X, InSpot.Y, bInBeat ? 1 : 0, InOffset, T->Side);
    return T;
}

void AFeyFlytrap::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Held.IsValid() && Held->IsLegHeld()) Held->ThrowFromLegHold(FVector(Along * SpitSign, 0.f), 200.f, 150.f);
    GTraps.RemoveAll([this](const TWeakObjectPtr<AFeyFlytrap>& P) { return !P.IsValid() || P.Get() == this; });
    Super::EndPlay(Reason);
}

void AFeyFlytrap::Build()
{
    UMaterialInterface* Plant = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyPlant.M_FeyPlant"));
    UMaterialInterface* Root = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyRoot.M_FeyRoot"));
    UMaterialInstanceDynamic* Still = Plant ? UMaterialInstanceDynamic::Create(Plant, this) : nullptr;   // (it moves by its parts, not by the kit's sway)
    if (Still) Still->SetScalarParameterValue(TEXT("Sway"), 0.f);
    UMaterialInterface* PlantM = Still ? Still : Plant;
    auto Make = [&](const TCHAR* Name, USceneComponent* Parent, FMapSurf& S, UMaterialInterface* M, bool bShadow)
    {
        auto* Pm = NewObject<UProceduralMeshComponent>(this, Name); Pm->SetupAttachment(Parent); Pm->bUseAsyncCooking = false;
        Pm->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
        if (M) Pm->SetMaterial(0, M);
        Pm->SetCollisionEnabled(ECollisionEnabled::NoCollision); Pm->SetCastShadow(bShadow); Pm->RegisterComponent();
        return Pm;
    };
    FRandomStream R(int32(Spot.X * 7.f + Spot.Y));
    // A leaf: a pointed blade from P0 along Dir, curling up toward Hint's side, both faces.
    auto Leaf = [&](FMapSurf& Sf, const FVector& P0, const FVector& Dir, const FVector& Hint, float Len, float Wd, const FColor& Col)
    {
        FVector Sd = FVector::CrossProduct(Hint, Dir).GetSafeNormal(); if (Sd.IsNearlyZero()) Sd = FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal();
        const FVector Nn = FVector::CrossProduct(Sd, Dir).GetSafeNormal();
        for (const float F : {1.f, -1.f})
        {
            const int32 B = Sf.V.Num();
            for (int32 U = 0; U <= 4; ++U) for (int32 J = 0; J <= 2; ++J)
            { const float Uf = U / 4.f, W = Wd * FMath::Sin(PI * FMath::Max(Uf, .08f)) * (J - 1.f); Sf.Vert(P0 + Dir * (Uf * Len) + Sd * W + Nn * (F * .2f + .12f * Len * Uf * Uf + .06f * FMath::Abs(W)), Nn * F, FVector2D(Uf, J * .5f), Col); }
            for (int32 U = 0; U < 4; ++U) for (int32 J = 0; J < 2; ++J) { const int32 Q = B + U * 3 + J; if (F > 0.f) Sf.Quad(Q, Q + 1, Q + 4, Q + 3); else Sf.Quad(Q, Q + 3, Q + 4, Q + 1); }
        }
    };
    if (Side == 0.f)
    {
        // The great bough across the path, out of the woods either side, mossed; leaves and moss hanging by the vine's root.
        FMapSurf B, L;
        // (2026-12-01) In the maze it spans one corridor, its ends buried in the hedges either side (they are 8.4 m high).
        const float Span = District == FeyMap::Maze ? 245.f / 760.f : 1.f;
        const FVector Pts[] = {FVector(-40.f, -760.f * Span, BoughZ - 70.f * Span), FVector(-20.f, -380.f * Span, BoughZ - 10.f), FVector(10.f, 0.f, BoughZ + 20.f), FVector(-15.f, 380.f * Span, BoughZ - 15.f), FVector(-35.f, 760.f * Span, BoughZ - 80.f * Span)};
        B.Pipe(Pts, 48.f, 34.f, 12, 3, Wood, R.FRand() * 9.f);
        Bough = Make(TEXT("Bough"), GetRootComponent(), B, Root, true);
        for (int32 K = 0; K < 14; ++K)
        {
            const float A = R.FRandRange(0.f, 2 * PI); const FVector Bs(10.f + 30.f * FMath::Cos(A), 30.f * FMath::Sin(A), BoughZ - 18.f);
            Leaf(L, Bs, FVector(FMath::Cos(A) * .6f, FMath::Sin(A) * .6f, -.8f).GetSafeNormal(), FVector::UpVector, R.FRandRange(40.f, 70.f), R.FRandRange(9.f, 14.f), R.FRand() < .4f ? LeafDark : LeafCol);
        }
        Make(TEXT("BoughLeaves"), GetRootComponent(), L, PlantM, false);
        Anchor = FVector(10.f, 0.f, BoughZ - 12.f);
    }
    else
    {
        // Its root out in the undergrowth: a mound of mossy roots it rises from, big leaves round it hiding where it lies.
        Anchor = FVector(0.f, Side * SideOut, 30.f);
        FMapSurf B, L;
        for (int32 K = 0; K < 5; ++K)
        {
            const float A = 2 * PI * K / 5.f + R.FRandRange(-.3f, .3f); const FVector Dd(FMath::Cos(A), FMath::Sin(A), 0.f);
            const FVector Rt[] = {Anchor + FVector(0, 0, 8.f), Anchor + Dd * 45.f + FVector(0, 0, 16.f), Anchor + Dd * 95.f + FVector(0, 0, -2.f), Anchor + Dd * 130.f + FVector(0, 0, -20.f)};
            B.Pipe(Rt, R.FRandRange(13.f, 17.f), 5.f, 9, 3, Wood, R.FRand() * 9.f);
        }
        Bough = Make(TEXT("Mound"), GetRootComponent(), B, Root, true);
        for (int32 K = 0; K < 22; ++K)
        {
            const float A = R.FRandRange(0.f, 2 * PI), Rr = R.FRandRange(20.f, 110.f);
            const FVector Bs = Anchor + FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, -22.f);
            // (none leaning far out over the path, so they hide the pile, not the strike)
            FVector Dd(FMath::Cos(A) * .55f, FMath::Sin(A) * .55f, R.FRandRange(.6f, 1.1f)); if (Dd.Y * Side < -.2f) Dd.Y *= .3f;
            Leaf(L, Bs, Dd.GetSafeNormal(), FVector::UpVector, R.FRandRange(70.f, 120.f), R.FRandRange(14.f, 24.f), R.FRand() < .45f ? LeafDark : LeafCol);
        }
        Make(TEXT("MoundLeaves"), GetRootComponent(), L, PlantM, false);
    }
    // The vine: a tube of fixed topology, its rings placed each frame along the curve (ShapeVine).
    {
        Vine = NewObject<UProceduralMeshComponent>(this, TEXT("Vine")); Vine->SetupAttachment(GetRootComponent()); Vine->bUseAsyncCooking = false;
        TArray<int32> Tri;
        for (int32 I = 0; I + 1 < VineRings; ++I)
            for (int32 J = 0; J < VineSides; ++J)
            {
                const int32 A0 = I * VineSides + J, A1 = I * VineSides + (J + 1) % VineSides;
                Tri.Append({A0, A1 + VineSides, A1, A0, A0 + VineSides, A1 + VineSides});
            }
        const int32 TubeN = VineRings * VineSides;
        for (int32 L = 0; L < VineLeaves; ++L)
            for (int32 F = 0; F < 2; ++F)
            {
                const int32 B = TubeN + L * LeafVerts + F * LeafU * LeafJ;
                for (int32 U = 0; U + 1 < LeafU; ++U)
                    for (int32 J = 0; J + 1 < LeafJ; ++J)
                    {
                        const int32 Q = B + U * LeafJ + J;
                        if (F == 0) Tri.Append({Q, Q + 1, Q + LeafJ + 1, Q, Q + LeafJ + 1, Q + LeafJ}); else Tri.Append({Q, Q + LeafJ + 1, Q + 1, Q, Q + LeafJ, Q + LeafJ + 1});
                    }
            }
        VV.SetNumZeroed(TubeN + VineLeaves * LeafVerts); VN.SetNumZeroed(VV.Num()); VUV.SetNumZeroed(VV.Num()); VC.SetNumZeroed(VV.Num()); VT.SetNum(VV.Num());
        for (int32 I = 0; I < VineRings; ++I)
            for (int32 J = 0; J < VineSides; ++J)
            {
                // mottled: darker streaks running along it, lighter toward the head, a little red at the root
                const float T = float(I) / (VineRings - 1), Ang = 2 * PI * J / VineSides;
                const float Mot = FMath::PerlinNoise2D(FVector2D(T * 9.f + Phase, FMath::Cos(Ang) * 1.7f + FMath::Sin(Ang) * .9f)) * .5f + .5f;
                const FLinearColor Base = FMath::Lerp(StemDark, StemLight, .25f + .45f * T + .35f * Mot);
                VC[I * VineSides + J] = FMath::Lerp(Base, FLinearColor(.22f, .08f, .04f, 0.f), FMath::Clamp(.35f - T, 0.f, .35f) * (.5f + Mot)).ToFColor(false);
                VUV[I * VineSides + J] = FVector2D(T * 6.f, float(J) / VineSides);
            }
        for (int32 K = TubeN; K < VV.Num(); ++K) VC[K] = ((K - TubeN) / LeafVerts) % 2 ? LeafDark : LeafCol;
        HeadAt = Side == 0.f ? FVector(0, 0, RestZ) : FVector(0.f, Side * (SideOut - 110.f), 120.f);
        Mouth = Side == 0.f ? FVector(0, 0, -1) : FVector(0.f, -Side, .45f).GetSafeNormal();
        ShapeVine();
        Vine->CreateMeshSection(0, VV, Tri, VN, VUV, VC, VT, false);
        if (PlantM) Vine->SetMaterial(0, PlantM);
        Vine->SetCollisionEnabled(ECollisionEnabled::NoCollision); Vine->SetCastShadow(true); Vine->RegisterComponent();
    }
    Head = NewObject<USceneComponent>(this, TEXT("Head")); Head->SetupAttachment(GetRootComponent()); Head->RegisterComponent();
    // Its calyx (a fat knob where the vine meets the hinge, toward +Z, the mouth toward -Z) and its collar of leaves.
    {
        FMapSurf C; const FVector2D Prof[] = {{.5f, 40.f}, {16.f, 36.f}, {27.f, 22.f}, {31.f, 8.f}, {26.f, -4.f}, {14.f, -10.f}, {.5f, -12.f}};
        C.LatheSmooth(FVector::ZeroVector, Prof, 40, Mix(StemDark, StemLight, .6f));   // (2026-12-02, the user: smooth, not polygonal)
        for (int32 K = 0; K < 7; ++K)
        {
            const float A = 2 * PI * K / 7.f + R.FRandRange(-.2f, .2f); const FVector Dd(FMath::Cos(A), FMath::Sin(A), 0.f);
            // (2026-11-29: up along the vine, clear of the jaws; out to the side they showed through the mouth)
            Leaf(C, Dd * 15.f + FVector(0, 0, 28.f), (Dd * .32f + FVector(0, 0, .95f)).GetSafeNormal(), Dd, R.FRandRange(30.f, 42.f), R.FRandRange(8.f, 11.f), K % 2 ? LeafDark : LeafCol);
        }
        Make(TEXT("Calyx"), Head, C, PlantM, true);
    }
    // A jaw: hinged along X at the head, hanging toward -Z, bulging out to Side (+1 +Y), its rim in the plane Y = 0 (where the
    // two meet when it shuts): kidney-shaped, deep green at the hinge, lighter toward the rim and blushing red there; within,
    // deep red at the hinge to pale red at the rim, darker veins fanning out; a yellow-green lip; long curved teeth round the
    // rim, a little across toward the other jaw (they interlace when it shuts); trigger hairs inside.
    auto Jaw = [&](float JSide) -> UProceduralMeshComponent*
    {
        FMapSurf J; constexpr int32 Nt = 30, Ns = 13;
        auto P = [&](float T, float S)
        {
            const float Kid = 1.f + .12f * FMath::Sin(T * 2.f) * S;   // (a little fuller either side of the middle)
            return FVector(JawW * FMath::Cos(T) * (1.f + .06f * S), JSide * Bulge * FMath::Sin(T) * FMath::Sin(PI * S) * Kid * (1.f + .1f * S), -JawL * FMath::Sin(T) * S * Kid);
        };
        auto Nrm = [&](float T, float S)
        {
            const float E = .01f; const FVector Dt = P(FMath::Min(T + E, PI), S) - P(FMath::Max(T - E, 0.f), S), Ds = P(T, FMath::Min(S + E, 1.f)) - P(T, FMath::Max(S - E, 0.f));
            FVector N = FVector::CrossProduct(Dt, Ds).GetSafeNormal(); if (N.Y * JSide < 0.f) N = -N; return N;
        };
        for (int32 Layer = 0; Layer < 2; ++Layer)   // 0 the outside, 1 the inside (3 cm in, facing in)
        {
            const int32 Base = J.V.Num();
            for (int32 I = 0; I <= Nt; ++I)
                for (int32 K = 0; K <= Ns; ++K)
                {
                    const float T = PI * I / Nt, S = float(K) / Ns; const FVector N = Nrm(FMath::Clamp(T, .02f, PI - .02f), FMath::Clamp(S, .02f, .98f));
                    FColor Col;
                    if (Layer == 0) Col = S > .94f ? LipCol.ToFColor(false) : Mix(Mix(OuterDeep, OuterMid, S * 1.4f), Blush, (S - .6f) * 2.2f);
                    else
                    {
                        const float Vn = FMath::Pow(FMath::Abs(FMath::Sin(T * 9.f + FMath::Sin(S * 5.f) * .6f)), 14.f) * FMath::Clamp(S * 2.f - .2f, 0.f, 1.f);
                        Col = S > .92f ? LipCol.ToFColor(false) : Mix(FMath::Lerp(InnerDeep, InnerPale, S * .9f), Vein, Vn * .8f);
                    }
                    J.Vert(P(T, S) - (Layer ? N * 3.f : FVector::ZeroVector), Layer ? -N : N, FVector2D(float(I) / Nt, S), Col);
                }
            for (int32 I = 0; I < Nt; ++I)
                for (int32 K = 0; K < Ns; ++K)
                {
                    const int32 A = Base + I * (Ns + 1) + K, B = A + Ns + 1;
                    const FVector Want = Layer ? -Nrm(PI * (I + .5f) / Nt, (K + .5f) / Ns) : Nrm(PI * (I + .5f) / Nt, (K + .5f) / Ns);
                    J.TriFacing(A, B, B + 1, Want); J.TriFacing(A, B + 1, A + 1, Want);
                }
        }
        // a tapering curved spike as a little tube along three points
        auto Curved = [&](const FVector& Bs, const FVector& D1, const FVector& D2, float Len, float Rad, const FColor& C0, const FColor& C1)
        {
            const FVector Pts[] = {Bs, Bs + D1 * Len * .5f, Bs + D1 * Len * .5f + D2 * Len * .5f};
            const int32 Base = J.V.Num(); constexpr int32 Sides = 4, Rings = 3;
            FVector Ref = FVector::UpVector;
            for (int32 I = 0; I < Rings; ++I)
            {
                const FVector Tg = (Pts[FMath::Min(I + 1, 2)] - Pts[FMath::Max(I - 1, 0)]).GetSafeNormal();
                if (FMath::Abs(FVector::DotProduct(Tg, Ref)) > .9f) Ref = FVector::ForwardVector;
                const FVector Ax = FVector::CrossProduct(Tg, Ref).GetSafeNormal(), Ay = FVector::CrossProduct(Ax, Tg);
                const float Rr = Rad * (I == 0 ? 1.f : I == 1 ? .55f : .05f);
                for (int32 K = 0; K < Sides; ++K) { const float A = 2 * PI * K / Sides; const FVector D = Ax * FMath::Cos(A) + Ay * FMath::Sin(A); J.Vert(Pts[I] + D * Rr, D, FVector2D(0, 0), I == 2 ? C1 : C0); }
            }
            for (int32 I = 0; I + 1 < Rings; ++I)
                for (int32 K = 0; K < Sides; ++K)
                {
                    const int32 A0 = Base + I * Sides + K, A1 = Base + I * Sides + (K + 1) % Sides;
                    const FVector Out = (J.V[A0] + J.V[A1 + Sides]) * .5f - (Pts[I] + Pts[I + 1]) * .5f;
                    J.TriFacing(A0, A1, A1 + Sides, Out); J.TriFacing(A0, A1 + Sides, A0 + Sides, Out);
                }
        };
        for (int32 I = 1; I < 23; ++I)
        {
            const float T = PI * (.03f + .94f * I / 23.f); const FVector Rim = P(T, 1.f);
            const FVector Tan(-JawW * FMath::Sin(T), 0.f, -JawL * FMath::Cos(T)); FVector Out = FVector::CrossProduct(Tan, FVector(0, 1, 0)).GetSafeNormal();
            if (FVector::DotProduct(Out, Rim - FVector(0, 0, -JawL * .35f)) < 0.f) Out = -Out;
            const FVector Across(0, -JSide, 0);
            const float Len = R.FRandRange(30.f, 44.f) * (.75f + .25f * FMath::Sin(T));
            Curved(Rim, (Out + Across * .15f).GetSafeNormal(), (Out * .6f + Across * .8f).GetSafeNormal(), Len, 2.8f, Tooth, ToothTip);
        }
        for (const FVector2D& Ts : {FVector2D(PI * .38f, .45f), FVector2D(PI * .62f, .5f), FVector2D(PI * .5f, .3f)})
        { const FVector N = Nrm(Ts.X, Ts.Y); Curved(P(Ts.X, Ts.Y) - N * 3.f, -N, (-N + FVector(0, 0, -.5f)).GetSafeNormal(), 15.f, 1.3f, Hair, Hair); }
        return Make(JSide > 0.f ? TEXT("JawR") : TEXT("JawL"), Head, J, PlantM, true);
    };
    LobeR = Jaw(1.f); LobeL = Jaw(-1.f);
    Attenuation = NewObject<USoundAttenuation>(this);
    Attenuation->Attenuation.bAttenuate = true; Attenuation->Attenuation.bSpatialize = true;
    Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Attenuation->Attenuation.AttenuationShapeExtents = FVector(300.f, 0, 0);
    Attenuation->Attenuation.FalloffDistance = 2400.f;
    for (int32 I = 0; I < 2; ++I)
    {
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_FeyTrapCreak_%02d.SFX_FeyTrapCreak_%02d"), I, I))) Creaks.Add(S);
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_FeyTrapSnap_%02d.SFX_FeyTrapSnap_%02d"), I, I))) Snaps.Add(S);
    }
    HoldSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FeyTrapHold.SFX_FeyTrapHold"));
    SpitSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FeyTrapSpit.SFX_FeyTrapSpit"));
    PrevBeat = FMath::Fmod(Offset, Period);
    Pose(Angle);
}

void AFeyFlytrap::ShapeVine()
{
    // From its root to the calyx: a cubic leaving the root its own way and arriving along the mouth's, with bends on it that
    // go from the drawn-back shape (the hanging one's lazy S; the sideways one's loose pile, lying on the ground) to the
    // struck one's few soft bends, the head's end first (Ext), and a ripple running down it as it moves (Wave).
    const FVector E = HeadAt - Mouth * 30.f, A = Anchor;
    const float Span = FMath::Max(60.f, static_cast<float>(FVector::Dist(A, E)));
    // (2026-11-29: the sideways one rises out of its mound leaning toward the path already, so it never kinks there)
    const FVector D0 = Side == 0.f ? FVector(0, 0, -1) : FVector(0.f, -Side * .75f, .66f).GetSafeNormal();
    const FVector P1 = A + D0 * Span * (Side == 0.f ? .35f : .45f), P2 = E - Mouth * Span * .35f;
    const FVector Lat = Side == 0.f ? FVector(0, 1, 0) : FVector(1, 0, 0);   // (sideways to the vine: across a hanging one, along the path for a sideways one)
    TArray<FVector> Pts; Pts.SetNum(VineRings);
    for (int32 I = 0; I < VineRings; ++I)
    {
        const float T = float(I) / (VineRings - 1), U = 1.f - T, Env = FMath::Sin(PI * T);
        FVector P = A * U * U * U + P1 * 3.f * U * U * T + P2 * 3.f * U * T * T + E * T * T * T;
        const float B = Ease(Ext * 1.4f - .4f * (1.f - T));
        FVector Rest, Struck;
        if (Side == 0.f)
        {
            const float Sw = 10.f * FMath::Sin(Clock * .7f + Phase);
            Rest = Lat * ((34.f + Sw) * FMath::Sin(1.5f * PI * T + Phase) * Env) + FVector(18.f * FMath::Sin(2.f * PI * T + Phase), 0, 0) * Env;
            Struck = Lat * (22.f * FMath::Sin(2.2f * PI * T + Phase * 1.7f) * Env) + FVector(10.f * FMath::Sin(3.f * PI * T), 0, 0) * Env;
        }
        else
        {
            const float Br = 6.f * FMath::Sin(Clock * 1.3f + Phase + T * 3.f);   // (breathing in its pile)
            Rest = FVector(55.f * FMath::Sin(2.6f * PI * T + Phase) * Env + Br, Side * 32.f * FMath::Sin(1.7f * PI * T + Phase * 1.3f) * Env, 24.f * FMath::Sin(3.f * PI * T + Phase) * Env);
            Struck = FVector(20.f * FMath::Sin(2.6f * PI * T + Phase) * Env * (1.f - .6f * T), 0.f, 14.f * FMath::Sin(2.f * PI * T + Phase * .7f) * Env + 12.f * Env);
        }
        P += FMath::Lerp(Rest, Struck, B);
        P += Lat * (11.f * FMath::Sin(9.f * T - Wave) * Env * FMath::Clamp(4.f * Ext * (1.f - Ext) + (State == EState::Drop ? .6f : 0.f), 0.f, 1.f));
        if (Side != 0.f)   // (it lies on the ground, never under it: the land under each part of it, its radius clear)
        {
            const FVector W = Spot + FQuat(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)), 0.f)).RotateVector(P);
            P.Z = FMath::Max(P.Z, FeyMap::LandZ(District, W.X, W.Y) - Spot.Z + 17.f);
        }
        Pts[I] = P;
    }
    // Rings by parallel transport (no twist popping between frames), thicker at the root, a little knotted.
    FVector Nrm0 = FVector::CrossProduct((Pts[1] - Pts[0]).GetSafeNormal(), FVector(0.3f, 0.5f, 0.8f).GetSafeNormal()).GetSafeNormal();
    FVector PrevTg = (Pts[1] - Pts[0]).GetSafeNormal();
    const float R0 = Side == 0.f ? 19.f : 15.f, R1 = Side == 0.f ? 13.f : 11.f;
    for (int32 I = 0; I < VineRings; ++I)
    {
        const FVector Tg = (Pts[FMath::Min(I + 1, VineRings - 1)] - Pts[FMath::Max(I - 1, 0)]).GetSafeNormal();
        const FQuat Q = FQuat::FindBetweenNormals(PrevTg, Tg); Nrm0 = Q.RotateVector(Nrm0); Nrm0 = (Nrm0 - Tg * FVector::DotProduct(Nrm0, Tg)).GetSafeNormal(); PrevTg = Tg;
        const FVector Bn = FVector::CrossProduct(Tg, Nrm0);
        const float T = float(I) / (VineRings - 1), Rr = FMath::Lerp(R0, R1, T) * (1.f + .09f * FMath::Sin(T * 23.f + Phase)) * (I == 0 ? .9f : 1.f);
        for (int32 J = 0; J < VineSides; ++J)
        {
            const float Aa = 2 * PI * J / VineSides; const FVector D = Nrm0 * FMath::Cos(Aa) + Bn * FMath::Sin(Aa);
            VV[I * VineSides + J] = Pts[I] + D * Rr; VN[I * VineSides + J] = D; VT[I * VineSides + J] = FProcMeshTangent(Tg, false);
        }
        for (int32 L = 0; L < VineLeaves; ++L)
        {
            if (LeafRing[L] != I) continue;
            // out of the vine's side (alternate sides), leaning toward the head, curling a little
            const float Ang = L * 2.4f + Phase; const FVector Out = (Nrm0 * FMath::Cos(Ang) + Bn * FMath::Sin(Ang)).GetSafeNormal();
            const FVector Dir = (Out * .75f + Tg * .65f).GetSafeNormal(), Wd = FVector::CrossProduct(Dir, Out).GetSafeNormal(), Nn = FVector::CrossProduct(Wd, Dir).GetSafeNormal();
            const float Len = 26.f + 6.f * (L % 3), Half = 6.5f;
            const FVector Base = Pts[I] + Out * Rr * .8f;
            for (int32 F = 0; F < 2; ++F)
                for (int32 U = 0; U < LeafU; ++U)
                    for (int32 J = 0; J < LeafJ; ++J)
                    {
                        const float Uf = float(U) / (LeafU - 1), W = Half * FMath::Sin(PI * FMath::Max(Uf, .1f)) * (J - 1.f);
                        const int32 K = VineRings * VineSides + L * LeafVerts + F * LeafU * LeafJ + U * LeafJ + J;
                        VV[K] = Base + Dir * (Uf * Len) + Wd * W + Nn * (.25f * Len * Uf * Uf + (F ? -.2f : .2f)); VN[K] = F ? -Nn : Nn; VT[K] = FProcMeshTangent(Dir, false);
                    }
        }
    }
}

void AFeyFlytrap::Pose(float A)
{
    Angle = A;
    // (2026-11-29) Nothing of it under the ground: the jaws' rims and teeth, posed as they are now, are checked against the
    // land under them and the head is lifted by whatever is short.
    {
        const FQuat Hq = FRotationMatrix::MakeFromXZ(FVector(1, 0, 0), -Mouth).ToQuat(), Rq(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)), 0.f));
        const float Rad = FMath::DegreesToRadians(A); float Short = 0.f;
        for (const float Js : {1.f, -1.f})
        {
            const FQuat Lq(FVector::ForwardVector, Js * Rad);
            for (const float T : {.12f, .3f, .5f, .7f, .88f})
                for (const float S : {.5f, 1.f})
                {
                    const float Tr = PI * T, Reach = S < 1.f ? JawL : JawL + 36.f;   // (the teeth stand out past the rim)
                    const FVector Lp(JawW * FMath::Cos(Tr), Js * Bulge * 1.15f * FMath::Sin(Tr) * FMath::Sin(PI * S), -Reach * FMath::Sin(Tr) * S);
                    const FVector Loc = HeadAt + Hq.RotateVector(Lq.RotateVector(Lp));
                    const FVector W = Spot + Rq.RotateVector(Loc);
                    const float Gz = FeyMap::LandZ(District, W.X, W.Y) + 6.f;
                    Short = FMath::Max(Short, Gz - W.Z);
                }
        }
        if (Short > 0.f) { HeadAt.Z += Short; HeadZ = HeadAt.Z; }
    }
    if (Head)
    {
        Head->SetRelativeLocation(HeadAt);
        Head->SetRelativeRotation(FRotationMatrix::MakeFromXZ(FVector(1, 0, 0), -Mouth).ToQuat());
    }
    const float Rad = FMath::DegreesToRadians(A);
    if (LobeR) LobeR->SetRelativeRotation(FQuat(FVector::ForwardVector, Rad));
    if (LobeL) LobeL->SetRelativeRotation(FQuat(FVector::ForwardVector, -Rad));
    if (Vine && Vine->GetNumSections() > 0) { ShapeVine(); Vine->UpdateMeshSection(0, VV, VN, VUV, VC, VT); }
}

const TCHAR* AFeyFlytrap::GetStateName() const
{
    switch (State) { case EState::Gape: return TEXT("Gape"); case EState::Drop: return TEXT("Drop"); case EState::Shut: return TEXT("Shut"); case EState::Hold: return TEXT("Hold"); case EState::Spit: return TEXT("Spit"); case EState::Rise: return TEXT("Rise"); default: return TEXT("Idle"); }
}

float AFeyFlytrap::GetBeatIn() const { return bBeat ? Period - FMath::Fmod(Clock + Offset, Period) : -1.f; }

bool AFeyFlytrap::InJaws(const AChuckCharacter* Chuck) const
{
    const FVector L = FeyLocal(Chuck->GetActorLocation());
    const FVector2D D = FVector2D(L) - FVector2D(Spot), Perp(-Along.Y, Along.X);
    const float A = FVector2D::DotProduct(D, Along), P = FVector2D::DotProduct(D, Perp);
    const float Feet = L.Z - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - Spot.Z;
    if (Side != 0.f) return FMath::Abs(A) < JawW + 12.f && FMath::Abs(P - Aim) < 100.f && Feet < 72.f;   // (a jump over its strike clears it)
    return FMath::Abs(A) < JawW + 12.f && FMath::Abs(P) < 95.f && Feet < 130.f;
}

void AFeyFlytrap::Sound(USoundBase* S, float Volume)
{
    if (S && Head) UGameplayStatics::PlaySoundAtLocation(this, S, Head->GetComponentLocation(), Volume, FMath::FRandRange(.94f, 1.05f), 0.f, Attenuation);
}

void AFeyFlytrap::Tick(float Dt)
{
    Super::Tick(Dt);
    Clock += Dt; StateT += Dt; Cool -= Dt; Wave += Dt * (State == EState::Drop || State == EState::Rise ? 26.f : 4.f);
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    auto Go = [&](EState S) { State = S; StateT = 0.f; From = HeadZ; FromAngle = Angle; FromExt = Ext; FromHead = HeadAt; FromMouth = Mouth; };
    const FVector2D Perp(-Along.Y, Along.X);
    auto Rel = [&](float& OutA, float& OutP, float& OutZ)
    {
        if (!Chuck) { OutA = OutP = OutZ = 1e9f; return; }
        const FVector L = FeyLocal(Chuck->GetActorLocation()); const FVector2D D = FVector2D(L) - FVector2D(Spot);
        OutA = FVector2D::DotProduct(D, Along); OutP = FVector2D::DotProduct(D, Perp); OutZ = L.Z - Spot.Z;
    };
    auto CameFrom = [&]()   // (+1: he came from ahead along the path, so he is spat back that way)
    {
        if (!Chuck) return 1.f;
        const FVector2D V(Chuck->GetVelocity()); const float Va = FVector2D::DotProduct(V, Along);
        if (FMath::Abs(Va) > 60.f) return Va > 0.f ? -1.f : 1.f;
        float A, P, Z; Rel(A, P, Z);
        return A >= 0.f ? 1.f : -1.f;
    };
    // (the sideways one's head: drawn back in its pile, reared to strike, struck at Aim across the path, lifted with him)
    const FVector RestP(12.f * FMath::Sin(Clock * .9f + Phase), Side * (SideOut - 110.f) + 8.f * FMath::Sin(Clock * .6f + Phase), 120.f + 10.f * FMath::Sin(Clock * 1.1f + Phase));
    // (2026-11-29, the user: never into the ground) It rears up high, lunges out and bites down onto him at about 45 degrees
    // (its jaws then open up and back, not down into the path); Pose keeps every jaw and tooth above the ground besides.
    const FVector MouthStrike = FVector(0.f, -Side * .72f, -.7f).GetSafeNormal();
    const FVector RearP(0.f, Side * (SideOut - 70.f), 190.f), StrikeP = FVector(0.f, Aim, 38.f) - MouthStrike * JawL * .55f, HoldP = StrikeP + FVector(0.f, Side * 70.f, 140.f);
    const FVector MouthRest = FVector(0.f, -Side, .45f).GetSafeNormal(), MouthRear = FVector(0.f, -Side * .8f, .55f).GetSafeNormal();
    auto SidePose = [&](const FVector& Back, const FVector& MBack, float K, float JawA)
    {
        HeadAt = FMath::Lerp(Back, StrikeP, K); Mouth = (MBack * (1.f - FMath::Clamp(K, 0.f, 1.f)) + MouthStrike * FMath::Clamp(K, 0.f, 1.f)).GetSafeNormal(); Ext = FMath::Clamp(K, 0.f, 1.05f); HeadZ = HeadAt.Z; Pose(JawA);
    };
    auto HangPose = [&](float Z, float JawA)
    {
        HeadZ = Z; HeadAt = FVector(0.f, 0.f, Z); Mouth = FVector(.06f * FMath::Sin(Clock * .5f + Phase), .08f * FMath::Sin(Clock * .8f + Phase), -1.f).GetSafeNormal();
        Ext = FMath::Clamp((RestZ - Z) / (RestZ - JawL - 8.f), 0.f, 1.f); Pose(JawA);
    };
    switch (State)
    {
    case EState::Idle:
    {
        const float Beat = FMath::Fmod(Clock + Offset, Period); const bool bOnBeat = Beat < PrevBeat; PrevBeat = Beat;
        bool bGo = false;
        if (!bTestHold && !AFeyLife::bCalm)   // (the route walker passes by them calmed)
        {
            if (bBeat) bGo = bOnBeat;
            else if (Chuck && Cool <= 0.f && !Chuck->IsJellyHanging())
            {
                float A, P, Z; Rel(A, P, Z);
                bGo = Side == 0.f ? FVector2D(A, P).Size() < Tell && Z < 260.f : FMath::Abs(A) < SideTell && P * Side < SideOut - 60.f && P * Side > -320.f && Z < 260.f;
            }
        }
        if (Side == 0.f) HangPose(RestZ + 22.f * FMath::Sin(Clock * .8f + Phase), 28.f + 5.f * FMath::Sin(Clock * 1.1f + Phase));
        else SidePose(RestP, MouthRest, 0.f, 22.f + 6.f * FMath::Sin(Clock * 1.3f + Phase));
        if (bGo) { SpitSign = CameFrom(); Go(EState::Gape); if (Creaks.Num()) Sound(Creaks[FMath::RandRange(0, Creaks.Num() - 1)], .9f); }
        return;
    }
    case EState::Gape:   // the tell: its jaws wide, the head drawn up (or reared back) a little (0.6 s; the sideways one 0.45 s)
    {
        const float Tl = Side == 0.f ? .6f : .45f, K = Ease(StateT / Tl);
        if (Side == 0.f) HangPose(FMath::Lerp(From, RestZ + 30.f, K), FMath::Lerp(FromAngle, 74.f, K));
        else
        {
            float A, P, Z; Rel(A, P, Z);
            Aim = FMath::Clamp(Chuck && FMath::Abs(A) < 900.f ? P : 0.f, -170.f, 170.f);   // (it watches where he is across the path)
            HeadAt = FMath::Lerp(RestP, RearP, K); Mouth = FMath::Lerp(MouthRest, MouthRear, K).GetSafeNormal(); Ext = 0.f; HeadZ = HeadAt.Z; Pose(FMath::Lerp(FromAngle, 74.f, K));
        }
        if (StateT >= Tl) { Go(EState::Drop); ++Strikes; if (Side != 0.f) ++SideStrikes; }
        return;
    }
    case EState::Drop:   // the hanging one down to the path (0.22 s); the sideways one's lunge (0.2 s, a little past and back)
    {
        if (Side == 0.f)
        {
            const float K = FMath::Clamp(StateT / .22f, 0.f, 1.f); HangPose(FMath::Lerp(From, JawL + 8.f, K * K), 74.f);
            if (StateT >= .22f) Go(EState::Shut);
        }
        else
        {
            SidePose(RearP, MouthRear, EaseOutBack(StateT / .2f), 74.f);
            if (StateT >= .2f) Go(EState::Shut);
        }
        return;
    }
    case EState::Shut:   // snapping shut (0.12 s); whoever is in it then is caught
    {
        const float K = FMath::Clamp(StateT / .12f, 0.f, 1.f), A = FMath::Lerp(74.f, 0.f, K * K);
        if (Side == 0.f) HangPose(HeadZ, A); else SidePose(RearP, MouthRear, 1.f, A);
        if (StateT < .12f) return;
        if (Snaps.Num()) Sound(Snaps[FMath::RandRange(0, Snaps.Num() - 1)], 1.f);
        if (Chuck && InJaws(Chuck) && !Chuck->IsRolling())
        {
            const float Sign = bBeat ? CameFrom() : SpitSign;
            if (Chuck->BeginLegHeld(this))
            {
                Held = Chuck; SpitSign = Sign; ++Catches;
                Chuck->SetSanity(FMath::Max(1, Chuck->GetSanity() - 2));   // (2 points; never his last, as with the dense woods' thorns)
                Sound(HoldSound, .9f);
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_CATCH at=%.0f,%.0f side=%.0f sanity=%d spit=%.0f"), Spot.X, Spot.Y, Side, Chuck->GetSanity(), SpitSign);
                Go(EState::Hold); return;
            }
        }
        ++Misses; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_MISS at=%.0f,%.0f side=%.0f"), Spot.X, Spot.Y, Side);
        Go(EState::Rise); return;
    }
    case EState::Hold:   // lifted in the shut jaws a little way, held a beat (1.2 s)
    {
        const float K = Ease(StateT / .9f);
        if (Side == 0.f) HangPose(FMath::Lerp(From, 300.f, K), 0.f);
        else { HeadAt = FMath::Lerp(StrikeP, HoldP, K); Mouth = FMath::Lerp(MouthStrike, FVector(0.f, -Side * .5f, -1.f).GetSafeNormal(), K).GetSafeNormal(); Ext = 1.f; HeadZ = HeadAt.Z; Pose(0.f); }
        if (AChuckCharacter* H = Held.Get())
        {
            const FVector Hand = GetActorTransform().TransformPosition(HeadAt + Mouth * JawL * .4f);
            H->SetLegHold(Hand, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)) + (SpitSign > 0.f ? 0.f : 180.f), Dt);
        }
        if (StateT < 1.2f) return;
        if (AChuckCharacter* H = Held.Get()) { H->ThrowFromLegHold(FVector(Along * SpitSign, 0.f), 380.f, 280.f); ++Spits; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_SPIT dir=%.0f side=%.0f"), SpitSign, Side); }
        Held.Reset(); Sound(SpitSound, 1.f);
        Go(EState::Spit); return;
    }
    case EState::Spit:   // the jaws fly open (0.15 s)
    {
        const float A = FMath::Lerp(0.f, 58.f, Ease(StateT / .15f));
        if (Side == 0.f) HangPose(HeadZ, A); else Pose(A);
        if (StateT >= .15f) Go(EState::Rise);
        return;
    }
    case EState::Rise:   // back to its rest (1.5 s; the sideways one drawn back into its pile, 1.3 s), its jaws back to half open
    {
        if (Side == 0.f)
        {
            const float K = Ease(StateT / 1.5f); HangPose(FMath::Lerp(From, RestZ, K), FMath::Lerp(FromAngle, 28.f, K));
            if (StateT >= 1.5f) { Go(EState::Idle); Cool = 1.2f; PrevBeat = FMath::Fmod(Clock + Offset, Period); }
        }
        else
        {
            const float K = Ease(StateT / 1.3f), Back = FromExt * (1.f - K);
            HeadAt = FMath::Lerp(FromHead, RestP, K); Mouth = FMath::Lerp(FromMouth, MouthRest, K).GetSafeNormal(); Ext = Back; HeadZ = HeadAt.Z;
            Pose(FMath::Lerp(FromAngle, 22.f, K));
            if (StateT >= 1.3f) { Go(EState::Idle); Cool = 1.4f; PrevBeat = FMath::Fmod(Clock + Offset, Period); }
        }
        return;
    }
    }
}
