#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChultTiefling.generated.h"

class ADockNPC;

/**
 * The lost tiefling (2027-01-02, the user: "add this tiefling NPC in Chult ... add the tiefling in the dead end, his character is
 * lost and milling about with lost body language, I'll provide lines later"; the picture: References/Chult/tiefling.png).
 * Where the old stone road runs out behind the landing he wanders from one spot to another, stops half way and turns back, looks
 * about with a hand over his eyes, strokes his beard, gives it up with both hands out. When Chuck comes close he stops and looks at him.
 * He says nothing until the user gives his lines: put them in Lines (and SetupVoice) where he is spawned.
 */
UCLASS()
class AChultTiefling : public AActor
{
    GENERATED_BODY()
public:
    AChultTiefling();
    virtual void Tick(float DeltaSeconds) override;
    static void Spawn(UWorld* World);
    ADockNPC* GetHim() const { return Him.Get(); }
    FVector GetHome() const { return Home; }
    struct FTold { int32 Walks = 0, TurnedBack = 0, Looks = 0, Shades = 0, Chins = 0, Shrugs = 0, Meets = 0, Blocked = 0; float Farthest = 0.f; };
    const FTold& GetTold() const { return Told; }
private:
    enum class EBeat : uint8 { Walk, Look, Shade, Chin, Shrug, Meet };
    bool Place();
    void Begin(EBeat Next);
    void Choose();
    TWeakObjectPtr<ADockNPC> Him;
    TArray<FVector> Spots;   // where he can stand (feet, world), and which he is at or going to
    int32 At = 0, To = 0;
    FVector Home = FVector::ZeroVector, Aim = FVector::ZeroVector;
    EBeat Beat = EBeat::Look, Before = EBeat::Look;
    float Clock = 0.f, Length = 2.f, TurnBackAt = -1.f, Speed = 70.f, MeetRest = 0.f, Waited = 0.f;
    bool bBack = false;
    TArray<EBeat> Bag;   // each of the four things he does standing, once before any comes again
    FRandomStream R{20270102};
    FTold Told;
};

// -ChuckTieflingTest: he is there, on the ground, keeps to the dead end, wanders and does all he does; frames with -ChuckTieflingCapture.
void StartChultTieflingReview(UWorld* World);
