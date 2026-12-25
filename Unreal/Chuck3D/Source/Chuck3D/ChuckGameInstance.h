#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ChuckGameInstance.generated.h"

/**
 * (Claude, 2026-12-25) The desert's blast puts him back on the docks by loading them afresh (DesertBlast.h): the first time this game
 * loads a level twice. Timers belong to the game, not to the level, and nearly every one here is a lambda holding its own world: each
 * level starts with none.
 */
UCLASS()
class CHUCK3D_API UChuckGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;
private:
    void FreshTimers(const FString& Map);
    FDelegateHandle Hook;
};
