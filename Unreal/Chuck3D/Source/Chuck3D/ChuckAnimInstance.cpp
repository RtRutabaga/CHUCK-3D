#include "ChuckAnimInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "BonePose.h"
#include "TwoBoneIK.h"
#include "Misc/ScopeExit.h"

void FChuckAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
    FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
    Params = CastChecked<UChuckAnimInstance>(InAnimInstance)->Params;
    DeltaTime = DeltaSeconds;
}

namespace
{
    FCompactPoseBoneIndex Find(const FBoneContainer& Bones, const TCHAR* Name)
    {
        const int32 Mesh = Bones.GetPoseBoneIndexForBoneName(FName(Name));
        return Mesh == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Mesh));
    }

    void CopyPose(const FPoseContext& From, FPoseContext& To)
    {
        To.Pose.CopyBonesFrom(From.Pose);
        To.Curve.CopyFrom(From.Curve);
        To.CustomAttributes.CopyFrom(From.CustomAttributes);
    }

    // Stance lock, settle step and ground-offset tuning (cm, s).
    constexpr float LockFade = .08f;
    constexpr float WalkRelease = 6.f;
    constexpr float SettleThreshold = 3.f;
    constexpr float SettleHover = .5f;
    constexpr float SettleTime = .18f;
    constexpr float SettleLift = 1.5f;
}

void FChuckAnimProxy::Mirror(FCompactPose& Pose)
{
    const FBoneContainer& Bones = Pose.GetBoneContainer();
    const int32 Num = Bones.GetCompactPoseNumBones();
    if (MirrorBones.Num() != Num || MirrorSerial != Bones.GetSerialNumber())
    {
        // Pair bones by the rig's _L/_R suffix; centre bones mirror onto themselves.
        MirrorSerial = Bones.GetSerialNumber();
        MirrorBones.Init(FCompactPoseBoneIndex(INDEX_NONE), Num);
        MirrorRefRotations.SetNumUninitialized(Num);
        const FReferenceSkeleton& Ref = Bones.GetReferenceSkeleton();
        for (FCompactPoseBoneIndex Index(0); Index < Num; ++Index)
        {
            FString Name = Ref.GetBoneName(Bones.MakeMeshPoseIndex(Index).GetInt()).ToString();
            MirrorBones[Index.GetInt()] = Index;
            // (2026-12-30, the user's photo: "Chuck's whole body still routinely gets all squiggly") Any case: a packaged game does not
            // keep the case of a name, so there "hand_L" may read "hand_l". Matched with its case, no limb found its pair in the
            // package, and in every stop on the other paw each arm and leg was mirrored onto itself, its joints on the wrong side.
            static const bool bAsItWas = FParse::Param(FCommandLine::Get(), TEXT("ChuckMirrorUnpaired"));   // (to see it in the editor)
            const bool bLeft = !bAsItWas && Name.EndsWith(TEXT("_L"), ESearchCase::IgnoreCase);
            if (bLeft || (!bAsItWas && Name.EndsWith(TEXT("_R"), ESearchCase::IgnoreCase)))
            {
                Name = Name.LeftChop(1) + (bLeft ? TEXT("R") : TEXT("L"));
                const FCompactPoseBoneIndex Other = Find(Bones, *Name);
                if (Other != INDEX_NONE) MirrorBones[Index.GetInt()] = Other;
            }
            const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Index);
            const FQuat Local = Bones.GetRefPoseTransform(Index).GetRotation();
            MirrorRefRotations[Index] = Parent == INDEX_NONE ? Local : MirrorRefRotations[Parent] * Local;
        }
    }
    FAnimationRuntime::MirrorPose(Pose, EAxis::Y, MirrorBones, MirrorRefRotations);
    // His rest is not quite the same on both sides (the tail lies to one, up to 3 cm), and the skin is bound to it: only the turns are
    // mirrored, and every joint but the root's, the pelvis's and the IK targets' stays where his skeleton has it.
    static const bool bAsItWas = FParse::Param(FCommandLine::Get(), TEXT("ChuckMirrorUnpaired"));
    const FCompactPoseBoneIndex Pelvis = Find(Bones, TEXT("pelvis"));
    if (!bAsItWas && Pelvis != INDEX_NONE)
        for (FCompactPoseBoneIndex Index(1); Index < Num; ++Index)
        {
            FCompactPoseBoneIndex Up = Bones.GetParentBoneIndex(Index);
            while (Up != INDEX_NONE && Up != Pelvis) Up = Bones.GetParentBoneIndex(Up);
            if (Up == Pelvis) Pose[Index].SetTranslation(Bones.GetRefPoseTransform(Index).GetTranslation());
        }
}

void FChuckAnimProxy::Sample(UAnimSequence* Clip, float Time, float Period, bool bMirror, FPoseContext& Out)
{
    ON_SCOPE_EXIT { if (bMirror) Mirror(Out.Pose); };
    const float Length = Clip->GetPlayLength();
    if (Period > 0.f)
    {
        Time = FMath::Fmod(Time, Period);
        if (Time < 0.f)
        {
            Time += Period;
        }
    }
    if (Period > Length + KINDA_SMALL_NUMBER && Time > Length)
    {
        // Between the last key and the loop start: blend the two samples.
        FPoseContext Last(Out), First(Out);
        FAnimationPoseData LastData(Last), FirstData(First), OutData(Out);
        Clip->GetAnimationPose(LastData, FAnimExtractContext(static_cast<double>(Length), false));
        Clip->GetAnimationPose(FirstData, FAnimExtractContext(0.0, false));
        FAnimationRuntime::BlendTwoPosesTogether(LastData, FirstData, 1.f - (Time - Length) / (Period - Length), OutData);
        return;
    }
    FAnimationPoseData OutData(Out);
    Clip->GetAnimationPose(OutData, FAnimExtractContext(static_cast<double>(FMath::Clamp(Time, 0.f, Length)), false));
}

void FChuckAnimProxy::BlendUpper(FPoseContext& Output, UAnimSequence* Clip, float Time, float Weight)
{
    FPoseContext Layer(Output);
    Sample(Clip, Time, 0.f, false, Layer);
    const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
    if (UpperMask.Num() != Output.Pose.GetNumBones() || UpperSerial != Bones.GetSerialNumber())
    {
        UpperSerial = Bones.GetSerialNumber();
        const FCompactPoseBoneIndex Root = Find(Bones, TEXT("spine_01"));
        UpperMask.Init(false, Output.Pose.GetNumBones());
        for (FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
        {
            // Parents precede children in a compact pose.
            const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Index);
            UpperMask[Index.GetInt()] = Index == Root || (Parent != INDEX_NONE && UpperMask[Parent.GetInt()]);
        }
    }
    for (FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
    {
        if (!UpperMask[Index.GetInt()]) continue;
        FTransform Blended;
        Blended.Blend(Output.Pose[Index], Layer.Pose[Index], FMath::Clamp(Weight, 0.f, 1.f));
        Output.Pose[Index] = Blended;
    }
}

bool FChuckAnimProxy::Evaluate(FPoseContext& Output)
{
    if (!Params.ClipA)
    {
        Output.ResetToRefPose();
        return true;
    }
    // 1. Sample and cross-fade the requested clips (local space).
    {
        // The run layer belongs to the WalkLoop sample, so cross-fades into
        // or out of the stride (rolls, landings) fade the whole run pose.
        const bool bRun = Params.ClipRun && Params.WeightRun > KINDA_SMALL_NUMBER;
        auto Over = [this](FPoseContext& Pose, UAnimSequence* Clip, float Time, float Period, float Weight)
        {
            FPoseContext Sampled(Pose), Blended(Pose);
            Sample(Clip, Time, Period, false, Sampled);
            FAnimationPoseData BaseData(Pose), OverData(Sampled), OutData(Blended);
            FAnimationRuntime::BlendTwoPosesTogether(BaseData, OverData, 1.f - FMath::Clamp(Weight, 0.f, 1.f), OutData);
            CopyPose(Blended, Pose);
        };
        auto AddRun = [this, &Over](FPoseContext& Pose)
        {
            Over(Pose, Params.ClipRun, Params.TimeRun, Params.PeriodRun, Params.WeightRun);
            if (Params.ClipSprint && Params.WeightSprint > KINDA_SMALL_NUMBER)
                Over(Pose, Params.ClipSprint, Params.TimeSprint, Params.PeriodSprint, Params.WeightSprint);
        };
        FPoseContext PoseA(Output);
        Sample(Params.ClipA, Params.TimeA, Params.PeriodA, Params.bMirrorA, PoseA);
        if (bRun && Params.bRunOnA) AddRun(PoseA);
        if (Params.bSnapshotB && Params.SnapshotSerial != SnapshotTaken) { SnapshotLocal = LastLocal; SnapshotTaken = Params.SnapshotSerial; }
        const bool bFromSnapshot = Params.bSnapshotB && SnapshotLocal.Num() == Output.Pose.GetNumBones();
        if ((Params.ClipB || bFromSnapshot) && Params.WeightB > KINDA_SMALL_NUMBER)
        {
            FPoseContext PoseB(Output);
            if (bFromSnapshot)
            {
                for (FCompactPoseBoneIndex I : PoseB.Pose.ForEachBoneIndex()) PoseB.Pose[I] = SnapshotLocal[I.GetInt()];
            }
            else
            {
                Sample(Params.ClipB, Params.TimeB, Params.PeriodB, Params.bMirrorB, PoseB);
                if (bRun && Params.bRunOnB) AddRun(PoseB);
            }
            FAnimationPoseData DataA(PoseA), DataB(PoseB), OutData(Output);
            FAnimationRuntime::BlendTwoPosesTogether(DataA, DataB, 1.f - FMath::Clamp(Params.WeightB, 0.f, 1.f), OutData);
        }
        else
        {
            CopyPose(PoseA, Output);
        }
        for (int32 Layer = 0; Layer < 2; ++Layer)
        {
            if (Params.ClipUpper[Layer] && Params.WeightUpper[Layer] > KINDA_SMALL_NUMBER)
            {
                BlendUpper(Output, Params.ClipUpper[Layer], Params.TimeUpper[Layer], Params.WeightUpper[Layer]);
            }
        }
    }
    LastLocal.SetNum(Output.Pose.GetNumBones());
    for (FCompactPoseBoneIndex I : Output.Pose.ForEachBoneIndex()) LastLocal[I.GetInt()] = Output.Pose[I];

    const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
    const FTransform& ToWorld = GetComponentTransform();
    // (2026-11-12 night: the user found the squiggle "much worse" with this on: only with -ChuckTailTwistFix, to compare.)
    static const bool bTailTwistFix = FParse::Param(FCommandLine::Get(), TEXT("ChuckTailTwistFix"));
    if (bTailTwistFix)
    {
        // No twist along the tail (user 2026-11-12: "Chuck turns squiggly for a moment"): a tail bone rolled about its own
        // length (a mirrored clip blending with an unmirrored one, or a clip's own roll) wrings the thin skinned tail into a
        // corkscrew. Each tail bone keeps only the swing of its pose from the rest pose, about the line to the next.
        static const TCHAR* TailBones[] = {TEXT("tail_0"), TEXT("tail_1"), TEXT("tail_2"), TEXT("tail_3"), TEXT("tail_4"), TEXT("tail_5")};
        float Worst = 0.f;
        for (int32 I = 0; I < UE_ARRAY_COUNT(TailBones); ++I)
        {
            const FCompactPoseBoneIndex B = Find(Bones, TailBones[I]);
            if (B == INDEX_NONE) continue;
            const FCompactPoseBoneIndex Next = I + 1 < UE_ARRAY_COUNT(TailBones) ? Find(Bones, TailBones[I + 1]) : FCompactPoseBoneIndex(INDEX_NONE);
            FVector Axis = Next != INDEX_NONE ? Bones.GetRefPoseTransform(Next).GetLocation() : Bones.GetRefPoseTransform(B).GetLocation();
            if (!Axis.Normalize()) continue;
            const FQuat Ref = Bones.GetRefPoseTransform(B).GetRotation();
            const FQuat Delta = Ref.Inverse() * Output.Pose[B].GetRotation();
            FQuat Swing, Twist;
            Delta.ToSwingTwist(Axis, Swing, Twist);
            const float TwistDeg = FMath::RadiansToDegrees(Twist.GetAngle());   // (q and -q: 360 is none)
            Worst = FMath::Max(Worst, FMath::Min(TwistDeg, 360.f - TwistDeg));
            Output.Pose[B].SetRotation((Ref * Swing).GetNormalized());
        }
        Result.TailTwist = FMath::Max(Result.TailTwist, Worst);
    }
    {
        // The squiggle (user 2026-11-12): the tail snapped up to half a metre between two frames - in a roll, in cross-fades
        // (idle into the walk, the slashes), at the idle's loop - where a tail bone's rotation in one pose and the next lie
        // far apart; smeared by the TAA it read as a squiggle for a moment. Each tail bone follows its pose with a little
        // lag (TailLag: the tail's own follow-through) and turns at most TailTurnRate a second, so a snap becomes a swing.
        static const TCHAR* TailChain[] = {TEXT("tail_0"), TEXT("tail_1"), TEXT("tail_2"), TEXT("tail_3"), TEXT("tail_4"), TEXT("tail_5")};
        constexpr float TailTurnRate = 360.f, TailLag = .045f;   // degrees per second, each bone about its parent; seconds
        const float MaxStep = FMath::DegreesToRadians(TailTurnRate) * FMath::Clamp(DeltaTime, 1.f / 120.f, 1.f / 20.f);
        if (TailPrev.Num() != UE_ARRAY_COUNT(TailChain)) { TailPrev.Init(FQuat::Identity, UE_ARRAY_COUNT(TailChain)); bTailPrevValid = false; }
        for (int32 I = 0; I < UE_ARRAY_COUNT(TailChain); ++I)
        {
            const FCompactPoseBoneIndex B = Find(Bones, TailChain[I]);
            if (B == INDEX_NONE) continue;
            FQuat Q = Output.Pose[B].GetRotation();
            if (bTailPrevValid)
            {
                if ((TailPrev[I] | Q) < 0.f) Q = -Q;   // (the same rotation, the nearer sign)
                const float Angle = static_cast<float>(TailPrev[I].AngularDistance(Q));
                const float Follow = Angle * (1.f - FMath::Exp(-FMath::Clamp(DeltaTime, 1.f / 120.f, 1.f / 20.f) / TailLag));
                const float Step = FMath::Min(Follow, MaxStep);
                if (Step < Angle - KINDA_SMALL_NUMBER) { Q = FQuat::Slerp(TailPrev[I], Q, Step / FMath::Max(Angle, 1e-5f)).GetNormalized(); if (Step >= MaxStep) ++Result.TailClamps; }
                Output.Pose[B].SetRotation(Q);
            }
            TailPrev[I] = Q;
        }
        bTailPrevValid = true;
    }
    if (Params.DuckWeight > KINDA_SMALL_NUMBER)
    {
        // Under a board: a rat lays its ears flat back and lifts its chin to
        // look along under it, which keeps the top of his head below the
        // plank. About the component's Y (- tips the top of a bone backward).
        FComponentSpacePoseContext Duck(this);
        Duck.Pose.InitPose(Output.Pose);
        const auto Turn = [&](const TCHAR* Name, float Degrees)
        {
            const FCompactPoseBoneIndex I = Find(Bones, Name);
            if (I == INDEX_NONE) return;
            FTransform X = Duck.Pose.GetComponentSpaceTransform(I);
            X.SetRotation(FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Degrees * Params.DuckWeight)) * X.GetRotation());
            const FBoneTransform Moved[] = {FBoneTransform(I, X)};
            Duck.Pose.LocalBlendCSBoneTransforms(Moved, 1.f);
        };
        Turn(TEXT("neck"), -4.f + .4f * Params.DuckLevel / FMath::Max(Params.DuckWeight, .01f));
        Turn(TEXT("head"), -6.f + .6f * Params.DuckLevel / FMath::Max(Params.DuckWeight, .01f));
        Turn(TEXT("ear_L"), -62.f);
        Turn(TEXT("ear_R"), -62.f);
        FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Duck.Pose), Output.Pose);
    }
    if (Params.WindWeight > .02f)
    {
        // (2026-12-23) The desert's gusts: each ear bends over the way the wind blows, shivering, and in the strongest is laid
        // back along his head as a rat lays them.
        FComponentSpacePoseContext Blown(this);
        Blown.Pose.InitPose(Output.Pose);
        const float W = Params.WindWeight, Strong = FMath::SmoothStep(.5f, .9f, W);
        const FVector Axis = FVector::CrossProduct(FVector::UpVector, Params.WindDir).GetSafeNormal();
        int32 Ear = 0;
        for (const TCHAR* Name : {TEXT("ear_L"), TEXT("ear_R")})
        {
            const float Ph = 1.9f * Ear++, T = Params.WindTime;
            const FCompactPoseBoneIndex I = Find(Bones, Name);
            if (I == INDEX_NONE) continue;
            const float Shiver = W * (3.5f * FMath::Sin(T * 23.f + Ph) + 2.5f * FMath::Sin(T * 37.f + Ph * 2.3f)), Bend = 26.f * W * (.8f + .2f * FMath::Sin(T * 2.7f + Ph)) + Shiver;
            FTransform X = Blown.Pose.GetComponentSpaceTransform(I);
            X.SetRotation(FQuat(Axis, FMath::DegreesToRadians(Bend)) * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-30.f * Strong * (1.f - Params.DuckWeight))) * X.GetRotation());
            const FBoneTransform Moved[] = {FBoneTransform(I, X)};
            Blown.Pose.LocalBlendCSBoneTransforms(Moved, 1.f);
        }
        FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Blown.Pose), Output.Pose);
    }
    static const TCHAR* Thigh[] = {TEXT("thigh_L"), TEXT("thigh_R")};
    static const TCHAR* Calf[] = {TEXT("calf_L"), TEXT("calf_R")};
    static const TCHAR* Foot[] = {TEXT("foot_L"), TEXT("foot_R")};
    static const TCHAR* Toes[] = {TEXT("toes_L"), TEXT("toes_R")};
    FComponentSpacePoseContext CS(this);
    CS.Pose.InitPose(Output.Pose);
    ++Result.Evaluations;

    if (Params.GripWeight > KINDA_SMALL_NUMBER)
    {
        // (2026-12-12, the user: "chucks hands more naturally on the tricycle handles") The clip's paws hung inside the grips,
        // palms turned in, the bar through the fingers. Each paw goes to the grip nearer it, turned palm down with the
        // knuckles over the top of the bar and the curled fingers round its front, the wrist a little behind and above;
        // the arm solved to it in the clip's elbow plane. It follows the bar as it steers.
        static const TCHAR* GUpper[] = {TEXT("upperarm_L"), TEXT("upperarm_R")};
        static const TCHAR* GLower[] = {TEXT("lowerarm_L"), TEXT("lowerarm_R")};
        static const TCHAR* GHand[] = {TEXT("hand_L"), TEXT("hand_R")};
        static const TCHAR* GFingers[] = {TEXT("fingers_L"), TEXT("fingers_R")};
        const FVector Fwd = Params.GripFwdCS.GetSafeNormal(), Up = Params.GripUpCS.GetSafeNormal();
        for (int32 S = 0; S < 2; ++S)
        {
            const FCompactPoseBoneIndex I0 = Find(Bones, GUpper[S]), I1 = Find(Bones, GLower[S]), I2 = Find(Bones, GHand[S]), I3 = Find(Bones, GFingers[S]);
            if (I0 == INDEX_NONE || I1 == INDEX_NONE || I2 == INDEX_NONE || I3 == INDEX_NONE) continue;
            FTransform Sh = CS.Pose.GetComponentSpaceTransform(I0), El = CS.Pose.GetComponentSpaceTransform(I1), Wr = CS.Pose.GetComponentSpaceTransform(I2);
            const FVector Knuckle0 = CS.Pose.GetComponentSpaceTransform(I3).GetLocation();
            const FVector Grip = FVector::DistSquared(Wr.GetLocation(), Params.GripCS[0]) <= FVector::DistSquared(Wr.GetLocation(), Params.GripCS[1]) ? Params.GripCS[0] : Params.GripCS[1];
            const FVector Mid = (Params.GripCS[0] + Params.GripCS[1]) * .5f;
            const FVector OutDir = FVector::VectorPlaneProject(Grip - Mid, Up).GetSafeNormal();
            // the clip's paw frame: along it (wrist to knuckles), and its palm (in, toward the middle)
            const float HandLen = FMath::Max(1.f, static_cast<float>(FVector::Dist(Knuckle0, Wr.GetLocation())));
            const FVector D0 = (Knuckle0 - Wr.GetLocation()).GetSafeNormal();
            FVector P0 = FVector::VectorPlaneProject(-OutDir, D0).GetSafeNormal();
            if (P0.IsNearlyZero()) P0 = FVector::VectorPlaneProject(-Up, D0).GetSafeNormal();
            // the wanted frame: forward, a little down and out over the bar; the palm down on it
            const FVector D1 = (Fwd + OutDir * .12f - Up * .35f).GetSafeNormal();
            const FVector P1 = FVector::VectorPlaneProject(-Up, D1).GetSafeNormal();
            const FMatrix M0(D0, P0, FVector::CrossProduct(D0, P0), FVector::ZeroVector), M1(D1, P1, FVector::CrossProduct(D1, P1), FVector::ZeroVector);
            const FQuat Turn = FQuat(M1) * FQuat(M0).Inverse();
            const FVector KnuckleAt = Grip + Up * 2.6f - Fwd * .6f;   // (the bar's radius and the paw's thickness over it)
            const FVector Effector = KnuckleAt - D1 * HandLen;
            const FVector ArmMid = (Sh.GetLocation() + Wr.GetLocation()) * .5f;
            FVector Pole = El.GetLocation() - ArmMid;
            Pole = Pole.SizeSquared() < 1e-4 ? -Fwd : Pole.GetSafeNormal();
            AnimationCore::SolveTwoBoneIK(Sh, El, Wr, El.GetLocation() + Pole * 10.0, Effector, false, 1.0, 1.0);
            Wr.SetRotation((Turn * CS.Pose.GetComponentSpaceTransform(I2).GetRotation()).GetNormalized());
            const FBoneTransform Solved[] = {FBoneTransform(I0, Sh), FBoneTransform(I1, El), FBoneTransform(I2, Wr)};
            CS.Pose.LocalBlendCSBoneTransforms(Solved, FMath::Clamp(Params.GripWeight, 0.f, 1.f));
            Result.GripMiss[S] = static_cast<float>(FVector::Dist(CS.Pose.GetComponentSpaceTransform(I3).GetLocation(), KnuckleAt));
        }
        FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS.Pose), Output.Pose);
        CS.Pose.InitPose(Output.Pose);
    }

    if (Params.ShakeWeight > KINDA_SMALL_NUMBER)
    {
        // (2026-12-13, the user: "lifts chuck in it's mouth and shakes him back and forth ... a real animal attack ... animation
        // for the mouth ragdoll shake") Lying across the jaws (the body turned 80 degrees about his forward, the component's
        // X: his spine, Z, lies level, and the world's vertical lies along +Y): slack, everything off the middle the jaws hold
        // hangs (head, arms, legs and tail droop toward -Y, about X) and trails each turn of the shake (about Y, by ShakeWhip,
        // more toward the ends of each chain), with a little loose flapping; limp once bitten through.
        const float W = FMath::Clamp(Params.ShakeWeight, 0.f, 1.f), Wh = Params.ShakeWhip * W, T = Params.ShakeTime;
        const float Limp = Params.HeldLimp, Flap = W * (1.f - .6f * Limp);
        const auto Turn = [&](const TCHAR* Name, const FVector& Axis, float Degrees)
        {
            const FCompactPoseBoneIndex I = Find(Bones, Name);
            if (I == INDEX_NONE || FMath::IsNearlyZero(Degrees)) return;
            FTransform X = CS.Pose.GetComponentSpaceTransform(I);
            X.SetRotation(FQuat(Axis, FMath::DegreesToRadians(Degrees)) * X.GetRotation());
            const FBoneTransform Moved[] = {FBoneTransform(I, X)};
            CS.Pose.LocalBlendCSBoneTransforms(Moved, 1.f);
        };
        const FVector AX = FVector::XAxisVector, AY = FVector::YAxisVector;
        const float F1 = FMath::Sin(UE_TWO_PI * 6.3f * T), F2 = FMath::Sin(UE_TWO_PI * 5.1f * T + 1.3f);
        // the trunk: the chest end trails a little, the head end more (the spine's top end is his head)
        Turn(TEXT("spine_01"), AY, .12f * Wh);
        Turn(TEXT("chest"), AY, .18f * Wh);
        Turn(TEXT("chest"), AX, 10.f * W);
        Turn(TEXT("neck"), AY, .25f * Wh);
        Turn(TEXT("neck"), AX, (22.f + 10.f * Limp) * W);
        Turn(TEXT("head"), AY, .3f * Wh + 6.f * F2 * Flap);
        Turn(TEXT("head"), AX, (18.f + 12.f * Limp) * W);
        Turn(TEXT("jaw"), AY, 16.f * W);
        static const TCHAR* Upper[] = {TEXT("upperarm_L"), TEXT("upperarm_R")};
        static const TCHAR* Lower[] = {TEXT("lowerarm_L"), TEXT("lowerarm_R")};
        static const TCHAR* Thighs[] = {TEXT("thigh_L"), TEXT("thigh_R")};
        static const TCHAR* Calves[] = {TEXT("calf_L"), TEXT("calf_R")};
        static const TCHAR* Feet[] = {TEXT("foot_L"), TEXT("foot_R")};
        for (int32 S = 0; S < 2; ++S)
        {
            const float Ph = S * 1.9f;
            Turn(Upper[S], AY, .55f * Wh + 14.f * FMath::Sin(UE_TWO_PI * 6.3f * T + Ph) * Flap);
            Turn(Upper[S], AX, -(40.f + 8.f * F1) * W);
            Turn(Lower[S], AY, .35f * Wh + 18.f * Flap);
            Turn(Thighs[S], AY, .5f * Wh + 12.f * FMath::Sin(UE_TWO_PI * 5.1f * T + Ph) * Flap);
            Turn(Thighs[S], AX, -(50.f + 6.f * F2) * W);
            Turn(Calves[S], AY, .3f * Wh + 20.f * W);
            Turn(Feet[S], AY, 10.f * F1 * Flap);
        }
        static const TCHAR* Tail[] = {TEXT("tail_0"), TEXT("tail_1"), TEXT("tail_2"), TEXT("tail_3"), TEXT("tail_4"), TEXT("tail_5")};
        for (int32 I = 0; I < 6; ++I)
        {
            Turn(Tail[I], AY, (.12f + .04f * I) * Wh);   // (every end trails the same way round: the whole body turns one way)
            Turn(Tail[I], AX, -(8.f + 2.f * I) * W);
        }
        for (int32 S = 0; S < 2; ++S)
        {
            Locks[S] = FFootLock();
            Result.LockAlpha[S] = 0.f; Result.Shortfall[S] = 0.f; Result.bSettling[S] = false;
            const FCompactPoseBoneIndex I3 = Find(Bones, Toes[S]);
            if (I3 != INDEX_NONE) Result.BallWorld[S] = ToWorld.TransformPosition(CS.Pose.GetComponentSpaceTransform(I3).GetLocation());
        }
        bHasResult = true;
        FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS.Pose), Output.Pose);
        return true;
    }
    if (Params.HeldWeight > KINDA_SMALL_NUMBER)
    {
        // In a zombie's grip (user 2026-10-14), over the jump's loose hang: he
        // fights it - legs kicking, arms pushing at its hands, back twisting,
        // head turned away, tail lashing. The bite jolts him; then he hangs limp.
        // Turns are about the component axes (X toward the zombie, Z up), parent first.
        const float W = FMath::Clamp(Params.HeldWeight, 0.f, 1.f), T = Params.HeldTime;
        const float Limp = Params.HeldLimp * W, Fight = W * (1.f - Params.HeldLimp);
        const float Jolt = Params.HeldBite >= 0.f ? W * FMath::Exp(-Params.HeldBite / .12f) : 0.f;
        const float Kick = UE_TWO_PI * 2.4f * T, Writhe = UE_TWO_PI * 1.7f * T;
        const auto Turn = [&](const TCHAR* Name, const FVector& Axis, float Degrees)
        {
            const FCompactPoseBoneIndex I = Find(Bones, Name);
            if (I == INDEX_NONE || FMath::IsNearlyZero(Degrees)) return;
            FTransform X = CS.Pose.GetComponentSpaceTransform(I);
            X.SetRotation(FQuat(Axis, FMath::DegreesToRadians(Degrees)) * X.GetRotation());
            const FBoneTransform Moved[] = {FBoneTransform(I, X)};
            CS.Pose.LocalBlendCSBoneTransforms(Moved, 1.f);
        };
        const auto Side = [&](const TCHAR* Name)
        {
            const FCompactPoseBoneIndex I = Find(Bones, Name);
            return I == INDEX_NONE ? 1.f : (CS.Pose.GetComponentSpaceTransform(I).GetLocation().Y >= 0.f ? 1.f : -1.f);
        };
        const FVector AX = FVector::XAxisVector, AY = FVector::YAxisVector, AZ = FVector::ZAxisVector;
        // (About Y: + curls forward/down, - arches back; a limb hanging down swings forward with -.)
        Turn(TEXT("spine_01"), AZ, 9.f * FMath::Sin(Writhe) * Fight);
        Turn(TEXT("spine_01"), AY, -6.f * Fight + 18.f * Jolt + 14.f * Limp);
        Turn(TEXT("chest"), AZ, 7.f * FMath::Sin(Writhe + 1.f) * Fight);
        Turn(TEXT("chest"), AY, -4.f * Fight + 10.f * Jolt);
        Turn(TEXT("head"), AZ, 22.f * FMath::Sin(Writhe * .6f + .5f) * Fight);
        Turn(TEXT("head"), AY, -14.f * Fight - 18.f * Jolt + 24.f * Limp);
        Turn(TEXT("jaw"), AY, 10.f * Fight + 18.f * Jolt);
        static const TCHAR* Upper[] = {TEXT("upperarm_L"), TEXT("upperarm_R")};
        static const TCHAR* Lower[] = {TEXT("lowerarm_L"), TEXT("lowerarm_R")};
        static const TCHAR* Thighs[] = {TEXT("thigh_L"), TEXT("thigh_R")};
        static const TCHAR* Calves[] = {TEXT("calf_L"), TEXT("calf_R")};
        static const TCHAR* Feet[] = {TEXT("foot_L"), TEXT("foot_R")};
        for (int32 S = 0; S < 2; ++S)
        {
            const float Half = S * PI, Out = Side(Upper[S]), LegOut = Side(Thighs[S]);
            Turn(Upper[S], AY, -(55.f + 18.f * FMath::Sin(Kick * .8f + Half)) * Fight - 10.f * Limp);
            Turn(Upper[S], AX, Out * (20.f * Fight + 10.f * Limp));
            Turn(Lower[S], AY, -(25.f + 15.f * FMath::Sin(Kick * .8f + Half + 1.f)) * Fight);
            Turn(Thighs[S], AY, -(25.f + 32.f * FMath::Sin(Kick + Half)) * Fight - 6.f * Limp);
            Turn(Thighs[S], AX, LegOut * 8.f * Fight);
            Turn(Calves[S], AY, (20.f + 22.f * FMath::Sin(Kick + Half + 1.2f)) * Fight);
            Turn(Feet[S], AY, 15.f * FMath::Sin(Kick + Half + 2.f) * Fight);
        }
        static const TCHAR* Tail[] = {TEXT("tail_0"), TEXT("tail_1"), TEXT("tail_2"), TEXT("tail_3"), TEXT("tail_4"), TEXT("tail_5")};
        for (int32 I = 0; I < 6; ++I)
        {
            Turn(Tail[I], AZ, ((12.f + 1.2f * I) * Fight + 25.f * Jolt) * FMath::Sin(Writhe * 1.3f - I * .7f));
            Turn(Tail[I], AY, -6.f * Limp);
        }
        for (int32 S = 0; S < 2; ++S)
        {
            Locks[S] = FFootLock();
            Result.LockAlpha[S] = 0.f; Result.Shortfall[S] = 0.f; Result.bSettling[S] = false;
            const FCompactPoseBoneIndex I3 = Find(Bones, Toes[S]);
            if (I3 != INDEX_NONE) Result.BallWorld[S] = ToWorld.TransformPosition(CS.Pose.GetComponentSpaceTransform(I3).GetLocation());
        }
        bHasResult = true;
        FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS.Pose), Output.Pose);
        return true;
    }

    if (!Params.bFootIK)
    {
        for (int32 Side = 0; Side < 2; ++Side)
        {
            Locks[Side] = FFootLock();
            Result.LockAlpha[Side] = 0.f;
            Result.Shortfall[Side] = 0.f;
            Result.bSettling[Side] = false;
            const FCompactPoseBoneIndex I3 = Find(Bones, Toes[Side]);
            if (I3 != INDEX_NONE)
            {
                Result.BallWorld[Side] = ToWorld.TransformPosition(CS.Pose.GetComponentSpaceTransform(I3).GetLocation());
            }
        }
        bHasResult = true;
        return true;
    }

    // 2. Clip ball positions before any correction.
    FVector ClipBall[2];
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const FCompactPoseBoneIndex I3 = Find(Bones, Toes[Side]);
        ClipBall[Side] = I3 == INDEX_NONE ? FVector::ZeroVector : CS.Pose.GetComponentSpaceTransform(I3).GetLocation();
    }
    const FCompactPoseBoneIndex Pelvis = Find(Bones, TEXT("pelvis"));
    if (Pelvis != INDEX_NONE && !FMath::IsNearlyZero(Params.PelvisOffset))
    {
        FTransform T = CS.Pose.GetComponentSpaceTransform(Pelvis);
        T.AddToTranslation(FVector(0, 0, Params.PelvisOffset));
        const FBoneTransform Moved[] = {FBoneTransform(Pelvis, T)};
        CS.Pose.LocalBlendCSBoneTransforms(Moved, 1.f);
    }

    // 3. Stance locks and settle steps, then two-bone IK per leg.
    // (2026-12-25) First the ground's own motion since the last pose, under the paws planted on it.
    const FVector Shift = Params.Carried - CarriedSeen; CarriedSeen = Params.Carried;
    if (!Shift.IsNearlyZero() && Shift.SizeSquared() < 60. * 60.)
        for (int32 Side = 0; Side < 2; ++Side) { Locks[Side].World += Shift; Locks[Side].SettleStart += Shift; if (bHasResult) Result.BallWorld[Side] += Shift; }
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const FCompactPoseBoneIndex I0 = Find(Bones, Thigh[Side]), I1 = Find(Bones, Calf[Side]);
        const FCompactPoseBoneIndex I2 = Find(Bones, Foot[Side]), I3 = Find(Bones, Toes[Side]);
        if (I0 == INDEX_NONE || I1 == INDEX_NONE || I2 == INDEX_NONE || I3 == INDEX_NONE)
        {
            continue;
        }
        const FVector AnimTarget = ClipBall[Side] + FVector(0, 0, Params.GroundOffset[Side]);
        FFootLock& Lock = Locks[Side];
        if (!Params.bStance[Side])
        {
            Lock.bReleased = false;
            Lock.bLocked = false;
            Lock.Settle = -1.f;
        }
        else if (!Lock.bLocked && !Lock.bReleased)
        {
            // Stance begins where the paw was last drawn, so locking never pops.
            Lock.bLocked = true;
            Lock.World = bHasResult ? Result.BallWorld[Side] : ToWorld.TransformPosition(AnimTarget);
            Lock.Alpha = 1.f;
        }
        float Lift = 0.f;
        if (Lock.bLocked)
        {
            const FVector Held = ToWorld.InverseTransformPosition(Lock.World);
            const float Error = FVector::Dist2D(Held, AnimTarget);
            // A paw caught mid-swing when Chuck stops is held in the air; step it down too.
            const bool bHovering = Held.Z - AnimTarget.Z > SettleHover;
            const bool bOtherSettling = Locks[1 - Side].Settle >= 0.f;
            if (Lock.Settle < 0.f && Params.bAllowSettle && (Error > SettleThreshold || bHovering) && !bOtherSettling)
            {
                Lock.Settle = 0.f;
                Lock.SettleStart = Lock.World;
            }
            if (Lock.Settle >= 0.f)
            {
                Lock.Settle = FMath::Min(1.f, Lock.Settle + DeltaTime / SettleTime);
                const float Ease = Lock.Settle * Lock.Settle * (3.f - 2.f * Lock.Settle);
                Lock.World = FMath::Lerp(Lock.SettleStart, ToWorld.TransformPosition(AnimTarget), Ease);
                Lift = FMath::Sin(Lock.Settle * PI) * SettleLift;
                if (Lock.Settle >= 1.f)
                {
                    Lock.Settle = -1.f;
                }
            }
            else if (!Params.bAllowSettle && Error > WalkRelease)
            {
                // A sharp turn outran the planted paw: let it follow the clip
                // until its next stance rather than stretching the leg.
                Lock.bLocked = false;
                Lock.bReleased = true;
                ++Result.Releases;
            }
        }
        Lock.Alpha = Lock.bLocked ? 1.f : FMath::Max(0.f, Lock.Alpha - DeltaTime / LockFade);
        const FVector LockTarget = ToWorld.InverseTransformPosition(Lock.World);
        const FVector TargetBall = FMath::Lerp(AnimTarget, LockTarget, Lock.Alpha) + FVector(0, 0, Lift);

        FTransform Hip = CS.Pose.GetComponentSpaceTransform(I0);
        FTransform Knee = CS.Pose.GetComponentSpaceTransform(I1);
        FTransform Hock = CS.Pose.GetComponentSpaceTransform(I2);
        const FVector Ball = CS.Pose.GetComponentSpaceTransform(I3).GetLocation();
        // Move the hock so the ball lands on target, keeping the clip's own
        // hock-to-ball vector so paw pitch and toe roll survive.
        const FVector BallOffset = Ball - Hock.GetLocation();
        const FVector Effector = TargetBall - BallOffset;
        // Keep the clip's knee plane.
        const FVector Mid = (Hip.GetLocation() + Hock.GetLocation()) * .5;
        FVector Pole = Knee.GetLocation() - Mid;
        Pole = Pole.SizeSquared() < 1e-4 ? FVector(1, 0, 0) : Pole.GetSafeNormal();
        AnimationCore::SolveTwoBoneIK(Hip, Knee, Hock, Knee.GetLocation() + Pole * 10.0, Effector, false, 1.0, 1.0);
        const FBoneTransform Solved[] = {FBoneTransform(I0, Hip), FBoneTransform(I1, Knee), FBoneTransform(I2, Hock)};
        CS.Pose.LocalBlendCSBoneTransforms(Solved, 1.f);

        const FVector FinalBall = CS.Pose.GetComponentSpaceTransform(I3).GetLocation();
        Result.BallWorld[Side] = ToWorld.TransformPosition(FinalBall);
        Result.LockAlpha[Side] = Lock.Alpha;
        Result.Shortfall[Side] = static_cast<float>(FVector::Dist(FinalBall, TargetBall));
        Result.bSettling[Side] = Lock.Settle >= 0.f;
    }
    bHasResult = true;
    FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(CS.Pose), Output.Pose);
    return true;
}
