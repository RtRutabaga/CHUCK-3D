#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DockEnding.generated.h"
class AChuckCharacter; class ADockNPC; class AHUD; class UCanvas;

/**
 * The end (Claude, 2026-12-28), as the 2D game's (its scenes ending_scene.py and credits_scene.py): once Bobert has had his say
 * the alley goes slowly dark; the cast rolls up over the places they were met, to the 2D game's credits track; then the two of
 * them in the alley, the numbers, THE END. Holding F runs it faster, Esc leaves it. Unlike the 2D game he is then back in the
 * alley, free to go where he likes (the user, 2026-12-28), and there is no cat.
 */
UCLASS()
class CHUCK3D_API ADockEnding : public AActor
{
    GENERATED_BODY()
public:
    ADockEnding();
    static void Begin(AChuckCharacter* Chuck, ADockNPC* Bobert);
    /** Everything it puts on the screen; false when it isn't playing. Called by the HUD. */
    static bool Draw(AHUD* Hud, UCanvas* Canvas);
    static ADockEnding* Playing();
    virtual void Tick(float DeltaSeconds) override;
    enum class EPage : uint8 { Dark, Cast, Pair, Numbers, TheEnd, Back };
    EPage GetPage() const { return Page; }
    /** How often he has died since this game began (kept in the save), for the numbers. */
    static int32 Deaths;
    /** (2026-12-30) The three chests with a golden carton in them that he has opened (kept in the save): all of them, and Bobert has
     *  more to say. */
    enum EChest : int32 { ShipChest = 1, HagChest = 2, DesertChest = 4, AllChests = 7 };
    static int32 Chests;
    static void Opened(EChest Which);
private:
    void Turn(EPage To);
    void Pose(float Dt);
    void Finish();
    void Paint(UCanvas* Canvas);
    float Roll() const;                     // how long the cast takes: the track's length less the pages after it
    TWeakObjectPtr<AChuckCharacter> Chuck; TWeakObjectPtr<ADockNPC> Bobert;
    UPROPERTY() TObjectPtr<class ACameraActor> Camera;
    UPROPERTY() TObjectPtr<class UAudioComponent> Song;
    UPROPERTY() TArray<TObjectPtr<class UTexture2D>> Places;
    UPROPERTY() TObjectPtr<class UFont> Face;
    EPage Page = EPage::Dark; float Clock = 0.f, Smoke = 0.f, Length = 97.f, Switched = -9.f; int32 Now = 0, Was = 0; bool bLeft = false;
    FVector Home = FVector::ZeroVector; float HomeYaw = 0.f;
};
/** -ChuckEndingTest: talks to Bobert, watches the whole ending through, and walks away from it. */
void StartDockEndingTest(UWorld* World);
void StartMouthAudit(UWorld* World);   // -ChuckMouthAudit (MouthAudit.cpp)
void StartEntityPoses(UWorld* World);   // -ChuckEntityPoses (EntityPoses.cpp)
