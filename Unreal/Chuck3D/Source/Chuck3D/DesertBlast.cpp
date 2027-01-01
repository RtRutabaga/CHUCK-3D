// The blast that ends the desert, the flight between worlds, and him back on the docks (Claude, 2026-12-25; DesertBlast.h).
#include "DesertBlast.h"
#include "DesertMend.h"
#include "DesertSetting.h"
#include "DesertSiege.h"
#include "DesertTrio.h"
#include "FeyMesh.h"
#include "HomeFilm.h"
#include "HomeVortex.h"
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
    // DesertTrio.cpp's worlds, by number: when each has mended, and its pieces stop coming by (frost, Feywild, desert, city, Phlegethos, ship, castle, Chult, temple)
    constexpr int32 BlWorlds = 9; constexpr float BlGone[BlWorlds] = {HomeTime::Bar(8), HomeTime::Bar(12), HomeTime::Bar(20), HomeTime::Bar(14), HomeTime::Bar(6), HomeTime::Bar(4), HomeTime::Bar(8), HomeTime::Bar(-2), HomeTime::Bar(0)};
    constexpr float BlFront = 16000.f, BlBehind = -4200.f;
    const FVector BlAt(185000.f, 2100.f, 150000.f);   // (over the arena, desert-local: far above anything, still the desert's own space)
    // what goes across the load with him
    struct FBlCarry { bool bOn = false, bSkipped = false; int32 Cigarettes = 0, Sanity = 0, Climbs = 0, Grips = 0, Npcs = 0; double LeftAt = 0.; TWeakObjectPtr<UAudioComponent> Song; };
    FBlCarry& BlCarry() { static FBlCarry C; return C; }
    TWeakPtr<SImage> BlWhite;
    bool BlTest() { return FParse::Param(FCommandLine::Get(), TEXT("ChuckDesertTest")); }
    struct FBlShot { float At; const TCHAR* Name; };
    const FBlShot BlShots[] = {{0.50f, TEXT("v00_Lifted")}, {2.30f, TEXT("v01_Face")}, {3.30f, TEXT("v01_Face2")}, {4.30f, TEXT("v02_Apart")}, {5.60f, TEXT("v03_Blast")}, {7.20f, TEXT("v04_Fall")}, {8.60f, TEXT("v04_Fall2")}, {10.00f, TEXT("v05_HisFace")}, {11.90f, TEXT("v05_HisFace2")}, {12.90f, TEXT("v06_Rent")}, 
        {14.30f, TEXT("v06_Rent2")}, {15.25f, TEXT("v06_Rent3")}, {15.92f, TEXT("v07_Chult")}, {18.02f, TEXT("v07_Chult2")}, {19.08f, TEXT("v07_Chult3")}, {20.83f, TEXT("v08_Temple")}, {22.84f, TEXT("v08_Temple2")}, {23.49f, TEXT("v09_Hit")}, {24.64f, TEXT("v09_Hit2")}, {25.70f, TEXT("v10_Down")}, 
        {26.80f, TEXT("v10_Down2")}, {28.65f, TEXT("v11_Ship")}, {30.66f, TEXT("v11_Ship2")}, {32.56f, TEXT("v12_Hell")}, {34.57f, TEXT("v12_Hell2")}, {35.57f, TEXT("v13_Castle")}, {36.67f, TEXT("v13_Castle2")}, {37.53f, TEXT("v14_Frost")}, {38.63f, TEXT("v14_Frost2")}, {39.28f, TEXT("v15_Paw")}, 
        {40.38f, TEXT("v15_Paw2")}, {41.23f, TEXT("v16_Eyes")}, {42.44f, TEXT("v16_Eyes2")}, {44.29f, TEXT("v17_Fey")}, {46.30f, TEXT("v17_Fey2")}, {48.20f, TEXT("v18_City")}, {50.21f, TEXT("v18_City2")}, {52.11f, TEXT("v19_Cabin")}, {54.12f, TEXT("v19_Cabin2")}, {54.82f, TEXT("v20_Storm")}, 
        {55.92f, TEXT("v20_Storm2")}, {56.98f, TEXT("v21_Beside")}, {57.98f, TEXT("v21_Beside2")}, {59.93f, TEXT("v22_Desert")}, {61.94f, TEXT("v22_Desert2")}, {62.74f, TEXT("v23_Speed")}, {63.94f, TEXT("v23_Speed2")}, {64.80f, TEXT("v24_Through")}, {65.89f, TEXT("v24_Through2")}, {66.55f, TEXT("v25_Montage")}, 
        {67.55f, TEXT("v25_Montage2")}, {68.95f, TEXT("v25_Montage3")}, {70.46f, TEXT("v26_Free")}, {71.66f, TEXT("v26_Free2")}, {72.86f, TEXT("v26_Free3")}, {73.69f, TEXT("v27_Rest")}, {75.39f, TEXT("v27_Rest2")}, {76.83f, TEXT("v28_Home")}, {78.43f, TEXT("v28_Home2")}, {79.62f, TEXT("v28_Home3")}, 
        {80.48f, TEXT("v29_White")}};
    const FBlShot BlHomeShots[] = {{2.f, TEXT("w00_Opening")}, {4.4f, TEXT("w01_Docks")}, {7.f, TEXT("w02_LookLeft")}, {8.6f, TEXT("w03_LookRight")}, {11.2f, TEXT("w04_Drag")}, {13.4f, TEXT("w05_Smoke")}};
    int32 BlNpcs() { int32 N = 0; for (const auto& P : ADockNPC::All()) N += P.IsValid(); return N; }
}
using namespace DesertBlastData; using namespace HomeTime;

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
        const FVector Want = S->From + FRotator(0, A, 0).RotateVector(-S->East) * 430.f + FVector(0, 0, 52.f); FHitResult Struck;
        const float Clear = World->SweepSingleByChannel(Struck, S->From + FVector(0, 0, 45.f), Want, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(22.f), Q) ? Struck.Time : 1.f;
        if (Clear > Best + .02f) { Best = Clear; S->LowLens = FMath::Lerp(S->From + FVector(0, 0, 45.f), Want, double(FMath::Max(.3f, Clear))); } if (Best >= 1.f) break;
    }
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->SetViewTargetWithBlend(S->Camera, .5f, VTBlend_EaseInOut, 2.f);
    if (auto* Mode = World->GetAuthGameMode<ADockGameMode>()) Mode->FadeOutMusic(2.6f);
    if (auto* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SW_DesertArrival.SW_DesertArrival"))) { S->Song = UGameplayStatics::CreateSound2D(World, W, 1.f, 1.f, 0.f, nullptr, true, false); }
    if (auto* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_HomeVortex_Loop.SFX_HomeVortex_Loop"))) S->Air = UGameplayStatics::CreateSound2D(World, W, 1.f, 1.f, 0.f, nullptr, false, false);
    for (UAudioComponent* A : {S->Song.Get(), S->Air.Get()}) if (A) { A->bOverridePriority = true; A->Priority = 100.f; }   // (the fight is loud: without this the engine drops the music for a voice)
    Trio->BreakApart(DesertLocal(S->From));
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_START at=%s lens_clear=%.2f song=%d air=%d"), *DesertLocal(S->From).ToCompactString(), Best, S->Song != nullptr, S->Air != nullptr);
    S->Mend = ADesertMend::Ready(Trio->GetOwner()); S->Vortex = AHomeVortex::Make(World, DesertWorld(BlAt), Trio->GetOwner()); if (S->Vortex.IsValid()) S->Vortex->Show(false); S->Films = AHomeFilm::Make(World);
    S->CutAt = {Face, Wide}; AHomeVortex::Cuts(S->CutAt); ADesertMend::Cuts(S->CutAt); S->Lens(0.f); return S;
}

ADesertBlast* ADesertBlast::StartReturn(AChuckCharacter* Chuck)
{
    UWorld* World = Chuck ? Chuck->GetWorld() : nullptr; if (!World) return nullptr;
    auto* S = World->SpawnActor<ADesertBlast>(Chuck->GetActorLocation(), FRotator::ZeroRotator); if (!S) return nullptr;
    FBlCarry& Q = BlCarry(); S->bReturn = true; S->Chuck = Chuck; S->Began = FPlatformTime::Seconds(); Chuck->AddTickPrerequisiteActor(S);
    if (Q.bOn) { Chuck->SetCigarettes(Q.Cigarettes); Chuck->SetSanity(Q.Sanity); S->Song = Q.Song.Get(); if (S->Song) S->Song->RemoveFromRoot(); }
    // his feet on the boards at the pier's end, where the title found him (DockMenu.cpp TitleChuckAt)
    S->Feet = FVector(740.f, 30.f, 40.f); S->Yaw0 = -14.f; FHitResult Struck; FCollisionQueryParams P(TEXT("DocksReturn"), false, Chuck);
    if (World->LineTraceSingleByChannel(Struck, S->Feet + FVector(0, 0, 40.f), S->Feet - FVector(0, 0, 120.f), ECC_Visibility, P)) S->Feet = Struck.ImpactPoint;
    S->Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator); S->Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->SetViewTarget(S->Camera);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DOCKS_RETURN_START skipped=%d load_seconds=%.1f song=%d cigarettes=%d sanity=%d"), Q.bSkipped, Q.bOn ? FPlatformTime::Seconds() - Q.LeftAt : 0., S->Song && S->Song->IsPlaying(), Chuck->GetCigarettes(), Chuck->GetSanity());
    ShowWhite(1.f); if (Q.bSkipped) S->bSkipping = true; Q.bOn = false; S->PoseReturn(0.f); S->Lens(0.f); return S;
}

void ADesertBlast::EndPlay(const EEndPlayReason::Type Reason)
{
    if (!bHome && !bReturn) ShowWhite(0.f); if (Films.IsValid()) Films->Hide();   // (broken off some other way than home)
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

FVector ADesertBlast::Bone(const TCHAR* Name) const   // (as it was last posed, carried to where he is now)
{
    const AChuckCharacter* C = Chuck.Get(); if (!C) return FVector::ZeroVector; const USkeletalMeshComponent* M = C->GetMesh(); return M->GetComponentTransform().TransformPosition(M->GetSocketTransform(Name, RTS_Component).GetLocation());
}
bool ADesertBlast::IsCut(float T) const { for (const float K : CutAt) if (T >= K && T < K + .12f) return true; return false; }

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
        auto* M = NewObject<UProceduralMeshComponent>(this, TEXT("BlastSky")); Sky = M; M->SetVisibility(false); M->SetupAttachment(RootComponent); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->bNeverDistanceCull = true; M->SetRelativeLocation(BlAt); M->RegisterComponent();
        M->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); auto* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_DesertAstralSky.M_DesertAstralSky")); M->SetMaterial(0, Mat); M->SetBoundsScale(4.f); if (!Mat) UE_LOG(LogTemp, Warning, TEXT("CHUCK_DESERT_MISSING M_DesertAstralSky"));
    }
    if (ADesertTrio* T = Trio.Get())
    {
        TArray<ADesertTrio::FFlightPiece> Got; T->TakeForFlight(Got);
        for (const auto& G : Got) { FPiece P; P.C = G.C; P.World = G.World; P.R = G.R; P.Pace = Rand.FRandRange(.86f, 1.18f); P.bLarge = G.bLarge; P.Size = G.bLarge ? 1.f : Rand.FRandRange(.75f, 1.35f); P.Spin = FRotator(Rand.FRandRange(-1.f, 1.f), Rand.FRandRange(-1.f, 1.f), Rand.FRandRange(-1.f, 1.f)) * (G.bLarge ? 8.f : 26.f); Lane(P); P.X = Rand.FRandRange(BlBehind * .4f, BlFront); Pieces.Add(P); }
    }
    TSet<int32> W; for (const FPiece& P : Pieces) W.Add(P.World);
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_FLIGHT pieces=%d worlds=%d seconds=%.2f"), Pieces.Num(), W.Num(), FPlatformTime::Seconds() - T0);
}

// a line past him for a piece: near, never through him nor through a lens close to him
void ADesertBlast::Lane(FPiece& P)
{
    const float Rb = P.R * P.Size, A = Rand.FRandRange(0.f, UE_TWO_PI), D = Rb + 560.f + 900.f * FMath::Pow(Rand.FRand(), 1.5f); P.Y = D * FMath::Cos(A); P.Z = D * FMath::Sin(A);
    const FVector In = FVector(0., -P.Y, -P.Z).GetSafeNormal(), Up = In * .75 + FVector(-.55, 0., .35) + FVector(Rand.GetUnitVector()) * (P.bLarge ? .25 : .5);   // (its ground turned to him: the worlds are to be seen, not their roots)
    if (P.C) P.C->SetRelativeRotation(FRotationMatrix::MakeFromZX(Up.GetSafeNormal(), Rand.GetUnitVector()).Rotator());
}

void ADesertBlast::TickPieces(float Dt, float T, bool bShown)
{
    const float Speed = T < Bar(0) ? FMath::Lerp(8200.f, 4200.f, BlEase(BlSpan(T, Flight, Bar(-6)))) : 6800.f; int32 In = 0; const FVector Eye = Camera->GetActorLocation() - GetActorLocation() - BlAt;
    for (FPiece& P : Pieces)
    {
        if (P.bGone || !P.C) continue; const float Last = FMath::Min(BlGone[P.World % BlWorlds], Bar(-4) + .1f * (P.World % BlWorlds)); P.X -= Speed * P.Pace * Dt;
        // (its world is whole again: what is still about falls away, and no more of it follows)
        if (T > Last) { const float K = T - Last, L = FMath::Max(1.f, FMath::Sqrt(P.Y * P.Y + P.Z * P.Z)); P.Y += P.Y / L * 700.f * K * Dt; P.Z += P.Z / L * 700.f * K * Dt; }
        if (P.X < BlBehind) { if (T > Last) { P.bGone = true; P.C->SetVisibility(false, true); continue; } P.X += BlFront - BlBehind; Lane(P); }
        const FVector At(P.X, P.Y, P.Z); const float Rb = P.R * P.Size, D = float(FVector::Dist(At, Eye)); P.C->SetRelativeLocation(BlAt + At); P.C->AddLocalRotation(P.Spin * Dt); P.C->SetRelativeScale3D(FVector(P.Size * FMath::Clamp((BlFront - P.X) / 2600.f, .02f, 1.f) * FMath::Clamp((D - Rb) / 160.f, .02f, 1.f))); ++In;
        if (P.bShown != bShown) { P.bShown = bShown; P.C->SetVisibility(bShown, true); }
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
        const float Tp = FMath::Min(T, Blast), Pull = 62.f * FMath::Square(FMath::Max(0.f, Tp - 1.2f)); FVector At = From + FVector(0, 0, 190.f * BlEase(Tp / 2.4f) + .22f * Pull + 5.f * FMath::Sin(Tp * 5.f)) + East * double(Pull * .55f);
        const float West = float((-East).Rotation().Yaw); FRotator R(FMath::Lerp(0.f, 24.f, BlEase(Tp / 1.4f)) + 5.f * FMath::Sin(Tp * 2.7f), Yaw0 + FMath::FindDeltaAngleDegrees(Yaw0, West) * BlEase((Tp - .15f) / 1.3f), 9.f * FMath::Sin(Tp * 2.1f));
        if (T > Blast) { const float S = T - Blast; At += (-East * 3600.f + FVector(0, 0, 900.f)) * S; R.Pitch += 520.f * S; }
        C->SetActorLocationAndRotation(At, R); if (C->Base != EClip::FallFlail) C->SetClip(EClip::FallFlail, 0, .35f); else C->BaseTime += Dt * .8f; return;
    }
    AHomeVortex* V = Vortex.Get(); if (!V) return; FVector At; FRotator R; bool bFlail; float Pace; V->Him(T, At, R, bFlail, Pace); C->SetActorLocationAndRotation(At, R);
    const EClip Want = bFlail ? EClip::FallFlail : EClip::JumpLoop; if (C->Base != Want) C->SetClip(Want, 0, IsCut(T) ? 0.f : .5f); else C->BaseTime += Dt * Pace;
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
    if (ADesertMend* Md = Mend.Get()) { float Focus = 0.f; if (Md->Lens(T, At, To, Focal, Stop, Roll, Focus)) { Warp(nullptr); Aim(At, To, Focal, Stop, Roll, Focus); return; } }
    if (T >= Flight) if (AHomeVortex* V = Vortex.Get())
    {
        const AHomeVortex::FLens L = V->Lens(T, C, Bone(TEXT("head")), Bone(TEXT("hand_r"))); Aim(L.At, L.To, L.Focal, L.Stop, L.Roll, L.Focus); FPostProcessSettings& P = Camera->GetCameraComponent()->PostProcessSettings;
        P.bOverride_ColorGain = true; P.ColorGain = FVector4(1, 1, 1, L.Gain); P.bOverride_ColorContrast = P.bOverride_ColorSaturation = true; P.ColorContrast = FVector4(1, 1, 1, 1.1f); P.ColorSaturation = FVector4(1, 1, 1, 1.12f); P.bOverride_MotionBlurAmount = P.bOverride_MotionBlurMax = true; P.MotionBlurAmount = .35f; P.MotionBlurMax = 3.f; P.bOverride_BloomIntensity = true; P.BloomIntensity = 1.1f; P.bOverride_VignetteIntensity = true; P.VignetteIntensity = .55f; Warp(&L); return;
    }
    const FVector Sd(-East.Y, East.X, 0.);
    if (T < Face) { const float U = BlEase(T / Face); At = LowLens + FVector(0, 0, 60.f * U); To = C + (East * 700.f + FVector(0, 0, 60.f)) * .35f; Focal = FMath::Lerp(24.f, 30.f, U); Stop = 5.6f; }
    else if (T < Wide) { const float U = BlSpan(T, Face, Wide); const FVector H = Bone(TEXT("head")); At = H - East * double(FMath::Lerp(118.f, 74.f, U)) + Sd * double(FMath::Lerp(40.f, -12.f, BlEase(U))) - FVector(0, 0, FMath::Lerp(26.f, 9.f, U)); To = H + FVector(0, 0, 2); Focal = 40.f; Stop = 2.2f; Roll = FMath::Lerp(7.f, -4.f, U); }
    else { const float U = BlSpan(T, Wide, Flight), W = BlSpan(T, Blast - .7f, Blast); At = DesertWorld(FVector(FMath::Lerp(177700.f, 176700.f, BlEase(U)), FMath::Lerp(-1300.f, -500.f, U), FMath::Lerp(2100.f, 2900.f, U))); To = DesertWorld(FVector(181300.f, 2150.f, 1250.f)); Focal = FMath::Lerp(22.f, 27.f, W * W) - (T > Blast ? 9.f * (1.f - FMath::Exp(-(T - Blast) * 6.f)) : 0.f); Stop = 16.f; Roll = FMath::Lerp(-3.f, 2.f, U); }
    // the ground going; a held breath; then the blast
    const float Sh = T < Wide ? 3.5f * BlSpan(T, 0.f, 1.2f) * (T < Face ? 1.f : .35f) : T < Blast ? 20.f * (1.f - BlSpan(T, Blast - .6f, Blast - .2f)) : 110.f * FMath::Exp(-(T - Blast) * 3.f);
    At += FVector(FMath::Sin(T * 91.f), FMath::Sin(T * 77.f + 1.f), FMath::Sin(T * 113.f + 2.f)) * Sh; Aim(At, To, Focal, Stop, Roll);
    if (!bReturn) { FPostProcessSettings& P = Camera->GetCameraComponent()->PostProcessSettings; P.bOverride_ColorGain = true; P.ColorGain = FVector4(1, 1, 1, T >= Face && T < Wide ? .6f : .86f); P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(1, 1, 1, 1.08f); }   // (the light of the rift, held back from burning him out)
}

// the picture's own warp, centred where he is in it (none: off)
void ADesertBlast::Warp(const AHomeVortex::FLens* L)
{
    AHomeVortex* V = Vortex.Get(); if (!V || !V->GetWarp()) return; FPostProcessSettings& P = Camera->GetCameraComponent()->PostProcessSettings; P.WeightedBlendables.Array.Reset(); if (!L) { P.bOverride_ColorGain = P.bOverride_ColorContrast = P.bOverride_ColorSaturation = false; return; }
    FVector2D S(1920, 1080); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(S); const float As = float(S.X / FMath::Max(1., S.Y)), Tn = 18.f / L->Focal; const FVector D = Camera->GetActorTransform().InverseTransformPositionNoScale(Him()); FVector2D Ce(.5, .5); if (D.X > 20.) Ce = FVector2D(FMath::Clamp(.5 + D.Y / (D.X * Tn * 2.), .25, .75), FMath::Clamp(.5 - D.Z * As / (D.X * Tn * 2.), .25, .75));
    V->SetWarp(*L, Ce, As); P.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, V->GetWarp()));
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
        for (const float K : CutAt) if (At(K)) { if (K == Wide && PC) PC->SetViewTarget(Camera); if (M) M->SetGameCameraCutThisFrame(); }
        if (At(.05f)) Play(TEXT("SFX_SealSurge_00"), .9f, .7f); if (At(.3f)) Play(TEXT("SFX_EarthRumble_01"), 1.f, .8f); if (At(Wide + .05f)) Play(TEXT("SFX_EarthRumble_03"), 1.f, .7f); if (At(Blast - 2.f)) Play(TEXT("SFX_HomeRiser_00"), .9f, 1.f);
        if (At(Wide)) if (ADesertTrio* T = Trio.Get()) if (AActor* Sg = T->GetSiege()) { Sg->SetActorHiddenInGame(true); Sg->SetActorTickEnabled(false); }
        if (At(Blast)) { if (ADesertTrio* T = Trio.Get()) T->Blow(); Play(TEXT("SFX_HomeBoom_00"), 1.f, .85f); Play(TEXT("SFX_SealBreak_00"), 1.f, .6f); Play(TEXT("SFX_BeholderConeBlast_00"), 1.f, .55f); if (Song) Song->FadeIn(.6f, .55f, 0.f); UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_BLOW at=%.2f song=%d"), B, Song && Song->IsPlaying()); }
        if (At(White + .1f)) BuildFlight();
        if (At(Flight) && Air) Air->FadeIn(.3f, .8f);
        // the song's hits; a breath drawn before each; the air of it as the lens goes by him; each world drawing itself shut
        for (const float K : {Bar(0), Bar(8), Bar(16), Bar(20), Bar(24)}) { if (At(K)) Play(TEXT("SFX_HomeBoom_01"), K == Bar(8) ? .5f : .85f, K == Bar(24) ? .8f : 1.f); if (K != Bar(8) && At(K - 2.f)) Play(TEXT("SFX_HomeRiser_00"), .5f, 1.f); }
        int32 N = 0; for (const float K : {Flight + .1f, Bar(-7) + .2f, Bar(-4) - 1.4f, Bar(0) + .05f, Bar(1) + .1f, Bar(10) - 1.1f, Bar(16) + .1f, Bar(17) + .6f, Bar(20) + .1f, Bar(20) + .8f, Bar(21) + .5f, Bar(27) + 1.6f}) { if (At(K)) Play(*FString::Printf(TEXT("SFX_HomeWhoosh_%02d"), N % 3), .55f, .85f + .07f * (N % 4)); ++N; }
        for (const AHomeFilm::FRow& R : AHomeFilm::Rows()) if (R.From < 900.f && R.To - R.From > 2.f * BarLen - .01f && FCString::Strcmp(R.Name, TEXT("montage")) && At(R.From + .02f)) { Play(N % 2 ? TEXT("SFX_HomeMend_00") : TEXT("SFX_HomeMend_01"), .75f, 1.f); ++N; } else ++N;
        for (int32 K = 0; K < ADesertMend::Worlds; ++K) if (At(Bar(6 + K) + 1.3f)) Play(TEXT("SFX_HomeBoom_01"), .5f, 1.15f);
        if (Air && B > Flight + .5f) { const bool bQuiet = ADesertMend::IsOn(B) || (Films.IsValid() && Films->IsFull()); const float V = bQuiet ? .12f : B < Bar(24) ? .8f : .8f - .6f * BlSpan(B, Bar(24), Bar(25)); if (FMath::Abs(V - AirAt) > .02f) { AirAt = V; Air->AdjustVolume(.18f, V); } }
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
    static const bool bSkipTest = FParse::Param(FCommandLine::Get(), TEXT("ChuckBlastSkip")); if (bSkipTest && !bReturn && Clock > 17.f) Skip();   // (tests: Esc part way through the flight)
    if (bReturn && Clock < Open && Frames < 40) DeltaSeconds = FMath::Min(DeltaSeconds, Open / 40.f);
    if (!bReturn && Clock > Flight + .5f) { WorstFrame = FMath::Max(WorstFrame, DeltaSeconds); Slow += DeltaSeconds > .05f; }
    const float Dt = FMath::Min(DeltaSeconds, .1f), Before = Clock; Clock += Dt; Events(Before, Clock);
    if (!bReturn)
    {
        const bool bMend = ADesertMend::IsOn(Clock), bIn = Clock >= White + .1f; if (Films.IsValid()) { if (bSkipping) Films->Hide(); else Films->Stage(Clock); } const bool bFilm = Films.IsValid() && Films->IsFull();
        if (bIn) { TickPieces(Dt, Clock, !bMend); if (Sky) Sky->SetVisibility(bMend); C->SetActorHiddenInGame(bMend); if (Vortex.IsValid()) { Vortex->Show(!bMend); if (!bMend) Vortex->Stage(Clock, bFilm ? FMath::Min(Dt, .02f) : Dt, Camera->GetActorLocation(), Films.Get()); } }
        if (Mend.IsValid() && bIn) Mend->Stage(Clock, Before, Camera->GetActorLocation());
    }
    if (bReturn) PoseReturn(Dt); else PoseBlast(Dt); Lens(Dt);
    // a flash is in the picture, between the bars; only the last white, which stays while the docks load, is over everything
    const float Wn = WhiteNow(); auto* Fp = Cast<APlayerController>(C->GetController()); APlayerCameraManager* Fm = Fp ? Fp->PlayerCameraManager : nullptr; const bool bIn = Fm && !bReturn && !bSkipping && Clock < Home;
    if (bIn) { Fm->SetManualCameraFade(Wn, FLinearColor::White, false); bFading = true; } else if (bFading && Fm) { Fm->StopCameraFade(); bFading = false; } ShowWhite(bIn ? 0.f : Wn);
    if (bReturn) { if (Clock >= (bSkipping ? Open + .9f : End)) FinishReturn(); return; }
    if (Clock >= Leave || (bSkipping && Clock - SkipAt >= .5f))
    {
        bHome = true; int32 Left = 0; for (const FPiece& P : Pieces) Left += !P.bGone;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_BLAST_END at=%.2f skipped=%d pieces=%d left=%d frames=%d fps=%.1f slow=%d worst_ms=%.0f mended=%d films=%d/%d late=%d missing=%d song=%d"), Clock, bSkipping, Pieces.Num(), Left, Frames, Frames / FMath::Max(.1, FPlatformTime::Seconds() - Began), Slow, WorstFrame * 1000.f, Mend.IsValid() ? Mend->GetMended() : 0, Films.IsValid() ? Films->GetShown() : 0, AHomeFilm::Rows().Num() - 1, Films.IsValid() ? Films->GetLate() : -1, Mend.IsValid() && Vortex.IsValid() && Films.IsValid() ? Mend->GetMissing() + Vortex->GetMissing() + Films->GetMissing() : -1, Song && Song->IsPlaying());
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
