#include "MissionDebriefPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AMissionDebriefPawn::AMissionDebriefPawn()
{
	GetCapsuleComponent()->InitCapsuleSize(22.0f, 114.0f);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("DebriefCamera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.0f, 0.0f, 99.0f));
	Camera->bUsePawnControlRotation = true;

	bUseControllerRotationYaw = true;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = 280.0f;
	Movement->BrakingDecelerationWalking = 1600.0f;
	Movement->bOrientRotationToMovement = false;
	Movement->GravityScale = 2.0f;
	Movement->JumpZVelocity = 0.0f;
}

void AMissionDebriefPawn::BeginPlay()
{
	Super::BeginPlay();

	SetActorLocation(FVector(-360.0f, -330.0f, 122.0f), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorRotation(FRotator(0.0f, 38.0f, 0.0f));

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
	}
}

void AMissionDebriefPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AMissionDebriefPawn::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AMissionDebriefPawn::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AMissionDebriefPawn::AddControllerYawInput);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AMissionDebriefPawn::AddControllerPitchInput);
}

void AMissionDebriefPawn::MoveForward(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		AddMovementInput(GetActorForwardVector(), Value);
	}
}

void AMissionDebriefPawn::MoveRight(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		AddMovementInput(GetActorRightVector(), Value);
	}
}
