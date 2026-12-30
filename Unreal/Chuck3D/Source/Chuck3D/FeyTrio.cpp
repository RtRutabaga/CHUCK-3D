// The Crossroads trio (Claude, 2026-11-23). See FeyTrio.h.
#include "FeyTrio.h"
#include "NPCGroom.h"
#include "FeyLife.h"
#include "ChuckCharacter.h"
#include "VoiceTalk.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GroomComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

float AFeyTrio::HoldAt = -1.f;

namespace
{
    const TCHAR* Names[] = {TEXT("FeyCentaur"), TEXT("FeySatyr"), TEXT("FeyGnome")};
    const TCHAR* Speakers[] = {TEXT("Centaur"), TEXT("Satyr"), TEXT("Gnome")};
    constexpr float Hearing = 2600.f;   // subtitles and the music's ducking, cm
    // How often they have been talked to in this game (kept while their district is unloaded; a new game's world starts over).
    TWeakObjectPtr<UWorld> GTalkWorld; int32 GTalks = 0;
}

void UFeyTalkerMesh::Ready()
{
    const USkeletalMesh* M = GetSkeletalMeshAsset(); if (!M) return;
    const FReferenceSkeleton& R = M->GetRefSkeleton(); const TArray<FTransform>& L = R.GetRefBonePose(); TArray<FTransform> C; C.SetNum(L.Num());
    for (int32 I = 0; I < L.Num(); ++I) C[I] = R.GetParentIndex(I) >= 0 ? L[I] * C[R.GetParentIndex(I)] : L[I];
    Head = R.FindBoneIndex(TEXT("head")); Jaw = R.FindBoneIndex(TEXT("jaw")); const int32 A = R.FindBoneIndex(TEXT("brow_l")), B = R.FindBoneIndex(TEXT("brow_r"));
    if (Head == INDEX_NONE) return;
    Under.Reset(); for (int32 I = Head; I < L.Num(); ++I) if (I == Head || Under.Contains(R.GetParentIndex(I))) Under.Add(I);
    HeadRest = C[Head].GetRotation();
    if (A != INDEX_NONE && B != INDEX_NONE) { FVector F = (C[A].GetTranslation() + C[B].GetTranslation()) * .5f - C[Head].GetTranslation(); F.Z = 0; if (F.Normalize()) Front = F; }
}

void UFeyTalkerMesh::FinalizeBoneTransform()
{
    TArray<FTransform>& S = GetEditableComponentSpaceTransforms();
    if (Head != INDEX_NONE && S.IsValidIndex(Head) && S.IsValidIndex(Under.Last()) && (LookWeight > .01f || JawOpen > .05f))
    {
        const FVector At = S[Head].GetTranslation(); FQuat Now = S[Head].GetRotation() * HeadRest.Inverse();
        if (LookWeight > .01f)
        {
            const FVector Want = (GetComponentTransform().InverseTransformPosition(LookAt) - At).GetSafeNormal(), Cur = Now.RotateVector(Front);
            FQuat Q = FQuat::FindBetweenNormals(Cur, Want); const float Angle = FMath::Min(float(Q.GetAngle()), FMath::DegreesToRadians(MaxLook)) * LookWeight;
            Q = FQuat(Q.GetRotationAxis(), Angle) * FQuat(Now.RotateVector(FVector::UpVector ^ Front), FMath::DegreesToRadians(Nod));
            for (const int32 I : Under) { S[I].SetTranslation(At + Q.RotateVector(S[I].GetTranslation() - At)); S[I].SetRotation(Q * S[I].GetRotation()); }
            Now = Q * Now;
        }
        if (Jaw != INDEX_NONE) S[Jaw].SetRotation(FQuat(Now.RotateVector(FVector::UpVector ^ Front), FMath::DegreesToRadians(JawOpen)) * S[Jaw].GetRotation());
    }
    Super::FinalizeBoneTransform();
}

AFeyTrio::AFeyTrio()
{
    PrimaryActorTick.bCanEverTick = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AFeyTrio* AFeyTrio::Spawn(UWorld* World, const FVector& Ground, float Yaw)
{
    if (!World) return nullptr;
    FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    return World->SpawnActor<AFeyTrio>(Ground, FRotator(0, Yaw, 0), P);
}

int32 AFeyTrio::CountMissing()
{
    int32 N = 0;
    for (const TCHAR* Name : Names)
    {
        N += !LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Characters/FeyTrio/%s/SK_%s.SK_%s"), Name, Name, Name));
        N += !LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Characters/FeyTrio/%s/Anim/AS_%s_Mill.AS_%s_Mill"), Name, Name, Name));
    }
    if (N) UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_TRIO_MISSING assets=%d (not cooked?)"), N);
    return N;
}

void AFeyTrio::BeginPlay()
{
    Super::BeginPlay();
    { float H; if (FParse::Value(FCommandLine::Get(), TEXT("-ChuckFeyTrioHold="), H)) HoldAt = H; }   // (stills: the loop held at that time)
    for (const TCHAR* Name : Names)
    {
        USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Characters/FeyTrio/%s/SK_%s.SK_%s"), Name, Name, Name));
        UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Characters/FeyTrio/%s/Anim/AS_%s_Mill.AS_%s_Mill"), Name, Name, Name));
        if (!Mesh || !Clip) { UE_LOG(LogTemp, Warning, TEXT("CHUCK_FEY_TRIO_MISSING %s mesh=%d clip=%d"), Name, Mesh != nullptr, Clip != nullptr); continue; }
        auto* Part = NewObject<UFeyTalkerMesh>(this, FName(Name));
        Part->SetupAttachment(RootComponent);
        Part->SetRelativeLocation(FVector(0, 0, Lift));
        Part->SetSkeletalMesh(Mesh); Part->Ready();
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(true);
        Part->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;   // (the box reads the centaur's bones)
        Part->RegisterComponent();
        Part->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        Part->SetAnimation(Clip);
        Part->Play(false);   // (positioned from one clock below, all three together)
        Parts.Add(Part);
        ChuckGroom::Attach(this, Part, Grooms);
        ++Loaded;
    }
    if (AFeyLife::bCalm) { UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIO_SPAWNED at=%s parts=%d grooms=%d calm=1"), *GetActorLocation().ToCompactString(), Loaded, Grooms.Num()); return; }   // (the route walker passes through them on the ring road)
    Body = NewObject<UBoxComponent>(this, TEXT("CentaurBody"));
    Body->SetupAttachment(RootComponent);
    Body->SetBoxExtent(FVector(95.f, 34.f, 60.f));
    Body->SetCollisionProfileName(TEXT("BlockAll"));
    Body->RegisterComponent();
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIO_SPAWNED at=%s parts=%d grooms=%d"), *GetActorLocation().ToCompactString(), Loaded, Grooms.Num());
}

void AFeyTrio::EndPlay(const EEndPlayReason::Type Reason)
{
    ChuckGroom::Release();
    if (Speech) Speech->Stop();
    Super::EndPlay(Reason);
}

FVector AFeyTrio::GetBodyAt() const
{
    return Parts.Num() ? Parts[0]->GetBoneLocation(TEXT("h_front")) : GetActorLocation();
}

AFeyTrio* AFeyTrio::Reachable(const UWorld* World, const AChuckCharacter* Chuck)
{
    for (TActorIterator<AFeyTrio> It(World); It; ++It) if (It->CanTalk(Chuck)) return *It;
    return nullptr;
}

bool AFeyTrio::CanTalk(const AChuckCharacter* Chuck) const
{
    if (!Chuck || Voice >= 0 || Parts.Num() < 3) return false;
    const FVector P = Chuck->GetActorLocation(); FVector Near = GetBodyAt();
    if (Body) { const FTransform T = Body->GetComponentTransform(); Near = T.TransformPosition(FBox(-Body->GetUnscaledBoxExtent(), Body->GetUnscaledBoxExtent()).GetClosestPointTo(T.InverseTransformPosition(P))); }
    const float D = FVector::Dist2D(P, Near);
    return D < 190.f && FMath::Abs(P.Z - GetActorLocation().Z) < 160.f && (D < 45.f || FVector::DotProduct((GetBodyAt() - P).GetSafeNormal2D(), Chuck->GetActorForwardVector()) > 0.f);
}

void AFeyTrio::Talk(const AChuckCharacter* Chuck)
{
    if (GTalkWorld.Get() != GetWorld()) { GTalkWorld = GetWorld(); GTalks = 0; }
    Take = GTalks == 0 ? 0 : 1 + (GTalks - 1) % 2; ++GTalks;
    static const TCHAR* const Ids[] = {TEXT("talk_00"), TEXT("talk_01"), TEXT("talk_02")};
    Voice = VoiceTalk::Find(TEXT("CrossroadsTrio"), Ids[Take]); VoiceAt = 0.f; Turn = LastTurn = -1; for (float& W : Widest) W = 0.f;
    USoundBase* Sound = VoiceTalk::Sound(Voice);
    if (Speech) Speech->Stop();
    Speech = Sound ? UGameplayStatics::SpawnSoundAttached(Sound, Parts[1], TEXT("head"), FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, 1.f, 1.f, 0.f, VoiceTalk::Falloff(this, 700.f, 2600.f)) : nullptr;
    UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIO_TALK time=%d take=%d sound=%d jaws=%d"), GTalks, Take + 1, Sound != nullptr, GetJaws());
}

void AFeyTrio::SkipTo(float Seconds) { if (Voice >= 0) { VoiceAt = Seconds; if (Speech) Speech->Play(Seconds); } }

void AFeyTrio::Speak(float Dt)
{
    float Loud = 0.f; Turn = -1;
    if (Voice >= 0)
    {
        VoiceAt += Dt; const FString Who = VoiceTalk::Turn(Voice, VoiceAt); Loud = VoiceTalk::Loudness(Voice, VoiceAt);
        for (int32 I = 0; I < 3; ++I) if (Who == Speakers[I]) Turn = I;
        if (Turn >= 0) LastTurn = Turn;
        if (VoiceAt > VoiceTalk::Seconds(Voice) + .2f) { Voice = -1; UE_LOG(LogTemp, Display, TEXT("CHUCK_FEY_TRIO_TALK_END take=%d widest=%.1f,%.1f,%.1f"), Take + 1, Widest[0], Widest[1], Widest[2]); }
    }
    const APawn* Chuck = UGameplayStatics::GetPlayerPawn(this, 0);
    for (int32 I = 0; I < Parts.Num(); ++I)
    {
        UFeyTalkerMesh* P = Parts[I]; const float Want = I == Turn ? 9.f * FMath::Pow(Loud, .8f) : 0.f;
        P->JawOpen = FMath::FInterpTo(P->JawOpen, Want, Dt, Want > P->JawOpen ? 28.f : 16.f); if (I < 3) Widest[I] = FMath::Max(Widest[I], P->JawOpen);
        P->Nod = FMath::FInterpTo(P->Nod, I == Turn ? 5.f * Loud : 0.f, Dt, 7.f);
        // To Chuck as it begins (the first words are for him); then the others to the speaker, and he to whoever spoke before him.
        FVector At = Chuck ? Chuck->GetActorLocation() + FVector(0, 0, 25) : P->GetBoneLocation(TEXT("head")) + GetActorForwardVector() * 300.f;
        if (Voice >= 0 && LastTurn >= 0 && Parts.Num() == 3 && !(Take == 0 && VoiceAt < 3.4f)) { const int32 To = I != LastTurn ? LastTurn : I == 1 ? 2 : 1; At = Parts[To]->GetBoneLocation(TEXT("head")); }
        P->LookAt = P->LookAt.IsZero() ? At : FMath::VInterpTo(P->LookAt, At, Dt, 3.5f); P->LookWeight = FMath::FInterpTo(P->LookWeight, Voice >= 0 ? .75f : 0.f, Dt, 2.4f);
    }
}

bool AFeyTrio::IsHeard(const FVector& Listener)
{
    if (GTalkWorld.IsValid()) for (TActorIterator<AFeyTrio> It(GTalkWorld.Get()); It; ++It) if (It->Voice >= 0 && FVector::Dist(It->GetBodyAt(), Listener) < Hearing) return true;
    return false;
}

bool AFeyTrio::GetSubtitle(const FVector& Listener, FString& Speaker, FString& Text)
{
    if (!GTalkWorld.IsValid()) return false;
    for (TActorIterator<AFeyTrio> It(GTalkWorld.Get()); It; ++It)
        if (It->Voice >= 0 && FVector::Dist(It->GetBodyAt(), Listener) < Hearing) return VoiceTalk::Words(It->Voice, It->VoiceAt, Text, &Speaker);
    return false;
}

void AFeyTrio::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Speak(DeltaSeconds);
    Clock = HoldAt >= 0.f ? HoldAt : Clock + DeltaSeconds;
    const float T = FMath::Fmod(Clock, Loop);
    for (UFeyTalkerMesh* Part : Parts)
        if (UAnimSingleNodeInstance* Single = Part->GetSingleNodeInstance()) Single->SetPosition(T, false);
    if (Parts.Num() && Body)
    {
        // The box on the horse's body: between the man's hips (its front) and the tail's root (its croup), level, turned his way.
        const FVector Front = Parts[0]->GetBoneLocation(TEXT("pelvis")), Back = Parts[0]->GetBoneLocation(TEXT("h_tail1"));
        const FVector Mid = (Front + Back) * .5f, Along = (Front - Back).GetSafeNormal2D();
        Body->SetWorldLocationAndRotation(Mid - FVector(0, 0, 10.f), Along.Rotation());
        ChuckGroom::Want(this, Parts[0]->GetBoneLocation(TEXT("head")));
    }
}
