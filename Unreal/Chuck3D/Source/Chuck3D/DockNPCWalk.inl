// (2026-12-13) People who walk (the day city's crowd, the lady in red, Animal Control; CityDayLife.cpp drives each one's way
// and speed every tick): the walk clips (Tools/build_npc_mocap.py Walk / WalkLady, in place) paced to the ground they cover,
// the jog clip over them when running; stepped along the traced ground, never off an edge. And Animal Control's net pole
// held in both hands. Included at the end of DockNPC.cpp.
namespace
{
    constexpr float WalkClipSpeed = 114.f;   // the walk clips' planted-foot speed at the clip skeleton's scale (2026-12-16: CMU 16_15 114.2, 08_04 112.9; was 95 for 74_01)
    constexpr float WalkerJogClip = 273.4f;  // the jog clip's
}

static const FVector GestureMouth(16.2f, 0.f, 163.5f);   // the tiefling's (manifest.json mouth_cm; component space)

void ADockNPC::BeginWalker(bool bStroll, bool bSolidSteps)
{
    bWalker = true; bStrollClip = bStroll; bWalkSweeps = bSolidSteps;
    WalkClock = FMath::FRandRange(0.f, 2.8f); JogTime = FMath::FRandRange(0.f, 1.f);
}

void ADockNPC::SetWalk(const FVector& Dir, float Speed, bool bRun)
{
    WalkDir = Dir.GetSafeNormal2D(); WalkWant = WalkDir.IsNearlyZero() ? 0.f : Speed; bWalkRun = bRun;
}

void ADockNPC::PlaceWalker(const FVector& Feet, float Yaw)
{
    SetActorLocationAndRotation(Feet + FVector(0, 0, HalfHeight), FRotator(0.f, Yaw, 0.f));
    HomeYaw = Yaw; WalkNow = 0.f; WalkWant = 0.f; ReactTime = -1.f;
}

void ADockNPC::TickWalker(float DeltaSeconds)
{
    const float Want = bTalking || ReactTime >= 0.f ? 0.f : WalkWant;
    WalkNow = FMath::FInterpTo(WalkNow, Want, DeltaSeconds, Want > WalkNow ? 3.5f : 7.f);
    if (WalkNow < 1.f && Want <= 0.f) WalkNow = 0.f;
    bWalkBlocked = false;
    if (Want > 0.f || WalkNow > 8.f)
    {
        float Yaw = static_cast<float>(GetActorRotation().Yaw), Ahead = 1.f;
        if (Want > 0.f)
        {
            const float To = static_cast<float>(WalkDir.Rotation().Yaw);
            Yaw = FMath::FixedTurn(Yaw, To, (bWalkRun ? 300.f : WalkTurn) * DeltaSeconds);
            Ahead = FMath::Clamp(FMath::Cos(FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Yaw, To))), 0.f, 1.f);   // (turns before he strides)
            SetActorRotation(FRotator(0.f, Yaw, 0.f));
            HomeYaw = Yaw; TurnHold = 0.f; bTurning = false;
        }
        const FVector Here = GetActorLocation(), Fwd = FRotator(0.f, Yaw, 0.f).Vector();
        FVector Next = Here + Fwd * WalkNow * Ahead * DeltaSeconds;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(WalkerStep), false, this);
        FHitResult Hit;
        if (bWalkSweeps && GetWorld()->SweepSingleByObjectType(Hit, Here + FVector(0, 0, 14.f), Next + FVector(0, 0, 14.f), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic),
            FCollisionShape::MakeCapsule(22.f, HalfHeight - 18.f), Q) && !Hit.bStartPenetrating) bWalkBlocked = true;
        else if (GetWorld()->LineTraceSingleByChannel(Hit, Next + FVector(0, 0, 60.f - HalfHeight), Next - FVector(0, 0, HalfHeight + 60.f), ECC_Visibility, Q)
            && FMath::Abs(Hit.ImpactPoint.Z + HalfHeight - Here.Z) < 45.f)
            Next.Z = FMath::FInterpTo(static_cast<float>(Here.Z), static_cast<float>(Hit.ImpactPoint.Z) + HalfHeight, DeltaSeconds, 14.f);   // (up and down curbs, eased)
        else bWalkBlocked = true;
        if (bWalkBlocked) WalkNow = FMath::Min(WalkNow, 20.f);
        else { Walked += static_cast<float>(FVector::Dist2D(Next, Here)); SetActorLocation(Next); }
    }
    const float Scale = FMath::Max(HipScale, .1f);
    WalkerBlend = FMath::FInterpTo(WalkerBlend, FMath::Clamp(WalkNow / 45.f, 0.f, 1.f), DeltaSeconds, 8.f);
    JogBlend = FMath::FInterpTo(JogBlend, bWalkRun && WalkNow > 130.f ? 1.f : 0.f, DeltaSeconds, 6.f);
    WalkClock += DeltaSeconds * WalkNow / (WalkClipSpeed * Scale);
    JogTime += DeltaSeconds * WalkNow / (WalkerJogClip * Scale);
}

void ADockNPC::SetGesture(EHandGesture G, float Weight)
{
    if (G == EHandGesture::None && Gesture == EHandGesture::None) return;
    Gesture = G; GestureW = G == EHandGesture::None ? 0.f : FMath::Clamp(Weight, 0.f, 1.f);
    Grip[0] = 0.f; Grip[1] = G == EHandGesture::Chin ? .55f * GestureW : 0.f;
}

void ADockNPC::PoseGesture(TArray<FTransform>& Space) const
{
    // (2027-01-02) two-bone arms, as PoseAim; the hand turned so its fingers lie along Way and its palm faces Palm. X his front, Y his right.
    const FReferenceSkeleton& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
    const int32 Count = Space.Num();
    TArray<FTransform> Local; Local.SetNum(Count);
    for (int32 B = 0; B < Count; ++B) { const int32 P = Ref.GetParentIndex(B); Local[B] = P >= 0 ? Space[B].GetRelativeTransform(Space[P]) : Space[B]; }
    const auto Descends = [&](int32 B, int32 From) { for (; B != INDEX_NONE; B = Ref.GetParentIndex(B)) if (B == From) return true; return false; };
    const auto Rotate = [&](int32 Bone, const FQuat& Q)
    {
        Space[Bone].SetRotation(Q * Space[Bone].GetRotation());
        for (int32 B = Bone + 1; B < Count; ++B) if (Descends(B, Bone)) Space[B] = Local[B] * Space[Ref.GetParentIndex(B)];
    };
    const float T = static_cast<float>(GetWorld()->GetTimeSeconds());
    const FVector SL = Space[BoneIndex[UpperL]].GetLocation(), SR = Space[BoneIndex[UpperR]].GetLocation(), Up = FVector::UpVector;
    const FVector Right = (SR - SL).GetSafeNormal2D(), Front = FVector::CrossProduct(Right, Up);
    // the mouth, carried by the head
    const FTransform& H = Space[BoneIndex[Head]];
    const FVector Mouth = H.TransformPosition(HeadRef.InverseTransformPosition(GestureMouth)), Eyes = H.TransformPosition(HeadRef.InverseTransformPosition(GestureMouth + FVector(-1.5f, 0.f, 7.5f)));
    for (int32 Side = Gesture == EHandGesture::Shrug ? 0 : 1; Side < 2; ++Side)
    {
        const int32 Upper = BoneIndex[Of(UpperL, Side)], Lower = BoneIndex[Of(LowerL, Side)], Hand = BoneIndex[Of(HandL, Side)], Middle = BoneIndex[Of(MiddleL, Side)];
        const int32 Index = Ref.FindBoneIndex(Side ? TEXT("index_01_r") : TEXT("index_01_l")), Pinky = Ref.FindBoneIndex(Side ? TEXT("pinky_01_r") : TEXT("pinky_01_l"));
        const float Sg = Side ? 1.f : -1.f;
        const FVector S = Space[Upper].GetLocation(); FVector Goal, Way, Palm, Out;
        if (Gesture == EHandGesture::Chin)
        {
            const float Stroke = FMath::Sin(T * 2.6f);
            Goal = Mouth + Front * 8.5f + Right * 6.f - Up * (15.5f + 1.3f * Stroke); Way = -Right * .55f + Up * .8f - Front * .12f; Palm = -Front - Right * .2f; Out = Right * .55f - Up * .9f;
        }
        else if (Gesture == EHandGesture::Shade)
        {
            Goal = Eyes + Front * 7.5f + Right * 15.5f + Up * 2.5f; Way = -Right * .95f + Front * .25f + Up * .18f; Palm = -Up - Front * .25f; Out = Right * .9f - Up * .55f + Front * .2f;
        }
        else
        {
            Goal = S + Front * 25.f + Right * Sg * 19.f - Up * 31.f; Way = Front * .75f + Right * Sg * .6f + Up * .05f; Palm = Up - Right * Sg * .15f; Out = Right * Sg * .45f - Up * .7f - Front * .5f;
        }
        Way.Normalize();
        const double W = GestureW;
        const float A = static_cast<float>(FVector::Dist(S, Space[Lower].GetLocation())), Bl = static_cast<float>(FVector::Dist(Space[Lower].GetLocation(), Space[Hand].GetLocation()));
        // the hand's way there bows out in front of him, clear of his cloak
        const FVector Wrist = FMath::Lerp(Space[Hand].GetLocation(), Goal, W) + Front * (11.f * FMath::Sin(PI * GestureW));
        const FVector Old = (Space[Lower].GetLocation() - S).GetSafeNormal();
        const float D = FMath::Clamp(static_cast<float>(FVector::Dist(Wrist, S)), FMath::Abs(A - Bl) + 1.f, A + Bl - .5f);
        const FVector Along = (Wrist - S).GetSafeNormal();
        const float CosA = FMath::Clamp((A * A + D * D - Bl * Bl) / (2.f * A * D), -1.f, 1.f);
        const FVector PoleOld = FVector::VectorPlaneProject(Old, Along).GetSafeNormal(), PoleNew = FVector::VectorPlaneProject(Out, Along).GetSafeNormal();
        const FVector Pole = FVector::VectorPlaneProject(FMath::Lerp(PoleOld, PoleNew, W), Along).GetSafeNormal();
        const FVector Elbow = S + Along * (A * CosA) + Pole * (A * FMath::Sqrt(1.f - CosA * CosA));
        Rotate(Upper, FQuat::FindBetweenNormals((Space[Lower].GetLocation() - S).GetSafeNormal(), (Elbow - S).GetSafeNormal()));
        Rotate(Lower, FQuat::FindBetweenNormals((Space[Hand].GetLocation() - Space[Lower].GetLocation()).GetSafeNormal(), (S + Along * D - Space[Lower].GetLocation()).GetSafeNormal()));
        // the hand: fingers along Way, then turned about them until the palm is right
        if (Index == INDEX_NONE || Pinky == INDEX_NONE) continue;
        const FVector HandAt = Space[Hand].GetLocation(), F0 = (Space[Middle].GetLocation() - HandAt).GetSafeNormal();
        const FVector P0 = FVector::VectorPlaneProject(FVector::CrossProduct(Space[Index].GetLocation() - Space[Pinky].GetLocation(), F0) * -Sg, F0).GetSafeNormal();
        const FQuat From = FRotationMatrix::MakeFromXZ(F0, P0).ToQuat(), To = FRotationMatrix::MakeFromXZ(Way, FVector::VectorPlaneProject(Palm, Way).GetSafeNormal()).ToQuat();
        Rotate(Hand, FQuat::Slerp(FQuat::Identity, To * From.Inverse(), static_cast<float>(W)));
    }
}

void ADockNPC::SetPole(const FVector& Dir, float Weight, float Lift)
{
    PoleWay = Dir.GetSafeNormal(); PoleW = FMath::Clamp(Weight, 0.f, 1.f); PoleLift = Lift;
    Grip[0] = Grip[1] = PoleW;
}

bool ADockNPC::GetPole(FVector& Middle, FVector& Dir) const
{
    if (!Body || !HasMocap() || PoleW <= 0.f) return false;
    const FVector L = Body->GetBoneLocationByName(TEXT("middle_01_l"), EBoneSpaces::WorldSpace), R = Body->GetBoneLocationByName(TEXT("middle_01_r"), EBoneSpaces::WorldSpace);
    Middle = (L + R) * .5f; Dir = PoleWay;
    return true;
}

void ADockNPC::PosePole(TArray<FTransform>& Space) const
{
    // Both fists on the pole, the left ahead of the right, in front of the belly (PoleLift higher): two-bone arms, as PoseAim.
    const FReferenceSkeleton& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
    const int32 Count = Space.Num();
    TArray<FTransform> Local; Local.SetNum(Count);
    for (int32 B = 0; B < Count; ++B)
    {
        const int32 P = Ref.GetParentIndex(B);
        Local[B] = P >= 0 ? Space[B].GetRelativeTransform(Space[P]) : Space[B];
    }
    const auto Descends = [&](int32 B, int32 From) { for (; B != INDEX_NONE; B = Ref.GetParentIndex(B)) if (B == From) return true; return false; };
    const auto Rotate = [&](int32 Bone, const FQuat& Q)
    {
        Space[Bone].SetRotation(Q * Space[Bone].GetRotation());
        for (int32 B = Bone + 1; B < Count; ++B)
            if (Descends(B, Bone)) Space[B] = Local[B] * Space[Ref.GetParentIndex(B)];
    };
    const FTransform& C = Body->GetComponentTransform();
    const FVector SL = Space[BoneIndex[UpperL]].GetLocation(), SR = Space[BoneIndex[UpperR]].GetLocation();
    const FVector Mid = (SL + SR) * .5f, Across = (SL - SR).GetSafeNormal();
    const FVector Up = C.InverseTransformVectorNoScale(FVector::UpVector), Dir = C.InverseTransformVectorNoScale(PoleWay);
    const FVector Ahead = C.InverseTransformVectorNoScale(GetActorForwardVector());
    const FVector Base = Mid + Ahead * 36.f + Up * (PoleLift - 24.f);
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const int32 Upper = BoneIndex[Of(UpperL, Side)], Lower = BoneIndex[Of(LowerL, Side)], Hand = BoneIndex[Of(HandL, Side)], Middle = BoneIndex[Of(MiddleL, Side)];
        const float Sg = Side ? -1.f : 1.f;
        const FVector S = Space[Upper].GetLocation();
        const float A = static_cast<float>(FVector::Dist(S, Space[Lower].GetLocation())), Bl = static_cast<float>(FVector::Dist(Space[Lower].GetLocation(), Space[Hand].GetLocation()));
        const FVector Knuckles = (-Across * Sg * .8f + Ahead * .55f).GetSafeNormal();
        const FVector GripAt = Base + Dir * (Side ? -16.f : 20.f);
        const FVector Wrist = FMath::Lerp(Space[Hand].GetLocation(), GripAt - Knuckles * 8.f, static_cast<double>(PoleW));
        const FVector To = Wrist - S, Along = To.GetSafeNormal();
        const float D = FMath::Clamp(static_cast<float>(To.Size()), FMath::Abs(A - Bl) + 1.f, A + Bl - .5f);
        const float CosA = FMath::Clamp((A * A + D * D - Bl * Bl) / (2.f * A * D), -1.f, 1.f);
        const FVector Out = FVector::VectorPlaneProject(Across * Sg * .8f - Up, Along).GetSafeNormal();
        const FVector Elbow = S + Along * (A * CosA) + Out * (A * FMath::Sqrt(1.f - CosA * CosA));
        Rotate(Upper, FQuat::FindBetweenNormals((Space[Lower].GetLocation() - S).GetSafeNormal(), (Elbow - S).GetSafeNormal()));
        Rotate(Lower, FQuat::FindBetweenNormals((Space[Hand].GetLocation() - Space[Lower].GetLocation()).GetSafeNormal(), (S + Along * D - Space[Lower].GetLocation()).GetSafeNormal()));
        const FQuat Turn = FQuat::FindBetweenNormals((Space[Middle].GetLocation() - Space[Hand].GetLocation()).GetSafeNormal(), Knuckles);
        Rotate(Hand, FQuat::Slerp(FQuat::Identity, Turn, PoleW));
    }
}
