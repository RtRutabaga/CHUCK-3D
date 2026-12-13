#include "CityCarnage.h"
#include "CitySetting.h"
#include "ChuckCharacter.h"
#include "ChultRaptor.h"
#include "ChultTRex.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "DockNPC.h"
#include "FeyMesh.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// (2026-12-13) D6's raptor attack: see CityCarnage.h.
using namespace City;

namespace
{
    // The street (day-local): the road Y 8900-10300 and its walks; its two holes into the Astral; Chult's ground between.
    // The people keep to the two stretches either side of Chult's ground; the raptors have the whole street.
    const FBox2D WestRun(FVector2D(21700.f, 8480.f), FVector2D(28050.f, 10720.f));
    const FBox2D EastRun(FVector2D(31550.f, 8480.f), FVector2D(35700.f, 10720.f));
    const FBox2D Street(FVector2D(21700.f, 8480.f), FVector2D(35700.f, 10720.f));
    const FBox2D Holes[] = {FBox2D(FVector2D(25900.f, 9150.f), FVector2D(27300.f, 10300.f)), FBox2D(FVector2D(32600.f, 8400.f), FVector2D(34000.f, 9800.f))};
    struct FCast { EDockHuman Kind; FVector2D At; float Yaw; };
    // along the trike's line from the landing building's fire escape east to Chult's ground, and a few beyond it
    const FCast Cast6[] = {
        {EDockHuman::Businessman, {22600.f, 9500.f}, 0.f},
        {EDockHuman::BusinessmanAsian, {23400.f, 8700.f}, 20.f},
        {EDockHuman::BusinesswomanCaucasian, {23900.f, 10500.f}, -160.f},
        {EDockHuman::Businessman, {24500.f, 9900.f}, 180.f},
        {EDockHuman::BusinessmanAsian, {25300.f, 8800.f}, 90.f},
        {EDockHuman::Businesswoman, {25200.f, 10400.f}, 0.f},
        {EDockHuman::Businessman, {27500.f, 8700.f}, -120.f},
        {EDockHuman::BusinessmanAsian, {27700.f, 10550.f}, 150.f},
        {EDockHuman::Businessman, {22200.f, 10500.f}, 40.f},
        {EDockHuman::BusinessmanAsian, {35200.f, 9300.f}, 0.f},   // (slice 3: off the T-rex's spot)
        {EDockHuman::Businessman, {34600.f, 10300.f}, 180.f},
        {EDockHuman::BusinesswomanCaucasian, {35000.f, 9000.f}, 160.f},
    };
    // slice 3 (2026-12-13): the T-rex at its kill on the north lane east of Chult's ground, facing west (its snout over the
    // man, its tail toward the far breach), seen from the street past Chult's tree; the people keep off it
    const FVector2D RexAt(32850.f, 10180.f);
    constexpr float RexYaw = 180.f;
    const FBox2D RexKeepOff(FVector2D(31700.f, 9750.f), FVector2D(34100.f, 10750.f));
    // the police: two at the street's east end firing west up it; one on the south walk at the west end, spinning as he
    // fires (as the 2D game's archer in the beholder's fight)
    struct FCop { FVector2D At; float Yaw; bool bSpinner; };
    const FCop Cops6[] = {{{35650.f, 8760.f}, 175.f, false}, {{35700.f, 10480.f}, 185.f, false}, {{24900.f, 8640.f}, 0.f, true}};
    constexpr float BulletSpeed = 2300.f, BulletLife = 1.6f;
    const FVector2D RaptorFrom[] = {{28700.f, 9300.f}, {29700.f, 10100.f}, {30900.f, 9200.f}, {29900.f, 8800.f}};
    const FLinearColor Suits[] = {{.03f, .031f, .034f}, {.02f, .028f, .052f}, {.058f, .044f, .03f}, {.11f, .11f, .115f}, {.015f, .015f, .017f}, {.075f, .02f, .03f}};
    const FLinearColor Ties[] = {{.045f, .012f, .016f}, {.012f, .02f, .06f}, {.02f, .045f, .025f}, {.09f, .06f, .015f}};
    const FLinearColor Blouses[] = {{.66f, .62f, .54f}, {.72f, .72f, .7f}, {.45f, .52f, .62f}};
    FBox2D ToWorld(const FBox2D& B)
    {
        const FVector A = CityWorld(DayLocal(static_cast<float>(B.Min.X), static_cast<float>(B.Min.Y), 0.f));
        const FVector C = CityWorld(DayLocal(static_cast<float>(B.Max.X), static_cast<float>(B.Max.Y), 0.f));
        return FBox2D(FVector2D(A), FVector2D(C));
    }
    FVector DayToLocal(const FVector& World) { return CityLocal(World) - DayAt; }
    FColor KS(int32 Kind, float R, float G, float B)   // M_CityStreet's surfaces (CitySetting.cpp's K)
    {
        return FColor(uint8(R * 255.f + .5f), uint8(G * 255.f + .5f), uint8(B * 255.f + .5f), uint8(12 + 25 * Kind));
    }
    bool Ground(UWorld* World, const FVector2D& Day, FVector& Feet)
    {
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(CarnageGround), false);
        if (!World->LineTraceSingleByChannel(Hit, CityWorld(DayLocal(static_cast<float>(Day.X), static_cast<float>(Day.Y), 900.f)),
            CityWorld(DayLocal(static_cast<float>(Day.X), static_cast<float>(Day.Y), -400.f)), ECC_Visibility, Q)) return false;
        Feet = Hit.ImpactPoint; return true;
    }
}

ACityCarnage::ACityCarnage()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ACityCarnage* ACityCarnage::Get(UWorld* World)
{
    if (World) for (TActorIterator<ACityCarnage> It(World); It; ++It) return *It;
    return nullptr;
}

bool ACityCarnage::IsCrowdPlaying() const
{
    for (const UAudioComponent* A : Crowd) if (A && A->IsPlaying()) return true;
    return false;
}

void ACityCarnage::Start()
{
    if (bStarted) return;
    bStarted = true;
    UWorld* World = GetWorld();
    // the businesspeople, already running
    TArray<FBox2D> Avoid;
    for (const FBox2D& H : Holes) Avoid.Add(ToWorld(H));
    Avoid.Add(ToWorld(RexKeepOff));
    int32 Men = 0, Women = 0;
    for (int32 I = 0; I < UE_ARRAY_COUNT(Cast6); ++I)
    {
        const FCast& C = Cast6[I];
        FVector Feet;
        if (!Ground(World, C.At, Feet)) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_CITY_CARNAGE_NO_GROUND at=%s"), *C.At.ToString()); continue; }
        ADockNPC* N = ADockNPC::SpawnHuman(World, C.Kind, Feet, C.Yaw);
        if (!N) continue;
        const bool bMan = N->IsMan();
        N->DisplayName = bMan ? TEXT("Businessman") : TEXT("Businesswoman");
        N->Tags.Add(TEXT("CityCarnage"));
        const FLinearColor& Suit = Suits[(I * 5 + 1) % UE_ARRAY_COUNT(Suits)];
        N->TintSlot(TEXT("Coat"), Suit); N->TintSlot(TEXT("Trousers"), Suit);
        if (bMan) N->TintSlot(TEXT("Tie"), Ties[I % UE_ARRAY_COUNT(Ties)]);
        else N->TintSlot(TEXT("Shirt"), Blouses[I % UE_ARRAY_COUNT(Blouses)]);
        N->StartPanic(ToWorld(C.At.X < 30000.f ? WestRun : EastRun), Avoid, I * .37f + .1f);
        People.Add(N); (bMan ? Men : Women)++;
    }
    FreeFor.Init(0.f, People.Num()); NextCry.Init(0.f, People.Num()); WasDown.Init(0, People.Num());
    // the raptors, out of Chult's ground
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    for (const FVector2D& From : RaptorFrom)
    {
        FVector Feet;
        if (!Ground(World, From, Feet)) continue;
        if (AChultRaptor* R = World->SpawnActor<AChultRaptor>(Feet + FVector(0, 0, 120.f), FRotator(0, From.Y > 9700.f ? 180.f : 160.f, 0), P))
        {
            R->GetCharacterMovement()->bCanWalkOffLedges = false;   // never down the holes into the Astral
            R->SetCityHunt(ToWorld(Street));
            Raptors.Add(R);
        }
    }
    // the crowd's panic along the street, and its screams
    for (int32 I = 0; I < 6; ++I)
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_ScreamMan_%02d.SFX_ScreamMan_%02d"), I, I))) ManScreams.Add(S);
    for (int32 I = 0; I < 4; ++I)
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_ScreamWoman_%02d.SFX_ScreamWoman_%02d"), I, I))) WomanScreams.Add(S);
    auto Atten = [this](float Inner, float Falloff)
    {
        USoundAttenuation* A = NewObject<USoundAttenuation>(this);
        A->Attenuation.bAttenuate = true; A->Attenuation.bSpatialize = true;
        A->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
        A->Attenuation.AttenuationShapeExtents = FVector(Inner, 0.f, 0.f);
        A->Attenuation.FalloffDistance = Falloff;
        return A;
    };
    Near = Atten(500.f, 4200.f); Far = Atten(2200.f, 7000.f);
    const FVector2D CrowdAt[] = {{24300.f, 9600.f}, {33200.f, 9600.f}};
    for (int32 I = 0; I < 2; ++I)
    {
        USoundBase* Loop = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_CrowdPanicLoop_%02d.SFX_CrowdPanicLoop_%02d"), I, I));
        if (!Loop) continue;
        if (UAudioComponent* A = UGameplayStatics::SpawnSoundAtLocation(this, Loop, CityWorld(DayLocal(static_cast<float>(CrowdAt[I].X), static_cast<float>(CrowdAt[I].Y), 250.f)),
            FRotator::ZeroRotator, .6f, 1.f, I * 11.f, Far, nullptr, false))
        {
            A->FadeIn(2.f, .6f, I * 11.f);
            Crowd.Add(A);
        }
    }
    BuildLitter();
    StartSlice3();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_START men=%d women=%d raptors=%d man_screams=%d woman_screams=%d crowd=%d litter=%d"),
        Men, Women, Raptors.Num(), ManScreams.Num(), WomanScreams.Num(), Crowd.Num(), LitterPieces);
}

void ACityCarnage::Scream(ADockNPC* Who, float Volume)
{
    const TArray<USoundBase*>& Set = Who->IsMan() ? ManScreams : WomanScreams;
    if (!Set.Num()) return;
    UGameplayStatics::PlaySoundAtLocation(this, Set[FMath::RandRange(0, Set.Num() - 1)], Who->GetActorLocation() + FVector(0, 0, 60.f),
        Volume, FMath::FRandRange(.93f, 1.07f), 0.f, Near);
    ++Screams;
}

void ACityCarnage::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!bStarted)
    {
        // asleep until he comes east of the building site (the crane's leap, a respawn in D6)
        if (!Chuck) return;
        const FVector L = DayToLocal(Chuck->GetActorLocation());
        if (L.X > D6X0 - 1300.f && L.Y > 7000.f && L.Y < 15500.f && L.Z > -500.f) Start();
        return;
    }
    Clock += DeltaSeconds;
    // who each raptor is after, and who has a raptor on him
    TSet<const ADockNPC*> Taken, Mauled;
    for (AChultRaptor* R : Raptors)
    {
        if (!R || R->GetState() == AChultRaptor::EState::Dead) continue;
        if (const ADockNPC* M = R->GetPrey()) { Taken.Add(M); if (R->GetState() == AChultRaptor::EState::Maul) Mauled.Add(M); }
    }
    for (AChultRaptor* R : Raptors)
    {
        if (!R || !R->WantsPrey()) continue;
        ADockNPC* Best = nullptr; double BestD = 1e12;
        for (ADockNPC* N : People)
        {
            if (!N || !N->IsMan() || N->IsDown() || Taken.Contains(N)) continue;
            const double D = FVector::DistSquared2D(N->GetActorLocation(), R->GetActorLocation());
            if (D < BestD) { BestD = D; Best = N; }
        }
        if (Best) { R->SetPrey(Best); Taken.Add(Best); }
    }
    for (int32 I = 0; I < People.Num(); ++I)
    {
        ADockNPC* N = People[I];
        if (!N) continue;
        // away from the nearest raptor
        double BestD = 1e12; FVector At = N->GetActorLocation() + FVector(1e5, 0, 0);
        for (const AChultRaptor* R : Raptors)
            if (R && R->GetState() != AChultRaptor::EState::Dead)
            {
                const double D = FVector::DistSquared2D(R->GetActorLocation(), N->GetActorLocation());
                if (D < BestD) { BestD = D; At = R->GetActorLocation(); }
            }
        N->SetThreat(At, static_cast<float>(FMath::Sqrt(BestD)));
        double NearD = 1e12; FVector NearAt = N->GetActorLocation() + FVector(1e5, 0, 0);
        for (const ADockNPC* O : People)
            if (O && O != N && !O->IsDown())
            {
                const double D2 = FVector::DistSquared2D(O->GetActorLocation(), N->GetActorLocation());
                if (D2 < NearD) { NearD = D2; NearAt = O->GetActorLocation(); }
            }
        N->SetNeighbour(NearAt, static_cast<float>(FMath::Sqrt(NearD)));
        const bool bDown = N->IsDown();
        if (bDown && !WasDown[I])
        {
            ++Takedowns; WomenDown += !N->IsMan();
            Scream(N, 1.f);
            NextCry[I] = Clock + FMath::FRandRange(1.f, 1.8f);
        }
        WasDown[I] = bDown;
        if (!bDown) { FreeFor[I] = 0.f; continue; }
        if (!Mauled.Contains(N) && FreeFor[I] < 0.f) FreeFor[I] = 0.f;
        if (Mauled.Contains(N))
        {
            if (FreeFor[I] >= 0.f && Stains.Num() < 14)
            {
                // where it tore at him, a dark stain on the street (once per maul; PG-13: no wound shown)
                Stains.Add(FVector4(N->GetActorLocation() - N->GetActorForwardVector() * 55.f - FVector(0, 0, 90.f),   // (he falls back: under his chest)
                    FMath::FRandRange(38.f, 62.f)));
                BuildStains();
            }
            FreeFor[I] = -1.f;
            if (Clock >= NextCry[I]) { Scream(N, .85f); NextCry[I] = Clock + FMath::FRandRange(1.3f, 2.3f); }
        }
        else if (!N->IsRising() && (FreeFor[I] += DeltaSeconds) > 4.5f + 2.f * FMath::Frac(I * .618f) && !Taken.Contains(N))
        {
            N->GetUp(); ++GetUps;   // he scrambles up and runs again
        }
    }
    TickPolice(Chuck, DeltaSeconds);
    TickTear(Chuck);
    if (Meal && Rex) Meal->SetMauled(Rex->GetState() == AChultTRex::EState::Patrol ? FMath::Max(0.f, .55f - Rex->GetFeedSeconds() * .018f) : 0.f);
    // the panic: screams from the running crowd, the nearer ones to him the likelier
    if (Clock >= NextScream && People.Num())
    {
        NextScream = Clock + FMath::FRandRange(.45f, 1.4f);
        const FVector From = Chuck ? Chuck->GetActorLocation() : GetActorLocation();
        for (int32 Try = 0; Try < 4; ++Try)
        {
            ADockNPC* N = People[FMath::RandRange(0, People.Num() - 1)];
            if (N && !N->IsDown() && FVector::Dist2D(N->GetActorLocation(), From) < 4000.f) { Scream(N, FMath::FRandRange(.55f, .85f)); break; }
        }
    }
}

void ACityCarnage::BuildLitter()
{
    // What the crowd dropped running: briefcases (some burst open) and papers strewn along the street.
    UWorld* World = GetWorld();
    if (!Litter)
    {
        Litter = NewObject<UProceduralMeshComponent>(this, TEXT("CarnageLitter"));
        Litter->SetupAttachment(RootComponent); Litter->RegisterComponent();
        Litter->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Litter->bNeverDistanceCull = true;
        if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"))) { Litter->SetMaterial(0, M); Litter->SetMaterial(1, M); }
    }
    FMapSurf S;
    FRandomStream R(613);
    const FVector O = GetActorLocation();
    const FColor Paper[] = {KS(8, .82f, .81f, .77f), KS(8, .9f, .9f, .88f), KS(8, .78f, .76f, .66f)};
    const FColor Case[] = {KS(7, .045f, .03f, .02f), KS(7, .02f, .02f, .022f), KS(7, .13f, .07f, .03f)};
    for (int32 I = 0; I < 70; ++I)
    {
        const FVector2D At(R.FRandRange(21800.f, 35600.f), R.FRandRange(8500.f, 10700.f));
        bool bHole = At.X > 28200.f && At.X < 31400.f;
        for (const FBox2D& H : Holes) bHole |= H.ExpandBy(60.f).IsInside(At);
        if (bHole) continue;
        FVector Feet;
        if (!Ground(World, At, Feet)) continue;
        const FVector P = Feet - O;
        const float Yaw = R.FRandRange(0.f, 360.f);
        if (I % 9 == 0)
        {
            // a briefcase on its side, its handle up; every other one burst, papers fanned out of it
            const FColor& C = Case[I % 3];
            S.Box(P + FVector(0, 0, 6.5f), FVector(22.f, 16.f, 6.f), Yaw, C);
            const FVector F = FRotator(0, Yaw, 0).Vector(), Sd = FRotator(0, Yaw + 90.f, 0).Vector();
            S.Box(P + F * 23.f + FVector(0, 0, 9.f), FVector(1.5f, 6.f, 1.4f), Yaw, KS(4, .2f, .2f, .2f));
            if (I % 2 == 0)
                for (int32 K = 0; K < 5; ++K)
                {
                    const FVector Q = P + F * (35.f + 14.f * K) + Sd * R.FRandRange(-30.f, 30.f);
                    S.Box(Q + FVector(0, 0, .5f + .05f * K), FVector(14.f, 10.5f, .25f), Yaw + R.FRandRange(-50.f, 50.f), Paper[K % 3]);
                }
            ++LitterPieces;
            continue;
        }
        // loose sheets, a few together
        const int32 Sheets = R.RandRange(1, 4);
        for (int32 K = 0; K < Sheets; ++K)
            S.Box(P + FVector(R.FRandRange(-40.f, 40.f), R.FRandRange(-40.f, 40.f), .5f + .05f * K), FVector(14.f, 10.5f, .25f), Yaw + R.FRandRange(-70.f, 70.f), Paper[(I + K) % 3]);
        ++LitterPieces;
    }
    Litter->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
}

void ACityCarnage::BuildStains()
{
    if (!Litter) return;
    FMapSurf S;
    const FVector O = GetActorLocation();
    for (int32 I = 0; I < Stains.Num(); ++I)
    {
        // an irregular dark pool, flat on the street, a smear off one side
        const FVector C = FVector(Stains[I].X, Stains[I].Y, Stains[I].Z) - O + FVector(0, 0, .9f + .02f * I);
        const float Rad = static_cast<float>(Stains[I].W);
        const FColor Col = KS(7, .075f, .006f, .008f);
        const int32 Mid = S.Vert(C, FVector::UpVector, FVector2D::ZeroVector, Col);
        constexpr int32 Ring = 14;
        for (int32 K = 0; K <= Ring; ++K)
        {
            const float A = UE_TWO_PI * K / Ring;
            const float Rr = Rad * (.7f + .3f * FMath::Sin(A * 3.f + I * 1.7f) * FMath::Cos(A * 2.f + I) + (K % Ring == 2 ? .6f : 0.f));
            S.Vert(C + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * Rr, FVector::UpVector, FVector2D::ZeroVector, Col);
            if (K) S.TriFacing(Mid, Mid + K, Mid + K + 1, FVector::UpVector);
        }
    }
    Litter->CreateMeshSection(1, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
}

bool ACityCarnage::bTestSparePlayer = false;

void ACityCarnage::StartSlice3()
{
    UWorld* World = GetWorld();
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    // ---- the T-rex over the man it brought down (he lies on his back, his head toward it; it tears at him, restrained)
    FVector Feet;
    if (Ground(World, RexAt, Feet))
    {
        const FVector Fwd = FRotator(0, RexYaw, 0).Vector();
        FVector ManFeet;
        const FVector2D ManAt = RexAt + FVector2D(Fwd) * 400.f;
        if (Ground(World, ManAt, ManFeet))
            if ((Meal = ADockNPC::SpawnHuman(World, EDockHuman::Businessman, ManFeet, RexYaw + 180.f)) != nullptr)
            {
                Meal->DisplayName = TEXT("Businessman");
                Meal->Tags.Add(TEXT("CityCarnage"));
                Meal->TintSlot(TEXT("Coat"), Suits[2]); Meal->TintSlot(TEXT("Trousers"), Suits[2]); Meal->TintSlot(TEXT("Tie"), Ties[0]);
                const FBox2D Here(ManAt - FVector2D(60.f, 60.f), ManAt + FVector2D(60.f, 60.f));
                Meal->StartPanic(ToWorld(Here), {}, 7.7f);
                Meal->TakeDown(Feet + FVector(0, 0, 90.f));
            }
        if ((Rex = World->SpawnActor<AChultTRex>(Feet + FVector(0, 0, 340.f), FRotator(0, RexYaw, 0), P)) != nullptr)
        {
            Rex->GetCharacterMovement()->bCanWalkOffLedges = false;
            Rex->SetCityFeed(Feet + FVector(0, 0, 340.f), RexYaw, 2600.f);
            Stains.Add(FVector4(ManFeet + Fwd * 25.f, 95.f));
            BuildStains();
        }
    }
    // ---- the police
    for (int32 I = 0; I < 6; ++I)
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_PoliceShot_%02d.SFX_PoliceShot_%02d"), I, I))) ShotSounds.Add(S);
    for (int32 I = 0; I < 2; ++I)
        if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/SFX_ShellCase_%02d.SFX_ShellCase_%02d"), I, I))) CaseSounds.Add(S);
    if (USoundBase* Loop = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_SirenLoop_00.SFX_SirenLoop_00")))
        if ((Siren = UGameplayStatics::SpawnSoundAtLocation(this, Loop, CityWorld(DayLocal(36200.f, 9600.f, 400.f)), FRotator::ZeroRotator, .45f, 1.f, 0.f, Far, nullptr, false)) != nullptr)
            Siren->FadeIn(3.f, .45f);
    for (int32 I = 0; I < UE_ARRAY_COUNT(Cops6); ++I)
    {
        const FCop& C = Cops6[I];
        FVector At;
        if (!Ground(World, C.At, At)) continue;
        ADockNPC* N = ADockNPC::SpawnHuman(World, I == 1 ? EDockHuman::BusinessmanAsian : EDockHuman::Businessman, At, C.Yaw);
        if (!N) continue;
        N->DisplayName = TEXT("Police officer");
        N->Tags.Add(TEXT("CityPolice"));
        N->TintSlot(TEXT("Coat"), FLinearColor(.012f, .016f, .045f)); N->TintSlot(TEXT("Trousers"), FLinearColor(.012f, .016f, .045f));
        N->TintSlot(TEXT("Shirt"), FLinearColor(.36f, .46f, .62f)); N->TintSlot(TEXT("Tie"), FLinearColor(.01f, .01f, .012f));
        N->SetHomeYaw(C.Yaw);
        Officers.Add(N);
        FOfficer O; O.bSpinner = C.bSpinner; O.Yaw = C.Yaw; O.Pause = 1.f + I * .7f;
        Cops.Add(O);
        auto* L = NewObject<UPointLightComponent>(this);
        L->SetupAttachment(RootComponent); L->RegisterComponent();
        L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetAttenuationRadius(700.f);
        L->SetLightColor(FLinearColor(1.f, .72f, .38f)); L->SetCastShadows(false);
        Flashes.Add(L);
    }
    auto Proc = [this](const TCHAR* Name, const TCHAR* Mat)
    {
        auto* M = NewObject<UProceduralMeshComponent>(this, Name);
        M->SetupAttachment(RootComponent); M->RegisterComponent();
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->bNeverDistanceCull = true; M->CastShadow = false;
        if (UMaterialInterface* Mi = LoadObject<UMaterialInterface>(nullptr, Mat)) M->SetMaterial(0, Mi);
        return M;
    };
    Fx = Proc(TEXT("CarnageFx"), TEXT("/Game/Art/City/M_CityNeon.M_CityNeon"));
    Kit = Proc(TEXT("CarnagePoliceKit"), TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"));
    Kit->CastShadow = true;
    TearBits = Proc(TEXT("CarnageTearBits"), TEXT("/Game/Art/City/M_CityStreet.M_CityStreet"));
    TearBits->CastShadow = true;
    if (USoundWave* Wind = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallWind_00.SFX_FallWind_00")))
    {
        Wind->bLooping = true;
        if ((TearWind = UGameplayStatics::SpawnSoundAtLocation(this, Wind, CityWorld(DayLocal(D6X1 + 40.f, TearY, 300.f)), FRotator::ZeroRotator, .5f, .8f, 0.f, Near, nullptr, false)) != nullptr)
            TearWind->FadeIn(2.f, .5f);
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_CARNAGE_SLICE3 rex=%d meal=%d officers=%d shots=%d cases=%d siren=%d"), Rex != nullptr, Meal != nullptr, Officers.Num(), ShotSounds.Num(), CaseSounds.Num(), Siren != nullptr);
}

void ACityCarnage::Fire(int32 I, const FVector& Muzzle, const FVector& Dir)
{
    FBullet B; B.P = Muzzle; B.V = Dir * BulletSpeed;
    Bullets.Add(B);
    ++Shots;
    Cops[I].Flash = .06f;
    if (ShotSounds.Num()) UGameplayStatics::PlaySoundAtLocation(this, ShotSounds[FMath::RandRange(0, ShotSounds.Num() - 1)], Muzzle, FMath::FRandRange(.8f, 1.f), FMath::FRandRange(.94f, 1.06f), 0.f, Near);
    if (CaseSounds.Num() && FMath::RandBool())
        UGameplayStatics::PlaySoundAtLocation(this, CaseSounds[FMath::RandRange(0, CaseSounds.Num() - 1)], Officers[I]->GetActorLocation() - FVector(0, 0, 85.f), .35f, 1.f, .25f, Near);
}

void ACityCarnage::TickPolice(AChuckCharacter* Chuck, float DeltaSeconds)
{
    UWorld* World = GetWorld();
    const FVector ChuckAt = Chuck ? Chuck->GetActorLocation() : FVector(1e7);
    const float ChuckHalf = Chuck ? Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 30.f;
    // he is fair game only down on the street (never on the landing building's roof or its fire escape's upper flights)
    const bool bChuckOnStreet = Chuck && !bTestSparePlayer && !Chuck->IsAstral() && DayToLocal(ChuckAt).Z < 260.f;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CarnageShot), false, this);
    for (ADockNPC* N : People) if (N) Q.AddIgnoredActor(N);
    for (ADockNPC* N : Officers) if (N) Q.AddIgnoredActor(N);
    if (Meal) Q.AddIgnoredActor(Meal);
    auto Clear = [&](const FVector& A, const FVector& B, const AActor* Mark)
    {
        FHitResult H;
        FCollisionQueryParams Q2 = Q; if (Mark) Q2.AddIgnoredActor(Mark); if (Chuck) Q2.AddIgnoredActor(Chuck);
        return !World->LineTraceSingleByChannel(H, A, B, ECC_Visibility, Q2);
    };
    for (int32 I = 0; I < Officers.Num(); ++I)
    {
        ADockNPC* N = Officers[I];
        if (!N) continue;
        FOfficer& O = Cops[I];
        O.Time += DeltaSeconds;
        O.Flash -= DeltaSeconds;
        const FVector Chest = N->GetActorLocation() + FVector(0, 0, 45.f);
        if (O.bSpinner)
        {
            // he turns round and round firing blind, the gun level and a little down (the street catches most of it)
            if (O.Stage == 0)
            {
                O.Aim = FMath::FInterpTo(O.Aim, .9f, DeltaSeconds, 3.f);   // (low ready: the gun stays up)
                if (O.Time > O.Pause) { O.Stage = 1; O.Time = 0.f; O.Left = 7 + FMath::RandRange(0, 3); }
            }
            else
            {
                O.Aim = FMath::FInterpTo(O.Aim, 1.f, DeltaSeconds, 8.f);
                O.Yaw += 175.f * DeltaSeconds;
                if (O.Time > .3f && O.Left > 0)
                {
                    O.Time = 0.f; --O.Left;
                    FVector M, D;
                    if (N->GetGunMuzzle(M, D)) { Fire(I, M, (FRotator(-7.f - FMath::FRandRange(0.f, 5.f), O.Yaw + FMath::FRandRange(-4.f, 4.f), 0).Vector())); ++SpinShots; }
                }
                if (O.Left <= 0 && O.Time > .5f) { O.Stage = 0; O.Time = 0.f; O.Pause = FMath::FRandRange(2.5f, 4.f); }
            }
            N->SetActorRotation(FRotator(0, O.Yaw, 0)); N->SetHomeYaw(O.Yaw);
            N->SetAim(Chest + FRotator(-10.f, O.Yaw, 0).Vector() * 300.f, O.Aim);
        }
        else
        {
            // pick a mark: the nearest dinosaur in his line, or the rat when it is close in front of him on the street
            if (O.Stage == 0)
            {
                O.Aim = FMath::FInterpTo(O.Aim, .9f, DeltaSeconds, 3.f);   // (low ready: the gun stays up, pointed down the street)
                if (O.Time > O.Pause)
                {
                    AActor* Best = nullptr; double BestD = 4200.0 * 4200.0;
                    auto Consider = [&](AActor* A) { if (!A) return; const double D2 = FVector::DistSquared2D(A->GetActorLocation(), Chest); if (D2 < BestD && Clear(Chest, A->GetActorLocation() + FVector(0, 0, 40.f), A)) { BestD = D2; Best = A; } };
                    for (AChultRaptor* R : Raptors) if (R && R->GetState() != AChultRaptor::EState::Dead) Consider(R);
                    Consider(Rex);
                    O.bAtChuck = false;
                    const FVector ToChuck = ChuckAt - Chest;
                    if (bChuckOnStreet && ToChuck.Size2D() < 2200.f && FVector::DotProduct(ToChuck.GetSafeNormal2D(), N->GetActorForwardVector()) > .2f
                        && Clear(Chest, ChuckAt, nullptr) && (!Best || FMath::FRand() < .45f))
                    { Best = Chuck; O.bAtChuck = true; }
                    O.Mark = Best;
                    O.Stage = Best ? 1 : 0; O.Time = 0.f; O.Pause = FMath::FRandRange(.8f, 1.5f);
                }
            }
            AActor* Mark = O.Mark.Get();
            if (O.Stage >= 1 && Mark)
            {
                const bool bRat = Mark == Chuck;
                O.Target = Mark->GetActorLocation() + (bRat ? FVector(0, 0, -ChuckHalf * .3f) : FVector(0, 0, Mark == Rex ? 120.f : 30.f));
                const float Want = static_cast<float>((O.Target - Chest).Rotation().Yaw);
                O.Yaw = FMath::FixedTurn(O.Yaw, Want, 140.f * DeltaSeconds);
                N->SetActorRotation(FRotator(0, O.Yaw, 0)); N->SetHomeYaw(O.Yaw);
                O.Aim = FMath::FInterpTo(O.Aim, 1.f, DeltaSeconds, 5.f);
                if (O.Stage == 1)
                {
                    // the tell: the gun comes up and steadies on its mark (longer on the rat)
                    if (O.Time > (bRat ? 1.05f : .7f)) { O.Stage = 2; O.Time = 10.f; O.Left = bRat ? 2 : FMath::RandRange(2, 4); }
                }
                else if (O.Time > (bRat ? .55f : .32f))
                {
                    O.Time = 0.f;
                    FVector M, D;
                    if (N->GetGunMuzzle(M, D))
                    {
                        const FVector Dir = ((O.Target - M).GetSafeNormal().Rotation() + FRotator(FMath::FRandRange(-1.5f, 1.5f), FMath::FRandRange(-2.5f, 2.5f), 0)).Vector();
                        Fire(I, M, Dir); ShotsAtChuck += bRat;
                    }
                    if (--O.Left <= 0) { O.Stage = 0; O.Time = 0.f; O.Pause = FMath::FRandRange(1.2f, 2.6f); }
                }
            }
            else if (O.Stage >= 1) { O.Stage = 0; O.Time = 0.f; }
            N->SetAim(O.Stage >= 1 ? O.Target : Chest + FRotator(-35.f, O.Yaw, 0).Vector() * 300.f, O.Aim);
        }
        if (Flashes.IsValidIndex(I) && Flashes[I])
        {
            FVector M, D;
            if (O.Flash > 0.f && N->GetGunMuzzle(M, D)) { Flashes[I]->SetWorldLocation(M + D * 20.f); Flashes[I]->SetIntensity(900.f); }
            else Flashes[I]->SetIntensity(0.f);
        }
    }
    // ---- the bullets: swept each frame; stopped by whatever they meet; a hit on him costs him sanity
    for (int32 I = Bullets.Num() - 1; I >= 0; --I)
    {
        FBullet& B = Bullets[I];
        const FVector From = B.P, To = B.P + B.V * DeltaSeconds;
        B.Age += DeltaSeconds;
        if (Chuck && !bTestSparePlayer && !Chuck->IsAstral())
        {
            FVector OnShot, OnRat;
            FMath::SegmentDistToSegmentSafe(From, To, ChuckAt - FVector(0, 0, ChuckHalf * .7f), ChuckAt + FVector(0, 0, ChuckHalf * .7f), OnShot, OnRat);
            if (FVector::Dist(OnShot, OnRat) < 26.f)
            {
                if (Chuck->TakeBite(From - B.V.GetSafeNormal() * 300.f, 1)) { ++HitsOnChuck; UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_POLICE_HIT hits=%d sanity=%d"), HitsOnChuck, Chuck->GetSanity()); }
                Sparks.Add(FVector4(OnShot, 0.f));
                Bullets.RemoveAtSwap(I); continue;
            }
        }
        FHitResult H;
        if (World->LineTraceSingleByChannel(H, From, To, ECC_Visibility, Q))
        {
            ShotsBlocked += !Cast<AChultRaptor>(H.GetActor()) && !Cast<AChultTRex>(H.GetActor());
            Sparks.Add(FVector4(H.ImpactPoint, 0.f));
            Bullets.RemoveAtSwap(I); continue;
        }
        B.P = To;
        if (B.Age > BulletLife) Bullets.RemoveAtSwap(I);
    }
    for (int32 I = Sparks.Num() - 1; I >= 0; --I) if ((Sparks[I].W += DeltaSeconds) > .16f) Sparks.RemoveAtSwap(I);
    BuildFx();
}

void ACityCarnage::BuildFx()
{
    if (!Fx || !Kit) return;
    const FVector O = GetActorLocation();
    FMapSurf S, K;
    auto Streak = [&](const FVector& A, const FVector& B, float W, const FColor& C)
    {
        const FVector D = (B - A).GetSafeNormal();
        for (const FVector& Side : {FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal(), FVector::UpVector})
        {
            const FVector X = FVector::VectorPlaneProject(Side, D).GetSafeNormal() * W;
            const FVector Nn = FVector::CrossProduct(D, X).GetSafeNormal();
            S.Face(A - X - O, B - X - O, B + X - O, A + X - O, Nn, C); S.Face(A - X - O, B - X - O, B + X - O, A + X - O, -Nn, C);
        }
    };
    const FColor Tracer(255, 196, 110, 255), Flash(255, 214, 140, 255), Spark(255, 170, 80, 255);
    for (const FBullet& B : Bullets) Streak(B.P - B.V.GetSafeNormal() * 70.f, B.P, .7f, Tracer);
    for (const FVector4& P : Sparks)
    {
        const FVector C(P.X, P.Y, P.Z);
        const float R = 6.f + 40.f * static_cast<float>(P.W);
        for (int32 K2 = 0; K2 < 3; ++K2) { const FVector D = FRotator(35.f + 20.f * K2, K2 * 120.f + P.X, 0).Vector(); Streak(C, C + D * R, .6f, Spark); }
    }
    for (int32 I = 0; I < Officers.Num(); ++I)
    {
        ADockNPC* N = Officers[I];
        if (!N) continue;
        FVector M, D;
        const bool bGun = N->GetGunMuzzle(M, D);
        if (bGun && Cops[I].Flash > 0.f)
            for (int32 K2 = 0; K2 < 4; ++K2)
            {
                const FVector Sd = FRotator(0, 0, K2 * 45.f).RotateVector(FVector::CrossProduct(D, FVector::UpVector).GetSafeNormal());
                Streak(M, M + D * 34.f + Sd * 9.f, 3.5f, Flash); Streak(M - Sd * 9.f, M + Sd * 9.f, 2.f, Flash);
            }
        // the pistol (dark steel, along the line from the hands) and the cap (navy, a black peak)
        if (bGun)
        {
            const float Yaw = static_cast<float>(D.Rotation().Yaw), Pitch = static_cast<float>(D.Rotation().Pitch);
            const FVector G = M - D * 10.f;
            K.Box(G - O, FVector(10.f, 1.6f, 2.4f + FMath::Abs(Pitch) * .0f), Yaw, KS(4, .025f, .025f, .028f));
            K.Box(G - D * 6.f - FVector(0, 0, 5.f) - O, FVector(2.2f, 1.5f, 4.f), Yaw, KS(4, .03f, .028f, .026f));
        }
        if (UPoseableMeshComponent* Body = N->GetBody())
        {
            const FVector Head = Body->GetBoneLocationByName(TEXT("head"), EBoneSpaces::WorldSpace);
            const float Yaw = static_cast<float>(N->GetActorRotation().Yaw);
            const FVector F = FRotator(0, Yaw, 0).Vector();
            K.Box(Head + FVector(0, 0, 11.5f) - F * 1.f - O, FVector(11.f, 10.f, 4.5f), Yaw, KS(7, .014f, .018f, .05f));
            K.Box(Head + FVector(0, 0, 8.5f) + F * 10.f - O, FVector(5.5f, 8.5f, .8f), Yaw, KS(7, .01f, .01f, .012f));
            K.Box(Head + FVector(0, 0, 12.5f) + F * 10.8f - O, FVector(.6f, 2.f, 1.6f), Yaw, KS(4, .6f, .5f, .2f));   // the badge
        }
    }
    Fx->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
    Kit->CreateMeshSection(0, K.V, K.T, K.N, K.UV, K.C, K.Tan, false);
}

bool ACityCarnage::IsTearWindPlaying() const { return TearWind && TearWind->IsPlaying(); }

void ACityCarnage::TickTear(AChuckCharacter* Chuck)
{
    // chunks of the road and Chult's earth hanging in the opening's rim, turning slowly, bobbing; a drift of fir needles
    // blown out of it onto the road (the wind). Lit, as the street.
    if (!TearBits) return;
    const float T = static_cast<float>(GetWorld()->GetTimeSeconds());
    const FVector O = GetActorLocation();
    FMapSurf S;
    const FColor Asphalt = KS(0, .2f, .2f, .21f), Earth = KS(8, .2f, .09f, .05f), Needle = KS(8, .05f, .07f, .04f);
    auto OBox = [&](const FVector& C, const FVector& H, const FQuat& Q, const FColor& Col)
    {
        const FVector Ax[] = {Q.RotateVector(FVector(H.X, 0, 0)), Q.RotateVector(FVector(0, H.Y, 0)), Q.RotateVector(FVector(0, 0, H.Z))};
        for (int32 F = 0; F < 6; ++F)
        {
            const int32 A = F / 2; const float Sg = F % 2 ? -1.f : 1.f;
            const FVector N = Ax[A] * Sg, U = Ax[(A + 1) % 3], V = Ax[(A + 2) % 3];
            S.Face(C + N - U - V - O, C + N + U - V - O, C + N + U + V - O, C + N - U + V - O, N.GetSafeNormal(), Col);
        }
    };
    for (int32 I = 0; I < 11; ++I)
    {
        const float Seed = I * 1.618f;
        const float A = FMath::Frac(Seed) * PI * .9f + .05f * PI;                 // round the opening's arch
        const float Rr = TearHalfW + 70.f + 90.f * FMath::Frac(Seed * 3.1f);
        const float Y = TearY + FMath::Cos(A) * Rr * 1.1f, Z = 120.f + FMath::Sin(A) * (TearH * .82f) + 25.f * FMath::Sin(T * (.5f + .1f * I) + I);
        const FVector C = CityWorld(DayLocal(D6X1 - 40.f - 50.f * FMath::Frac(Seed * 7.f) + 15.f * FMath::Sin(T * .3f + I), Y, Z));
        const FQuat Q = FQuat(FVector(.3f, .8f, .5f).GetSafeNormal(), T * (.25f + .08f * I) + I) * FQuat(FVector::UpVector, I);
        const FVector H(12.f + 14.f * FMath::Frac(Seed * 5.f), 18.f + 22.f * FMath::Frac(Seed * 9.f), 6.f + 8.f * FMath::Frac(Seed * 13.f));
        OBox(C, H, Q, I % 3 == 0 ? Earth : Asphalt);
    }
    for (int32 I = 0; I < 26; ++I)
    {
        const float Life = 3.4f, Ph = FMath::Frac(T / Life + I * .137f);
        const float Y = TearY + (FMath::Frac(I * .61f) - .5f) * 2.f * TearHalfW * .8f + 60.f * FMath::Sin(T * 1.3f + I);
        const FVector C = CityWorld(DayLocal(D6X1 + 80.f - Ph * 900.f, Y, 30.f + 280.f * FMath::Frac(I * .29f) * (1.f - Ph) + 15.f * FMath::Sin(T * 6.f + I)));
        OBox(C, FVector(4.f, .5f, .4f), FQuat(FVector(0, 0, 1), T * 3.f + I) * FQuat(FVector(1, 0, 0), T * 5.f + I), Needle);
    }
    TearBits->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false);
    if (Chuck && !bTearEntered)
    {
        const FVector L = DayToLocal(Chuck->GetActorLocation());
        if (L.X > D6X1 + 150.f && L.X < D6X1 + TearDeep && FMath::Abs(L.Y - TearY) < 900.f && L.Z > -200.f && L.Z < TearRoof)
        {
            bTearEntered = true;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_CITY_TEAR_ENTER at=%s"), *L.ToCompactString());
        }
    }
}
