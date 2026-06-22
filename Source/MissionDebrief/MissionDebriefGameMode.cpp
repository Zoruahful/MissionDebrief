#include "MissionDebriefGameMode.h"

#include "MissionDebriefHUD.h"
#include "MissionDebriefPawn.h"
#include "MissionDebriefReviewActor.h"
#include "MissionDebriefPlayerController.h"
#include "EngineUtils.h"

AMissionDebriefGameMode::AMissionDebriefGameMode()
{
	DefaultPawnClass = AMissionDebriefPawn::StaticClass();
	PlayerControllerClass = AMissionDebriefPlayerController::StaticClass();
	HUDClass = AMissionDebriefHUD::StaticClass();
}

void AMissionDebriefGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (!GetWorld())
	{
		return;
	}

	for (TActorIterator<AMissionDebriefReviewActor> It(GetWorld()); It; ++It)
	{
		return;
	}

	GetWorld()->SpawnActor<AMissionDebriefReviewActor>(FVector::ZeroVector, FRotator::ZeroRotator);
}
