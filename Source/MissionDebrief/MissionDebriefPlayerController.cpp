#include "MissionDebriefPlayerController.h"

#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "MissionDebriefReviewActor.h"

void AMissionDebriefPlayerController::BeginPlay()
{
	Super::BeginPlay();

	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
	SetControlRotation(FRotator(-2.0f, 38.0f, 0.0f));

	if (APawn* ControlledPawn = GetPawn())
	{
		SetViewTarget(ControlledPawn);
	}
}

void AMissionDebriefPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return;
	}

	for (TActorIterator<AMissionDebriefReviewActor> It(GetWorld()); It; ++It)
	{
		It->SetOperatorLocation(ControlledPawn->GetActorLocation());
		return;
	}
}

void AMissionDebriefPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AMissionDebriefPlayerController::AdvanceDebrief);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AMissionDebriefPlayerController::ResetDebrief);
}

void AMissionDebriefPlayerController::AdvanceDebrief()
{
	for (TActorIterator<AMissionDebriefReviewActor> It(GetWorld()); It; ++It)
	{
		if (APawn* ControlledPawn = GetPawn())
		{
			It->SetOperatorLocation(ControlledPawn->GetActorLocation());
		}

		It->AdvanceReview();
		return;
	}
}

void AMissionDebriefPlayerController::ResetDebrief()
{
	for (TActorIterator<AMissionDebriefReviewActor> It(GetWorld()); It; ++It)
	{
		It->ResetReview();
		return;
	}
}
