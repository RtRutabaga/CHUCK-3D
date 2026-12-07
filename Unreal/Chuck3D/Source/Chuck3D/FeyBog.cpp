// The Deepwood bog's hands (Claude, 2026-12-05). See FeyBog.h and docs/regions/FEYWILD-BOG.md.
#include "FeyBog.h"
#include "FeyMap.h"
#include "FeyMesh.h"
#include "FeyJelly.h"
#include "FeywildSetting.h"
#include "ChuckCharacter.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

int32 AFeyBog::Tells = 0, AFeyBog::Rises = 0, AFeyBog::Catches = 0, AFeyBog::Drowned = 0, AFeyBog::WadeCalls = 0;
bool AFeyBog::bTestHold = false;
int32 AFeyBog::DripsShed = 0;

namespace
{
    TWeakObjectPtr<AFeyBog> GBog;
    float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
    FColor Lc(float R, float G, float B) { return FLinearColor(R, G, B, 0.f).ToFColor(false); }
    // M_FeyBogHand: RGB albedo (linear) ten times over (the material scales it back: near black needs the bytes), wet. Near
    // black, a little green and brown in the muck.
    const FColor ArmC = Lc(.16f, .2f, .14f), HandC = Lc(.24f, .26f, .18f), NailC = Lc(.5f, .45f, .3f), WaterC = Lc(.62f, .66f, .6f);
    // M_FeyBogDrip: the vertex colour as it is (not ten times over).
    const FColor WaterDripC = Lc(.075f, .085f, .072f), MuckDripC = Lc(.022f, .026f, .02f);
    float DistToSegment(const FVector& P, const FVector& A, const FVector& B) { return FVector::Dist(P, FMath::ClosestPointOnSegment(P, A, B)); }
}

AFeyBog::AFeyBog()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

AFeyBog* AFeyBog::Get() { return GBog.Get(); }

AFeyBog* AFeyBog::Spawn(UWorld* World, int32 InDistrict)
{
    if (!World) return nullptr;
    const FeyMap::FBog& B = FeyMap::Bog();
    FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AFeyBog* G = World->SpawnActor<AFeyBog>(FeyWorld(FVector(B.C.X, B.C.Y, B.WaterZ)), FRotator::ZeroRotator, Sp);
    if (!G) return nullptr;
    G->District = InDistrict;
    G->Mesh = NewObject<UProceduralMeshComponent>(G, TEXT("Hands")); G->Mesh->SetupAttachment(G->GetRootComponent()); G->Mesh->bUseAsyncCooking = false;
    G->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); G->Mesh->SetCastShadow(true); G->Mesh->RegisterComponent();
    UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/Creatures/Bog/M_FeyBogHand.M_FeyBogHand"));
    if (!M)
    {
        // (the hands' own wet material missing: the plants' still, which at least takes the vertex colour)
        if (UMaterialInterface* Plant = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/M_FeyPlant.M_FeyPlant")))
        { UMaterialInstanceDynamic* Still = UMaterialInstanceDynamic::Create(Plant, G); Still->SetScalarParameterValue(TEXT("Sway"), 0.f); M = Still; }
        UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_BOG_MATERIAL_MISSING"));
    }
    if (M) G->Mesh->SetMaterial(0, M);
    // (the drops: glossy and faintly bright, as water; the hands' own if missing)
    UMaterialInterface* DripM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Feywild/Creatures/Bog/M_FeyBogDrip.M_FeyBogDrip"));
    G->bDripMaterial = DripM != nullptr;
    if (DripM || M) G->Mesh->SetMaterial(1, DripM ? DripM : M);
    G->Attenuation = NewObject<USoundAttenuation>(G);
    G->Attenuation->Attenuation.bAttenuate = true; G->Attenuation->Attenuation.bSpatialize = true;
    G->Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
    G->Attenuation->Attenuation.AttenuationShapeExtents = FVector(300.f, 0, 0);
    G->Attenuation->Attenuation.FalloffDistance = 2400.f;
    auto Load = [](const FString& N) { return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s.%s"), *N, *N)); };
    for (int32 I = 0; I < 6; ++I) { if (USoundBase* S = Load(FString::Printf(TEXT("SFX_FeyBodySplash_%02d"), I))) G->Splashes.Add(S); if (USoundBase* S = Load(FString::Printf(TEXT("SFX_StreamSplash_%02d"), I))) G->Drips.Add(S); }
    G->GrabSound = Load(TEXT("SFX_FeyMoundEngulf"));
    if (USoundBase* Loop = Load(TEXT("SFX_FeyCauldronLoop_00")))
    {
        // The bog's own murmur: the cauldron's bubbling slowed down low, from the water nearest him.
        G->Murk = NewObject<UAudioComponent>(G, TEXT("Murk")); G->Murk->SetupAttachment(G->GetRootComponent());
        G->Murk->SetSound(Loop); G->Murk->bAutoActivate = false; G->Murk->bAllowSpatialization = true; G->Murk->AttenuationSettings = G->Attenuation;
        G->Murk->SetPitchMultiplier(.55f); G->Murk->SetVolumeMultiplier(0.f); G->Murk->RegisterComponent();
    }
    GBog = G;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_HANDS district=%s material=%d splashes=%d"), FeyMap::District(InDistrict).Name, M != nullptr, G->Splashes.Num());
    return G;
}

void AFeyBog::EndPlay(const EEndPlayReason::Type Reason)
{
    if (AChuckCharacter* H = Held.Get()) if (H->IsCarried()) H->EndCarried();
    if (IsValid(View)) View->Destroy();
    if (GBog.Get() == this) GBog.Reset();
    Super::EndPlay(Reason);
}

float AFeyBog::WaterZ() const { return GetActorLocation().Z; }

void AFeyBog::Sound(USoundBase* S, const FVector& At, float Volume, float Pitch)
{
    if (S) UGameplayStatics::PlaySoundAtLocation(this, S, At, Volume, Pitch * FMath::FRandRange(.95f, 1.05f), 0.f, Attenuation);
}

void AFeyBog::PlayOn(AChuckCharacter* Chuck, uint8 ClipIndex, float Rate, float Dt, float Blend)
{
    using EClip = AChuckCharacter::EClip;
    const EClip Clip = static_cast<EClip>(ClipIndex);
    if (Chuck->Base != Clip) Chuck->SetClip(Clip, 0.f, Blend);
    const UAnimSequence* Seq = Chuck->Clips.IsValidIndex(ClipIndex) ? Chuck->Clips[ClipIndex] : nullptr;
    Chuck->BaseTime = FMath::Fmod(Chuck->BaseTime + Dt * Rate, Seq ? FMath::Max(Seq->GetPlayLength(), .1f) : 1.f);
}

void AFeyBog::NewHand(const FVector& World, float Tell)
{
    FHand H; H.Base = FVector(World.X, World.Y, WaterZ()); H.Tell = Tell; H.Seed = FMath::FRandRange(0.f, 100.f);
    H.Wrist = H.Base; H.T = 0.f;
    if (const AChuckCharacter* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        // Up to about his middle as he hangs (or stands), a little over it.
        const float Mid = static_cast<float>(Chuck->GetActorLocation().Z) - WaterZ();
        H.Height = FMath::Clamp(Mid + 12.f, 70.f, 235.f);
        H.Aim = (Chuck->GetActorLocation() - H.Base).GetSafeNormal2D();
    }
    if (H.Aim.IsNearlyZero()) H.Aim = FVector(1, 0, 0);
    Hands.Add(H); ++Tells;
}

void AFeyBog::ForceHand(const FVector2D& LocalXY, float Tell)
{
    NewHand(FeyWorld(FVector(LocalXY.X, LocalXY.Y, 0.f)), Tell);
}

bool AFeyBog::Touches(const FHand& H, const AChuckCharacter* Chuck) const
{
    const UCapsuleComponent* Cap = Chuck->GetCapsuleComponent();
    const float Half = Cap->GetScaledCapsuleHalfHeight();
    const FVector C = Chuck->GetActorLocation(), A = C - FVector(0, 0, Half * .8f), B = C + FVector(0, 0, Half * .7f);
    const FVector Up = (H.Wrist - (H.Base + FVector(0, 0, H.Height * .5f))).GetSafeNormal();
    for (const FVector& P : {H.Wrist + Up * 14.f, H.Wrist + Up * 32.f, H.Wrist + Up * 5.f})
        if (DistToSegment(P, A, B) < CatchR) return true;
    return false;
}

void AFeyBog::Catch(FHand& H, AChuckCharacter* Chuck)
{
    // (the user: "if they catch him the jelly fish flies off and he gets dragged under")
    AFeyJelly* Jelly = Chuck->GetJellyMount();
    if (Jelly) Jelly->Flee(H.Wrist);
    Chuck->BeginCarried();
    Chuck->SetClip(AChuckCharacter::EClip::Tumble, 0.f, .1f);
    Held = Chuck; HeldHand = Hands.IndexOfByPredicate([&](const FHand& X) { return &X == &H; });
    H.bHolding = true; H.Grip = 1.f;
    DragT = 0.f; bFaded = false;
    DragFrom = Chuck->GetActorLocation(); DragTo = H.Base;
    DragYaw = static_cast<float>(Chuck->GetActorRotation().Yaw);
    ++Catches;
    Sound(GrabSound, DragFrom, .9f, .8f);
    if (Splashes.Num()) Sound(Splashes[FMath::RandRange(0, Splashes.Num() - 1)], H.Base, .8f, .8f);
    for (FHand& O : Hands) if (&O != &H) O.T = FMath::Max(O.T, O.Tell + RiseTime + StayTime);   // (the others go down)
    // The view held where it was, turning to watch him go (his own would follow a body the hand turns and pulls under).
    if (auto* PC = Cast<APlayerController>(Chuck->GetController()); PC && PC->PlayerCameraManager)
    {
        if (!IsValid(View)) { FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; View = GetWorld()->SpawnActor<ACameraActor>(Sp); }
        if (View)
        {
            const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
            View->SetActorLocationAndRotation(Eye, (DragFrom - Eye).Rotation());
            View->GetCameraComponent()->SetFieldOfView(PC->PlayerCameraManager->GetFOVAngle());
            View->GetCameraComponent()->bConstrainAspectRatio = false;
            PC->SetViewTargetWithBlend(View, 0.f);
        }
    }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_CATCH at=%s jelly=%d n=%d"), *FeyLocal(DragFrom).ToCompactString(), Jelly != nullptr, Catches);
}

void AFeyBog::Tick(float Dt)
{
    Super::Tick(Dt);
    Clock += Dt;
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Chuck) return;
    const FeyMap::FBog& B = FeyMap::Bog();
    const FVector L = FeyLocal(Chuck->GetActorLocation());
    const bool bHere = FeyMap::DistrictAt(L.X, L.Y) == District || FVector2D::Distance(FVector2D(L), B.C) < B.ROut + 1500.f;
    const float K = bHere ? FeyMap::BogK(L.X, L.Y) : 0.f;
    const bool bOver = K > .2f && !Chuck->IsCarried() && L.Z < B.WaterZ + 600.f;
    // His start for the bog: the near bank, marked reached as he comes to the water (FeyRespawn: the nearest reached spot).
    static const int32 NearSpot = FeyMap::SpotOf(TEXT("FeyDeepwoodNorth"));
    if (bHere && NearSpot >= 0 && FVector2D::Distance(FVector2D(L), B.C) < B.ROut + 1300.f) FeyReachSpots(FeySpotWorld(NearSpot));
    // The murmur from the black water nearest him.
    if (Murk)
    {
        const float Rb = FVector2D::Distance(FVector2D(L), B.C);
        const FVector2D Dir = (FVector2D(L) - B.C).GetSafeNormal();
        FVector2D Near = B.C + Dir * FMath::Clamp(Rb, B.RIn + 300.f, B.ROut - 300.f);
        if (Near.Y > B.C.Y) Near.Y = B.C.Y;
        const float Dd = FVector2D::Distance(Near, FVector2D(L));
        const float Want = bHere ? .5f * FMath::Clamp(1.f - (Dd - 300.f) / 2400.f, 0.f, 1.f) : 0.f;
        Murk->SetWorldLocation(FeyWorld(FVector(Near.X, Near.Y, B.WaterZ + 20.f)));
        Murk->SetVolumeMultiplier(FMath::FInterpTo(Murk->VolumeMultiplier, Want, Dt, 1.5f));
        if (Want > .01f && !Murk->IsPlaying()) Murk->Play();
        else if (Murk->VolumeMultiplier < .005f && Murk->IsPlaying()) Murk->Stop();
    }
    // His own velocity, measured (carried by a jellyfish his movement's reads nothing).
    if (Dt > 0.f) { const FVector V = (Chuck->GetActorLocation() - LastAt) / Dt; if (V.Size() < 2000.f) Vel = FMath::VInterpTo(Vel, V * FVector(1, 1, 0), Dt, 6.f); }
    LastAt = Chuck->GetActorLocation();
    if (Held.IsValid()) TickDrag(Dt, Chuck);
    else if (bOver && !bTestHold)
    {
        // Wading in it brings one up under him at once.
        const float Feet = static_cast<float>(L.Z) - Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        if (!Chuck->IsJellyHanging() && Feet < B.WaterZ + 12.f && K > .4f) Wading += Dt; else Wading = 0.f;
        if (Wading > .35f && !Hands.ContainsByPredicate([&](const FHand& H) { return FVector::Dist2D(H.Base, Chuck->GetActorLocation()) < 160.f; }))
        {
            NewHand(Chuck->GetActorLocation() + Vel * .5f, .45f); ++WadeCalls;
            UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_WADE at=%s"), *L.ToCompactString());
        }
        // Over it: where he is heading, now and then (on his line, or to one side of it).
        NextHand -= Dt;
        if (NextHand <= 0.f && Hands.Num() < MaxHands)
        {
            const FVector V = Vel;
            const FVector Fwd = V.Size() > 80.f ? V.GetSafeNormal() : FRotator(0, Chuck->GetActorRotation().Yaw, 0).Vector();
            const FVector Side(-Fwd.Y, Fwd.X, 0.f);
            for (int32 Try = 0; Try < 8; ++Try)
            {
                // (on his line: up to full height just as he gets there, if he keeps on as he is)
                const float Lead = TellTime + RiseTime * .6f + FMath::FRandRange(-.05f, .15f), Off = (Shown > 0 && FMath::FRand() < .6f) ? FMath::FRandRange(-30.f, 30.f) : FMath::FRandRange(170.f, 320.f) * (FMath::RandBool() ? 1.f : -1.f);
                FVector P = Chuck->GetActorLocation() + (V.Size() > 80.f ? V * Lead : Fwd * FMath::FRandRange(120.f, 300.f)) + Side * Off;
                const FVector Pl = FeyLocal(P);
                if (FeyMap::BogK(Pl.X, Pl.Y) < .6f) continue;
                if (Hands.ContainsByPredicate([&](const FHand& H) { return FVector::Dist2D(H.Base, P) < 260.f; })) continue;   // (room to swerve between two)
                NewHand(P, TellTime); ++Shown; break;   // (the first of a crossing to one side of him: a warning)
            }
            NextHand = FMath::FRandRange(1.f, 1.6f);   // (.6-1.05 s and 72% on his line on 12-05: impossible; 12-06 the ripples are fair warning)
        }
    }
    else { NextHand = FMath::Min(NextHand, .6f); if (!bOver && !Held.IsValid()) Shown = 0; }
    TickHands(Dt, Chuck, bOver);
    TickDrips(Dt);
    BuildMesh();
}

void AFeyBog::TickHands(float Dt, AChuckCharacter* Chuck, bool bOver)
{
    AFeywildSetting* Set = AFeywildSetting::Get(GetWorld());
    for (int32 I = Hands.Num() - 1; I >= 0; --I)
    {
        FHand& H = Hands[I];
        H.T += Dt;
        if (H.bHolding) continue;   // (TickDrag places it)
        const float Rise = H.Tell, Stay = Rise + RiseTime + StayTime, End = Stay + SinkTime;
        if (H.T < Rise)
        {
            // The tell: rings spreading and bubbles where it will come up.
            // (12-06: the warning to swerve by, plain from a jellyfish's height: wider, brighter rings, quicker, and a gulp as they begin)
            if (H.T >= H.NextRing && Set)
            {
                if (H.NextRing == 0.f && Drips.Num()) Sound(Drips[FMath::RandRange(0, Drips.Num() - 1)], H.Base, .6f, .4f);
                const float K = H.T / Rise;
                Set->Ring(H.Base + FVector(FMath::FRandRange(-8.f, 8.f), FMath::FRandRange(-8.f, 8.f), 0.f), FMath::Lerp(55.f, 130.f, K), .5f, 1.1f);
                if (FMath::FRand() < .7f) Set->PawSplash(H.Base + FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), 0.f));
                H.NextRing = H.T + FMath::Lerp(.22f, .1f, K);
                if (Drips.Num() && FMath::FRand() < .35f) Sound(Drips[FMath::RandRange(0, Drips.Num() - 1)], H.Base, .35f, .55f);
            }
            H.Wrist = H.Base - FVector(0, 0, 40.f);
            continue;
        }
        if (!H.bRisen)
        {
            H.bRisen = true; ++Rises;
            if (Set) Set->Splash(H.Base, .6f);
            if (Splashes.Num()) Sound(Splashes[FMath::RandRange(0, Splashes.Num() - 1)], H.Base, .7f, .75f);
        }
        if (H.T >= End) { Hands.RemoveAt(I); if (HeldHand > I) --HeldHand; continue; }
        H.SinceRise += Dt;
        const float U = Ease((H.T - Rise) / RiseTime), S = Ease((H.T - Stay) / SinkTime);
        // Leaning toward him (no more than LeanMax off its column), swaying; reaching up or down after him as he passes.
        const FVector To = (Chuck->GetActorLocation() - H.Base) * FVector(1, 1, 0);
        // (its height is where he was when the ripples began: 12-06; following him up and down made it inescapable)
        const FVector Lean = To.GetClampedToMaxSize(LeanMax) + FVector(FMath::Sin(Clock * 2.1f + H.Seed) * 9.f, FMath::Cos(Clock * 1.7f + H.Seed) * 9.f, 0.f);
        const FVector Want = H.Base + Lean * U + FVector(0, 0, H.Height * U * (1.f - S) - 45.f * S);
        H.Wrist = FMath::VInterpTo(H.Wrist, Want, Dt, 14.f);
        if (!To.IsNearlyZero()) H.Aim = FMath::VInterpNormalRotationTo(H.Aim, To.GetSafeNormal(), Dt, 120.f);
        H.Grip = FMath::FInterpTo(H.Grip, S > 0.f ? .75f : 0.f, Dt, 4.f);
        if (bOver && U > .5f && S < .3f && !Held.IsValid() && !Chuck->IsCarried() && Touches(H, Chuck)) Catch(H, Chuck);
    }
}

void AFeyBog::TickDrag(float Dt, AChuckCharacter* Chuck)
{
    using EClip = AChuckCharacter::EClip;
    if (!Chuck->IsCarried() || !Hands.IsValidIndex(HeldHand))
    {
        // (put somewhere else meanwhile: let go)
        Held.Reset(); if (Hands.IsValidIndex(HeldHand)) Hands[HeldHand].bHolding = false; HeldHand = -1;
        if (auto* PC = Cast<APlayerController>(Chuck->GetController())) if (PC->GetViewTarget() == View) PC->SetViewTargetWithBlend(Chuck, 0.f);
        return;
    }
    DragT += Dt;
    const float T = DragT, Wz = WaterZ(), Half = Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FHand& H = Hands[HeldHand];
    // Pulled across to the hand's column and down onto the water (.8 s), struggling there, then under (from 1.5 s).
    const float Pull = Ease(T / .8f), Under = Ease((T - 1.5f) / .7f);
    const float Bob = 3.f * FMath::Sin(T * 5.3f) + 2.f * FMath::Sin(T * 8.1f + .7f);
    FVector At = FMath::Lerp(DragFrom, FVector(DragTo.X, DragTo.Y, Wz + Half - 38.f + Bob), Pull);
    At.Z -= 85.f * Under;
    const FRotator R(-18.f * Pull + 9.f * FMath::Sin(T * 3.1f), DragYaw + 35.f * FMath::Sin(T * 1.6f), 14.f * FMath::Sin(T * 2.5f + .3f));
    Chuck->SetCarried(At, R);
    if (T < .5f) PlayOn(Chuck, uint8(EClip::Tumble), 1.2f, Dt, .1f);
    else PlayOn(Chuck, uint8(EClip::RiverStruggle), 1.35f, Dt, .2f);
    // The hand round his middle, its arm bent back down into the water.
    H.Wrist = At + FVector(0, 0, -Half * .15f) - (At - H.Base).GetSafeNormal2D() * 12.f;
    H.Grip = 1.f; H.Height = FMath::Max(10.f, static_cast<float>(H.Wrist.Z - Wz));
    if (AFeywildSetting* Set = AFeywildSetting::Get(GetWorld()); Set && T > .5f && T < 2.1f && FMath::Frac(T * 5.f) < Dt * 5.f)
    {
        Set->PawSplash(FVector(At.X, At.Y, Wz) + FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), 0.f));
        if (Drips.Num() && FMath::FRand() < .6f) Sound(Drips[FMath::RandRange(0, Drips.Num() - 1)], At, .55f, .9f);
    }
    if (T >= .78f && T - Dt < .78f && Splashes.Num()) { Sound(Splashes[FMath::RandRange(0, Splashes.Num() - 1)], At, 1.f, .8f); if (AFeywildSetting* Set = AFeywildSetting::Get(GetWorld())) Set->Splash(FVector(At.X, At.Y, Wz), .8f); }
    if (IsValid(View))
    {
        FVector Eye = View->GetActorLocation(); const FVector Off = Eye - At;
        if (Off.Size() > 460.f) Eye = FMath::VInterpTo(Eye, At + Off.GetSafeNormal() * 460.f, Dt, 3.f);
        Eye.Z = FMath::Max(Eye.Z, Wz + 90.f);
        View->SetActorLocationAndRotation(Eye, FMath::RInterpTo(View->GetActorRotation(), (At - Eye).Rotation(), Dt, 8.f));
    }
    if (T >= 1.65f && !bFaded)
    {
        bFaded = true;
        if (Splashes.Num()) Sound(Splashes[FMath::RandRange(0, Splashes.Num() - 1)], At, .8f, .6f);
        if (auto* PC = Cast<APlayerController>(Chuck->GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, .65f, FLinearColor::Black, false, true);
    }
    if (T >= 2.4f)
    {
        // Gone under, the view dark: back at the near bank as from any death (EndCarried; FeyRespawn: the nearest reached
        // spot, and he is put there first so it is that one).
        static const int32 NearSpot = FeyMap::SpotOf(TEXT("FeyDeepwoodNorth"));
        if (NearSpot >= 0) { FeyReachSpots(FeySpotWorld(NearSpot)); Chuck->SetActorLocation(FeySpotWorld(NearSpot), false, nullptr, ETeleportType::TeleportPhysics); }
        Chuck->EndCarried();
        if (auto* PC = Cast<APlayerController>(Chuck->GetController())) PC->SetViewTargetWithBlend(Chuck, 0.f);
        ++Drowned;
        H.bHolding = false; H.T = H.Tell + RiseTime + StayTime + SinkTime;   // (gone with him)
        Held.Reset(); HeldHand = -1; Wading = 0.f; NextHand = 2.f;
        UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_BOG_DROWNED n=%d"), Drowned);
    }
}

FVector AFeyBog::ArmPoint(const FHand& H, float U) const
{
    // (world; AddHand's arm path, without its sway)
    const FVector Base = H.Base - FVector(0, 0, 40.f), W = H.Wrist;
    const float Rise = FMath::Max(1.f, static_cast<float>(W.Z - Base.Z));
    const FVector Mid = Base + FVector(0, 0, Rise * .55f) + (W - Base) * FVector(.25f, .25f, 0.f);
    return FMath::Lerp(FMath::Lerp(Base, Mid, U), FMath::Lerp(Mid, W, U), U);
}

void AFeyBog::TickDrips(float Dt)
{
    // The user (2026-12-05): "give them a dripping effect". Water and muck run off each arm out of the water: a stream as it
    // comes up, then a steady dripping from the fingers, the hand and along the forearm, falling back with small rings and
    // the odd drip heard.
    const float Wz = WaterZ();
    AFeywildSetting* Set = AFeywildSetting::Get(GetWorld());
    for (FHand& H : Hands)
    {
        if (!(H.bRisen || H.bHolding)) continue;
        if (H.Wrist.Z < Wz + 25.f) continue;   // (sunk, or still coming up)
        const float Rate = (H.bHolding ? 24.f : 20.f) + 80.f * FMath::Exp(-H.SinceRise / .7f);   // drops a second
        H.DripDue += Rate * Dt;
        while (H.DripDue >= 1.f && Dripping.Num() < 420)
        {
            H.DripDue -= 1.f;
            FDrip D;
            const float Pick = FMath::FRand();
            const FVector Fwd = (H.Wrist - ArmPoint(H, .85f)).GetSafeNormal();
            if (Pick < .45f) D.P = H.Wrist + Fwd * FMath::FRandRange(8.f, 30.f) + FMath::VRand() * 6.f;           // the fingers and hand
            else D.P = ArmPoint(H, FMath::FRandRange(.3f, .95f)) + FMath::VRand() * FMath::FRandRange(6.f, 11.f);  // off the forearm
            if (D.P.Z < Wz + 4.f) continue;
            D.V = FVector(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-60.f, 0.f));
            D.R = FMath::FRandRange(1.1f, 2.f) * (Pick < .2f ? 1.3f : 1.f);
            Dripping.Add(D); ++DripsShed;
        }
        H.DripDue = FMath::Min(H.DripDue, 3.f);
        // A drop hanging from each fingertip, swelling and drawing out on a thread, then falling (quicker as it first comes up).
        for (int32 K = 0; K < H.NumTips; ++K)
        {
            H.Pend[K] += Dt * (1.1f + .35f * FMath::Sin(H.Seed + K * 2.3f) + 1.2f * FMath::Exp(-H.SinceRise / .8f));
            if (H.Pend[K] < 1.f) continue;
            H.Pend[K] = FMath::FRandRange(0.f, .2f);
            if (Dripping.Num() >= 420) continue;
            FDrip D; D.P = H.Tips[K] - FVector(0, 0, 9.f); D.V = FVector(0, 0, -40.f); D.R = FMath::FRandRange(1.4f, 1.9f);
            Dripping.Add(D); ++DripsShed;
        }
    }
    for (int32 I = Dripping.Num() - 1; I >= 0; --I)
    {
        FDrip& D = Dripping[I];
        D.V.Z -= 980.f * Dt; D.P += D.V * Dt;
        if (D.P.Z > Wz) continue;
        if (Set && FMath::FRand() < .55f) Set->Ring(FVector(D.P.X, D.P.Y, Wz), FMath::FRandRange(6.f, 11.f) * D.R, .2f, .7f);
        if (Drips.Num() && Clock >= NextDripSound && FMath::FRand() < .25f) { Sound(Drips[FMath::RandRange(0, Drips.Num() - 1)], D.P, .12f, 1.4f); NextDripSound = Clock + .18f; }
        Dripping.RemoveAtSwap(I, 1, EAllowShrinking::No);
    }
}

void AFeyBog::BuildMesh()
{
    if (!Mesh) return;
    FMapSurf S, Dr;
    for (const FHand& H : Hands) if (H.T >= H.Tell || H.bHolding) AddHand(S, H);
    // The drops: each a small bead, a little drawn out along its fall (section 1, M_FeyBogDrip: wet water, faintly bright;
    // some darker, the arm's own muck).
    const FVector O = GetActorLocation();
    for (const FDrip& D : Dripping)
    {
        const FVector Dir = D.V.GetSafeNormal(), P = D.P - O;
        const float Len = FMath::Clamp(static_cast<float>(D.V.Size()) * .004f, .5f, 2.6f) * D.R;
        const FVector Pts[] = {P - Dir * (Len + D.R * .6f), P - Dir * Len * .5f, P, P + Dir * D.R * .85f};
        const float Rr[] = {.3f * D.R, D.R * .75f, D.R, .35f * D.R};
        const bool bMuck = FMath::Frac(D.R * 7.3f) >= .7f;
        Dr.PipeR(MakeArrayView(Pts), MakeArrayView(Rr), 8, bMuck ? (bDripMaterial ? MuckDripC : ArmC) : (bDripMaterial ? WaterDripC : WaterC), D.R * 17.f, 0.f);
    }
    for (const FHand& H : Hands)
    {
        if (!(H.bRisen || H.bHolding) || H.Wrist.Z < WaterZ() + 25.f) continue;
        for (int32 K = 0; K < H.NumTips; ++K)
        {
            // (the hanging drop: a thread from the tip, a bead swelling at its end)
            const float U = H.Pend[K], Len = .6f + 5.5f * U * U, R = .5f + 1.2f * U;
            const FVector T = H.Tips[K] - O;
            const FVector Pts[] = {T + FVector(0, 0, .5f), T - FVector(0, 0, Len * .5f), T - FVector(0, 0, Len), T - FVector(0, 0, Len + R), T - FVector(0, 0, Len + R * 1.9f)};
            const float Rr[] = {.55f, .3f + .06f * U, R * .8f, R, .3f * R};
            Dr.PipeR(MakeArrayView(Pts), MakeArrayView(Rr), 8, bDripMaterial ? WaterDripC : WaterC, H.Seed + K, 0.f);
        }
    }
    if (S.V.Num()) Mesh->CreateMeshSection(0, S.V, S.T, S.N, S.UV, S.C, S.Tan, false); else Mesh->ClearMeshSection(0);
    if (Dr.V.Num()) Mesh->CreateMeshSection(1, Dr.V, Dr.T, Dr.N, Dr.UV, Dr.C, Dr.Tan, false); else Mesh->ClearMeshSection(1);
}

void AFeyBog::AddHand(FMapSurf& S, const FHand& H) const
{
    // In the actor's frame (it never turns): long, dark, wet; the arm out of the water bent toward him, the hand open (Grip
    // 0) with long splayed fingers, or closed round him (1).
    const FVector O = GetActorLocation();
    const FVector Base = H.Base - O - FVector(0, 0, 40.f), W = H.Wrist - O;
    const float Rise = FMath::Max(1.f, static_cast<float>(W.Z - Base.Z));
    const FVector Mid = Base + FVector(0, 0, Rise * .55f) + (W - Base) * FVector(.25f, .25f, 0.f)
        + FVector(FMath::Sin(Clock * 1.9f + H.Seed) * 10.f, FMath::Cos(Clock * 1.5f + H.Seed * 1.3f) * 10.f, 0.f);
    TArray<FVector> Path; TArray<float> Radii;
    constexpr int32 N = 11;
    for (int32 I = 0; I <= N; ++I)
    {
        const float U = float(I) / N;
        Path.Add(FMath::Lerp(FMath::Lerp(Base, Mid, U), FMath::Lerp(Mid, W, U), U));
        Radii.Add(FMath::Lerp(13.f, 6.5f, U) + 2.5f * FMath::Sin(U * PI * 1.6f));
    }
    S.PipeR(Path, Radii, 8, ArmC, H.Seed, .3f);
    // The hand: forward F (out of the forearm), palm facing him (Np), across it Sd.
    FVector F = (W - Path[N - 2]).GetSafeNormal(); if (F.IsNearlyZero()) F = FVector::UpVector;
    FVector Np = H.Aim - F * FVector::DotProduct(H.Aim, F); Np = Np.GetSafeNormal(); if (Np.IsNearlyZero()) Np = FVector::CrossProduct(F, FVector::RightVector).GetSafeNormal();
    const FVector Sd = FVector::CrossProduct(F, Np).GetSafeNormal();
    const float G = H.Grip;
    {
        const FVector P0 = W, P1 = W + F * 9.f + Np * 1.5f, P2 = W + F * 17.f;
        const FVector Pts[] = {P0 - F * 3.f, P0, P1, P2}; const float Rr[] = {6.f, 7.f, 9.f, 7.5f};
        S.PipeR(MakeArrayView(Pts), MakeArrayView(Rr), 8, HandC, H.Seed + 3.f, .12f);
    }
    // Four long fingers spread open, curling in toward the palm as it grips; a thumb.
    const float Offs[] = {-6.5f, -2.2f, 2.2f, 6.5f}, Lens[] = {.85f, 1.f, 1.05f, .9f};
    for (int32 Fg = 0; Fg < 5; ++Fg)
    {
        const bool bThumb = Fg == 4;
        FVector P = bThumb ? W + F * 6.f + Sd * 8.f : W + F * 16.f + Sd * Offs[Fg];
        FVector D = bThumb ? (F * .55f + Sd * .7f + Np * .45f).GetSafeNormal() : (F + Sd * (Offs[Fg] * .045f * (1.f - G * .8f)) + Np * (.05f * (1.f - G))).GetSafeNormal();
        const float Segs[] = {11.f, 8.5f, 6.5f};
        const int32 Ns = bThumb ? 2 : 3;
        const float Wob = .1f * FMath::Sin(Clock * 3.3f + H.Seed + Fg * 1.7f) * (1.f - G);
        TArray<FVector> Fp; TArray<float> Fr; Fp.Add(P - D * 3.f); Fr.Add(3.4f); Fp.Add(P); Fr.Add(3.3f);
        for (int32 K = 0; K < Ns; ++K)
        {
            const float Curl = FMath::Lerp(.14f + Wob, bThumb ? .7f : 1.05f, G);
            D = (D * FMath::Cos(Curl) + Np * FMath::Sin(Curl)).GetSafeNormal();
            P += D * Segs[K] * (bThumb ? .95f : Lens[Fg]) * 1.15f;
            Fp.Add(P); Fr.Add(FMath::Lerp(3.f, 1.3f, float(K + 1) / Ns));
        }
        Fp.Add(P + D * 1.5f); Fr.Add(.6f);
        H.Tips[Fg] = P + D * 1.5f + O; H.NumTips = 5;
        S.PipeR(Fp, Fr, 6, Fg == 4 ? HandC : (Fg % 2 ? HandC : NailC), H.Seed + Fg, .08f);
    }
}
