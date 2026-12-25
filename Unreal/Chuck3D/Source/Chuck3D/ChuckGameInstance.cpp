#include "ChuckGameInstance.h"
#include "ChuckClimbable.h"
#include "TimerManager.h"
#include "UObject/UObjectGlobals.h"

void UChuckGameInstance::Init()
{
    Super::Init();
    Hook = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UChuckGameInstance::FreshTimers);
}

void UChuckGameInstance::Shutdown()
{
    FCoreUObjectDelegates::PreLoadMap.Remove(Hook);
    Super::Shutdown();
}

void UChuckGameInstance::FreshTimers(const FString& Map)
{
    // (before the old level goes: what its actors clear on their way out is simply not there any more)
    delete TimerManager; TimerManager = new FTimerManager(this);
    ResetChuckTraversal();   // (and what he can climb and swing from: the new level registers its own)
    UE_LOG(LogTemp, Display, TEXT("CHUCK_LEVEL_FRESH map=%s"), *Map);
}
