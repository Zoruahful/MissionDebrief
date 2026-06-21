#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MissionDebriefGameMode.generated.h"

UCLASS()
class MISSIONDEBRIEF_API AMissionDebriefGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMissionDebriefGameMode();

	virtual void BeginPlay() override;
};
