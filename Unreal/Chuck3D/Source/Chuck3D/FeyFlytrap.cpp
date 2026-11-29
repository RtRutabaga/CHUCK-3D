// The dense woods' giant flytraps (Claude, 2026-11-28). See FeyFlytrap.h.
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

int32 AFeyFlytrap::Strikes = 0, AFeyFlytrap::Catches = 0, AFeyFlytrap::Spits = 0, AFeyFlytrap::Misses = 0;
bool AFeyFlytrap::bTestHold = false;

namespace
{
    TArray<TWeakObjectPtr<AFeyFlytrap>> GTraps;
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    // Vertex colours for M_FeyPlant (RGB albedo, A glow) and M_FeyRoot (R moss, G light).
    const FColor Outer = FLinearColor(.1f, .3f, .05f, 0.f).ToFColor(false), Inner = FLinearColor(.55f, .04f, .05f, 0.f).ToFColor(false);
    const FColor Lip = FLinearColor(.42f, .1f, .06f, 0.f).ToFColor(false), Tooth = FLinearColor(.5f, .56f, .22f, 0.f).ToFColor(false);
    const FColor Hair = FLinearColor(.3f, .03f, .04f, 0.f).ToFColor(false), Stem = FLinearColor(.12f, .26f, .06f, 0.f).ToFColor(false);
    const FColor Wood = FLinearColor(.75f, 1.f, 0.f, 1.f).ToFColor(false);
}

const TArray<TWeakObjectPtr<AFeyFlytrap>>& AFeyFlytrap::All() { return GTraps; }

AFeyFlytrap::AFeyFlytrap()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

AFeyFlytrap* AFeyFlytrap::Spawn(UWorld* World, int32 InDistrict, const FVector2D& InSpot, const FVector2D& InAlong, bool bInBeat, float InOffset)
{
    if (!World) return nullptr;
    const float Z = FeyMap::LandZ(InDistrict, InSpot.X, InSpot.Y);
    FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AFeyFlytrap* T = World->SpawnActor<AFeyFlytrap>(FeyWorld(FVector(InSpot.X, InSpot.Y, Z)), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(InAlong.Y, InAlong.X)), 0.f), Sp);
    if (!T) return nullptr;
    T->District = InDistrict; T->Spot = FVector(InSpot.X, InSpot.Y, Z); T->Along = InAlong.GetSafeNormal(); T->bBeat = bInBeat; T->Offset = InOffset;
    T->Phase = FMath::Frac(InSpot.X * .0137f) * 6.28f;
    T->Build();
    GTraps.Add(T);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP district=%s at=%.0f,%.0f beat=%d offset=%.2f"), FeyMap::District(InDistrict).Name, InSpot.X, InSpot.Y, bInBeat ? 1 : 0, InOffset);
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
    auto Make = [&](const TCHAR* Name, USceneComponent* Parent, FMapSurf& S, UMaterialInterface* M, bool bShadow)
    {
        auto* Pm = NewObject<UProceduralMeshComponent>(this, Name); Pm->SetupAttachment(Parent); Pm->bUseAsyncCooking = false;
        Pm->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
        if (M) Pm->SetMaterial(0, M);
        Pm->SetCollisionEnabled(ECollisionEnabled::NoCollision); Pm->SetCastShadow(bShadow); Pm->RegisterComponent();
        return Pm;
    };
    FRandomStream R(int32(Spot.X * 7.f + Spot.Y));
    // The great bough across the path, out of the woods either side, mossed.
    {
        FMapSurf B;
        const FVector Pts[] = {FVector(-40.f, -760.f, BoughZ - 70.f), FVector(-20.f, -380.f, BoughZ - 10.f), FVector(10.f, 0.f, BoughZ + 20.f), FVector(-15.f, 380.f, BoughZ - 15.f), FVector(-35.f, 760.f, BoughZ - 80.f)};
        B.Pipe(Pts, 48.f, 34.f, 12, 3, Wood, R.FRand() * 9.f);
        Bough = Make(TEXT("Bough"), GetRootComponent(), B, Root, true);
    }
    // The stalk: from under the bough down to the head, built a metre long and stretched to fit (SetRelativeScale3D).
    {
        FMapSurf S;
        const FVector Pts[] = {FVector(0.f, 0.f, 0.f), FVector(9.f, 6.f, -28.f), FVector(-7.f, 4.f, -62.f), FVector(4.f, -3.f, -88.f), FVector(0.f, 0.f, -100.f)};
        S.Pipe(Pts, 21.f, 15.f, 10, 3, Stem, R.FRand() * 9.f);
        auto* Holder = NewObject<USceneComponent>(this, TEXT("StalkFrom")); Holder->SetupAttachment(GetRootComponent()); Holder->SetRelativeLocation(FVector(10.f, 0.f, BoughZ - 10.f)); Holder->RegisterComponent();
        Stalk = Make(TEXT("Stalk"), Holder, S, Still ? Still : Plant, true);
    }
    Head = NewObject<USceneComponent>(this, TEXT("Head")); Head->SetupAttachment(GetRootComponent()); Head->RegisterComponent();
    // Its calyx: a fat knob where the stalk meets the hinge.
    {
        FMapSurf C; const FVector2D Prof[] = {{.5f, 34.f}, {22.f, 30.f}, {30.f, 14.f}, {26.f, -2.f}, {14.f, -10.f}, {.5f, -12.f}};
        C.Lathe(FVector::ZeroVector, Prof, 12, Stem);
        Make(TEXT("Calyx"), Head, C, Still ? Still : Plant, true);
    }
    // A jaw: hinged along X at the head, hanging down, bulging out to Side (+1 +Y), its rim in the plane Y = 0 (where the two
    // meet when it shuts); green outside, red within, a reddish lip, long teeth round the rim, trigger hairs inside.
    auto Jaw = [&](float Side) -> UProceduralMeshComponent*
    {
        FMapSurf J; constexpr int32 Nt = 18, Ns = 9;
        auto P = [&](float T, float S) { return FVector(JawW * FMath::Cos(T), Side * Bulge * FMath::Sin(T) * FMath::Sin(PI * S), -JawL * FMath::Sin(T) * S); };
        auto Nrm = [&](float T, float S)
        {
            const float E = .01f; const FVector Dt = P(FMath::Min(T + E, PI), S) - P(FMath::Max(T - E, 0.f), S), Ds = P(T, FMath::Min(S + E, 1.f)) - P(T, FMath::Max(S - E, 0.f));
            FVector N = FVector::CrossProduct(Dt, Ds).GetSafeNormal(); if (N.Y * Side < 0.f) N = -N; return N;
        };
        for (int32 Layer = 0; Layer < 2; ++Layer)   // 0 the outside, 1 the inside (3 cm in, facing in)
        {
            const int32 Base = J.V.Num();
            for (int32 I = 0; I <= Nt; ++I)
                for (int32 K = 0; K <= Ns; ++K)
                {
                    const float T = PI * I / Nt, S = float(K) / Ns; const FVector N = Nrm(FMath::Clamp(T, .02f, PI - .02f), FMath::Clamp(S, .02f, .98f));
                    J.Vert(P(T, S) - (Layer ? N * 3.f : FVector::ZeroVector), Layer ? -N : N, FVector2D(float(I) / Nt, S), Layer ? (S > .9f ? Lip : Inner) : (S > .93f ? Lip : Outer));
                }
            for (int32 I = 0; I < Nt; ++I)
                for (int32 K = 0; K < Ns; ++K)
                {
                    const int32 A = Base + I * (Ns + 1) + K, B = A + Ns + 1;
                    const FVector Want = Layer ? -Nrm(PI * (I + .5f) / Nt, (K + .5f) / Ns) : Nrm(PI * (I + .5f) / Nt, (K + .5f) / Ns);
                    J.TriFacing(A, B, B + 1, Want); J.TriFacing(A, B + 1, A + 1, Want);
                }
        }
        // the teeth: long, thin, out from the rim and a little across toward the other jaw (they interlace when it shuts)
        auto Spike = [&](const FVector& Bs, const FVector& Dir, float Len, float Rad, const FColor& Col)
        {
            FVector Ax = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal(); if (Ax.IsNearlyZero()) Ax = FVector::ForwardVector;
            const FVector Ay = FVector::CrossProduct(Dir, Ax).GetSafeNormal(), Tip = Bs + Dir * Len; FVector Q[3];
            for (int32 K = 0; K < 3; ++K) Q[K] = Bs + (Ax * FMath::Cos(2 * PI * K / 3) + Ay * FMath::Sin(2 * PI * K / 3)) * Rad;
            for (int32 K = 0; K < 3; ++K)
            {
                const FVector& A = Q[K]; const FVector& B = Q[(K + 1) % 3]; FVector Nn = FVector::CrossProduct(B - A, Tip - A).GetSafeNormal();
                if (FVector::DotProduct(Nn, (A + B + Tip) / 3.f - Bs) < 0.f) Nn = -Nn;
                J.TriFacing(J.Vert(A, Nn, FVector2D(0, 0), Col), J.Vert(B, Nn, FVector2D(1, 0), Col), J.Vert(Tip, Nn, FVector2D(.5f, 1), Col), Nn);
            }
        };
        for (int32 I = 1; I < 16; ++I)
        {
            const float T = PI * (.04f + .92f * I / 16.f); const FVector Rim = P(T, 1.f);
            const FVector Tan(-JawW * FMath::Sin(T), 0.f, -JawL * FMath::Cos(T)); FVector Out = FVector::CrossProduct(Tan, FVector(0, 1, 0)).GetSafeNormal();
            if (FVector::DotProduct(Out, Rim - FVector(0, 0, -JawL * .35f)) < 0.f) Out = -Out;
            Spike(Rim, (Out + FVector(0, -Side * .35f, 0)).GetSafeNormal(), R.FRandRange(30.f, 40.f), 2.6f, Tooth);
        }
        for (const FVector2D& Ts : {FVector2D(PI * .4f, .45f), FVector2D(PI * .6f, .5f), FVector2D(PI * .5f, .3f)})
        { const FVector N = Nrm(Ts.X, Ts.Y); Spike(P(Ts.X, Ts.Y) - N * 3.f, -N, 14.f, 1.2f, Hair); }
        return Make(Side > 0.f ? TEXT("JawR") : TEXT("JawL"), Head, J, Still ? Still : Plant, true);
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

void AFeyFlytrap::Pose(float A)
{
    Angle = A;
    if (Head) Head->SetRelativeLocation(FVector(0.f, 0.f, HeadZ));
    const float Rad = FMath::DegreesToRadians(A);
    if (LobeR) LobeR->SetRelativeRotation(FQuat(FVector::ForwardVector, Rad));
    if (LobeL) LobeL->SetRelativeRotation(FQuat(FVector::ForwardVector, -Rad));
    if (Stalk) Stalk->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(.2f, (BoughZ - 10.f - (HeadZ + 30.f)) / 100.f)));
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
    return FMath::Abs(A) < JawW + 12.f && FMath::Abs(P) < 95.f && Feet < 130.f;
}

void AFeyFlytrap::Sound(USoundBase* S, float Volume)
{
    if (S && Head) UGameplayStatics::PlaySoundAtLocation(this, S, Head->GetComponentLocation(), Volume, FMath::FRandRange(.94f, 1.05f), 0.f, Attenuation);
}

void AFeyFlytrap::Tick(float Dt)
{
    Super::Tick(Dt);
    Clock += Dt; StateT += Dt; Cool -= Dt;
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    auto Go = [&](EState S) { State = S; StateT = 0.f; From = HeadZ; FromAngle = Angle; };
    auto CameFrom = [&]()   // (+1: he came from ahead along the path, so he is spat back that way)
    {
        if (!Chuck) return 1.f;
        const FVector2D V(Chuck->GetVelocity()); const float Va = FVector2D::DotProduct(V, Along);
        if (FMath::Abs(Va) > 60.f) return Va > 0.f ? -1.f : 1.f;
        const float Pa = FVector2D::DotProduct(FVector2D(FeyLocal(Chuck->GetActorLocation())) - FVector2D(Spot), Along);
        return Pa >= 0.f ? 1.f : -1.f;
    };
    switch (State)
    {
    case EState::Idle:
    {
        HeadZ = RestZ + 22.f * FMath::Sin(Clock * .8f + Phase); const float A = 28.f + 5.f * FMath::Sin(Clock * 1.1f + Phase);
        const float Beat = FMath::Fmod(Clock + Offset, Period); const bool bOnBeat = Beat < PrevBeat; PrevBeat = Beat;
        bool bGo = false;
        if (!bTestHold && !AFeyLife::bCalm)   // (the route walker passes under them calmed)
        {
            if (bBeat) bGo = bOnBeat;
            else if (Chuck && Cool <= 0.f)
            {
                const FVector L = FeyLocal(Chuck->GetActorLocation());
                bGo = FVector2D::Distance(FVector2D(L), FVector2D(Spot)) < Tell && L.Z < Spot.Z + 260.f && !Chuck->IsJellyHanging();
            }
        }
        Pose(A);
        if (bGo) { SpitSign = CameFrom(); Go(EState::Gape); if (Creaks.Num()) Sound(Creaks[FMath::RandRange(0, Creaks.Num() - 1)], .9f); }
        return;
    }
    case EState::Gape:   // the tell: its jaws wide, the head drawn up a little (0.6 s)
    {
        const float K = Ease(StateT / .6f); HeadZ = FMath::Lerp(From, RestZ + 30.f, K); Pose(FMath::Lerp(FromAngle, 74.f, K));
        if (StateT >= .6f) { Go(EState::Drop); ++Strikes; }
        return;
    }
    case EState::Drop:   // down to the path (0.22 s), jaws wide
    {
        const float K = FMath::Clamp(StateT / .22f, 0.f, 1.f); HeadZ = FMath::Lerp(From, JawL + 8.f, K * K); Pose(74.f);
        if (StateT >= .22f) Go(EState::Shut);
        return;
    }
    case EState::Shut:   // snapping shut over its spot (0.12 s); whoever is in it then is caught
    {
        const float K = FMath::Clamp(StateT / .12f, 0.f, 1.f); Pose(FMath::Lerp(74.f, 0.f, K * K));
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
                UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_CATCH at=%.0f,%.0f sanity=%d spit=%.0f"), Spot.X, Spot.Y, Chuck->GetSanity(), SpitSign);
                Go(EState::Hold); return;
            }
        }
        ++Misses; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_MISS at=%.0f,%.0f"), Spot.X, Spot.Y);
        Go(EState::Rise); return;
    }
    case EState::Hold:   // lifted in the shut jaws a little way, held a beat (1.2 s)
    {
        const float K = Ease(StateT / .9f); HeadZ = FMath::Lerp(From, 300.f, K); Pose(0.f);
        if (AChuckCharacter* H = Held.Get())
        {
            const FVector Hand = Head->GetComponentLocation() - FVector(0.f, 0.f, JawL * .4f);
            H->SetLegHold(Hand, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)) + (SpitSign > 0.f ? 0.f : 180.f), Dt);
        }
        if (StateT < 1.2f) return;
        if (AChuckCharacter* H = Held.Get()) { H->ThrowFromLegHold(FVector(Along * SpitSign, 0.f), 380.f, 280.f); ++Spits; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_FLYTRAP_SPIT dir=%.0f"), SpitSign); }
        Held.Reset(); Sound(SpitSound, 1.f);
        Go(EState::Spit); return;
    }
    case EState::Spit:   // the jaws fly open (0.15 s)
    {
        Pose(FMath::Lerp(0.f, 58.f, Ease(StateT / .15f)));
        if (StateT >= .15f) Go(EState::Rise);
        return;
    }
    case EState::Rise:   // back up to its rest (1.5 s), its jaws back to half open
    {
        const float K = Ease(StateT / 1.5f); HeadZ = FMath::Lerp(From, RestZ, K); Pose(FMath::Lerp(FromAngle, 28.f, K));
        if (StateT >= 1.5f) { Go(EState::Idle); Cool = 1.2f; PrevBeat = FMath::Fmod(Clock + Offset, Period); }
        return;
    }
    }
}
