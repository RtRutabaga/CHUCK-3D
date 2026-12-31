#include "WardAmbience.h"
#include "DockEnding.h"
#include "DockNPC.h"
#include "DockQuarter.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

static TWeakObjectPtr<AWardAmbience> TheWardAmbience;
static constexpr float WardLevel = .68f;   // (2026-12-31, the user: "slightly reduce the town background noises") all of it but the bell
AWardAmbience* AWardAmbience::Get() { return TheWardAmbience.Get(); }
AWardAmbience::AWardAmbience() { PrimaryActorTick.bCanEverTick = true; SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root"))); }

USoundBase* AWardAmbience::Load(const FString& Name)
{
    if (const auto* S = Sounds.Find(Name)) return *S;
    USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), *Name, *Name));
    if (!S) { ++Missing; UE_LOG(LogTemp, Warning, TEXT("CHUCK_WARD_SOUND_MISSING %s"), *Name); }
    Sounds.Add(Name, S); return S;
}

USoundAttenuation* AWardAmbience::Reach(float Inner, float Falloff)
{
    USoundAttenuation* A = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& S = A->Attenuation;
    S.bAttenuate = S.bSpatialize = true; S.AttenuationShape = EAttenuationShape::Sphere; S.AttenuationShapeExtents = FVector(Inner, 0, 0); S.FalloffDistance = Falloff; S.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; S.dBAttenuationAtMax = -46.f;
    S.bAttenuateWithLPF = true; S.LPFRadiusMin = Inner * 2.f; S.LPFRadiusMax = Inner + Falloff; S.LPFFrequencyAtMax = 2600.f;
    Reaches.Add(A); return A;
}

void AWardAmbience::BeginPlay()
{
    Super::BeginPlay(); TheWardAmbience = this; Random.GenerateNewSeed(); const float Z = WardData::TerraceZ;
    const auto Around = [&](const TCHAR* Name) { UAudioComponent* C = NewObject<UAudioComponent>(this); C->SetupAttachment(RootComponent); C->SetSound(Load(Name)); C->bAutoActivate = false; C->bAllowSpatialization = false; C->SetVolumeMultiplier(0.f); C->RegisterComponent(); return C; };
    Crowd = Around(TEXT("SFX_WardCrowd_Loop")); Street = Around(TEXT("SFX_WardStreet_Loop"));
    const auto Place = [&](const TCHAR* Name, const FVector& At, float Volume, float Inner, float Falloff, float Pitch)
    {
        UAudioComponent* C = NewObject<UAudioComponent>(this); C->SetupAttachment(RootComponent); C->SetWorldLocation(At); C->SetSound(Load(Name)); C->bAutoActivate = false; C->AttenuationSettings = Reach(Inner, Falloff); C->SetPitchMultiplier(Pitch);
        C->SetVolumeMultiplier(Volume); C->RegisterComponent(); Places.Add(C); PlaceVolume.Add(Volume);
    };
    // where they stand (DockTownsfolk.cpp, DockQuarter.cpp): the stalls either side of the square, the couples talking, the garden
    Place(TEXT("SFX_WardTalk_Loop_00"), FVector(80, -6400, 90), .85f, 170, 1500, 1.f); Place(TEXT("SFX_WardTalk_Loop_01"), FVector(-110, -7540, 90), .8f, 160, 1400, .98f);
    Place(TEXT("SFX_WardTalk_Loop_02"), FVector(905, -6970, 100), .75f, 120, 1100, 1.02f); Place(TEXT("SFX_WardTalk_Loop_03"), FVector(-1590, -6925, Z + 80), .75f, 120, 1100, .96f);
    Place(TEXT("SFX_WardTalk_Loop_01"), FVector(260, -5250, 110), .5f, 150, 1100, 1.05f);
    Place(TEXT("SFX_WardInn_Loop"), FVector(1010, -7250, 110), .8f, 110, 850, 1.f); Place(TEXT("SFX_WardChildren_Loop"), FVector(-1900, -8300, Z + 120), .55f, 300, 2200, 1.f);
    // now and then, each from where it would come
    const auto Now = [&](const TCHAR* Stem, int32 Count, float Volume, float Weight, float Inner, float Falloff, TArray<FVector> At) { FNow N; N.Stem = Stem; N.Count = Count; N.Volume = Volume; N.Weight = Weight; N.Reach = Reach(Inner, Falloff); N.At = MoveTemp(At); for (int32 I = 0; I < Count; ++I) Load(FString::Printf(TEXT("SFX_%s_%02d"), Stem, I)); Nows.Add(MoveTemp(N)); };
    Now(TEXT("WardLaugh"), 3, .5f, 2.f, 200, 1800, {FVector(420, -6400, 110), FVector(905, -6970, 110), FVector(-290, -7585, 100), FVector(1010, -7250, 110)});
    Now(TEXT("WardCoins"), 2, .5f, 2.f, 120, 900, {FVector(-250, -6400, 95), FVector(420, -6410, 95), FVector(-300, -7530, 95)});
    Now(TEXT("WardBroom"), 2, .55f, 1.5f, 150, 1100, {FVector(40, -5480, 10), FVector(980, -7390, 10), FVector(-945, -5720, 10)});
    Now(TEXT("WardHammer"), 2, .5f, 1.2f, 300, 2600, {FVector(-2250, -5575, 160), FVector(1300, -8600, 200)});
    Now(TEXT("WardPigeon"), 3, .6f, 2.f, 200, 1500, {FVector(150, -6950, 330), FVector(800, -7690, 620), FVector(-340, -5720, 640), FVector(-560, -7420, 420)});
    Now(TEXT("WardDog"), 1, .45f, 1.f, 350, 3200, {FVector(-2600, -7600, 60), FVector(1700, -8700, 60)});
    Now(TEXT("WardHooves"), 1, .8f, 1.f, 300, 2600, {FVector(980, -9150, 40)});
    Now(TEXT("WardNeigh"), 2, .5f, .7f, 350, 3000, {FVector(980, -9300, 140)});
    Now(TEXT("WardDishes"), 2, .5f, 1.f, 130, 900, {FVector(1010, -7250, 120), FVector(-640, -7700, 420)});
    Now(TEXT("WardBell"), 1, .8f, 0.f, 900, 9000, {WardData::BellTower + FVector(0, 0, WardData::BellFloor + 150.f)});
    UE_LOG(LogTemp, Display, TEXT("CHUCK_WARD_AMBIENCE places=%d kinds=%d sounds=%d missing=%d"), Places.Num(), Nows.Num(), Sounds.Num(), Missing);
}

int32 AWardAmbience::GetPlaying() const { int32 N = (Crowd && Crowd->IsPlaying()) + (Street && Street->IsPlaying()); for (const auto& P : Places) N += P && P->IsPlaying(); return N; }

void AWardAmbience::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds); const APawn* Who = UGameplayStatics::GetPlayerPawn(this, 0); if (!Who) return;
    using namespace WardData; const FVector P = Who->GetActorLocation(); const double T = GetWorld()->GetTimeSeconds();
    // how far into it he is: nothing past the plaza's middle, all of it once he is through the gate; thinner up on the roofs
    const float Out = FVector2D(FMath::Max3(X0 - float(P.X), 0.f, float(P.X) - X1), FMath::Max3(Y0 - float(P.Y), 0.f, float(P.Y) - Y1)).Size(), In = FMath::Square(1.f - FMath::Clamp(Out / 1500.f, 0.f, 1.f));
    const float High = FMath::Clamp((float(P.Z) - 350.f) / 1500.f, 0.f, 1.f), Square = 1.f - FMath::SmoothStep(700.f, 2300.f, float(FVector2D::Distance(FVector2D(P), FVector2D(150.f, -6950.f))));
    bool bTalk = false; for (TActorIterator<ADockNPC> It(GetWorld()); It && !bTalk; ++It) bTalk = It->IsSpeaking() && FVector::DistSquared(It->GetActorLocation(), P) < FMath::Square(700.f);
    Duck = FMath::FInterpTo(Duck, ADockEnding::Playing() ? 0.f : bTalk ? .38f : 1.f, DeltaSeconds, 1.8f); Bed = FMath::FInterpTo(Bed, In, DeltaSeconds, 2.f);
    const float All = Bed * Duck * (1.f - .55f * High); const bool bOn = Bed > .004f && Duck > .01f;
    const auto Keep = [bOn](UAudioComponent* C, float V, float Mind) { if (!C || !C->Sound) return; if (bOn && !C->IsPlaying()) C->Play(FMath::FRandRange(0.f, Mind)); else if (!bOn && C->IsPlaying()) C->Stop(); if (bOn) C->SetVolumeMultiplier(FMath::Max(V, .0005f)); };
    Keep(Crowd, WardLevel * All * (.2f + .6f * Square), 40.f); Keep(Street, WardLevel * All * (.55f - .25f * Square), 40.f);
    for (int32 I = 0; I < Places.Num(); ++I) Keep(Places[I], WardLevel * Duck * FMath::Min(1.f, Bed * 2.f) * PlaceVolume[I], 25.f);
    if (!bOn || Duck < .3f) { NextAt = FMath::Max(NextAt, T + 1.5); return; }
    const auto Play = [&](int32 K) { const FNow& N = Nows[K]; const FVector At = N.At[Random.RandHelper(N.At.Num())]; if (USoundBase* S = Load(FString::Printf(TEXT("SFX_%s_%02d"), *N.Stem, Random.RandHelper(N.Count)))) { UGameplayStatics::PlaySoundAtLocation(this, S, At, WardLevel * N.Volume * Duck, Random.FRandRange(.95f, 1.05f), 0.f, N.Reach); ++Heard; } };
    // the bell: noon as he first comes in, twelve strokes; after that one for each five minutes
    if (BellAt < 0. && In > .95f) { BellAt = T + 6.; Strokes = 12; }
    if (BellAt > 0. && T > BellAt) { const FNow& N = Nows.Last(); if (USoundBase* S = Load(TEXT("SFX_WardBell_00"))) { UGameplayStatics::PlaySoundAtLocation(this, S, N.At[0], N.Volume * Duck, .84f, 0.f, N.Reach); ++Heard; } BellAt = T + (--Strokes > 0 ? 3.1 : 300.); if (Strokes <= 0) Strokes = 1; }
    if (T > NextAt)
    {
        float Sum = 0.f; for (int32 K = 0; K < Nows.Num(); ++K) if (K != Last) Sum += Nows[K].Weight; float R = Random.FRand() * Sum; int32 Pick = 0;
        for (int32 K = 0; K < Nows.Num(); ++K) { if (K == Last || Nows[K].Weight <= 0.f) continue; Pick = K; R -= Nows[K].Weight; if (R <= 0.f) break; }
        Play(Pick); Last = Pick; NextAt = T + Random.FRandRange(3.5f, 9.f);
    }
}
