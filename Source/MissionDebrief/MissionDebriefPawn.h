#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MissionDebriefPawn.generated.h"

class UCameraComponent;

UCLASS()
class MISSIONDEBRIEF_API AMissionDebriefPawn : public ACharacter
{
	GENERATED_BODY()

public:
	AMissionDebriefPawn();

	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Debrief")
	TObjectPtr<UCameraComponent> Camera;

	void MoveForward(float Value);
	void MoveRight(float Value);
};
