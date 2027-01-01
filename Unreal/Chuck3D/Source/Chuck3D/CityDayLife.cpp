#include "CityDayLife.h"
#include "CitySetting.h"
#include "ChuckCharacter.h"
#include "DockNPC.h"
#include "FeyMesh.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

// (2026-12-13) The day city's walking people and officers: see CityDayLife.h.
using namespace City;

namespace
{
    constexpr float RingIn = 1290.f, RingOut = 1770.f, LadyRing = 1520.f;   // between the fountain's step and the benches
    constexpr float PoleFront = 165.f, PoleLength = 225.f, HoopR = 36.f, BagDeep = 62.f;
    constexpr float FeetDown = 90.f;                                        // an NPC's centre over his feet
    struct FBeat { FVector2D A, B; };
    // (day-local) D2's east sidewalk below the terrace; D4's lane east of its alley
    const FBeat Beats[] = {{{1250.f, 2700.f}, {1250.f, 6700.f}}, {{12000.f, 11950.f}, {13700.f, 11950.f}}};
    struct FPost { FVector2D At; float Yaw; };
    // the plaza's north-east, between its trees, looking over the fountain toward the arch; D4's alley, at its north end
    const FPost Posts[] = {{{2650.f, 12950.f}, -125.f}, {{11250.f, 15100.f}, -90.f}};
    FColor KS(int32 Kind, float R, float G, float B)   // M_CityStreet's surfaces (CitySetting.cpp's K)
    {
        return FColor(uint8(R * 255.f + .5f), uint8(G * 255.f + .5f), uint8(B * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    bool GroundAt(UWorld* World, const FVector2D& Day, FVector& Feet)
    {
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DayLifeGround), false);
        if (!World->LineTraceSingleByChannel(Hit, CityWorld(DayLocal(static_cast<float>(Day.X), static_cast<float>(Day.Y), 260.f)),
            CityWorld(DayLocal(static_cast<float>(Day.X), static_cast<float>(Day.Y), -200.f)), ECC_Visibility, Q)) return false;
        Feet = Hit.ImpactPoint; return true;
    }
    // a round bar between two points (its ends open)
    void Bar(FMapSurf& S, const FVector& A, const FVector& B, float R, const FColor& C, int32 Sides = 6)
    {
        const FVector D = (B - A).GetSafeNormal();
        const FVector X = FVector::CrossProduct(D, FMath::Abs(D.Z) > .9f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal(), Y = FVector::CrossProduct(D, X);
        for (int32 I = 0; I < Sides; ++I)
        {
            const float T0 = UE_TWO_PI * I / Sides, T1 = UE_TWO_PI * (I + 1) / Sides;
            const FVector N0 = X * FMath::Cos(T0) + Y * FMath::Sin(T0), N1 = X * FMath::Cos(T1) + Y * FMath::Sin(T1);
            S.Face(A + N0 * R, B + N0 * R, B + N1 * R, A + N1 * R, (N0 + N1).GetSafeNormal(), C);
        }
    }
}

bool ACityDayLife::bOfficersBlind = false;

ACityDayLife::ACityDayLife()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ACityDayLife* ACityDayLife::Get(UWorld* World)
{
    if (World) for (TActorIterator<ACityDayLife> It(World); It; ++It) return *It;
    return nullptr;
}

const TCHAR* ACityDayLife::GetNetState(int32 I) const
{
    static const TCHAR* Names[] = {TEXT("Beat"), TEXT("Notice"), TEXT("Chase"), TEXT("Draw"), TEXT("Swing"), TEXT("Recover"), TEXT("Hold"), TEXT("Back")};
    return Netters.IsValidIndex(I) ? Names[static_cast<int32>(Netters[I].State)] : TEXT("none");
}

void ACityDayLife::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();
    // (the region's other trials walk and climb here: the officers leave those alone)
    bOfficersBlind = (FParse::Param(FCommandLine::Get(), TEXT("ChuckChultTest")) || FParse::Param(FCommandLine::Get(), TEXT("ChuckMouthAudit"))) && !FParse::Param(FCommandLine::Get(), TEXT("ChuckCityDayLifeTest"));
    const FVector2D F(DayFountain.X, DayFountain.Y);
    const auto OnRing = [&](float Ring, float Deg) { return F + FVector2D(FMath::Cos(FMath::DegreesToRadians(Deg)), FMath::Sin(FMath::DegreesToRadians(Deg))) * Ring; };
    // ---- the stream of black suits, round the fountain one way
    const EDockHuman Kinds[] = {EDockHuman::Businessman, EDockHuman::BusinessmanAsian, EDockHuman::BusinesswomanCaucasian, EDockHuman::Businessman, EDockHuman::Businesswoman,
        EDockHuman::BusinessmanAsian, EDockHuman::Businessman, EDockHuman::BusinessmanAsian, EDockHuman::Businesswoman, EDockHuman::Businessman};
    const float Rings[] = {1430.f, 1600.f, 1350.f, 1690.f, 1510.f, 1400.f, 1640.f, 1340.f, 1560.f, 1470.f};
    const FLinearColor Black(.012f, .012f, .014f), White(.7f, .7f, .7f);
    FRandomStream R(1999); int32 Said[2] = {0, 0};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Kinds); ++I)
    {
        const float Deg = 170.f + I * 10.f + R.FRandRange(-3.f, 3.f);
        FVector Feet;
        if (!GroundAt(World, OnRing(Rings[I], Deg), Feet)) continue;
        ADockNPC* N = ADockNPC::SpawnHuman(World, Kinds[I], Feet, Deg + 90.f);
        if (!N) continue;
        N->DisplayName = N->IsMan() ? TEXT("Businessman") : TEXT("Businesswoman");
        N->Lines = {TEXT("Ah! A rat!")}; { static const TCHAR* const His[] = {TEXT("CityMan1"), TEXT("CityMan2"), TEXT("CityMan3")}; static const TCHAR* const Hers[] = {TEXT("CityWoman2"), TEXT("CityWoman3")}; int32& C = Said[N->IsMan()]; N->SetupVoice(N->IsMan() ? His[C % 3] : Hers[C % 2]); ++C; }   // (2026-12-31: the user's recordings)
        N->Tags.Add(TEXT("CityStroller"));
        N->TintSlot(TEXT("Coat"), Black); N->TintSlot(TEXT("Trousers"), Black); N->TintSlot(TEXT("Shirt"), White);
        if (N->IsMan()) N->TintSlot(TEXT("Tie"), Black);
        N->BeginWalker(false, false);
        Crowd.Add(N);
        FStroll S; S.Ring = Rings[I]; S.Dir = 1.f; S.Speed = R.FRandRange(98.f, 108.f);
        Strolls.Add(S);
    }
    // ---- and the lady in red, the other way
    {
        FVector Feet;
        if (GroundAt(World, OnRing(LadyRing, 60.f), Feet) && (Lady = ADockNPC::SpawnHuman(World, EDockHuman::LadyInRed, Feet, -30.f)) != nullptr)
        {
            Lady->DisplayName = TEXT("Lady in red");
            Lady->Lines = {TEXT("Ah! A rat!")}; Lady->SetupVoice(TEXT("CityWoman1"));
            Lady->Tags.Add(TEXT("CityLadyInRed"));
            Lady->BeginWalker(true, false);
        }
        FStroll S; S.Ring = LadyRing; S.Dir = -1.f; S.Speed = 88.f;
        Strolls.Add(S);
    }
    // ---- Animal Control
    for (const FBeat& Bt : Beats)
    {
        FNetter E;
        if (!GroundAt(World, Bt.A, E.A) || !GroundAt(World, Bt.B, E.B)) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_CITY_NET_NO_GROUND at=%s"), *Bt.A.ToString()); continue; }
        E.N = ADockNPC::SpawnHuman(World, EDockHuman::AnimalControl, FMath::Lerp(E.A, E.B, .5), static_cast<float>((E.B - E.A).Rotation().Yaw));
        if (!E.N) continue;
        E.N->DisplayName = TEXT("Animal Control");
        E.N->Tags.Add(TEXT("CityAnimalControl"));
        E.N->BeginWalker(false, true);
        Officers.Add(E.N); Netters.Add(E);
    }
    // ---- the police
    for (const FPost& P : Posts)
    {
        FVector Feet;
        if (!GroundAt(World, P.At, Feet)) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_CITY_COP_NO_GROUND at=%s"), *P.At.ToString()); continue; }
        FCop C; C.N = ADockNPC::SpawnHuman(World, EDockHuman::PoliceOfficer, Feet, P.Yaw);
        if (!C.N) continue;
        C.N->DisplayName = TEXT("Police officer");
        C.N->Tags.Add(TEXT("CityPolice"));
        C.HomeYaw = C.Yaw = P.Yaw;
        Officers.Add(C.N); Cops.Add(C);
    }
    const auto Proc = [this](const TCHAR* Name, const TCHAR* Mat, bool bShadow)
    {
        auto* M = NewObject<UProceduralMeshComponent>(this, Name);
        M->SetupAttachment(RootComponent); M->RegisterComponent();
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->CastShadow = bShadow;
        if (UMaterialInterface* Mi = LoadObject<UMaterialInterface>(nullptr, Mat)) M->SetMaterial(0, Mi);
        return M;
    };
    Fx = Proc(TEXT("DayLifeFx"), TEXT("/Game/Art/City/M_CityNeon.M_CityNeon"), false);
    Kit = Proc(TEXT("DayLifeKit"), TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"), true);
    // (the aiming light's own, dimmer: the neon's white core at full brightness washes a red out)
    if (UMaterialInterface* Mi = Fx->GetMaterial(0))
    {
        auto* Mid = UMaterialInstanceDynamic::Create(Mi, this);
        Mid->SetScalarParameterValue(TEXT("Bright"), 2.2f);
        Fx->SetMaterial(1, Mid);
    }
    FlashLight = NewObject<UPointLightComponent>(this);
    FlashLight->SetupAttachment(RootComponent); FlashLight->RegisterComponent();
    FlashLight->SetIntensityUnits(ELightUnits::Candelas); FlashLight->SetIntensity(0.f); FlashLight->SetAttenuationRadius(700.f);
    FlashLight->SetLightColor(FLinearColor(1.f, .72f, .38f)); FlashLight->SetCastShadows(false);
    Near = NewObject<USoundAttenuation>(this);
    Near->Attenuation.bAttenuate = true; Near->Attenuation.bSpatialize = true;
    Near->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    Near->Attenuation.AttenuationShapeExtents = FVector(400.f, 0.f, 0.f);
    Near->Attenuation.FalloffDistance = 4000.f;
    const auto Load = [](TArray<USoundBase*>& Set, const TCHAR* Stem, int32 Count)
    {
        for (int32 I = 0; I < Count; ++I)
            if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(Sound);
    };
    Load(ShotSounds, TEXT("SFX_PoliceShot"), 6); Load(SwingSounds, TEXT("SFX_SkeletonSwing"), 3);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_DAYLIFE crowd=%d lady=%d nets=%d police=%d blind=%d"), Crowd.Num(), Lady != nullptr, Netters.Num(), Cops.Num(), bOfficersBlind);
}

void ACityDayLife::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck) return;
    const FVector At = Chuck->GetActorLocation();
    if (SeenReset != Chuck->GetResetGeneration()) { SeenReset = Chuck->GetResetGeneration(); ResetOfficers(); }
    const bool bDay = InCityDay(At);
    // everyone within reach of sight awake, the rest asleep (each ticks and poses a whole body)
    const auto Wake = [](ADockNPC* N, bool bOn) { if (N && N->IsActorTickEnabled() != bOn) N->SetActorTickEnabled(bOn); };
    const auto Awake = [&](ADockNPC* N, float Range)
    {
        const bool bOn = N && bDay && FVector::DistSquared2D(N->GetActorLocation(), At) < FMath::Square(Range);
        Wake(N, bOn);
        return bOn;
    };
    const FVector Fountain = CityWorld(DayAt + DayFountain);
    const bool bPlaza = bDay && FVector::DistSquared2D(Fountain, At) < FMath::Square(8000.f);
    for (ADockNPC* N : Crowd) Wake(N, bPlaza);
    Wake(Lady, bPlaza);
    if (bPlaza) TickStrollers(Chuck, DeltaSeconds);
    bool bAny = false;
    for (FNetter& E : Netters) if (Awake(E.N, 7000.f)) { TickNetter(E, Chuck, DeltaSeconds); bAny = true; }
    for (FCop& C : Cops) if (Awake(C.N, 7000.f)) { TickCop(C, Chuck, DeltaSeconds); bAny = true; }
    if (!Gunfire.Idle())
    {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DayLifeShot), false, this);
        for (ADockNPC* N : Officers) if (N) Q.AddIgnoredActor(N);
        Q.AddIgnoredActor(Chuck);
        Gunfire.Tick(GetWorld(), Chuck, false, Q, DeltaSeconds);
    }
    if (bAny) { DrawKit(Chuck); bKitDrawn = true; }
    else if (bKitDrawn) { Kit->ClearAllMeshSections(); Fx->ClearAllMeshSections(); FlashLight->SetIntensity(0.f); bKitDrawn = false; }
}

// ------------------------------------------------------------------ the stream round the fountain and the lady in red
void ACityDayLife::TickStrollers(AChuckCharacter* Chuck, float Dt)
{
    const FVector O = CityWorld(DayAt + DayFountain);
    const FVector Rat = Chuck->GetActorLocation();
    const FVector LadyAt = Lady ? Lady->GetActorLocation() : FVector(1e7);
    for (int32 I = 0; I <= Crowd.Num(); ++I)
    {
        const bool bLady = I == Crowd.Num();
        ADockNPC* N = bLady ? Lady : Crowd[I];
        if (!N) continue;
        FStroll& S = Strolls[I];
        const FVector P = N->GetActorLocation();
        const FVector Out = (P - O).GetSafeNormal2D();
        const float Ring = static_cast<float>(FVector::Dist2D(P, O));
        const FVector Along = FVector(-Out.Y, Out.X, 0.f) * S.Dir;
        float Want = S.Ring, Speed = S.Speed;
        // out of one another's way: each steps in or out of a nearer one ahead; the crowd parts for her, she keeps her line
        for (int32 J = 0; J <= Crowd.Num(); ++J)
        {
            const ADockNPC* M = J == Crowd.Num() ? Lady : Crowd[J];
            if (!M || M == N || (bLady && J < Crowd.Num())) continue;
            const FVector To = M->GetActorLocation() - P;
            const float Ahead = static_cast<float>(FVector::DotProduct(To, Along)), D = static_cast<float>(To.Size2D());
            const bool bHer = M == Lady;
            if (Ahead < (bHer ? -60.f : 0.f) || D > (bHer ? 480.f : 230.f)) continue;
            const float Other = static_cast<float>(FVector::Dist2D(M->GetActorLocation(), O));
            const float Apart = bHer ? 115.f : 80.f;
            if (FMath::Abs(Other - S.Ring) < Apart) Want = Other + (S.Ring >= Other ? Apart : -Apart);
            if (!bHer && D < 110.f && Ahead > 0.f) Speed = FMath::Min(Speed, M->GetWalkNow() * .85f);
        }
        Want = FMath::Clamp(Want, RingIn, RingOut);
        // the rat in the way: round him, and never onto him
        const FVector ToRat = Rat - P;
        const float RatAhead = static_cast<float>(FVector::DotProduct(ToRat, Along)), RatSide = static_cast<float>(FVector::DotProduct(ToRat, Out));
        if (FMath::Abs(ToRat.Z) < 150.f && RatAhead > 0.f && RatAhead < 230.f && FMath::Abs(RatSide) < 70.f)
        {
            Want = FMath::Clamp(Ring + (RatSide > 0.f ? -90.f : 90.f), RingIn, RingOut);
            if (RatAhead < 75.f) Speed = 0.f;
        }
        S.Off = FMath::FInterpTo(S.Off, FMath::Clamp((Want - Ring) / 170.f, -.6f, .6f), Dt, 2.5f);
        N->SetWalk(Along + Out * S.Off, Speed);
        if (bLady || !Lady) continue;
        // heads turn to her as she comes and after her as she goes by
        const FVector ToHer = LadyAt - P;
        const float Her = static_cast<float>(ToHer.Size2D());
        const bool bLook = Her < 520.f && FVector::DotProduct(ToHer.GetSafeNormal2D(), N->GetActorForwardVector()) > (I % 3 == 0 ? -.6f : .1f);
        N->SetGlanceAt(LadyAt + FVector(0, 0, 65.f), bLook);
        if (bLook && !S.bTurned) ++HeadsTurned;
        S.bTurned = bLook;
        ClosestPass = FMath::Min(ClosestPass, Her);
    }
}

// ------------------------------------------------------------------ what an officer can see, and his way round things
bool ACityDayLife::Sees(const ADockNPC* N, const AChuckCharacter* Chuck, float Range, float MinDot) const
{
    if (bOfficersBlind || Chuck->IsAstral() || Chuck->GetSanity() <= 0) return false;
    const FVector Eye = N->GetActorLocation() + FVector(0, 0, 70.f), To = Chuck->GetActorLocation() - Eye;
    if (To.Size2D() > Range || FVector::DotProduct(To.GetSafeNormal2D(), N->GetActorForwardVector()) < MinDot) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DayLifeSight), false, N);
    Q.AddIgnoredActor(Chuck);
    FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Chuck->GetActorLocation() + FVector(0, 0, 12.f), ECC_Visibility, Q);
}

FVector ACityDayLife::Steer(const FNetter& E, const FVector& To) const
{
    // straight at it if the next metre is clear and floored, else the nearest way round that is
    const FVector P = E.N->GetActorLocation(), Want = To.GetSafeNormal2D();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DayLifeSteer), false, E.N);
    for (const float Deg : {0.f, 30.f, -30.f, 60.f, -60.f, 90.f, -90.f, 130.f, -130.f})
    {
        const FVector D = FRotator(0.f, Deg * E.Side, 0.f).RotateVector(Want);
        FHitResult Hit;
        if (GetWorld()->SweepSingleByObjectType(Hit, P + FVector(0, 0, 14.f), P + D * 110.f + FVector(0, 0, 14.f), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic),
            FCollisionShape::MakeCapsule(26.f, 70.f), Q)) continue;
        if (!GetWorld()->LineTraceSingleByChannel(Hit, P + D * 80.f, P + D * 80.f - FVector(0, 0, FeetDown + 60.f), ECC_Visibility, Q)) continue;
        return D;
    }
    return Want;
}

// ------------------------------------------------------------------ Animal Control
void ACityDayLife::SetNet(FNetter& E, ENet State) { E.State = State; E.Time = 0.f; }

void ACityDayLife::ResetOfficers()
{
    for (FNetter& E : Netters)
    {
        if (!E.N) continue;
        E.N->PlaceWalker(FMath::Lerp(E.A, E.B, .5), static_cast<float>((E.B - E.A).Rotation().Yaw));
        E.Trail.Reset(); E.Cooldown = 2.f; E.Unseen = E.Stuck = E.Pause = E.Raise = 0.f; E.Scratches0 = E.N->GetScratches(); E.bToB = true;
        SetNet(E, ENet::Beat);
    }
    for (FCop& C : Cops) { C.Stage = 0; C.Time = 0.f; C.Pause = 1.f; C.Fired = 0; C.Flash = -1.f; }
    Gunfire.Bullets.Reset();
}

void ACityDayLife::TickNetter(FNetter& E, AChuckCharacter* Chuck, float Dt)
{
    ADockNPC* N = E.N;
    E.Time += Dt; E.Cooldown = FMath::Max(0.f, E.Cooldown - Dt);
    const FVector P = N->GetActorLocation(), Rat = Chuck->GetActorLocation();
    const float Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector RatFeet = Rat - FVector(0, 0, Half), To = Rat - P;
    const float Dist = static_cast<float>(To.Size2D()), Rise = static_cast<float>(RatFeet.Z - (P.Z - FeetDown));
    const bool bFree = !Chuck->IsHelpless() && !Chuck->IsRiding();
    const float Yaw = static_cast<float>(N->GetActorRotation().Yaw);
    const auto Face = [&](float Rate) { N->SetActorRotation(FRotator(0.f, FMath::FixedTurn(Yaw, static_cast<float>(To.Rotation().Yaw), Rate * Dt), 0.f)); };
    const auto Stand = [&]() { N->SetWalk(FVector::ZeroVector, 0.f); };
    // scratched at the shins: he starts back (his swing is lost); after the fourth he has had enough
    if (N->IsReacting() && (E.State == ENet::Draw || E.State == ENet::Swing || E.State == ENet::Chase || E.State == ENet::Notice)) SetNet(E, ENet::Recover);
    if (N->GetScratches() - E.Scratches0 >= 4 && E.State != ENet::Back && E.State != ENet::Hold) { E.Scratches0 = N->GetScratches(); E.Cooldown = 14.f; SetNet(E, ENet::Back); }
    float Raise = 0.f;   // the pole: 0 carried, 1 drawn back over his shoulder, -1 down on the ground
    switch (E.State)
    {
    case ENet::Beat:
    {
        const FVector Goal = E.bToB ? E.B : E.A;
        if (E.Pause > 0.f) { E.Pause -= Dt; Stand(); }
        else if (FVector::Dist2D(P, Goal) < 60.f) { E.bToB = !E.bToB; E.Pause = FMath::FRandRange(1.5f, 3.f); }
        else N->SetWalk(Steer(E, Goal - P), 82.f);
        if (E.Cooldown <= 0.f && bFree && FMath::Abs(Rise) < 140.f && (Sees(N, Chuck, NetSight, .25f) || Sees(N, Chuck, 240.f, -1.f)))
        {
            ++Notices; E.Trail.Reset(); E.Trail.Add(P); E.Scratches0 = N->GetScratches();
            SetNet(E, ENet::Notice);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_NET_NOTICE dist=%.0f"), Dist);
        }
        break;
    }
    case ENet::Notice:   // he stops, turns to him, the net coming up off his shoulder
        Stand(); Face(260.f);
        Raise = .35f;
        if (E.Time > .8f) { E.Unseen = E.Stuck = 0.f; SetNet(E, ENet::Chase); }
        break;
    case ENet::Chase:
    {
        Raise = .35f;
        E.Unseen = Sees(N, Chuck, NetLose, -1.f) ? 0.f : E.Unseen + Dt;
        E.Stuck = Rise > 140.f || N->IsWalkBlocked() || (N->GetWalkNow() < 25.f && E.Time > 1.f) ? E.Stuck + Dt : FMath::Max(0.f, E.Stuck - Dt);
        if (Chuck->IsAstral() || E.Unseen > 2.5f || Dist > NetLose || E.Stuck > 3.5f || E.Time > 25.f)
        {
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_NET_LOST unseen=%.1f dist=%.0f stuck=%.1f t=%.1f"), E.Unseen, Dist, E.Stuck, E.Time);
            E.Cooldown = 5.f; SetNet(E, ENet::Back); break;
        }
        if (Dist < NetReach && FMath::Abs(Rise) < 70.f && bFree) { Stand(); SetNet(E, ENet::Draw); break; }
        if (Dist > 110.f) N->SetWalk(Steer(E, To), NetChase, true); else { Stand(); Face(260.f); }
        if (!E.Trail.Num() || FVector::Dist2D(P, E.Trail.Last()) > 150.f) E.Trail.Add(P);
        break;
    }
    case ENet::Draw:   // the tell: planted, the pole drawn back over his shoulder; he fixes the spot just before it comes down
        Stand();
        if (E.Time < .55f)
        {
            Face(300.f);
            const FVector Reach = To.GetSafeNormal2D() * FMath::Clamp(Dist, 95.f, 190.f);
            const float Floor = static_cast<float>(P.Z) - FeetDown;
            E.Aim = FVector(P.X + Reach.X, P.Y + Reach.Y, FMath::Clamp(static_cast<float>(RatFeet.Z), Floor - 60.f, Floor + 60.f));
        }
        Raise = 1.f;
        if (E.Time > .75f)
        {
            ++Swings;
            if (SwingSounds.Num()) UGameplayStatics::PlaySoundAtLocation(this, SwingSounds[FMath::RandRange(0, SwingSounds.Num() - 1)], P + FVector(0, 0, 60.f), .8f, .85f, 0.f, Near);
            SetNet(E, ENet::Swing);
        }
        break;
    case ENet::Swing:
        Stand();
        Raise = -1.f;
        if (E.Time > .2f)
        {
            const float Off = static_cast<float>(FVector::Dist2D(RatFeet, E.Aim));
            const bool bCaught = Off < 52.f && FMath::Abs(RatFeet.Z - E.Aim.Z) < 45.f && bFree && Chuck->BeginHeld(N);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_NET_SWING swings=%d off=%.0f caught=%d"), Swings, Off, bCaught);
            if (bCaught) { ++Catches; E.Aim = RatFeet; SetNet(E, ENet::Hold); }
            else SetNet(E, ENet::Recover);
        }
        break;
    case ENet::Recover:
        Stand();
        Raise = E.Time < .5f && !N->IsReacting() ? -1.f : .35f;
        if (E.Time > 1.3f && !N->IsReacting()) { E.Unseen = E.Stuck = 0.f; SetNet(E, ENet::Chase); }
        break;
    case ENet::Hold:
    {
        // under the net: he struggles where he was caught; four seconds, then the net comes off and he is let be
        Stand(); Face(120.f);
        Raise = -1.f;
        if (!Chuck->IsInGrip()) { E.Cooldown = 10.f; SetNet(E, ENet::Back); break; }   // (gone from it: a death, a reset)
        const float T = E.Time;
        Chuck->SetHeldPose(E.Aim + FVector(2.f * FMath::Sin(T * 9.f), 2.f * FMath::Cos(T * 7.3f), Half + 5.5f + 1.5f * FMath::Abs(FMath::Sin(T * 8.f))), Yaw + 180.f + 18.f * FMath::Sin(T * 5.3f));
        if (T >= NetHold)
        {
            ++Releases; LastHold = T;
            Chuck->ThrowFromHeld(To.GetSafeNormal2D() * 120.f + FVector(0, 0, 120.f));
            E.Cooldown = 12.f;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_NET_RELEASE held=%.2f sanity=%d"), T, Chuck->GetSanity());
            SetNet(E, ENet::Back);
        }
        break;
    }
    case ENet::Back:
    {
        // back along the way he came, then his beat again
        if (E.Time < 1.2f) { Stand(); break; }
        while (E.Trail.Num() > 1 && FVector::Dist2D(P, E.Trail.Last()) < 70.f) E.Trail.Pop();
        const FVector Goal = E.Trail.Num() ? E.Trail.Last() : E.A;
        if (E.Trail.Num() <= 1 && FVector::Dist2D(P, Goal) < 70.f) { E.Trail.Reset(); E.Scratches0 = N->GetScratches(); SetNet(E, ENet::Beat); break; }
        N->SetWalk(Steer(E, Goal - P), 110.f);
        E.Stuck = N->IsWalkBlocked() || N->GetWalkNow() < 20.f ? E.Stuck + Dt : 0.f;
        if (E.Stuck > 4.f && E.Trail.Num() > 1) { E.Trail.Pop(); E.Stuck = 0.f; }
        // (wedged for good, and the rat far off: put back)
        if (E.Time > 60.f && Dist > 2500.f) { N->PlaceWalker(E.A, static_cast<float>((E.B - E.A).Rotation().Yaw)); E.Trail.Reset(); SetNet(E, ENet::Beat); }
        break;
    }
    }
    // the pole: carried upright and a little forward; drawn back; or down on the spot
    E.Raise = FMath::FInterpTo(E.Raise, Raise, Dt, Raise < -.5f ? 22.f : 9.f);
    const FVector Fwd = N->GetActorForwardVector(), Left = -N->GetActorRightVector();
    FVector Mid, Was;
    if (!N->GetPole(Mid, Was)) Mid = P + Fwd * 36.f + FVector(0, 0, 25.f);
    const FVector Carry = (FVector::UpVector + Fwd * .28f + Left * .16f).GetSafeNormal();
    const FVector Drawn = (FVector::UpVector - Fwd * .75f).GetSafeNormal();
    const FVector Rim = E.Aim - Fwd * HoopR;
    const FVector Down = (Rim - Mid).GetSafeNormal();
    FVector Dir;
    if (E.Raise >= 0.f) Dir = FMath::Lerp(Carry, Drawn, static_cast<double>(E.Raise)).GetSafeNormal();
    else
    {
        // swung over forward: from upright down to the spot
        const FVector Over = (FVector::UpVector * .5f + Fwd).GetSafeNormal();
        const float T = -E.Raise;
        Dir = (T < .5f ? FMath::Lerp(Carry, Over, static_cast<double>(T * 2.f)) : FMath::Lerp(Over, Down, static_cast<double>(T * 2.f - 1.f))).GetSafeNormal();
    }
    E.PoleDir = Dir;
    N->SetPole(Dir, 1.f, 14.f * FMath::Max(0.f, E.Raise));
    const bool bDown = E.Raise < -.85f && E.State != ENet::Back;
    const float Out = bDown ? FMath::Clamp(static_cast<float>(FVector::Dist(Mid, Rim)), 60.f, PoleFront) : PoleFront;
    const FVector Hoop = bDown ? Mid + Dir * Out + Fwd * HoopR : Mid + Dir * (Out + HoopR);
    // the bag hangs from the hoop, trailing its swing; over him, it stands up on him and shakes
    const FVector Hang = E.State == ENet::Hold ? Hoop + FVector(3.f * FMath::Sin(E.Time * 11.f), 3.f * FMath::Sin(E.Time * 8.7f), 74.f + 4.f * FMath::Sin(E.Time * 16.f))
        : bDown ? Hoop + FVector(0, 0, FMath::Lerp(45.f, 12.f, FMath::Min(1.f, E.Time * 2.f))) : Hoop - FVector(0, 0, BagDeep) - Fwd * 14.f;
    E.Tail = E.Tail.IsZero() || E.State == ENet::Hold ? Hang : FMath::VInterpTo(E.Tail, Hang, Dt, 11.f);
    E.Hoop = Hoop;
}

// ------------------------------------------------------------------ the police
void ACityDayLife::TickCop(FCop& C, AChuckCharacter* Chuck, float Dt)
{
    ADockNPC* N = C.N;
    C.Time += Dt; C.Flash -= Dt;
    const FVector Chest = N->GetActorLocation() + FVector(0, 0, 45.f), Rat = Chuck->GetActorLocation();
    const bool bSees = Sees(N, Chuck, CopSight, C.Stage == 0 ? .15f : -1.f) && Rat.Z - Chest.Z < 350.f && !Chuck->IsHelpless();
    const auto TurnTo = [&](float Yaw, float Rate) { C.Yaw = FMath::FixedTurn(C.Yaw, Yaw, Rate * Dt); N->SetActorRotation(FRotator(0.f, C.Yaw, 0.f)); N->SetHomeYaw(C.Yaw); };
    if (C.Stage == 0)   // watching
    {
        C.Aim = FMath::FInterpTo(C.Aim, C.Fired ? .75f : 0.f, Dt, 3.f);   // (the gun stays low ready a while after a shot)
        if (C.Fired && C.Time > 5.f) C.Fired = 0;
        if (!C.Fired) TurnTo(C.HomeYaw + 28.f * FMath::Sin(GetWorld()->GetTimeSeconds() * .35f + C.HomeYaw), 60.f);
        if (C.Time > C.Pause && bSees) { C.Stage = 1; C.Time = 0.f; C.Target = Rat; }
    }
    else   // the tell: drawn, the red light on him; it stops following him a fifth of a second before the shot
    {
        if (!bSees) { C.Stage = 0; C.Time = 0.f; C.Pause = .5f; }
        else
        {
            if (C.Time < CopTell - .2f) C.Target = FMath::VInterpTo(C.Target, Rat - FVector(0, 0, 8.f), Dt, 12.f);
            TurnTo(static_cast<float>((C.Target - Chest).Rotation().Yaw), 200.f);
            C.Aim = FMath::FInterpTo(C.Aim, 1.f, Dt, 7.f);
            FVector M, D;
            if (C.Time > CopTell && C.Aim > .9f && N->GetGunMuzzle(M, D))
            {
                Gunfire.Fire(M, (C.Target - M).GetSafeNormal());
                ++Shots; ++C.Fired; C.Flash = .06f;
                if (ShotSounds.Num()) UGameplayStatics::PlaySoundAtLocation(this, ShotSounds[FMath::RandRange(0, ShotSounds.Num() - 1)], M, FMath::FRandRange(.8f, .95f), FMath::FRandRange(.94f, 1.06f), 0.f, Near);
                C.Stage = 0; C.Time = 0.f; C.Pause = C.Fired % 3 == 0 ? 2.8f : 1.1f;
            }
        }
    }
    const FVector Low = Chest + FRotator(-38.f, C.Yaw, 0.f).Vector() * 300.f;
    N->SetAim(FMath::Lerp(Low, C.Target, C.Stage == 1 ? static_cast<double>(FMath::SmoothStep(0.f, .4f, C.Time)) : 0.), C.Aim < .03f ? 0.f : C.Aim);
}

// ------------------------------------------------------------------ the nets, the pistols, the aiming lights, the shots
void ACityDayLife::DrawKit(const AChuckCharacter* Chuck)
{
    const FVector O = GetActorLocation(), Eye = Chuck->GetActorLocation();
    FMapSurf S, K, Lt;
    const FColor Ash = KS(7, .34f, .24f, .13f), Steel = KS(4, .34f, .34f, .33f), Cord = KS(8, .62f, .6f, .5f);
    for (const FNetter& E : Netters)
    {
        FVector Mid, Dir;
        if (!E.N || !E.N->IsActorTickEnabled() || !E.N->GetPole(Mid, Dir)) continue;
        const FVector Fwd = E.N->GetActorForwardVector();
        const bool bDown = E.Raise < -.85f && E.State != ENet::Back;
        const FVector Tip = bDown ? E.Hoop - Fwd * HoopR : E.Hoop - Dir * HoopR;
        const float Front = static_cast<float>(FVector::Dist(Mid, Tip));
        Bar(K, Mid - Dir * FMath::Max(PoleLength - Front, 35.f) - O, Tip - O, 1.5f, Ash, 8);
        // the hoop: flat on the ground when it is down, else standing in the pole's own plane across his way
        const FVector X = bDown ? Fwd : Dir, Y = FVector::CrossProduct(X, bDown ? FVector::UpVector : Fwd).GetSafeNormal();
        constexpr int32 Seg = 18, Rows = 6;
        const auto Net = [&](int32 I, float T)
        {
            const float A = UE_TWO_PI * I / Seg;
            const FVector Ring = X * FMath::Cos(A) + Y * FMath::Sin(A);
            return FVector(FMath::Lerp(E.Hoop, E.Tail, static_cast<double>(T)) + Ring * HoopR * FMath::Pow(FMath::Max(0.f, 1.f - T * T), .55f) - O);
        };
        for (int32 I = 0; I < Seg; ++I) Bar(K, Net(I, 0.f), Net(I + 1, 0.f), 1.f, Steel, 5);
        if (FVector::Dist(E.Hoop, Eye) > 3500.f) continue;
        // its mesh: cords slanting both ways from row to row, so the holes are diamonds
        for (int32 J = 0; J < Rows; ++J)
            for (int32 I = 0; I < Seg; I += 2)
            {
                const int32 I0 = I + J % 2;
                const float T0 = float(J) / Rows, T1 = float(J + 1) / Rows;
                FCityGunfire::Streak(K, FVector::ZeroVector, Net(I0, T0), Net(I0 + 1, T1), .28f, Cord);
                FCityGunfire::Streak(K, FVector::ZeroVector, Net(I0, T0), Net(I0 - 1, T1), .28f, Cord);
            }
    }
    float Flash = 0.f;
    for (const FCop& C : Cops)
    {
        if (!C.N || !C.N->IsActorTickEnabled() || C.Aim < .3f) continue;
        FCityGunfire::DrawPistol(K, S, O, C.N, C.Flash > 0.f);
        FVector M, D;
        if (!C.N->GetGunMuzzle(M, D)) continue;
        if (C.Flash > 0.f) { FlashLight->SetWorldLocation(M + D * 20.f); Flash = 900.f; }
        if (C.Stage != 1) continue;
        // the light on its line, brightening as the shot nears, and its dot
        const float T = FMath::Clamp(C.Time / CopTell, 0.f, 1.f);
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DayLifeLight), false, C.N);
        const FVector To = M + (C.Target - M).GetSafeNormal() * (FVector::Dist(M, C.Target) + 20.f);
        const FVector End = GetWorld()->LineTraceSingleByChannel(Hit, M, To, ECC_Visibility, Q) ? FVector(Hit.ImpactPoint) : C.Target;
        const FColor Red(uint8(FMath::Lerp(90.f, 255.f, T)), 0, 0, 255);
        FCityGunfire::Streak(Lt, O, M, End, FMath::Lerp(.15f, .35f, T), Red);
        for (int32 I = 0; I < 3; ++I) { const FVector V = FRotator(I * 60.f, I * 70.f, 0.f).Vector() * FMath::Lerp(1.5f, 3.2f, T); FCityGunfire::Streak(Lt, O, End - V, End + V, 1.4f, Red); }
    }
    FlashLight->SetIntensity(Flash);
    Gunfire.Draw(S, O);
    Fx->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
    Fx->CreateMeshSection(1, Lt.V, Lt.T, Lt.N, Lt.UV, Lt.C, Lt.Tan, false);
    Kit->CreateMeshSection(0, K.V, K.T, K.N, K.UV, K.C, K.Tan, false);
}
