// The blast that ends the desert, the flight between worlds, and him back on the docks (Claude, 2026-12-25; DesertBlast.h).
#include "DesertBlast.h"
#include "DesertMend.h"
#include "DesertSetting.h"
#include "DesertSiege.h"
#include "DesertTrio.h"
#include "FeyMesh.h"
#include "ChuckCharacter.h"
#include "ChuckClimbable.h"
#include "ChuckClipData.h"
#include "DockGameMode.h"
#include "DockNPC.h"
#include "DockReturn.h"
#include "DockMidday.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Widgets/Images/SImage.h"

namespace DesertBlastData
{
    float BlEase(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    float BlSpan(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    const TCHAR* const BlHome = TEXT("/Game/Maps/WaterdeepDocks");
    // the 2D scene's order (city, Chult, Feywild, Phlegethos, ship, courtyard, frost, the desert last), the temple beside its jungle;
    // the numbers are DesertTrio.cpp's worlds. A world stops coming LeaveFrom + N * LeaveEvery seconds into the flight.
    constexpr int32 BlWorlds = 9; constexpr int32 BlLeave[BlWorlds] = {3, 8, 7, 1, 4, 5, 6, 0, 2}; constexpr float BlLeaveFrom = 3.2f, BlLeaveEvery = .6f;
    constexpr float BlFront = 16000.f, BlBehind = -4200.f;
    const FVector BlAt(185000.f, 2100.f, 150000.f);   // (over the arena, desert-local: far above anything, still the desert's own space)
    // what goes across the load with him
    struct FBlCarry { bool bOn = false, bSkipped = false; int32 Cigarettes = 0, Sanity = 0, Climbs = 0, Grips = 0, Npcs = 0; double LeftAt = 0.; TWeakObjectPtr<UAudioComponent> Song; };
    FBlCarry& BlCarry() { static FBlCarry C; return C; }
    TWeakPtr<SImage> BlWhite;
    bool BlTest() { return FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertTest")); }
    struct FBlShot { float At; const TCHAR* Name; };
    const FBlShot BlShots[] = {{.5f, TEXT("v00_Lifted")}, {1.5f, TEXT("v01_Parting")}, {2.6f, TEXT("v02_Apart")}, {3.55f, TEXT("v03_Blast")}, {5.6f, TEXT("v04_Flight")}, {7.4f, TEXT("v05_Flight2")}, {8.8f, TEXT("v06_Side")}, {10.4f, TEXT("v07_Side2")},
        {11.8f, TEXT("v08_Ahead")}, {13.6f, TEXT("v09_Ahead2")}, {15.2f, TEXT("v10_Broken")}, {18.4f, TEXT("v11_Broken2")}, {20.6f, TEXT("v20_City")}, {21.9f, TEXT("v20_City2")}, {24.5f, TEXT("v20_City3")}, {26.4f, TEXT("v21_Temple")}, {27.8f, TEXT("v21_Temple2")}, {30.4f, TEXT("v21_Temple3")},
        {32.3f, TEXT("v22_Chult")}, {33.7f, TEXT("v22_Chult2")}, {36.4f, TEXT("v22_Chult3")}, {38.1f, TEXT("v23_Fey")}, {39.3f, TEXT("v23_Fey2")}, {41.6f, TEXT("v23_Fey3")}, {43.3f, TEXT("v24_Hell")}, {44.6f, TEXT("v24_Hell2")}, {46.9f, TEXT("v24_Hell3")}, {48.6f, TEXT("v25_Ship")}, {49.8f, TEXT("v25_Ship2")}, {52.1f, TEXT("v25_Ship3")},
        {53.8f, TEXT("v26_Castle")}, {54.9f, TEXT("v26_Castle2")}, {57.1f, TEXT("v26_Castle3")}, {58.7f, TEXT("v27_Frost")}, {59.7f, TEXT("v27_Frost2")}, {61.7f, TEXT("v27_Frost3")}, {63.4f, TEXT("v28_Desert")}, {64.7f, TEXT("v28_Desert2")}, {67.1f, TEXT("v28_Desert3")}, {68.6f, TEXT("v30_Whole")}, {71.6f, TEXT("v31_Leaving")}, {74.f, TEXT("v32_LastLeaves")}, {76.5f, TEXT("v33_Home")}, {78.4f, TEXT("v34_Home2")}, {80.2f, TEXT("v35_White")}};
    const FBlShot BlHomeShots[] = {{2.f, TEXT("w00_Opening")}, {4.4f, TEXT("w01_Docks")}, {7.f, TEXT("w02_LookLeft")}, {8.6f, TEXT("w03_LookRight")}, {11.2f, TEXT("w04_Drag")}, {13.4f, TEXT("w05_Smoke")}};
    int32 BlNpcs() { int32 N = 0; for (const auto& P : ADockNPC::All()) N += P.IsValid(); return N; }
}
using namespace DesertBlastData;

ADesertBlast::ADesertBlast() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PrePhysics; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

bool ADesertBlast::IsReturn(const UWorld* World)
{
    const AGameModeBase* Mode = World ? World->GetAuthGameMode() : nullptr;
    return Mode && UGameplayStatics::ParseOption(Mode->OptionsString, TEXT("ChuckStart")) == TEXT("DocksReturn");
}

// White over everything, the bars too, and it stays on the glass while the level loads.
void ADesertBlast::ShowWhite(float Opacity)
{
    UGameViewportClient* View = GEngine ? GEngine->GameViewport : nullptr; if (!View) return; TSharedPtr<SImage> W = BlWhite.Pin();
    if (Opacity <= 0.f) { if (W.IsValid()) View->RemoveViewportWidgetContent(W.ToSharedRef()); BlWhite.Reset(); return; }
    if (!W.IsValid()) { TSharedRef<SImage> Made = SNew(SImage).Image(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).ColorAndOpacity(FLinearColor::White).Visibility(EVisibility::HitTestInvisible); View->AddViewportWidgetContent(Made, 10000); W = Made; BlWhite = W; }
    W->SetRenderOpacity(FMath::Clamp(Opacity, 0.f, 1.f));
}

void ADesertBlast::GoHome(UWorld* World, AChuckCharacter* Chuck, UAudioComponent* Song, bool bSkipped)
{
    FBlCarry& Q = BlCarry(); Q.bOn = true; Q.bSkipped = bSkipped; Q.LeftAt = FPlatformTime::Seconds();
    Q.Cigarettes = Chuck ? Chuck->GetCigarettes() : 0; Q.Sanity = Chuck ? FMath::Max(1, Chuck->GetSanity()) : AChuckCharacter::MaxSanity;
    if (Song) { Song->AddToRoot(); Q.Song = Song; }
    ShowWhite(1.f); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->SetSuppressTransitionMessage(true);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_HOME skipped=%d cigarettes=%d sanity=%d song=%d"), bSkipped, Q.Cigarettes, Q.Sanity, Song && Song->IsPlaying());
    UGameplayStatics::OpenLevel(World, FName(BlHome), true, TEXT("ChuckStart=DocksReturn"));
}

ADesertBlast* ADesertBlast::StartBlast(AChuckCharacter* Chuck, ADesertTrio* Trio)
{
    UWorld* World = Chuck ? Chuck->GetWorld() : nullptr; if (!World || !Trio) return nullptr;
    auto* S = World->SpawnActor<ADesertBlast>(DesertOrigin(), FRotator::ZeroRotator); if (!S) return nullptr;
    S->Chuck = Chuck; S->Trio = Trio; S->Rand.Initialize(251226); S->Began = FPlatformTime::Seconds(); Chuck->AddTickPrerequisiteActor(S);
    S->Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator); S->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    S->From = Chuck->GetActorLocation(); S->Yaw0 = Chuck->GetActorRotation().Yaw; S->East = (DesertWorld(Trio->GetRiftAt()) - S->From).GetSafeNormal2D();
    // low behind him with the rift beyond, wherever nothing stands between
    FCollisionQueryParams Q(TEXT("DesertBlastLens"), false, Chuck); float Best = -1.f;
    for (const float A : {16.f, -16.f, 34.f, -34.f, 55.f, -55.f, 80.f, -80.f})
    {
        const FVector Want = S->From + FRotator(0, A, 0).RotateVector(-S->East) * 430.f + FVector(0, 0, 52.f); FHitResult Hit;
        const float Clear = World->SweepSingleByChannel(Hit, S->From + FVector(0, 0, 45.f), Want, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(22.f), Q) ? Hit.Time : 1.f;
        if (Clear > Best + .02f) { Best = Clear; S->LowLens = FMath::Lerp(S->From + FVector(0, 0, 45.f), Want, double(FMath::Max(.3f, Clear))); } if (Best >= 1.f) break;
    }
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->SetViewTargetWithBlend(S->Camera, .5f, VTBlend_EaseInOut, 2.f);
    if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) Mode->FadeOutMusic(2.6f);
    if (auto* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_DesertArrival.SW_DesertArrival"))) { S->Song = UGameplayStatics::CreateSound2D(World, W, 1.f, 1.f, 0.f, nullptr, true, false); }
    if (auto* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_FallRush_00.SFX_FallRush_00"))) S->Air = UGameplayStatics::CreateSound2D(World, W, 1.f, 1.f, 0.f, nullptr, false, false);
    for (UAudioComponent* A : {S->Song.Get(), S->Air.Get()}) if (A) { A->bOverridePriority = true; A->Priority = 100.f; }   // (the fight is loud: without this the engine drops the music for a voice)
    Trio->BreakApart(DesertLocal(S->From));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_START at=%s lens_clear=%.2f song=%d air=%d"), *DesertLocal(S->From).ToCompactString(), Best, S->Song != nullptr, S->Air != nullptr);
    S->Mend = ADesertMend::Ready(Trio->GetOwner()); S->Lens(0.f); return S;
}

ADesertBlast* ADesertBlast::StartReturn(AChuckCharacter* Chuck)
{
    UWorld* World = Chuck ? Chuck->GetWorld() : nullptr; if (!World) return nullptr;
    auto* S = World->SpawnActor<ADesertBlast>(Chuck->GetActorLocation(), FRotator::ZeroRotator); if (!S) return nullptr;
    FBlCarry& Q = BlCarry(); S->bReturn = true; S->Chuck = Chuck; S->Began = FPlatformTime::Seconds(); Chuck->AddTickPrerequisiteActor(S);
    if (Q.bOn) { Chuck->SetCigarettes(Q.Cigarettes); Chuck->SetSanity(Q.Sanity); S->Song = Q.Song.Get(); if (S->Song) S->Song->RemoveFromRoot(); }
    // his feet on the boards at the pier's end, where the title found him (DockMenu.cpp TitleChuckAt)
    S->Feet = FVector(740.f, 30.f, 40.f); S->Yaw0 = -14.f; FHitResult Hit; FCollisionQueryParams P(TEXT("DocksReturn"), false, Chuck);
    if (World->LineTraceSingleByChannel(Hit, S->Feet + FVector(0, 0, 40.f), S->Feet - FVector(0, 0, 120.f), ECC_Visibility, P)) S->Feet = Hit.ImpactPoint;
    S->Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator); S->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->SetViewTarget(S->Camera);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DOCKS_RETURN_START skipped=%d load_seconds=%.1f song=%d cigarettes=%d sanity=%d"), Q.bSkipped, Q.bOn ? FPlatformTime::Seconds() - Q.LeftAt : 0., S->Song && S->Song->IsPlaying(), Chuck->GetCigarettes(), Chuck->GetSanity());
    ShowWhite(1.f); if (Q.bSkipped) S->bSkipping = true; Q.bOn = false; S->PoseReturn(0.f); S->Lens(0.f); return S;
}

void ADesertBlast::EndPlay(const EEndPlayReason::Type Reason)
{
    if (!bHome && !bReturn) ShowWhite(0.f);   // (broken off some other way than home)
    if (Air) Air->Stop(); Super::EndPlay(Reason);
}

void ADesertBlast::Skip()
{
    if (bSkipping || bDone || bHome) return; bSkipping = true; SkipAt = Clock; SkipWhite = WhiteNow();
    if (Air) Air->FadeOut(.4f, 0.f); if (Song && Song->IsPlaying()) Song->FadeOut(bReturn ? 1.5f : .5f, 0.f);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_SKIP at=%.2f return=%d"), Clock, bReturn);
    if (bReturn) FinishReturn();
}

float ADesertBlast::WhiteNow() const
{
    const float T = Clock; if (bReturn) return 1.f - BlEase(BlSpan(T, Open, bSkipping ? Open + .9f : OpenBy));
    float W = 0.f;
    if (T >= Blast) W = T < Flight ? FMath::Max(.75f * FMath::Exp(-(T - Blast) * 5.f), BlEase(BlSpan(T, Blast + .25f, White))) : 1.f - BlEase(BlSpan(T, Flight, Flight + 1.2f));
    W = FMath::Max(W, BlEase(BlSpan(T, Out, Leave - .15f)));
    return bSkipping ? FMath::Max(W, FMath::Lerp(SkipWhite, 1.f, BlEase((T - SkipAt) / .45f))) : W;
}

FVector ADesertBlast::Him() const { const AChuckCharacter* C = Chuck.Get(); return C ? C->GetMesh()->GetComponentLocation() + C->GetMesh()->GetComponentQuat().RotateVector(FVector(0, 0, 32.f)) : FVector::ZeroVector; }

void ADesertBlast::Aim(const FVector& At, const FVector& To, float FocalMM, float FStop, float Roll, float Focus)
{
    UCameraComponent* L = Camera->GetCameraComponent(); FRotator R = (To - At).Rotation(); R.Roll = Roll; Camera->SetActorLocationAndRotation(At, R); L->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(36.f / (2.f * FocalMM))));
    FPostProcessSettings& P = L->PostProcessSettings; L->PostProcessBlendWeight = 1.f; P.bOverride_DepthOfFieldFstop = true; P.DepthOfFieldFstop = FStop; P.bOverride_DepthOfFieldSensorWidth = true; P.DepthOfFieldSensorWidth = 36.f;
    P.bOverride_DepthOfFieldFocalDistance = true; P.DepthOfFieldFocalDistance = FMath::Max(10.f, Focus > 0.f ? Focus : float(FVector::Dist(At, Him())));
}

// ---------------------------------------------------------------------------- the flight
void ADesertBlast::BuildFlight()
{
    const double T0 = FPlatformTime::Seconds();
    {   // the starry Astral all round, facing in
        FMapSurf S; constexpr int32 Segs = 64, Bands = 32; constexpr float Rad = 42000.f; TArray<TArray<int32>> G; G.SetNum(Bands + 1);
        for (int32 I = 0; I <= Bands; ++I) for (int32 J = 0; J <= Segs; ++J) { const float Th = PI * (-.5f + float(I) / Bands) * .999f, Ph = UE_TWO_PI * J / Segs; const FVector D(FMath::Cos(Ph) * FMath::Cos(Th), FMath::Sin(Ph) * FMath::Cos(Th), FMath::Sin(Th)); G[I].Add(S.Vert(D * Rad, -D, FVector2D::ZeroVector, FColor::White)); }
        for (int32 I = 0; I < Bands; ++I) for (int32 J = 0; J < Segs; ++J) S.Quad(G[I][J], G[I][J + 1], G[I + 1][J + 1], G[I + 1][J]);
        auto* M = NewObject<UProceduralMeshComponent>(this, TEXT("BlastSky")); M->SetupAttachment(RootComponent); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->bNeverDistanceCull = true; M->SetRelativeLocation(BlAt); M->RegisterComponent();
        M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); auto* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_DesertAstralSky.M_DesertAstralSky")); M->SetMaterial(0, Mat); M->SetBoundsScale(4.f); if (!Mat) UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING M_DesertAstralSky"));
    }
    if (ADesertTrio* T = Trio.Get())
    {
        TArray<ADesertTrio::FFlightPiece> Got; T->TakeForFlight(Got);
        for (const auto& G : Got) { FPiece P; P.C = G.C; P.World = G.World; P.R = G.R; P.Pace = Rand.FRandRange(.86f, 1.18f); P.bLarge = G.bLarge; P.Size = G.bLarge ? 1.f : Rand.FRandRange(.75f, 1.35f); P.Spin = FRotator(Rand.FRandRange(-1.f, 1.f), Rand.FRandRange(-1.f, 1.f), Rand.FRandRange(-1.f, 1.f)) * (G.bLarge ? 8.f : 26.f); Lane(P, 0.f); P.X = Rand.FRandRange(BlBehind * .4f, BlFront); Pieces.Add(P); }
    }
    Glow = NewObject<UPointLightComponent>(this, TEXT("BlastGlow")); Glow->SetupAttachment(RootComponent); Glow->SetIntensityUnits(ELightUnits::Candelas); Glow->SetIntensity(26.f); Glow->SetAttenuationRadius(1200.f); Glow->SetLightColor(FLinearColor(.82f, .8f, 1.f)); Glow->SetCastShadows(false); Glow->SetRelativeLocation(BlAt + FVector(120.f, -260.f, 190.f)); Glow->RegisterComponent();
    TSet<int32> W; for (const FPiece& P : Pieces) W.Add(P.World);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_FLIGHT pieces=%d worlds=%d seconds=%.2f"), Pieces.Num(), W.Num(), FPlatformTime::Seconds() - T0);
}

// a line past him for a piece: near, never through him nor through the lens (beside him to the south); late, only beyond him
void ADesertBlast::Lane(FPiece& P, float T)
{
    const bool bLate = T > ADesertMend::Start - Flight - 3.4f; const float Rb = P.R * P.Size;
    for (int32 K = 0; K < 24; ++K)
    {
        const float A = Rand.FRandRange(0.f, UE_TWO_PI), D = Rb + 260.f + 3000.f * FMath::Pow(Rand.FRand(), 1.5f) + (P.R > 600.f ? 700.f : 0.f); P.Y = D * FMath::Cos(A); P.Z = D * FMath::Sin(A) * .8f;
        if (bLate && P.Y < Rb + 300.f) continue; if (P.Y > -720.f - Rb && P.Y < 230.f + Rb && P.Z > -230.f - Rb && P.Z < 330.f + Rb) continue; break;
        }
    if (bLate && P.Y < Rb + 300.f) { P.Y = Rb + 900.f; P.Z = -Rb; }
    // its ground turned to him and to the lens (behind him, then ahead of him): the worlds are to be seen, not their roots
    const FVector In = FVector(0., -P.Y, -P.Z).GetSafeNormal(), Up = In * .75 + FVector(T < Ahead - Flight - 2.2f ? -.75 : .75, 0., .35) + FVector(Rand.GetUnitVector()) * (P.bLarge ? .25 : .5);
    if (P.C) P.C->SetRelativeRotation(FRotationMatrix::MakeFromZX(Up.GetSafeNormal(), Rand.GetUnitVector()).Rotator());
}

void ADesertBlast::TickPieces(float Dt, float T)
{
    const float Speed = FMath::Lerp(8800.f, 5600.f, BlEase(T / 9.f)); int32 In = 0;
    for (FPiece& P : Pieces)
    {
        if (P.bGone || !P.C) continue; const int32 Order = int32(MakeArrayView(BlLeave).Find(P.World)); const float Last = BlLeaveFrom + BlLeaveEvery * Order;
        P.X -= Speed * P.Pace * Dt;
        // (its world's time come: what is still ahead goes by and falls away, and no more of it follows)
        if (T > Last) { const float K = T - Last; const float L = FMath::Max(1.f, FMath::Sqrt(P.Y * P.Y + P.Z * P.Z)); P.Y += P.Y / L * 700.f * K * Dt; P.Z += (P.Z / L * 400.f - 900.f) * K * Dt; }
        if (P.X < BlBehind) { if (T > Last) { P.bGone = true; P.C->SetVisibility(false, true); continue; } P.X += BlFront - BlBehind; Lane(P, T); }
        P.C->SetRelativeLocation(BlAt + FVector(P.X, P.Y, P.Z)); P.C->AddLocalRotation(P.Spin * Dt); P.C->SetRelativeScale3D(FVector(P.Size * FMath::Clamp((BlFront - P.X) / 2600.f, .02f, 1.f))); ++In;
    }
    Streamed = In;
}

// ---------------------------------------------------------------------------- him
void ADesertBlast::PoseBlast(float Dt)
{
    AChuckCharacter* C = Chuck.Get(); if (!C) return; using EClip = AChuckCharacter::EClip; const float T = Clock;
    if (T < Flight)
    {
        // lifted off his feet, turned from the light and drawn backward toward it; then flung back the other way
        const float Tp = FMath::Min(T, Blast), Pull = 300.f * FMath::Square(FMath::Max(0.f, Tp - .7f)); FVector At = From + FVector(0, 0, 175.f * BlEase(Tp / 1.7f) + .22f * Pull + 5.f * FMath::Sin(Tp * 5.f)) + East * double(Pull * .55f);
        const float West = float((-East).Rotation().Yaw); FRotator R(FMath::Lerp(0.f, 24.f, BlEase(Tp / 1.4f)) + 5.f * FMath::Sin(Tp * 2.7f), Yaw0 + FMath::FindDeltaAngleDegrees(Yaw0, West) * BlEase((Tp - .15f) / 1.3f), 9.f * FMath::Sin(Tp * 2.1f));
        if (T > Blast) { const float S = T - Blast; At += (-East * 3600.f + FVector(0, 0, 900.f)) * S; R.Pitch += 520.f * S; }
        C->SetActorLocationAndRotation(At, R); if (C->Base != EClip::FallFlail) C->SetClip(EClip::FallFlail, 0, .35f); else C->BaseTime += Dt * .8f; return;
    }
    if (T >= ADesertMend::Start && Mend.IsValid()) { FVector At; FRotator R; Mend->Him(T, At, R); C->SetActorLocationAndRotation(At, R); if (C->Base != EClip::JumpLoop) C->SetClip(EClip::JumpLoop, 0, .5f); C->BaseTime += Dt * .22f; return; }
    // over and over, then belly down with his head the way he goes, slowly rolling; when nothing rushes any more, only drifting
    const float S = T - Flight, Calm = BlEase(BlSpan(S, 9.f, 13.f)), Over = 1.f - BlEase(BlSpan(S, .4f, 3.1f));
    C->SetActorLocationAndRotation(DesertWorld(BlAt) + FVector(26.f * FMath::Sin(S * .8f), 34.f * FMath::Sin(S * .55f), 22.f * FMath::Sin(S * 1.1f)), FRotator(-90.f + 7.f * FMath::Sin(S * .9f) + 14.f * Calm, 0.f, (24.f * FMath::Sin(S * .6f) + 8.f * FMath::Sin(S * 1.9f)) * (1.f - .5f * Calm)));
    if (Over > 0.f) C->AddActorWorldRotation(FQuat(FVector::RightVector, -Over * 2.f * UE_TWO_PI));
    const EClip Want = Over > .25f ? EClip::FallFlail : EClip::JumpLoop; if (C->Base != Want) C->SetClip(Want, 0, .5f); C->BaseTime += Dt * (Over > .25f ? .8f : .45f - .25f * Calm);
}

void ADesertBlast::PoseReturn(float Dt)
{
    AChuckCharacter* C = Chuck.Get(); if (!C) return; using EClip = AChuckCharacter::EClip; const float T = Clock;
    // he looks left, then right, then the way he was facing
    const float Len = C->Clips[int32(EClip::TurnLeft90)]->GetPlayLength(); constexpr float A = Near + .3f, B = Near + 1.9f, D = Near + 3.4f;
    auto Turn = [&](float Y, float Start, float Delta) { const float F = FMath::Clamp((T - Start) * 30.f, 0.f, float(ChuckClipData::TurnYawFrames)); const int32 I = FMath::Min(FMath::FloorToInt(F), ChuckClipData::TurnYawFrames - 1); return Y + FMath::Lerp(ChuckClipData::TurnYaw[I], ChuckClipData::TurnYaw[I + 1], F - I) / 90.f * Delta; };
    float Y = 0.f; if (T >= D) Y = Turn(55.f, D, -55.f); else if (T >= B) Y = Turn(-65.f, B, 120.f); else if (T >= A) Y = Turn(0.f, A, -65.f); Y += Yaw0;
    C->SetActorLocationAndRotation(Feet + FVector(0, 0, 34.65f), FRotator(0, Y, 0));
    auto Clip = [&](EClip K, float Start) { if (C->Base != K) C->SetClip(K, 0, .15f); C->BaseTime = T - Start; };
    if (T >= A && T < A + Len) Clip(EClip::TurnLeft90, A); else if (T >= B && T < B + Len) Clip(EClip::TurnRight90, B); else if (T >= D && T < D + Len) Clip(EClip::TurnLeft90, D); else { if (C->Base != EClip::Idle) C->SetClip(EClip::Idle, 0, .3f); else C->BaseTime += Dt; }
}

// ---------------------------------------------------------------------------- the lens
void ADesertBlast::Lens(float Dt)
{
    if (!Camera) return; const float T = Clock; const FVector C = Him(); FVector At, To; float Focal = 24.f, Stop = 8.f, Roll = 0.f;
    if (bReturn)
    {
        if (T < Near) { const float U = BlEase(BlSpan(T, 0.f, Near)); At = FMath::Lerp(FVector(-120.f, 140.f, 170.f), FVector(130.f, 110.f, 138.f), U); To = FVector(900.f, FMath::Lerp(-110.f, -30.f, U), 62.f); Focal = 32.f; Stop = 11.f; }
        else if (T < Drag) { At = Feet + FRotator(0, Yaw0, 0).RotateVector(FVector(215.f - 3.f * (T - Near), 62.f, 52.f)); To = Feet + FVector(0, 0, 44.f); Focal = 35.f; Stop = 4.f; }
        else { const AChuckCharacter* K = Chuck.Get(); const FVector Head = K ? K->GetMesh()->GetSocketLocation(TEXT("socket_cigarette")) : C, F = K ? K->GetActorForwardVector() : FVector::ForwardVector; At = Head + F * (92.f + 2.5f * (T - Drag)) + FVector(F.Y, -F.X, 0.f) * 50.f + FVector(0, 0, 7.f); To = Head + FVector(0, 0, 1.f); Focal = 45.f; Stop = 2.4f; }
        Aim(At, To, Focal, Stop); return;
    }
    if (ADesertMend* Md = Mend.Get()) { float Focus = 0.f; if (Md->Lens(T, C, At, To, Focal, Stop, Roll, Focus)) { Aim(At, To, Focal, Stop, Roll, Focus); return; } }
    if (T < Wide) { At = LowLens + FVector(0, 0, 70.f * BlEase(T / Wide)); To = C + (East * 700.f + FVector(0, 0, 60.f)) * .35f; Focal = 24.f; Stop = 5.6f; }
    else if (T < Flight) { const float U = BlSpan(T, Wide, Flight); At = DesertWorld(FVector(FMath::Lerp(177500.f, 176900.f, U), -900.f, 2700.f)); To = DesertWorld(FVector(181300.f, 2150.f, 1250.f)); Focal = 22.f; Stop = 16.f; }
    else if (T < Side) { const float U = BlSpan(T, Flight, Side); At = C + FVector(FMath::Lerp(-330.f, -470.f, U), -110.f, 125.f); To = C + FVector(1300.f, 60.f, -90.f); Focal = 20.f; Stop = 11.f; Roll = FMath::Lerp(-7.f, 4.f, BlEase(U)); }
    else if (T < Ahead) { const float U = BlSpan(T, Side, Ahead); At = C + FVector(FMath::Lerp(-80.f, 110.f, U), -500.f, 55.f); To = C + FVector(110.f, 0, 0); Focal = 26.f; Stop = 6.f; }
    else { At = C + FVector(500.f, -150.f, 95.f); To = C + FVector(0, 0, 8.f); Focal = 28.f; Stop = 8.f; Roll = 3.f; }
    // the ground going, then the blast
    const float Sh = T < Flight ? 3.5f * BlSpan(T, 0.f, 1.2f) * (T < Wide ? 1.f : 6.f) + (T > Blast ? 90.f * FMath::Exp(-(T - Blast) * 3.f) : 0.f) : 5.f * (1.f - BlSpan(T, Flight, Flight + 7.f));
    At += FVector(FMath::Sin(T * 91.f), FMath::Sin(T * 77.f + 1.f), FMath::Sin(T * 113.f + 2.f)) * Sh; Aim(At, To, Focal, Stop, Roll);
}

// ---------------------------------------------------------------------------- the clock
void ADesertBlast::Events(float A, float B)
{
    auto At = [&](float K) { return A < K && K <= B; }; AChuckCharacter* C = Chuck.Get(); auto* PC = C ? Cast<APlayerController>(C->GetController()) : nullptr; APlayerCameraManager* M = PC ? PC->PlayerCameraManager : nullptr;
    auto Play = [&](const TCHAR* N, float V, float P) { const FString Path = FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), N, N); if (auto* S = LoadObject<USoundBase>(nullptr, *Path)) UGameplayStatics::PlaySound2D(this, S, V, P); else UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING %s"), N); };
    if (bReturn)
    {
        for (float K : {Near, Drag}) if (At(K) && M) M->SetGameCameraCutThisFrame();
        if (C && (At(Drag + .6f) || At(Drag + 2.9f))) { C->Exhale(); ++Exhaled; }
        if (At(End - 2.f) && Song) Song->FadeOut(5.f, 0.f);
    }
    else
    {
        TArray<float> Cut = {Wide, Flight, Side, Ahead}; ADesertMend::Cuts(Cut); for (float K : Cut) if (At(K)) { if (K == Wide && PC) PC->SetViewTarget(Camera); if (M) M->SetGameCameraCutThisFrame(); }
        if (At(.05f)) Play(TEXT("SFX_SealSurge_00"), .9f, .7f); if (At(.3f)) Play(TEXT("SFX_EarthRumble_01"), 1.f, .8f); if (At(1.9f)) Play(TEXT("SFX_EarthRumble_03"), 1.f, .7f);
        if (At(Wide)) if (ADesertTrio* T = Trio.Get()) if (AActor* Sg = T->GetSiege()) { Sg->SetActorHiddenInGame(true); Sg->SetActorTickEnabled(false); }
        if (At(Blast)) { if (ADesertTrio* T = Trio.Get()) T->Blow(); Play(TEXT("SFX_SealBreak_00"), 1.f, .6f); Play(TEXT("SFX_BeholderConeBlast_00"), 1.f, .55f); if (Song) Song->FadeIn(.6f, .55f, 0.f); if (Air) Air->FadeIn(1.f, .7f); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_BLOW at=%.2f song=%d"), B, Song && Song->IsPlaying()); }
        if (At(White + .15f)) BuildFlight();
        if (At(ADesertMend::Start)) for (FPiece& P : Pieces) if (!P.bGone && P.C) { P.bGone = true; P.C->SetVisibility(false, true); }   // (a cut: the last stragglers are behind it)
        if (At(ADesertMend::Last)) { Glow->SetRelativeLocation(BlAt + FVector(260.f, -30.f, 40.f)); Glow->SetLightColor(FLinearColor(1.f, .8f, .55f)); }
        if (At(ADesertMend::Start - 1.5f) && Air) Air->FadeOut(4.f, 0.f);
    }
    if (BlTest())
    {
        const TArrayView<const FBlShot> Shots = bReturn ? MakeArrayView(BlHomeShots) : MakeArrayView(BlShots);
        if (NextShot < Shots.Num() && B >= Shots[NextShot].At) { FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (FString(TEXT("Desert/")) + Shots[NextShot].Name + TEXT(".png")), true, false); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_SHOT %s t=%.2f pieces=%d"), Shots[NextShot].Name, B, Streamed); ++NextShot; }
    }
}

void ADesertBlast::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds); if (bDone || bHome) return; ++Frames; AChuckCharacter* C = Chuck.Get(); if (!C || !Camera) { Destroy(); return; }
    // (the return waits under its white until the fresh level is drawing smoothly: a few frames, however long each takes)
    static const bool bSkipTest = FParse::Param(FCommandLine::Get(), TEXT("ChuckBlastSkip")); if (bSkipTest && !bReturn && Clock > 6.f) Skip();   // (tests: Esc part way through the flight)
    if (bReturn && Clock < Open && Frames < 40) DeltaSeconds = FMath::Min(DeltaSeconds, Open / 40.f);
    if (!bReturn && Clock > Flight + .5f) { WorstFrame = FMath::Max(WorstFrame, DeltaSeconds); Slow += DeltaSeconds > .05f; }
    const float Dt = FMath::Min(DeltaSeconds, .1f), Before = Clock; Clock += Dt; Events(Before, Clock);
    if (!bReturn && Clock >= Flight && Clock < ADesertMend::Start + 1.f) TickPieces(Dt, Clock - Flight);
    if (!bReturn && Mend.IsValid() && Clock >= White) Mend->Stage(Clock, Before, Camera->GetActorLocation());
    if (!bReturn && Clock > ADesertMend::Last && Glow) Glow->SetIntensity(26.f + 150.f * BlEase(BlSpan(Clock, ADesertMend::Last, Out + .8f)));
    if (bReturn) PoseReturn(Dt); else PoseBlast(Dt); Lens(Dt); ShowWhite(WhiteNow());
    if (bReturn) { if (Clock >= (bSkipping ? Open + .9f : End)) FinishReturn(); return; }
    if (Clock >= Leave || (bSkipping && Clock - SkipAt >= .5f))
    {
        bHome = true; int32 Left = 0; for (const FPiece& P : Pieces) Left += !P.bGone;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_END at=%.2f skipped=%d pieces=%d left=%d frames=%d fps=%.1f slow=%d worst_ms=%.0f mended=%d gone=%d locked=%d/%d missing=%d song=%d"), Clock, bSkipping, Pieces.Num(), Left, Frames, Frames / FMath::Max(.1, FPlatformTime::Seconds() - Began), Slow, WorstFrame * 1000.f, Mend.IsValid() ? Mend->GetMended() : 0, Mend.IsValid() ? Mend->GetGone() : 0, Mend.IsValid() ? Mend->GetLocked() : 0, Mend.IsValid() ? Mend->GetPieces() : -1, Mend.IsValid() ? Mend->GetMissing() : -1, Song && Song->IsPlaying());
        GoHome(GetWorld(), C, bSkipping ? nullptr : Song.Get(), bSkipping);
    }
}

void ADesertBlast::FinishReturn()
{
    if (bDone) return; bDone = true; ShowWhite(0.f); AChuckCharacter* C = Chuck.Get(); UWorld* World = GetWorld(); if (Song && !bSkipping && !Song->IsPlaying()) Song = nullptr;
    if (GEngine && GEngine->GameViewport) GEngine->GameViewport->SetSuppressTransitionMessage(false);
    if (C) C->EndDocksReturn(Feet + FVector(0, 0, 36.f), Yaw0); if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) Mode->PlayDocks();
    const FBlCarry& Q = BlCarry(); const int32 Climbs = GetChuckClimbables().Num(), Grips = GetChuckSwingGrips().Num(), Npcs = BlNpcs(); const bool bClean = CheckDockMidday(World);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DOCKS_RETURN_END clean=%d skipped=%d exhales=%d climbs=%d/%d grips=%d/%d npcs=%d/%d cigarettes=%d sanity=%d frames=%d seconds=%.1f"), bClean, bSkipping, Exhaled, Climbs, Q.Climbs, Grips, Q.Grips, Npcs, Q.Npcs, C ? C->GetCigarettes() : -1, C ? C->GetSanity() : -1, Frames, FPlatformTime::Seconds() - Began);
    if (Camera) Camera->SetLifeSpan(3.f); SetActorTickEnabled(false); SetLifeSpan(30.f);
    if (!BlTest() || !C) return;
    // the test's last part: he has his own legs again, on the boards, in a level like the first one
    struct FEnd { FTimerHandle H; float T = 0.f; FVector At; int32 Step = 0; }; auto W = MakeShared<FEnd>(); W->At = C->GetActorLocation(); const bool bSame = Climbs == Q.Climbs && Grips == Q.Grips && Npcs > Q.Npcs;
    World->GetTimerManager().SetTimer(W->H, [W, World, bClean, bSame, Wk = TWeakObjectPtr<AChuckCharacter>(C)]()
    {
        AChuckCharacter* K = Wk.Get(); if (!K) return; W->T += World->GetDeltaSeconds();
        if (W->Step == 0 && W->T > 1.8f) { W->Step = 1; W->At = K->GetActorLocation(); K->SetTestHoldWorld(FVector(-1, 0, 0)); }
        if (W->Step == 1 && W->T > 3.6f)
        {
            W->Step = 2; K->SetTestHoldWorld(FVector::ZeroVector); auto* PC = Cast<APlayerController>(K->GetController()); auto* Mode = World->GetAuthGameMode<ADockGameMode>(); const float Went = float(FVector::Dist2D(W->At, K->GetActorLocation())); const bool bView = PC && PC->GetViewTarget() == K, bMusic = Mode && Mode->CountMusicPlaying() == 1;
            const bool bOk = Went > 60.f && K->GetCharacterMovement()->IsMovingOnGround() && bView && bMusic && bClean && bSame;
            FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("Desert/w06_Playing.png"), true, false);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_DOCKS_RETURN_TEST failures=%d walked=%.0f ground=%d view=%d music=%d clean=%d same=%d"), !bOk, Went, K->GetCharacterMovement()->IsMovingOnGround(), bView, bMusic, bClean, bSame);
            FTimerHandle Bye; World->GetTimerManager().SetTimer(Bye, [bOk]() { FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1); }, 2.f, false);
        }
    }, 1.f / 60.f, true);
}

void NoteFirstDocks()   // (DockGameMode::StartPlay: what the first level had, for the second to be held to)
{
    static bool bFirst = true; if (!bFirst) return; bFirst = false; FBlCarry& Q = BlCarry(); Q.Climbs = GetChuckClimbables().Num(); Q.Grips = GetChuckSwingGrips().Num(); Q.Npcs = BlNpcs();
}
