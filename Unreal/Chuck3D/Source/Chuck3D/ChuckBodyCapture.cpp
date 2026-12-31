// -ChuckBodyCapture (Claude, 2026-12-30; the user, with a photo: "Chuck's whole body still routinely gets all squiggly like
// this"): he walks out and back, stops at every part of the stride, turns, jumps, rolls and slashes, while each frame's skeleton is
// measured against his rest: how far any bone is rolled about its own length, or drawn off its joint, and which clips were playing.
// A frame worse than any before it is saved from behind him (Saved/Screenshots/.../BodyCapture). CHUCK_BODY_WORST lines; then quits.
#include "ChuckAnimInstance.h"
#include "ChuckCharacter.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    struct FBodyFault { float Twist = 0.f, Off = 0.f, Drawn = 0.f, Scale = 0.f; FName TwistBone, OffBone; FString All; };

    FBodyFault MeasureBody(const USkeletalMeshComponent* Mesh)
    {
        FBodyFault F; const USkeletalMesh* Asset = Mesh->GetSkeletalMeshAsset(); const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
        const TArray<FTransform>& CS = Mesh->GetComponentSpaceTransforms(); const TArray<FTransform>& Rest = Ref.GetRefBonePose();
        if (CS.Num() != Ref.GetNum()) return F;
        for (int32 B = 1; B < Ref.GetNum(); ++B)
        {
            const int32 P = Ref.GetParentIndex(B); const FTransform Local = CS[B].GetRelativeTransform(CS[P]);
            const float Off = static_cast<float>(FVector::Dist(Local.GetLocation(), Rest[B].GetLocation())); if (P > 0 && Ref.GetBoneName(B) != TEXT("pelvis") && !Ref.GetBoneName(B).ToString().StartsWith(TEXT("ik_"))) F.Drawn = FMath::Max(F.Drawn, Off);
            if (Off > .3f && P > 0 && !Ref.GetBoneName(B).ToString().StartsWith(TEXT("ik_"))) F.All += FString::Printf(TEXT(" %s=%.1f"), *Ref.GetBoneName(B).ToString(), Off);
            if (Off > F.Off && P > 0 && !Ref.GetBoneName(B).ToString().StartsWith(TEXT("ik_"))) { F.Off = Off; F.OffBone = Ref.GetBoneName(B); }
            F.Scale = FMath::Max(F.Scale, static_cast<float>((CS[B].GetScale3D() - FVector::OneVector).GetAbsMax()));
            FVector Axis = FVector::ZeroVector; for (int32 C = B + 1; C < Ref.GetNum(); ++C) if (Ref.GetParentIndex(C) == B && Rest[C].GetLocation().Size() > Axis.Size()) Axis = Rest[C].GetLocation();
            if (!Axis.Normalize()) continue;
            FQuat Swing, Twist; (Rest[B].GetRotation().Inverse() * Local.GetRotation()).ToSwingTwist(Axis, Swing, Twist); float D = FMath::RadiansToDegrees(static_cast<float>(Twist.GetAngle())); D = FMath::Min(D, 360.f - D);
            if (D > F.Twist) { F.Twist = D; F.TwistBone = Ref.GetBoneName(B); }
        }
        return F;
    }
}

void StartChuckBodyCapture(UWorld* World)
{
    auto* Chuck = Cast<AChuckCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)); auto* PC = UGameplayStatics::GetPlayerController(World, 0);
    if (!Chuck || !PC) { FPlatformMisc::RequestExit(false); return; }
    auto* Cam = World->SpawnActor<ACameraActor>(); Cam->GetCameraComponent()->SetFieldOfView(40.f); PC->SetViewTarget(Cam);
    struct FRun { double Start = 0.; int32 Leg = -1, Shot = 0, Mirrored = 0, Frames = 0, Faults = 0; float Drawn = 0.f; double LegAt = 0., ShotAt = 0.; FVector Fwd, Home; TMap<FString, float> Worst; FTimerHandle Timer; };
    auto Run = MakeShared<FRun>(); Run->Start = Run->LegAt = World->GetTimeSeconds(); Run->Fwd = Chuck->GetActorForwardVector().GetSafeNormal2D(); Run->Home = Chuck->GetActorLocation();
    // -ChuckBodyAt=X,Y,Z: somewhere else in the world, and a frame every second besides
    FString AtText; TArray<FString> Parts; if (FParse::Value(FCommandLine::Get(), TEXT("ChuckBodyAt="), AtText, false) && AtText.ParseIntoArray(Parts, TEXT(",")) == 3) Run->Home = FVector(FCString::Atod(*Parts[0]), FCString::Atod(*Parts[1]), FCString::Atod(*Parts[2]));
    World->GetTimerManager().SetTimer(Run->Timer, [World, Chuck, Cam, Run]()
    {
        const double Now = World->GetTimeSeconds(); constexpr int32 Legs = 30; constexpr double LegSeconds = 1.9;
        if (Run->Leg < 0 || Now - Run->LegAt > LegSeconds)
        {
            ++Run->Leg; Run->LegAt = Now; if (Run->Leg >= Legs) { UE_LOG(LogTemp, Display, TEXT("CHUCK_BODY_TEST failures=%d frames=%d mirrored=%d drawn_cm=%.2f bad_frames=%d shots=%d"), (Run->Faults > 0) + (Run->Mirrored < 20), Run->Frames, Run->Mirrored, Run->Drawn, Run->Faults, Run->Shot); FPlatformMisc::RequestExit(false); return; }
            if (Run->Leg % 2 == 0) Chuck->SetActorLocation(Run->Home, false, nullptr, ETeleportType::TeleportPhysics);
            Chuck->SetRunHeld(Run->Leg >= 16 && Run->Leg < 22);
        }
        // out and back, let go a thirtieth of a second later each time
        const double T = Now - Run->LegAt; const float Go = .55f + .034f * Run->Leg; const FVector Dir = Run->Fwd * (Run->Leg % 2 ? -1. : 1.);
        if (T < Go) { Chuck->SetTestStickWorld(Dir); Chuck->AddMovementInput(Dir, 1.f, true); } else Chuck->SetTestStick(FVector2D::ZeroVector);
        static int32 Did = -1; if (Run->Leg >= 22 && T > .5 && Did != Run->Leg) { Did = Run->Leg; switch (Run->Leg % 4) { case 0: Chuck->JumpPressed(); break; case 1: Chuck->DodgeToward(FVector2D(0, 1)); break; case 2: Chuck->Slash(); break; default: Chuck->DodgeToward(FVector2D(1, 0)); } }
        const FVector At = Chuck->GetActorLocation(), Fwd = Chuck->GetActorForwardVector().GetSafeNormal2D(), Eye = At - Fwd * 150.f + FVector(0, 0, 22.f); Cam->SetActorLocationAndRotation(Eye, (At - FVector(0, 0, 4.f) - Eye).Rotation());
        const FBodyFault F = MeasureBody(Chuck->GetMesh()); const auto* Anim = Cast<UChuckAnimInstance>(Chuck->GetMesh()->GetAnimInstance()); if (!Anim) return; const FChuckAnimParams& P = Anim->Params;
        ++Run->Frames; Run->Mirrored += P.bMirrorA; Run->Drawn = FMath::Max(Run->Drawn, F.Drawn); Run->Faults += F.Drawn > .5f;   // (no joint but the pelvis's leaves its place)
        const FString Key = FString::Printf(TEXT("%s_%s%s"), Chuck->GetGaitName(), P.ClipA ? *P.ClipA->GetName().Replace(TEXT("AS_Chuck_"), TEXT("")) : TEXT("none"), P.bMirrorA ? TEXT("_mirrored") : P.bMirrorB ? TEXT("_frommirrored") : TEXT(""));
        float& W = Run->Worst.FindOrAdd(Key, -1.f); const float Bad = F.Twist + F.Off * 10.f + F.Scale * 100.f;
        static const bool bEvery = FParse::Param(FCommandLine::Get(), TEXT("ChuckBodyEvery"));
        if ((Bad > W * 1.15f + 2.f && Now - Run->ShotAt > .05) || (bEvery && Now - Run->ShotAt > .8))
        {
            W = Bad; Run->ShotAt = Now; const FString Name = FString::Printf(TEXT("BodyCapture/%03d_%s_%.0f.png"), Run->Shot++, *Key, Bad); FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / Name, false, false);
            UE_LOG(LogTemp, Display, TEXT("CHUCK_BODY_WORST shot=%d %s twist=%.0f(%s) off_cm=%.2f(%s) scale=%.3f fade=%.2f from=%s time=%.2f off:%s"), Run->Shot - 1, *Key, F.Twist, *F.TwistBone.ToString(), F.Off, *F.OffBone.ToString(), F.Scale, P.WeightB, P.ClipB ? *P.ClipB->GetName() : TEXT("-"), P.TimeA, *F.All);
        }
    }, 1.f / 60.f, true);
}
