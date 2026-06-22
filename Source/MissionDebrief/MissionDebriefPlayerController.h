#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MissionDebriefPlayerController.generated.h"

UCLASS()
class MISSIONDEBRIEF_API AMissionDebriefPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;

private:
	void AdvanceDebrief();
	void ResetDebrief();
};
