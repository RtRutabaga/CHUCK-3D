#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SkeletalMeshComponent.h"
#include "FeyTrio.generated.h"

class UBoxComponent;
class UGroomComponent;
class UAudioComponent;
class AChuckCharacter;
class UAnimSequence;

/** A kit human playing a clip who can speak over it: after each pose his jaw is opened by JawOpen (deg) and his head turned
 *  toward LookAt (world) by LookWeight, at most MaxLook. */
UCLASS()
class CHUCK3D_API UFeyTalkerMesh : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    void Ready();                       // once its mesh is set
    virtual void FinalizeBoneTransform() override;
    float JawOpen = 0.f, LookWeight = 0.f, Nod = 0.f, MaxLook = 38.f;
    FVector LookAt = FVector::ZeroVector, FaceWay = FVector::ForwardVector;
    bool HasJaw() const { return Jaw != INDEX_NONE && Head != INDEX_NONE; }
    /** (2026-12-30) How he carries himself as he talks: this clip at TalkTime laid over the loop by TalkWeight, all but his Root and
     *  the horse's bones (h_*); his head's part of it goes on top of the look. All of him first moved by Shift (what carries him has moved). */
    UPROPERTY() UAnimSequence* TalkClip = nullptr;
    float TalkTime = 0.f, TalkWeight = 0.f;
    FTransform Shift = FTransform::Identity;
    FTransform ChestShift = FTransform::Identity;   // how the clip has moved his own chest (spine_03) from the loop's, for who rides on him
private:
    void LayTalk(TArray<FTransform>& S);
    TArray<int32> ToSkeleton; int32 Chest = INDEX_NONE; TArray<bool> Kept;
    int32 Head = INDEX_NONE, Jaw = INDEX_NONE;
    TArray<int32> Under;                // the head's own and all below it
    FQuat HeadRest = FQuat::Identity; FVector Front = FVector::ForwardVector;
};

/**
 * The Crossroads trio (Claude, 2026-11-23; the user, with References/Feywild/crossroads-trio.png: "create these guys and
 * have them mill around next to the giant tree in crossroads (I'll give the dialogue later)"): a centaur carrying a
 * laughing satyr on his back, a scowling old gnome on the satyr's shoulders pointing the way. Tools/build_fey_trio.py
 * made them, Tools/build_fey_trio_anims.py their one loop (AS_<Name>_Mill, 60 s), played here together in lockstep from
 * one clock: the centaur's Root bone carries all three round a circle 4 m across (stand, walk half round, stand, walk
 * back, stand), so the actor stays where it was put. All three meshes share one place, raised by the centaur's lift (his
 * hooves are that far below the human's floor in the build). A box follows the centaur's body so he cannot be walked
 * through; their strand hair rides on their heads (ChuckGroom). Spawned by AFeyLife with the Crossroads, gone with it.
 * (2026-12-29) The user's three recordings: talked to, they play the first, then the second, the third, and from then on the
 * second and third by turns; each one's mouth moves on his own words, and they look at whoever is speaking. Chuck keeps his feet.
 * (2026-12-30) They talk with their whole bodies: a clip each for each recording (AS_<Name>_Talk<0..2>, Tools/build_fey_trio_talk.py),
 * its gestures timed to the words, and the centaur stands still for it (walking, he finishes his half round first).
 */
UCLASS()
class CHUCK3D_API AFeyTrio : public AActor
{
    GENERATED_BODY()
public:
    AFeyTrio();
    virtual void Tick(float DeltaSeconds) override;
    /** The trio standing at World (on the ground), the start of its loop heading Yaw. */
    static AFeyTrio* Spawn(UWorld* World, const FVector& Ground, float Yaw);
    static constexpr float Lift = 42.2f;      // cm: the centaur's hooves below the human's floor (manifest lift_cm; 2026-11-26: his torso set lower)
    static constexpr float Loop = 60.f;       // the clip's length (s)
    /** Tests: where the centaur's body is now (world), and how many parts loaded. */
    FVector GetBodyAt() const;
    int32 GetLoaded() const { return Loaded; }
    /** How many of the trio's meshes and clips are not in this build (counted into the Feywild map's missing, so a package
     *  cooked without /Game/Characters/FeyTrio fails its verification; 2026-11-24, the user found them gone). */
    static int32 CountMissing();
    /** Whether Chuck may talk to them now: near the centaur, turned toward them, and none of them speaking. */
    bool CanTalk(const AChuckCharacter* Chuck) const;
    static AFeyTrio* Reachable(const UWorld* World, const AChuckCharacter* Chuck);
    void Talk(const AChuckCharacter* Chuck);
    bool IsSpeaking() const { return Voice >= 0; }
    /** What is being said now, near enough to be heard, for the HUD's subtitles and the music's ducking. */
    static bool GetSubtitle(const FVector& Listener, FString& Speaker, FString& Text);
    static bool IsHeard(const FVector& Listener);
    /** Tests: the recording playing (0 to 2; -1 none), how far into it, whose turn it is (0 centaur, 1 satyr, 2 gnome; -1), and how wide each jaw has been. */
    int32 GetTake() const { return Voice >= 0 ? Take : -1; }
    float GetVoiceTime() const { return VoiceAt; }
    UFeyTalkerMesh* GetPart(int32 Who) const { return Parts[Who]; }
    FVector GetFaceWay(int32 Who) const { return Parts[Who]->FaceWay; }   // which way his face is turned (world)
    int32 GetTurn() const { return Turn; }
    float GetTalkWeight() const { return TalkWeight; }
    bool IsWalking() const;
    FRotator GetHeading() const;
    /** Where one of them has a hand now, from that shoulder, in his own heading (cm: ahead, to his left, up). */
    FVector GetHand(int32 Who, bool bLeft) const;
    float GetWidest(int32 Who) const { return Widest[Who]; }
    int32 GetJaws() const { int32 N = 0; for (const auto* P : Parts) N += P->HasJaw(); return N; }
    void SkipTo(float Seconds);
    /** Stills: hold the loop at this time (s); < 0 runs. */
    static float HoldAt;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() TArray<UFeyTalkerMesh*> Parts;
    UPROPERTY() UAudioComponent* Speech = nullptr;
    UPROPERTY() TArray<UGroomComponent*> Grooms;
    UPROPERTY() UBoxComponent* Body = nullptr;
    UPROPERTY() TArray<UAnimSequence*> Talks;   // three takes of three
    float Clock = Loop, Rate = 1.f, TalkWeight = 0.f; bool bBack = false;
    void Gesture(float Dt);
    int32 Loaded = 0, Voice = -1, Take = 0, Turn = -1, LastTurn = -1;
    float VoiceAt = 0.f, Widest[3] = {0.f, 0.f, 0.f};
    void Speak(float Dt);
};
