// The desert's sand in motion (Claude, 2026-12-18). See DesertSand.h.
#include "DesertSand.h"
#include "ChuckCharacter.h"
#include "DesertLayout.h"
#include "DesertSetting.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr int32 MaxGrains = 1800, MaxDust = 260, MaxDrift = 220, MaxPlume = 420, PrintPool = 64;
    constexpr float PlumeReach = 14000.f;   // (2026-12-19) crests streaming sand out to 140 m
    constexpr float Near = 4500.f, DustFrames = 64.f;
    // the sand's dust and grains as lit by the low sun and the sky (unlit sprites: their colour is their light; matched by eye to
    // the sunlit sand in the stills, Tools/shots/desert-sand.txt)
    const FLinearColor DustLit(.62f, .43f, .27f), GrainLit(.5f, .33f, .19f), DriftLit(.74f, .53f, .34f), PlumeLit(.86f, .63f, .42f);
    float Smooth01(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
    FTransform Billboard(const FVector& P, const FVector& Eye, float Spin, float Size)
    {
        FVector Z = Eye - P; if (!Z.Normalize()) Z = FVector::UpVector;
        FVector X0 = FVector::CrossProduct(FMath::Abs(Z.Z) > .98f ? FVector::ForwardVector : FVector::UpVector, Z).GetSafeNormal();
        const FVector Y0 = FVector::CrossProduct(Z, X0);
        float S, C; FMath::SinCos(&S, &C, Spin);
        const FVector X = X0 * C + Y0 * S, Y = Y0 * C - X0 * S;
        return FTransform(FMatrix(X, Y, Z, FVector::ZeroVector).ToQuat(), P, FVector(Size / 100.f));
    }
    // a sheet of blown sand: facing the eye, its length along the wind (as the eye sees it), Len by Hgt cm
    FTransform Streak(const FVector& P, const FVector& Eye, const FVector& Along, float Len, float Hgt)
    {
        FVector Z = Eye - P; if (!Z.Normalize()) Z = FVector::UpVector;
        FVector X = Along - Z * FVector::DotProduct(Along, Z); if (!X.Normalize()) X = FVector::CrossProduct(FVector::UpVector, Z).GetSafeNormal();
        const FVector Y = FVector::CrossProduct(Z, X);
        return FTransform(FMatrix(X, Y, Z, FVector::ZeroVector).ToQuat(), P, FVector(Len / 100.f, Hgt / 100.f, 1.f));
    }
    UStaticMesh* GSandQuad = nullptr;
    FVector WindDir() { const FVector2D W = Desert::Wind(); return FVector(W.X, W.Y, 0.f).GetSafeNormal(); }
    bool OnSand(const UPrimitiveComponent* C) { return C && C->ComponentHasTag(TEXT("Sand")) && Cast<ADesertSetting>(C->GetOwner()); }
    // (2026-12-23) the trail's render target: TrailN texels square over TrailS cm of the desert (3 cm a texel), wrapped
    constexpr int32 TrailN = 2048; constexpr float TrailS = 6144.f, TrailTexel = TrailS / TrailN;
    bool Loose(const FVector& World) { const FVector L = DesertLocal(World); return Desert::Fey(L.X, L.Y) <= .5f && Desert::Jungle(L.X, L.Y) <= .5f && Desert::Wood(L.X, L.Y) <= .5f; }
    bool SandBelow(UWorld* World, const FVector& At, FHitResult& Hit, float Up = 120.f, float Down = 600.f)
    {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DesertSlough), false);
        return World->LineTraceSingleByChannel(Hit, At + FVector(0, 0, Up), At - FVector(0, 0, Down), ECC_Visibility, Q) && OnSand(Hit.GetComponent());
    }
}

ADesertSandFx::ADesertSandFx()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;   // (after the camera has moved this frame)
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Quad(TEXT("/Engine/BasicShapes/Plane.Plane"));
    GSandQuad = Quad.Object;
    Rand.Initialize(1218);
}

ADesertSandFx* ADesertSandFx::Get(UWorld* World, bool bCreate)
{
    if (!World) return nullptr;
    for (TActorIterator<ADesertSandFx> It(World); It; ++It) return *It;
    if (!bCreate) return nullptr;
    ADesertSandFx* A = World->SpawnActor<ADesertSandFx>();
    if (!A) return nullptr;
    A->GrainFx = A->Pool(TEXT("SandGrains"), TEXT("/Game/Art/Desert/M_DesertGrain.M_DesertGrain"), MaxGrains);
    A->DustFx = A->Pool(TEXT("SandDust"), TEXT("/Game/Art/Desert/M_DesertDust.M_DesertDust"), MaxDust);
    A->DriftFx = A->Pool(TEXT("SandDrift"), TEXT("/Game/Art/Desert/M_DesertDrift.M_DesertDrift"), MaxDrift);
    A->PlumeFx = A->Pool(TEXT("SandPlume"), TEXT("/Game/Art/Desert/M_DesertDrift.M_DesertDrift"), MaxPlume);
    UMaterialInterface* PrintMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_DesertPrint.M_DesertPrint"));
    A->Missing += PrintMat == nullptr;
    A->PrintMat = PrintMat;
    for (int32 I = 0; I < PrintPool; ++I) A->Prints.Add(A->NewPrint());
    // (2026-12-23) the trail: the render target and collection the sand's material reads (Tools/create_desert_assets.py), and a
    // soft round brush to press with
    A->TrailRT = LoadObject<UTextureRenderTarget2D>(nullptr, TEXT("/Game/Art/Desert/RT_DesertTrail.RT_DesertTrail"));
    A->SandMPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Art/Desert/MPC_DesertSand.MPC_DesertSand"));
    A->Missing += A->TrailRT == nullptr || A->SandMPC == nullptr;
    if (UTexture2D* B = UTexture2D::CreateTransient(64, 64, PF_B8G8R8A8))
    {
        B->SRGB = false; B->Filter = TF_Bilinear; B->AddressX = B->AddressY = TA_Clamp;
        FTexture2DMipMap& Mip = B->GetPlatformData()->Mips[0];
        FColor* Px = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
        for (int32 Y = 0; Y < 64; ++Y) for (int32 X = 0; X < 64; ++X)
        {
            const float R = FVector2D((X + .5f) / 32.f - 1.f, (Y + .5f) / 32.f - 1.f).Size();
            const uint8 V = static_cast<uint8>(255.f * (1.f - Smooth01((R - .45f) / .55f)));
            Px[Y * 64 + X] = FColor(V, V, V, V);
        }
        Mip.BulkData.Unlock(); B->UpdateResource(); A->Brush = B;
    }
    auto Load = [A](TArray<TObjectPtr<USoundBase>>& Set, const TCHAR* Stem, int32 Count)
    {
        for (int32 I = 0; I < Count; ++I)
            if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Art/Audio/SFX/%s_%02d.%s_%02d"), Stem, I, Stem, I))) Set.Add(S);
        A->Missing += Set.Num() == 0;
    };
    Load(A->StepSounds, TEXT("SFX_DesertStep"), 12);
    Load(A->PourSounds, TEXT("SFX_DesertPour"), 4);
    Load(A->PackedSounds, TEXT("SFX_DesertPacked"), 6); Load(A->CrustSounds, TEXT("SFX_DesertCrust"), 6);
    Load(A->GravelSounds, TEXT("SFX_DesertGravel"), 6); Load(A->TurfSounds, TEXT("SFX_DesertTurf"), 5);
    A->PawSound = NewObject<USoundAttenuation>(A);
    A->PawSound->Attenuation.bSpatialize = true; A->PawSound->Attenuation.bAttenuate = true;
    A->PawSound->Attenuation.AttenuationShapeExtents = FVector(700.f); A->PawSound->Attenuation.FalloffDistance = 2600.f;   // (full at his camera's distance: only the side it comes from changes)
    if (auto* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_DesertBoom_Loop.SFX_DesertBoom_Loop")))
    {
        W->bLooping = true; auto* C = NewObject<UAudioComponent>(A); C->SetupAttachment(A->RootComponent); C->bAutoActivate = false; C->bAutoDestroy = false;
        C->bAllowSpatialization = false; C->SetSound(W); C->SetVolumeMultiplier(0.f); C->RegisterComponent(); A->BoomSound = C;
    }
    else ++A->Missing;
    A->ChuckWind = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Art/Desert/MPC_ChuckWind.MPC_ChuckWind"));
    A->JacketMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Desert/M_ChuckJacketWind.M_ChuckJacketWind"));
    A->Missing += !A->ChuckWind; A->Missing += !A->JacketMat;
    if (auto* W = LoadObject<USoundWave>(nullptr, TEXT("/Game/Art/Audio/SFX/SFX_DesertSlide_Loop.SFX_DesertSlide_Loop")))
    {
        W->bLooping = true; auto* C = NewObject<UAudioComponent>(A); C->SetupAttachment(A->RootComponent); C->bAutoActivate = false; C->bAutoDestroy = false;
        C->bAllowSpatialization = false; C->SetSound(W); C->SetVolumeMultiplier(0.f); C->RegisterComponent(); A->SlideSound = C;
    }
    else ++A->Missing;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_SAND_FX steps=%d pours=%d slide=%d missing=%d"), A->StepSounds.Num(), A->PourSounds.Num(), A->SlideSound ? 1 : 0, A->Missing);
    return A;
}

UInstancedStaticMeshComponent* ADesertSandFx::Pool(const TCHAR* Name, const TCHAR* Material, int32 Count)
{
    auto* C = NewObject<UInstancedStaticMeshComponent>(this, Name);
    C->SetStaticMesh(GSandQuad);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCastShadow(false);
    C->SetMobility(EComponentMobility::Movable);
    C->NumCustomDataFloats = 6;
    UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, Material);
    Missing += M == nullptr || GSandQuad == nullptr;
    C->SetMaterial(0, M);
    C->SetupAttachment(RootComponent);
    C->RegisterComponent();
    TArray<FTransform> Zero; Zero.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Count);
    C->AddInstances(Zero, false, true);
    return C;
}

void ADesertSandFx::Puff(const FVector& At, int32 NGrains, float Speed, int32 NDust, float Size, const FVector& Push)
{
    const float Lit = Clock - CarveSunAt < 2.5f ? CarveSun : 1.f;   // (while the skate is ridden its pops and landings glow as its spray does)
    for (int32 I = 0; I < NGrains && Grains.Num() < MaxGrains; ++I)
    {
        FGrain G; G.P = At + FVector(Rand.FRandRange(-3.f, 3.f), Rand.FRandRange(-3.f, 3.f), Rand.FRandRange(0.f, 2.f));
        const FVector D = FVector(Rand.FRandRange(-1.f, 1.f), Rand.FRandRange(-1.f, 1.f), 0.f).GetSafeNormal();
        G.V = D * Speed * Rand.FRandRange(.25f, 1.f) + Push * Rand.FRandRange(.5f, 1.2f) + FVector(0, 0, Speed * Rand.FRandRange(.6f, 1.4f));
        G.Life = Rand.FRandRange(.5f, 1.1f); G.Size = Rand.FRandRange(.7f, 1.6f); G.Shade = Rand.FRandRange(.8f, 1.15f) * Lit;
        Grains.Add(G);
    }
    for (int32 I = 0; I < NDust && Dust.Num() < MaxDust; ++I)
    {
        FDust C; C.P = At + FVector(Rand.FRandRange(-1.f, 1.f), Rand.FRandRange(-1.f, 1.f), Rand.FRandRange(.1f, .5f)) * Size * .25f;
        C.V = FVector(Rand.FRandRange(-1.f, 1.f), Rand.FRandRange(-1.f, 1.f), 0.f) * Speed * .25f + Push * .4f + FVector(0, 0, Rand.FRandRange(6.f, 20.f));
        C.Life = Rand.FRandRange(1.1f, 2.f); C.Size0 = Size * Rand.FRandRange(.3f, .5f); C.Size1 = Size * Rand.FRandRange(1.2f, 1.8f);
        C.Frame = Rand.FRand() * DustFrames; C.Rate = Rand.FRandRange(8.f, 14.f); C.Spin = Rand.FRand() * 2.f * PI; C.SpinRate = Rand.FRandRange(-.6f, .6f);
        C.Peak = Rand.FRandRange(.3f, .5f); C.Glow = Lit;
        Dust.Add(C);
    }
}

UDecalComponent* ADesertSandFx::NewPrint()
{
    auto* D = NewObject<UDecalComponent>(this);
    D->SetDecalMaterial(PrintMat); D->DecalSize = FVector(10.f, 4.2f, 7.f); D->SetupAttachment(RootComponent); D->SetVisibility(false);
    D->SetFadeScreenSize(.0008f); D->RegisterComponent();
    return D;
}

void ADesertSandFx::Step(const FVector& Paw, const FVector& Facing, float Speed)
{
    ++Steps;
    // (2026-12-19) on the Feywild's turf or Chult's jungle floor (E2, E3) a step raises no sand and leaves no print
    { const FVector L = DesertLocal(Paw); if (Desert::Fey(L.X, L.Y) > .5f || Desert::Jungle(L.X, L.Y) > .5f || Desert::Wood(L.X, L.Y) > .5f) { ++TurfSteps; Footfall(Turf, Paw, FMath::Clamp((Speed - 80.f) / 200.f, 0.f, 1.f)); return; } }
    const float Run = FMath::Clamp((Speed - 80.f) / 200.f, 0.f, 1.f);
    const FVector Back = -Facing.GetSafeNormal2D();
    Puff(Paw, 3 + int32(7 * Run), 40.f + 70.f * Run, 1 + int32(Run > .4f), 22.f + 26.f * Run, Back * (30.f + 90.f * Run));
    // the print: pressed in where the paw came down, along his heading. (2026-12-23) Into the trail, where it lasts; the decal only
    // if the trail's assets are missing
    if (HasTrail())
    {
        Stamp(Paw, FVector2D(7.5f + 2.f * Run, 5.f), static_cast<float>(Facing.Rotation().Yaw), FLinearColor(.6f, 0.f, 0.f, 1.f)); ++PrintsMade;
        TrySlough(Paw);
    }
    else if (Prints.Num())
    {
        // (a decal given a fade destroys itself when the fade ends: its slot is made again)
        if (!IsValid(Prints[NextPrint])) Prints[NextPrint] = NewPrint();
        UDecalComponent* D = Prints[NextPrint]; NextPrint = (NextPrint + 1) % Prints.Num();
        D->SetWorldLocationAndRotation(Paw + FVector(0, 0, 2.f), FRotator(-90.f, Facing.Rotation().Yaw, 0.f));
        D->SetVisibility(true); D->SetFadeOut(24.f, 10.f, false); D->MarkRenderStateDirty(); ++PrintsMade;
    }
    // (2026-12-23) what lies under the paw: grit along the foot of the opening area's rock, the pan's crust on its flats in patches,
    // sand packed on the windward backs, loose sand everywhere else
    const FVector L = DesertLocal(Paw); int32 Kind = Soft; FHitResult Hit;
    if (SandBelow(GetWorld(), Paw, Hit, 20.f, 40.f))
    {
        const float In = L.X < 15000.f ? Desert::Walk(L.X, L.Y) : 1e6f, Deep = DesertSandSink(Hit);
        if (Hit.GetComponent()->ComponentHasTag(TEXT("Snow"))) Kind = Crust;   // (E6: the pan's crisp crust under the paw, for snow)
        else if (In < 380.f + 160.f * FMath::PerlinNoise2D(FVector2D(L.X, L.Y) / 300.f)) Kind = Gravel;
        else if (Hit.ImpactNormal.Z > .994f && FMath::PerlinNoise2D(FVector2D(L.X, L.Y) / 1100.f + FVector2D(4.3f, 1.1f)) > .12f) Kind = Crust;
        else if (Deep < 2.15f) Kind = Packed;
    }
    Footfall(Kind, Paw, Run);
}

void ADesertSandFx::Footfall(int32 Kind, const FVector& Paw, float Run)
{
    ++GroundSteps[Kind];
    const TArray<TObjectPtr<USoundBase>>* Sets[] = {&StepSounds, &PackedSounds, &CrustSounds, &GravelSounds, &TurfSounds};
    static const float Loud[] = {1.f, .85f, .9f, .85f, .8f};
    const TArray<TObjectPtr<USoundBase>>& Set = Sets[Kind]->Num() ? *Sets[Kind] : StepSounds; if (!Set.Num()) return;
    UGameplayStatics::PlaySoundAtLocation(this, Set[Rand.RandRange(0, Set.Num() - 1)], Paw, FRotator::ZeroRotator, FMath::Lerp(.26f, .4f, Run) * Loud[Kind], Rand.FRandRange(.94f, 1.08f), 0.f, PawSound);
}

// (2026-12-23, idea 8) the gust that reaches him: a rock, a wall or a dune close upwind shelters him. The jacket's hem and the fur
// take it from MPC_ChuckWind, the ears through his pose (ChuckAnimInstance.cpp)
void ADesertSandFx::TickWindOn(float Dt, AChuckCharacter* Chuck, bool bHere)
{
    const FVector W = WindDir();
    if (bHere && Chuck && (ShelterCarry -= Dt) <= 0.f)
    {
        ShelterCarry = .15f; const FVector At = Chuck->GetActorLocation(); FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(DesertShelter), false, Chuck);
        Exposed = GetWorld()->LineTraceSingleByChannel(Hit, At, At - W * 700.f + FVector(0, 0, 60.f), ECC_Visibility, Q) ? FMath::Lerp(.12f, .8f, FMath::Clamp(float(Hit.Distance) / 700.f, 0.f, 1.f)) : 1.f;
    }
    WindOn = FMath::FInterpTo(WindOn, bHere && Chuck ? Gust * Exposed : 0.f, Dt, bHere ? 3.f : 12.f); if (!bHere && WindOn < .01f) WindOn = 0.f;
    if (ChuckWind) UKismetMaterialLibrary::SetVectorParameterValue(this, ChuckWind, TEXT("Wind"), FLinearColor(W.X, W.Y, WindOn, 0.f));
    if (!Chuck || !JacketMat) return;
    USkeletalMeshComponent* M = Chuck->GetMesh();
    if (bHere && !JacketWas.Num())
    {
        const TArray<FName> Slots = M->GetMaterialSlotNames();
        for (int32 I = 0; I < Slots.Num(); ++I) if (Slots[I].ToString().StartsWith(TEXT("Jacket")) || Slots[I].ToString().StartsWith(TEXT("Seam"))) { JacketWas.Add(I, M->GetMaterial(I)); M->SetMaterial(I, JacketMat); }
    }
    else if (!bHere && JacketWas.Num() && WindOn <= 0.f) { for (const auto& J : JacketWas) M->SetMaterial(J.Key, J.Value); JacketWas.Reset(); }
}

void ADesertSandFx::Stamp(const FVector& World, FVector2D Size, float Yaw, const FLinearColor& Col)
{
    if (!bTrailLive || Stamps.Num() > 600) return;
    const FVector L = DesertLocal(World);
    Stamps.Add({FVector2D(L.X, L.Y), Size, Yaw, Col}); ++TrailStamps;
}

// (2026-12-23) a step along a slipface's brink: the lip gives, and a sheet of sand runs down the face below, slowing as it goes
void ADesertSandFx::TrySlough(const FVector& Paw)
{
    if (Slides.Num() >= 4 || Rand.FRand() > .75f) return;
    UWorld* World = GetWorld(); const FVector W = WindDir();
    FHitResult Lip, Far;
    if (!SandBelow(World, Paw + W * 60.f, Lip) || !SandBelow(World, Paw + W * 220.f, Far, 120.f, 900.f)) return;
    if (Lip.ImpactPoint.Z < Paw.Z - 30.f || Paw.Z - Far.ImpactPoint.Z < 70.f) return;   // (on a brink: level a little way on, then the face falls away)
    FSlough S; S.P = Lip.ImpactPoint + W * 30.f; S.Down = W; S.Painted = FVector2D(S.P);
    S.Speed = Rand.FRandRange(140.f, 210.f); S.Life = Rand.FRandRange(1.6f, 2.6f); S.Width = Rand.FRandRange(16.f, 28.f);
    Slides.Add(S); ++Sloughs;
    Puff(S.P, 10, 50.f, 1, 45.f, W * 120.f);
    if (PourSounds.Num() && Clock - LastPour > .9f) { LastPour = Clock; UGameplayStatics::PlaySound2D(this, PourSounds[Rand.RandRange(0, PourSounds.Num() - 1)], .11f, Rand.FRandRange(1.05f, 1.2f)); }
}

void ADesertSandFx::TickSloughs(float Dt)
{
    UWorld* World = GetWorld();
    for (int32 I = Slides.Num() - 1; I >= 0; --I)
    {
        FSlough& S = Slides[I]; S.Age += Dt;
        const float K = 1.f - S.Age / S.Life; if (K <= 0.f) { Slides.RemoveAtSwap(I); continue; }
        const float Sp = S.Speed * (.25f + .75f * K);
        S.P += S.Down * Sp * Dt; S.Width += Dt * 14.f;
        FHitResult Hit; if (!SandBelow(World, S.P, Hit)) { Slides.RemoveAtSwap(I); continue; }
        S.P = Hit.ImpactPoint;
        const FVector N = Hit.ImpactNormal, Along = (S.Down - N * FVector::DotProduct(S.Down, N)).GetSafeNormal(), Side(-S.Down.Y, S.Down.X, 0.f);
        // the sheet: grains running down the face hugging it, a little dust rolling off its head
        S.Carry += Dt * 75.f * K;
        while (S.Carry >= 1.f && Grains.Num() < MaxGrains)
        {
            S.Carry -= 1.f;
            FGrain G; G.bHug = true; G.P = S.P + Side * Rand.FRandRange(-.5f, .5f) * S.Width - Along * Rand.FRandRange(0.f, 25.f) + N * 1.2f;
            G.V = Along * Sp * Rand.FRandRange(.6f, 1.25f); G.Life = Rand.FRandRange(.35f, .8f); G.Size = Rand.FRandRange(.6f, 1.2f); G.Shade = Rand.FRandRange(.75f, 1.05f);
            Grains.Add(G);
        }
        if (Rand.FRand() < Dt * 4.f * K) Puff(S.P, 0, 20.f, 1, 35.f + 40.f * K, Along * Sp * .3f);
        // the scar it leaves: darker sand down the face
        if (FVector2D::Distance(FVector2D(S.P), S.Painted) > 6.f)
        {
            S.Painted = FVector2D(S.P);
            Stamp(S.P, FVector2D(S.Width * 1.1f, S.Width), static_cast<float>(S.Down.Rotation().Yaw), FLinearColor(0.f, .1f + .3f * K, 0.f, 1.f));
        }
    }
}

// (2026-12-23) the trail: his steps' prints and his body's furrow pressed into the render target under the window round him; the
// window moves with him (a strip cleared as it does), and everything in it fills in slowly, faster in the gusts
void ADesertSandFx::TickTrail(float Dt, AChuckCharacter* Chuck)
{
    if (!HasTrail() || !Chuck) return;
    const FVector L = DesertLocal(Chuck->GetActorLocation());
    auto Snap = [](const FVector2D& P) { return FVector2D(FMath::RoundToFloat(P.X / TrailTexel) * TrailTexel, FMath::RoundToFloat(P.Y / TrailTexel) * TrailTexel); };
    struct FRect { float U, V, W, H; };   // texels, opaque black
    TArray<FRect> Clears; float Fade = 0.f;
    if (!bTrailLive)
    {
        UKismetRenderingLibrary::ClearRenderTarget2D(this, TrailRT, FLinearColor::Black);
        TrailC = Snap(FVector2D(L)); bTrailLive = true; bFurrow = false; Stamps.Reset();
    }
    else
    {
        const FVector2D D = FVector2D(L) - TrailC;
        if (FMath::Abs(D.X) > TrailS * .25f || FMath::Abs(D.Y) > TrailS * .25f)
        {
            const FVector2D C1 = Snap(FVector2D(L)), M = C1 - TrailC; ++TrailRecentres;
            auto Tex = [](float P) { return FMath::Frac(P / TrailS) * TrailN; };
            if (FMath::Abs(M.X) >= TrailS || FMath::Abs(M.Y) >= TrailS) Clears.Add({0.f, 0.f, float(TrailN), float(TrailN)});
            else
            {
                if (M.X > 0.f) Clears.Add({Tex(TrailC.X + TrailS * .5f), 0.f, float(M.X / TrailTexel), float(TrailN)});
                if (M.X < 0.f) Clears.Add({Tex(C1.X - TrailS * .5f), 0.f, float(-M.X / TrailTexel), float(TrailN)});
                if (M.Y > 0.f) Clears.Add({0.f, Tex(TrailC.Y + TrailS * .5f), float(TrailN), float(M.Y / TrailTexel)});
                if (M.Y < 0.f) Clears.Add({0.f, Tex(C1.Y - TrailS * .5f), float(TrailN), float(-M.Y / TrailTexel)});
            }
            TrailC = C1;
        }
    }
    UKismetMaterialLibrary::SetVectorParameterValue(this, SandMPC, TEXT("Trail"), FLinearColor(TrailC.X, TrailC.Y, TrailS, 1.f));
    // his body's furrow: a shallow continuous line where he goes on the sand (wider and deeper down a slide)
    const UCharacterMovementComponent* Move = Chuck->GetCharacterMovement();
    const FVector Feet = Chuck->GetActorLocation() - FVector(0, 0, Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const bool bOn = Move->IsMovingOnGround() && OnSand(Move->CurrentFloor.HitResult.GetComponent()) && Loose(Feet);
    if (!bOn) bFurrow = false;
    else
    {
        const FVector2D Now2(Feet.X, Feet.Y);
        if (!bFurrow) { LastFurrow = Now2; bFurrow = true; }
        const float Len = FVector2D::Distance(Now2, LastFurrow);
        if (Len > 4.f && Len < 400.f)
        {
            const ADesertSetting* Setting = ADesertSetting::Get(GetWorld()); const bool bSlide = Setting && Setting->IsSliding();
            const float Yaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Now2.Y - LastFurrow.Y, Now2.X - LastFurrow.X)));
            const int32 N = FMath::Min(40, FMath::CeilToInt(Len / 3.f));
            for (int32 I = 1; I <= N; ++I)
            {
                const FVector2D P = FMath::Lerp(LastFurrow, Now2, float(I) / N);
                Stamp(FVector(P.X, P.Y, Feet.Z), bSlide ? FVector2D(10.f, 18.f) : FVector2D(8.f, 9.f), Yaw, FLinearColor(.2f, 0.f, 0.f, 1.f));
            }
            LastFurrow = Now2;
        }
        else if (Len >= 400.f) LastFurrow = Now2;   // (moved, not walked)
    }
    FadeCarry += Dt;
    if (FadeCarry >= .5f) { Fade = .0006f + .0034f * Gust * Gust; FadeCarry = 0.f; }   // (half gone in ~10 min in a calm, ~1.5 min in strong gusts)
    if (!Clears.Num() && !Stamps.Num() && Fade <= 0.f) return;
    UCanvas* Canvas = nullptr; FVector2D Size; FDrawToRenderTargetContext Ctx;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, TrailRT, Canvas, Size, Ctx);
    if (!Canvas) return;
    auto Draw = [Canvas](float U, float V, float W, float H, float Yaw, const FLinearColor& Col, const FTexture* Tex, ESimpleElementBlendMode Blend, bool bCentred)
    {
        // (wrapped: drawn again across each edge it crosses)
        const float X0 = bCentred ? U - W * .5f : U, Y0 = bCentred ? V - H * .5f : V, Reach = bCentred ? FMath::Max(W, H) * .75f : 0.f;
        for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J)
        {
            const float X = X0 + I * TrailN, Y = Y0 + J * TrailN;
            if (X + W + Reach < 0.f || Y + H + Reach < 0.f || X - Reach > TrailN || Y - Reach > TrailN) continue;
            FCanvasTileItem Item(FVector2D(X, Y), Tex, FVector2D(W, H), Col); Item.BlendMode = Blend;
            if (bCentred) { Item.Rotation = FRotator(0.f, Yaw, 0.f); Item.PivotPoint = FVector2D(.5f, .5f); }
            Canvas->DrawItem(Item);
        }
    };
    for (const FRect& R : Clears) Draw(R.U, R.V, R.W, R.H, 0.f, FLinearColor::Black, GWhiteTexture, SE_BLEND_Opaque, false);
    if (Fade > 0.f)
    {
        FCanvasTileItem Fill(FVector2D(0.f, 0.f), GWhiteTexture, FVector2D(TrailN, TrailN), FLinearColor(0.f, 0.f, 0.f, Fade)); Fill.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Fill);
    }
    for (const FStamp& S : Stamps)
    {
        const float U = FMath::Frac(S.P.X / TrailS) * TrailN, V = FMath::Frac(S.P.Y / TrailS) * TrailN;
        Draw(U, V, S.Size.X / TrailTexel, S.Size.Y / TrailTexel, S.Yaw, S.Col, Brush->GetResource(), SE_BLEND_Additive, true);
    }
    Stamps.Reset();
    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, Ctx);
}

FLinearColor ADesertSandFx::TrailAt(const FVector2D& Local) const
{
    if (!TrailRT) return FLinearColor::Transparent;
    auto Wrap = [](double P) { const double F = P / TrailS; return static_cast<float>(F - FMath::FloorToDouble(F)); };
    return UKismetRenderingLibrary::ReadRenderTargetRawUV(const_cast<ADesertSandFx*>(this), TrailRT, Wrap(Local.X), Wrap(Local.Y));
}

bool ADesertSandFx::NearestCrest(const FVector& WorldFrom, FVector& OutWorld) const
{
    float Best = 1e12f;
    for (const FCrest& C : Crests) { if (C.Sand == 0) continue; const float D = static_cast<float>(FVector::DistSquared2D(C.P, WorldFrom)); if (D < Best) { Best = D; OutWorld = C.P; } }
    return Best < 1e12f;
}

void ADesertSandFx::Land(const FVector& At, float Fall)
{
    ++Landings;
    const float K = FMath::Clamp(Fall / 300.f, .2f, 1.f);
    Puff(At, int32(14 + 40 * K), 90.f + 160.f * K, int32(2 + 6 * K), 50.f + 90.f * K, FVector::ZeroVector);
    if (PourSounds.Num() && Fall > 60.f) UGameplayStatics::PlaySound2D(this, PourSounds[Rand.RandRange(0, PourSounds.Num() - 1)], .22f + .2f * K, Rand.FRandRange(.95f, 1.1f));
}

void ADesertSandFx::Groove(const FVector& From, const FVector& To, float Width, float Deep)
{
    const float Len = static_cast<float>(FVector::Dist2D(From, To)), Yaw = static_cast<float>((To - From).Rotation().Yaw); const int32 N = FMath::Clamp(FMath::CeilToInt(Len / 7.f), 1, 40);
    for (int32 I = 1; I <= N; ++I) Stamp(FMath::Lerp(From, To, float(I) / N), FVector2D(18.f, Width), Yaw, FLinearColor(Deep, 0.f, 0.f, 1.f));
}

void ADesertSandFx::Carve(const FVector& At, const FVector& Way, const FVector& Side, float Speed, float Amount, float Hard, float Dt)
{
    CarveCarry += Dt * (20.f + 720.f * Amount); CarveDust += Dt * (4.f + 46.f * Amount);
    const FVector Across = FVector::CrossProduct(FVector::UpVector, Way).GetSafeNormal(); const bool bSide = !Side.IsNearlyZero();
    // the low sun shines through it; none in a dune's shade
    if (Clock - CarveSunAt > .12f)
    {
        CarveSunAt = Clock; FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(CarveSun), false); if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0)) Q.AddIgnoredActor(P);
        const FVector A = At + FVector(0, 0, 50.f); CarveSunTo = GetWorld()->LineTraceSingleByChannel(H, A, A - DesertSunRot().Vector() * 9000.f, ECC_Visibility, Q) ? .85f : 1.75f;
    }
    CarveSun = FMath::FInterpTo(CarveSun, CarveSunTo, Dt, 5.f);
    for (; CarveCarry >= 1.f; CarveCarry -= 1.f)
    {
        if (Grains.Num() >= MaxGrains) { CarveCarry = 0.f; break; }
        // from along the edge that digs in, thrown up and out in a fan, dragged along with it a little
        const FVector S = bSide ? Side : Across * (Rand.FRand() < .5f ? -1.f : 1.f); const float U = Rand.FRand();
        FGrain G; G.P = At + S * Rand.FRandRange(26.f, 40.f) + Way * Rand.FRandRange(-42.f, 18.f) + FVector(0, 0, 2.f);
        G.V = Way * Speed * Rand.FRandRange(.25f, .6f) + S * Speed * (.08f + .34f * Hard) * Rand.FRandRange(.5f, 1.2f) + FVector(0, 0, (40.f + Speed * (.1f + .2f * Hard)) * (.35f + U));
        G.Life = Rand.FRandRange(.45f, 1.1f); G.Size = Rand.FRandRange(1.f, 2.6f); G.Shade = Rand.FRandRange(.85f, 1.2f) * CarveSun; Grains.Add(G); ++Carved;
    }
    for (; CarveDust >= 1.f; CarveDust -= 1.f)
    {
        if (Dust.Num() >= MaxDust) { CarveDust = 0.f; break; }
        const FVector S = bSide ? Side : Across * Rand.FRandRange(-1.f, 1.f); const float Size = 34.f + 70.f * Amount;
        FDust C; C.P = At + S * Rand.FRandRange(14.f, 34.f) - Way * Rand.FRandRange(10.f, 50.f) + FVector(0, 0, Size * .12f);
        C.V = Way * Speed * Rand.FRandRange(.12f, .3f) + S * Speed * .16f * Hard + FVector(0, 0, Rand.FRandRange(14.f, 34.f) + 60.f * Hard); C.Life = Rand.FRandRange(.7f, 1.4f); C.Size0 = Size * .4f; C.Size1 = Size * Rand.FRandRange(1.3f, 1.9f);
        C.Frame = Rand.FRand() * DustFrames; C.Rate = Rand.FRandRange(9.f, 15.f); C.Spin = Rand.FRand() * 2.f * PI; C.SpinRate = Rand.FRandRange(-.8f, .8f); C.Peak = .26f + .36f * Amount; C.Glow = CarveSun; Dust.Add(C);
    }
}

void ADesertSandFx::TickSlide(float Dt, AChuckCharacter* Chuck)
{
    const ADesertSetting* Setting = ADesertSetting::Get(GetWorld());
    const bool bSlide = Setting && Setting->IsSliding() && Chuck;
    float Want = 0.f;
    if (bSlide)
    {
        UCharacterMovementComponent* Move = Chuck->GetCharacterMovement();
        const FVector N = Move->CurrentFloor.HitResult.ImpactNormal; const FVector Down = FVector(N.X, N.Y, 0.f).GetSafeNormal();
        const float Sp = Move->Velocity.Size(), K = FMath::Clamp(Sp / 400.f, .15f, 1.f);
        const FVector Feet = Chuck->GetActorLocation() - FVector(0, 0, Chuck->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const FVector Side = FVector::CrossProduct(FVector::UpVector, Down);
        if (!bWasSliding) { Puff(Feet, 30, 120.f, 4, 80.f, Down * 120.f); if (PourSounds.Num()) UGameplayStatics::PlaySound2D(this, PourSounds[Rand.RandRange(0, PourSounds.Num() - 1)], .3f, 1.f); }
        // the spray: grains thrown down the face and out to the sides from his feet, dust rolling off them
        SprayCarry += Dt * (35.f + 110.f * K);
        while (SprayCarry >= 1.f && Grains.Num() < MaxGrains)
        {
            SprayCarry -= 1.f;
            FGrain G; G.P = Feet + Side * Rand.FRandRange(-12.f, 12.f) + FVector(0, 0, 2.f);
            G.V = Down * Sp * Rand.FRandRange(.3f, .9f) + Side * Rand.FRandRange(-1.f, 1.f) * (60.f + 120.f * K) + FVector(0, 0, Rand.FRandRange(40.f, 150.f) * K);
            G.Life = Rand.FRandRange(.4f, .9f); G.Size = Rand.FRandRange(.8f, 1.8f); G.Shade = Rand.FRandRange(.8f, 1.15f);
            Grains.Add(G);
        }
        if (Rand.FRand() < Dt * (5.f + 12.f * K))
        {
            Puff(Feet + Down * Rand.FRandRange(0.f, 30.f), 0, 30.f, 1, 60.f + 70.f * K, Down * Sp * .35f + Side * Rand.FRandRange(-40.f, 40.f));
            ++SlideSprays;
        }
        // rills: sand set running on down the face ahead and beside him, hugging it
        const FVector Along = (Down - N * FVector::DotProduct(Down, N)).GetSafeNormal();
        RillCarry += Dt * (40.f + 90.f * K);
        while (RillCarry >= 1.f && Grains.Num() < MaxGrains)
        {
            RillCarry -= 1.f;
            FGrain G; G.bHug = true;
            G.P = Feet + Down * Rand.FRandRange(10.f, 140.f) + Side * Rand.FRandRange(-45.f, 45.f); G.P.Z = Feet.Z + FVector::DotProduct(G.P - Feet, FVector(Along.X, Along.Y, 0.f)) * (Along.Z / FMath::Max(.2f, FVector2D(Along.X, Along.Y).Size())) + 1.5f;
            G.V = Along * Rand.FRandRange(50.f, 160.f) * (.6f + K);
            G.Life = Rand.FRandRange(.6f, 1.4f); G.Size = Rand.FRandRange(.6f, 1.2f); G.Shade = Rand.FRandRange(.7f, 1.f);
            Grains.Add(G);
        }
        Want = FMath::Lerp(.18f, .5f, K);
    }
    bWasSliding = bSlide;
    // (idea 6) a long run of sand down a big face hums: it comes in only once the slide has lasted and is fast, and dies with it
    SlideClock = bSlide ? SlideClock + Dt : 0.f;
    const float Sing = bSlide ? Smooth01((SlideClock - .5f) / 1.6f) * Smooth01((float(Chuck->GetVelocity().Size()) - 220.f) / 260.f) * .55f : 0.f;
    BoomVol = FMath::FInterpTo(BoomVol, Sing, Dt, Sing > BoomVol ? 1.8f : 1.2f); BoomPeak = FMath::Max(BoomPeak, BoomVol);
    if (BoomSound)
    {
        if (BoomVol > .01f && !BoomSound->IsPlaying()) BoomSound->Play(Rand.FRandRange(0.f, 6.f));
        BoomSound->SetVolumeMultiplier(BoomVol); BoomSound->SetPitchMultiplier(.94f + .12f * FMath::Clamp(BoomVol * 2.f, 0.f, 1.f));
        if (BoomVol <= .01f && BoomSound->IsPlaying()) BoomSound->Stop();
    }
    SlideVol = FMath::FInterpTo(SlideVol, Want, Dt, Want > SlideVol ? 8.f : 3.f);
    if (SlideSound)
    {
        if (SlideVol > .005f && !SlideSound->IsPlaying()) SlideSound->Play(Rand.FRandRange(0.f, 8.f));
        SlideSound->SetVolumeMultiplier(SlideVol);
        if (SlideVol <= .005f && SlideSound->IsPlaying()) SlideSound->Stop();
    }
}

// (2026-12-19) the dunes' brinks, found once: sand that stands higher than the sand a little upwind of it, with the lee face
// falling away steeply downwind of it (a slipface's top, where real dunes stream sand in the wind); one to every 6.5 m cell
void ADesertSandFx::BuildCrests()
{
    bCrestsBuilt = true; Crests.Reset();
    const FVector2D W = Desert::Wind(); constexpr float Step = 350.f, Cell = 650.f, Look = 220.f;
    TSet<FIntPoint> Taken;
    for (float X = -15000.f; X <= 42000.f; X += Step)
        for (float Y = -15000.f; Y <= 15000.f; Y += Step)
        {
            if (Desert::Walk(X, Y) < -3500.f && Desert::EastWalk(X, Y) < -3500.f) continue;
            const float Jx = X + (Desert::Hash(int32(X), int32(Y)) - .5f) * Step, Jy = Y + (Desert::Hash(int32(Y), int32(X) + 7) - .5f) * Step;
            const float Z = Desert::SandZ(Jx, Jy), Zd = Desert::SandZ(Jx + W.X * Look, Jy + W.Y * Look), Zu = Desert::SandZ(Jx - W.X * Look, Jy - W.Y * Look);
            const float Drop = Z - Zd; if (Drop < 70.f || Drop > 320.f || Zu > Z + 6.f) continue;   // (more than a slipface's drop: a cliff or the tear)
            const FIntPoint K(FMath::FloorToInt(Jx / Cell), FMath::FloorToInt(Jy / Cell)); if (Taken.Contains(K)) continue; Taken.Add(K);
            FCrest C; C.P = DesertWorld(FVector(Jx, Jy, Z)); C.Drop = FMath::Clamp((Drop - 70.f) / 90.f, 0.f, 1.f); Crests.Add(C);
        }
    UE_LOG(LogTemp, Display, TEXT("CHUCK_DESERT_CRESTS n=%d"), Crests.Num());
}

void ADesertSandFx::TickWind(float Dt, const FVector& Eye)
{
    UWorld* World = GetWorld();
    const FVector W = WindDir();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(DesertDrift), false);
    // A gust front moves downwind at 6 m/s. Both kinds of airborne sand respond
    // to the same passing front, with a slight stagger across the dune.
    const auto Front = [&](const FVector& Position)
    {
        const FVector Local = DesertLocal(Position);
        const float Along = FVector::DotProduct(Local, W);
        const float Across = Local.Y * W.X - Local.X * W.Y;
        const float Phase = (Along - Clock * 600.f) / 950.f + .65f * FMath::Sin(Across / 1300.f);
        return FMath::SmoothStep(.15f, .96f, FMath::Cos(Phase));
    };
    auto Ground = [&](const FVector& At, FHitResult& Hit) { return World->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 2500.f), At - FVector(0, 0, 4000.f), ECC_Visibility, Query) && OnSand(Hit.GetComponent()); };
    // sheets of sand skimming the dunes round him, along the wind, with the gusts
    auto FollowSlope = [](FDust& Sheet, const FVector& Normal)
    {
        // Keep horizontal wind speed, project onto the terrain's tangent plane.
        const double Rise = -(Sheet.V.X * Normal.X + Sheet.V.Y * Normal.Y) / FMath::Max(Normal.Z, .55);
        Sheet.V.Z = FMath::Clamp(Rise, -220., 220.);
    };
    DriftCarry += Dt * (4.f + 14.f * Gust);
    while (DriftCarry >= 1.f && Drift.Num() < MaxDrift)
    {
        DriftCarry -= 1.f;
        const bool bFar = Rand.FRand() < .35f;
        const float A = Rand.FRandRange(0.f, 2.f * PI), R = bFar ? Rand.FRandRange(2800.f, Near - 300.f) : FMath::Lerp(250.f, 2800.f, FMath::Sqrt(Rand.FRand()));
        const FVector Try = FVector(Eye.X + FMath::Cos(A) * R, Eye.Y + FMath::Sin(A) * R, Eye.Z) - W * 300.f;
        FHitResult Hit; if (!Ground(Try, Hit) || Hit.ImpactNormal.Z < .55f) continue;
        // a crest (higher than the sand a little upwind and downwind) throws more, and higher
        FHitResult Up, Dn; const bool bU = Ground(Hit.ImpactPoint - W * 140.f, Up), bD = Ground(Hit.ImpactPoint + W * 140.f, Dn);
        const float Crest = (bU && bD) ? FMath::Clamp(float(FMath::Min(Hit.ImpactPoint.Z - Up.ImpactPoint.Z, Hit.ImpactPoint.Z - Dn.ImpactPoint.Z)) / 25.f, 0.f, 1.f) : 0.f;
        FDust D; D.P = Hit.ImpactPoint + FVector(0, 0, Rand.FRandRange(4.f, 12.f) + 10.f * Crest);
        D.V = W * Rand.FRandRange(160.f, 300.f) * (.6f + .7f * Gust);
        FollowSlope(D, Hit.ImpactNormal);
        D.Life = Rand.FRandRange(2.2f, 4.5f); D.Size0 = Rand.FRandRange(150.f, 360.f); D.Size1 = Rand.FRandRange(14.f, 30.f) * (1.f + .6f * Crest);   // (length, height)
        D.Frame = Rand.FRand() * 100.f; D.Rate = Rand.FRandRange(.6f, 1.2f); D.Peak = Rand.FRandRange(.05f, .1f) * (1.f + 1.2f * Crest) * (.5f + Gust);
        const float Lift = Front(D.P);
        D.Peak = FMath::Min(.38f, D.Peak * (1.f + 2.f * Lift));
        D.Size0 *= 1.f + .45f * Lift;
        D.Size1 *= 1.15f + .85f * Lift;
        if (bFar) { D.Size0 *= 2.4f; D.Size1 *= 1.7f; D.Life *= 1.3f; D.Peak *= .85f; }
        Drift.Add(D);
        // spindrift: torn off a crest's lip in a gust
        if (Crest > .5f && Rand.FRand() < Gust)
        {
            Puff(Hit.ImpactPoint + FVector(0, 0, 4.f), 8, 30.f, 1, 70.f, W * 260.f * (.6f + Gust));
        }
    }
    for (int32 I = Drift.Num() - 1; I >= 0; --I)
    {
        FDust& D = Drift[I]; D.Age += Dt;
        if (D.Age >= D.Life || FVector::Dist2D(Eye, D.P) > Near) { Drift.RemoveAtSwap(I); continue; }
        D.P += D.V * Dt; D.Frame += D.Rate * Dt;
        // keep to the sand under it (a sheet over a dip sinks into it, over a rise climbs it)
        if (FMath::Fmod(D.Age, .16f) < Dt)
        {
            FHitResult Hit;
            if (Ground(D.P, Hit) && Hit.ImpactNormal.Z >= .55)
            {
                D.P.Z = FMath::Lerp(D.P.Z, Hit.ImpactPoint.Z + 12.f, .65);
                FollowSlope(D, Hit.ImpactNormal);
            }
            else D.Life = FMath::Min(D.Life, D.Age + .4f);
        }
    }
    // (2026-12-19) plumes off the brinks in view out to 140 m: more and longer in the gusts; each a long veil streaming downwind,
    // spreading and settling into the lee as it goes
    if (!bCrestsBuilt) BuildCrests();
    const FVector Fwd = GetWorld()->GetFirstPlayerController() && GetWorld()->GetFirstPlayerController()->PlayerCameraManager ? GetWorld()->GetFirstPlayerController()->PlayerCameraManager->GetCameraRotation().Vector() : FVector::ForwardVector;
    if (FMath::Fmod(Clock, .5f) < Dt || !NearCrests.Num())
    {
        NearCrests.Reset();
        for (int32 I = 0; I < Crests.Num(); ++I)
        {
            FCrest& C = Crests[I]; const FVector To = C.P - Eye; const float D = static_cast<float>(To.Size2D());
            if (D > PlumeReach || (D > 2500.f && FVector::DotProduct(To / D, Fwd) < .25f)) continue;
            if (C.Sand < 0) { FHitResult Hit; C.Sand = Ground(C.P, Hit) ? 1 : 0; if (C.Sand) C.P.Z = Hit.ImpactPoint.Z; }
            if (C.Sand) NearCrests.Add(I);
        }
    }
    PlumeCarry += Dt * FMath::Min(110.f, NearCrests.Num() * (.12f + 1.1f * Gust * Gust));
    while (PlumeCarry >= 1.f && Plume.Num() < MaxPlume && NearCrests.Num())
    {
        PlumeCarry -= 1.f;
        const FCrest& C = Crests[NearCrests[Rand.RandRange(0, NearCrests.Num() - 1)]];
        if (Rand.FRand() > .35f + .65f * C.Drop) continue;
        const FVector Side(-W.Y, W.X, 0.f);
        FDust D; D.P = C.P + Side * Rand.FRandRange(-240.f, 240.f) + FVector(0, 0, Rand.FRandRange(6.f, 22.f));
        D.V = W * Rand.FRandRange(300.f, 520.f) * (.55f + .6f * Gust) + FVector(0, 0, Rand.FRandRange(12.f, 46.f));
        D.Life = Rand.FRandRange(2.8f, 5.5f); D.Size0 = Rand.FRandRange(260.f, 520.f); D.Size1 = Rand.FRandRange(45.f, 100.f);
        D.Frame = Rand.FRand() * 100.f; D.Rate = Rand.FRandRange(.5f, 1.f); D.Peak = Rand.FRandRange(.06f, .14f) * (.35f + .9f * Gust) * (.6f + .4f * C.Drop);
        const float Lift = Front(C.P);
        D.Peak *= .8f + 1.25f * Lift;
        D.V += W * (95.f * Lift);
        D.Size1 *= 1.f + .35f * Lift;
        Plume.Add(D); ++PlumesMade;
    }
    for (int32 I = Plume.Num() - 1; I >= 0; --I)
    {
        FDust& D = Plume[I]; D.Age += Dt;
        if (D.Age >= D.Life || FVector::Dist2D(Eye, D.P) > PlumeReach + 2000.f) { Plume.RemoveAtSwap(I); continue; }
        D.V *= FMath::Exp(-.15f * Dt); D.V.Z -= 14.f * Dt; D.P += D.V * Dt; D.Frame += D.Rate * Dt;
        D.Size0 *= 1.f + .32f * Dt; D.Size1 *= 1.f + .5f * Dt;
    }
    // fine grains streaming past, low over the sand, in the gusts (none in a calm)
    const APawn* Who = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
    const float Floor = Who ? static_cast<float>(Who->GetActorLocation().Z) - 34.f : static_cast<float>(Eye.Z) - 150.f;
    MoteCarry += Dt * 160.f * FMath::Pow(Gust, 2.5f);
    while (MoteCarry >= 1.f && Grains.Num() < MaxGrains)
    {
        MoteCarry -= 1.f;
        const float A = Rand.FRandRange(0.f, 2.f * PI), R = Rand.FRandRange(80.f, 1000.f);
        FGrain G; G.bAir = true; G.P = FVector(Eye.X + FMath::Cos(A) * R, Eye.Y + FMath::Sin(A) * R, Floor + 3.f + 70.f * FMath::Square(Rand.FRand())) - W * 400.f;
        G.V = W * Rand.FRandRange(500.f, 900.f) * (.6f + .5f * Gust) + FVector(Rand.FRandRange(-20.f, 20.f), Rand.FRandRange(-20.f, 20.f), Rand.FRandRange(-10.f, 14.f));
        G.Life = Rand.FRandRange(1.1f, 2.1f); G.Size = Rand.FRandRange(.9f, 1.8f); G.Shade = Rand.FRandRange(.9f, 1.35f);
        Grains.Add(G); ++MotesMade;
    }
}

void ADesertSandFx::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UWorld* World = GetWorld();
    const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
    if (!PC || !PC->PlayerCameraManager || !GrainFx || !DustFx || !DriftFx || !PlumeFx) return;
    const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
    auto* Chuck = Cast<AChuckCharacter>(PC->GetPawn());
    const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 1.f / 20.f);
    Clock += Dt;
    const bool bHere = InDesert(Eye);
    if (!bHere)
    {
        if (Grains.Num() || Dust.Num() || Drift.Num() || Plume.Num()) { Grains.Reset(); Dust.Reset(); Drift.Reset(); Plume.Reset(); }
        if (SlideSound && SlideSound->IsPlaying()) SlideSound->Stop();
        if (BoomSound && BoomSound->IsPlaying()) BoomSound->Stop();
        if (bTrailLive) { bTrailLive = false; Slides.Reset(); Stamps.Reset(); if (SandMPC) UKismetMaterialLibrary::SetVectorParameterValue(this, SandMPC, TEXT("Trail"), FLinearColor(0.f, 0.f, TrailS, 0.f)); }
    }
    else
    {
        Gust = FMath::Clamp(.45f + .55f * FMath::PerlinNoise1D(Clock * .09f) + .25f * FMath::PerlinNoise1D(Clock * .31f + 17.f), .05f, 1.f);
        if (ADesertSetting* S = ADesertSetting::Get(World)) S->SetWindGust(Gust);
        TickSlide(Dt, Chuck);
        TickWind(Dt, Eye);
        TickSloughs(Dt);
        TickTrail(Dt, Chuck);
    }
    TickWindOn(Dt, Chuck, bHere);
    // grains fly and fall (the hugging ones run down the face), dust swells and drifts downwind
    const FVector Wd = WindDir() * (40.f + 60.f * Gust);
    for (int32 I = Grains.Num() - 1; I >= 0; --I)
    {
        FGrain& G = Grains[I]; G.Age += Dt;
        if (G.Age >= G.Life || FVector::Dist(Eye, G.P) > Near) { Grains.RemoveAtSwap(I); continue; }
        if (G.bAir) G.V.Z += 30.f * FMath::Sin(G.Age * 9.f + G.Size * 40.f) * Dt;   // (a mote rides the wind, bobbing)
        else if (!G.bHug) { G.V *= FMath::Exp(-1.2f * Dt); G.V.Z -= 980.f * Dt; G.V += Wd * Dt; }
        G.P += G.V * Dt;
    }
    for (int32 I = Dust.Num() - 1; I >= 0; --I)
    {
        FDust& C = Dust[I]; C.Age += Dt;
        if (C.Age >= C.Life || FVector::Dist(Eye, C.P) > Near) { Dust.RemoveAtSwap(I); continue; }
        C.V *= FMath::Exp(-1.4f * Dt); C.V += Wd * 1.5f * Dt;
        C.P += C.V * Dt; C.Frame += C.Rate * Dt; C.Spin += C.SpinRate * Dt;
    }
    // draw (12-23, E6: over the frozen world what flies is snow)
    const FVector EyeL = DesertLocal(Eye); const float Sno = Desert::E6Snow(EyeL.X, EyeL.Y); const FLinearColor White(.86f, .9f, .97f);
    const FLinearColor DustC = FMath::Lerp(DustLit, White, Sno), GrainC = FMath::Lerp(GrainLit, White, Sno), DriftC = FMath::Lerp(DriftLit, White, Sno), PlumeC = FMath::Lerp(PlumeLit, White, Sno);
    const FTransform Hidden(FQuat::Identity, Eye, FVector::ZeroVector);
    TArray<FTransform> GX, CX, DX, PX; GX.Init(Hidden, GrainFx->GetInstanceCount()); CX.Init(Hidden, DustFx->GetInstanceCount()); DX.Init(Hidden, DriftFx->GetInstanceCount()); PX.Init(Hidden, PlumeFx->GetInstanceCount());
    int32 NG = 0, NC = 0, ND = 0, NP = 0, NM = 0;
    for (const FGrain& G : Grains)
    {
        if (NG >= GX.Num()) break;
        const float A = G.Age / G.Life; const int32 Index = NG++; NM += G.bAir;
        GX[Index] = Billboard(G.P, Eye, 0.f, G.Size);
        const float Data[6] = {0.f, 0.f, Smooth01(G.Age / .05f) * (1.f - Smooth01((A - .7f) / .3f)), GrainC.R * G.Shade, GrainC.G * G.Shade, GrainC.B * G.Shade};
        GrainFx->SetCustomData(Index, MakeArrayView(Data, 6), false);
    }
    for (const FDust& C : Dust)
    {
        if (NC >= CX.Num()) break;
        const float A = C.Age / C.Life; const int32 Index = NC++;
        CX[Index] = Billboard(C.P, Eye, C.Spin, FMath::Lerp(C.Size0, C.Size1, Smooth01(A * 1.2f)));
        const float Data[6] = {C.Frame, 0.f, C.Peak * Smooth01(A / .1f) * (1.f - Smooth01((A - .25f) / .75f)), DustC.R * C.Glow * (C.Glow > 1.f ? FMath::Lerp(1.12f, 1.f, Sno) : 1.f), DustC.G * C.Glow, DustC.B * C.Glow * (C.Glow > 1.f ? FMath::Lerp(.82f, 1.f, Sno) : 1.f)};
        DustFx->SetCustomData(Index, MakeArrayView(Data, 6), false);
    }
    const FVector W = WindDir();
    for (const FDust& D : Drift)
    {
        if (ND >= DX.Num()) break;
        const float A = D.Age / D.Life; const int32 Index = ND++;
        DX[Index] = Streak(D.P, Eye, D.V.GetSafeNormal(), D.Size0, D.Size1);
        const float Fade = Smooth01((float(FVector::Dist(Eye, D.P)) - 120.f) / 300.f)
            * Smooth01((Near - float(FVector::Dist2D(Eye, D.P))) / 600.f);
        const float Data[6] = {D.Frame, 0.f, D.Peak * Smooth01(A / .25f) * (1.f - Smooth01((A - .6f) / .4f)) * Fade, DriftC.R, DriftC.G, DriftC.B};
        DriftFx->SetCustomData(Index, MakeArrayView(Data, 6), false);
    }
    for (const FDust& D : Plume)
    {
        if (NP >= PX.Num()) break;
        const float A = D.Age / D.Life; const int32 Index = NP++;
        PX[Index] = Streak(D.P, Eye, W, D.Size0, D.Size1);
        const float Dist = static_cast<float>(FVector::Dist(Eye, D.P));
        const float Data[6] = {D.Frame, 0.f, D.Peak * Smooth01(A / .2f) * (1.f - Smooth01((A - .55f) / .45f)) * Smooth01((Dist - 250.f) / 500.f) * (1.f - Smooth01((Dist - PlumeReach * .85f) / (PlumeReach * .15f))), PlumeC.R, PlumeC.G, PlumeC.B};
        PlumeFx->SetCustomData(Index, MakeArrayView(Data, 6), false);
    }
    PlumeFx->BatchUpdateInstancesTransforms(0, PX, true, false, true); PlumeFx->MarkRenderStateDirty();
    GrainFx->BatchUpdateInstancesTransforms(0, GX, true, false, true);
    DustFx->BatchUpdateInstancesTransforms(0, CX, true, false, true);
    DriftFx->BatchUpdateInstancesTransforms(0, DX, true, false, true);
    GrainFx->MarkRenderStateDirty(); DustFx->MarkRenderStateDirty(); DriftFx->MarkRenderStateDirty();
    GrainsDrawn = NG; DustDrawn = NC; DriftDrawn = ND; PlumeDrawn = NP; MotesDrawn = NM;
}

float DesertWindOn(UWorld* World, FVector& OutDir)
{
    OutDir = WindDir(); const ADesertSandFx* Fx = ADesertSandFx::Get(World, false);
    return Fx ? Fx->GetWindOn() : 0.f;
}

bool DesertSandStep(AActor* Who, const FVector& Paw, const FVector& Facing, float Speed, const UPrimitiveComponent* Floor)
{
    if (!Who || !OnSand(Floor)) return false;
    ADesertSandFx* Fx = ADesertSandFx::Get(Who->GetWorld());
    if (!Fx) return false;
    Fx->Step(Paw, Facing, Speed);
    return true;
}

void DesertSandLand(AActor* Who, const FVector& Feet, float Fall)
{
    if (!Who || !InDesert(Feet)) return;
    FHitResult Hit; FCollisionQueryParams Query(SCENE_QUERY_STAT(DesertLand), false, Who);
    if (!Who->GetWorld()->LineTraceSingleByChannel(Hit, Feet + FVector(0, 0, 20.f), Feet - FVector(0, 0, 40.f), ECC_Visibility, Query) || !OnSand(Hit.GetComponent())) return;
    if (ADesertSandFx* Fx = ADesertSandFx::Get(Who->GetWorld())) Fx->Land(Hit.ImpactPoint, Fall);
}

float DesertSandSink(const FHitResult& Floor)
{
    if (!Floor.bBlockingHit || !OnSand(Floor.GetComponent()) || !Loose(Floor.ImpactPoint)) return 0.f;
    if (Floor.GetComponent()->ComponentHasTag(TEXT("Snow"))) return 5.f;   // (E6)
    const FVector N = Floor.ImpactNormal; const FVector2D W = Desert::Wind();
    const float Lee = static_cast<float>(N.X * W.X + N.Y * W.Y), Slope = FMath::Clamp(static_cast<float>(FVector2D(N.X, N.Y).Size()) * 6.f, 0.f, 1.f);
    const float Steep = FMath::Clamp((1.f - static_cast<float>(N.Z)) / .22f, 0.f, 1.f);
    return FMath::Clamp(2.4f + Lee * Slope * 4.f + Steep * .8f, 1.2f, 3.8f);
}
