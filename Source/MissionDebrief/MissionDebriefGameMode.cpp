#include "MissionDebriefGameMode.h"

#include "MissionDebriefHUD.h"
#include "MissionDebriefPawn.h"
#include "MissionDebriefReviewActor.h"
#include "MissionDebriefPlayerController.h"

AMissionDebriefGameMode::AMissionDebriefGameMode()
{
	DefaultPawnClass = AMissionDebriefPawn::StaticClass();
	PlayerControllerClass = AMissionDebriefPlayerController::StaticClass();
	HUDClass = AMissionDebriefHUD::StaticClass();
}

void AMissionDebriefGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (GetWorld())
	{
		GetWorld()->SpawnActor<AMissionDebriefReviewActor>(FVector::ZeroVector, FRotator::ZeroRotator);
	}
}
