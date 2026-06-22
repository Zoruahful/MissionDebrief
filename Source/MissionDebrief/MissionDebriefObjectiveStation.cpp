#include "MissionDebriefObjectiveStation.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

AMissionDebriefObjectiveStation::AMissionDebriefObjectiveStation()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BaseDisc = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseDisc"));
	BaseDisc->SetupAttachment(SceneRoot);

	SignalBeacon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignalBeacon"));
	SignalBeacon->SetupAttachment(SceneRoot);

	ConsoleBlock = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ConsoleBlock"));
	ConsoleBlock->SetupAttachment(SceneRoot);

	EvidencePillarA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EvidencePillarA"));
	EvidencePillarA->SetupAttachment(SceneRoot);

	EvidencePillarB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EvidencePillarB"));
	EvidencePillarB->SetupAttachment(SceneRoot);

	ReportCardA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReportCardA"));
	ReportCardA->SetupAttachment(SceneRoot);

	ReportCardB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReportCardB"));
	ReportCardB->SetupAttachment(SceneRoot);

	ReportCardC = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReportCardC"));
	ReportCardC->SetupAttachment(SceneRoot);

	StationText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StationText"));
	StationText->SetupAttachment(SceneRoot);

	ActionText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ActionText"));
	ActionText->SetupAttachment(SceneRoot);
}

void AMissionDebriefObjectiveStation::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	SetupMesh(BaseDisc, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	BaseDisc->SetRelativeLocation(FVector::ZeroVector);
	BaseDisc->SetRelativeScale3D(FVector(1.08f, 1.08f, 0.08f));
	BaseDisc->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	SetupMesh(SignalBeacon, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	SignalBeacon->SetRelativeLocation(FVector(0.0f, 0.0f, 76.0f));
	SignalBeacon->SetRelativeScale3D(FVector(0.38f));
	SignalBeacon->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	SetupMesh(ConsoleBlock, TEXT("/Engine/BasicShapes/Cube.Cube"));
	ConsoleBlock->SetRelativeLocation(FVector(0.0f, -52.0f, 36.0f));
	ConsoleBlock->SetRelativeScale3D(FVector(0.48f, 0.18f, 0.42f));
	ConsoleBlock->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	SetupMesh(EvidencePillarA, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	EvidencePillarA->SetRelativeLocation(FVector(-44.0f, 42.0f, 44.0f));
	EvidencePillarA->SetRelativeScale3D(FVector(0.18f, 0.18f, 0.82f));
	EvidencePillarA->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	SetupMesh(EvidencePillarB, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	EvidencePillarB->SetRelativeLocation(FVector(44.0f, 42.0f, 62.0f));
	EvidencePillarB->SetRelativeScale3D(FVector(0.18f, 0.18f, 1.16f));
	EvidencePillarB->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	SetupMesh(ReportCardA, TEXT("/Engine/BasicShapes/Cube.Cube"));
	ReportCardA->SetRelativeLocation(FVector(-58.0f, 38.0f, 48.0f));
	ReportCardA->SetRelativeScale3D(FVector(0.58f, 0.04f, 0.22f));
	ReportCardA->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	SetupMesh(ReportCardB, TEXT("/Engine/BasicShapes/Cube.Cube"));
	ReportCardB->SetRelativeLocation(FVector(0.0f, 38.0f, 80.0f));
	ReportCardB->SetRelativeScale3D(FVector(0.66f, 0.04f, 0.22f));
	ReportCardB->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	SetupMesh(ReportCardC, TEXT("/Engine/BasicShapes/Cube.Cube"));
	ReportCardC->SetRelativeLocation(FVector(58.0f, 38.0f, 112.0f));
	ReportCardC->SetRelativeScale3D(FVector(0.58f, 0.04f, 0.22f));
	ReportCardC->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	StationText->SetRelativeLocation(FVector(0.0f, -78.0f, 122.0f));
	StationText->SetHorizontalAlignment(EHTA_Center);
	StationText->SetVerticalAlignment(EVRTA_TextCenter);
	StationText->SetWorldSize(15.0f);
	StationText->SetTextRenderColor(FColor::White);
	StationText->SetCastShadow(false);

	ActionText->SetRelativeLocation(FVector(0.0f, -78.0f, 98.0f));
	ActionText->SetHorizontalAlignment(EHTA_Center);
	ActionText->SetVerticalAlignment(EVRTA_TextCenter);
	ActionText->SetWorldSize(10.0f);
	ActionText->SetTextRenderColor(FColor::White);
	ActionText->SetCastShadow(false);

	RefreshVisualState();
}

void AMissionDebriefObjectiveStation::ConfigureStation(int32 InStationIndex, const FString& InStationLabel, const FString& InActionLabel)
{
	StationIndex = InStationIndex;
	StationLabel = InStationLabel;
	ActionLabel = InActionLabel;
	RefreshVisualState();
}

void AMissionDebriefObjectiveStation::SetStationState(bool bInCompleted, bool bInActive, bool bInOperatorInRange)
{
	bCompleted = bInCompleted;
	bActive = bInActive;
	bOperatorInRange = bInOperatorInRange;
	RefreshVisualState();
}

void AMissionDebriefObjectiveStation::FaceLabelsToward(const FVector& CameraLocation)
{
	if (StationText)
	{
		StationText->SetWorldRotation((CameraLocation - StationText->GetComponentLocation()).Rotation());
	}

	if (ActionText)
	{
		ActionText->SetWorldRotation((CameraLocation - ActionText->GetComponentLocation()).Rotation());
	}
}

FVector AMissionDebriefObjectiveStation::GetInteractionLocation() const
{
	return GetActorLocation();
}

void AMissionDebriefObjectiveStation::RefreshVisualState()
{
	const FLinearColor PendingColor(0.16f, 0.38f, 0.44f);
	const FLinearColor ActiveColor = bOperatorInRange ? FLinearColor(0.20f, 0.95f, 0.46f) : FLinearColor(1.0f, 0.78f, 0.24f);
	const FLinearColor CompleteColor(0.10f, 0.74f, 0.56f);
	const FLinearColor StationColor = bCompleted ? CompleteColor : (bActive ? ActiveColor : PendingColor);

	// Pending, active, in-range, and completed states are visible before the UI is read.
	ApplyMaterial(BaseDisc, StationColor, FString::Printf(TEXT("StationBaseMat%d"), StationIndex));
	ApplyMaterial(SignalBeacon, StationColor, FString::Printf(TEXT("StationBeaconMat%d"), StationIndex));
	ApplyMaterial(ConsoleBlock, bActive ? FLinearColor(0.08f, 0.16f, 0.18f) : FLinearColor(0.10f, 0.13f, 0.14f), FString::Printf(TEXT("StationConsoleMat%d"), StationIndex));

	if (StationText)
	{
		StationText->SetText(FText::FromString(StationLabel));
		StationText->SetTextRenderColor((bActive ? FLinearColor(1.0f, 0.88f, 0.32f) : FLinearColor(0.92f, 0.96f, 0.96f)).ToFColor(true));
	}

	if (ActionText)
	{
		const FString RangeCopy = bCompleted ? TEXT("Complete") : (bActive ? (bOperatorInRange ? TEXT("Press E") : TEXT("Move here")) : ActionLabel);
		ActionText->SetText(FText::FromString(RangeCopy));
		ActionText->SetTextRenderColor((bActive ? ActiveColor : FLinearColor(0.72f, 0.82f, 0.86f)).ToFColor(true));
	}

	const bool bWarningStation = StationIndex == 2;
	const bool bReportStation = StationIndex == 3;

	// Only the relevant station reveals warning evidence or report cards during the sequence.
	EvidencePillarA->SetVisibility(bWarningStation && (bActive || bCompleted));
	EvidencePillarB->SetVisibility(bWarningStation && bCompleted);
	ApplyMaterial(EvidencePillarA, FLinearColor(1.0f, 0.72f, 0.22f), TEXT("EvidencePillarAMat"));
	ApplyMaterial(EvidencePillarB, FLinearColor(1.0f, 0.86f, 0.34f), TEXT("EvidencePillarBMat"));

	ReportCardA->SetVisibility(bReportStation && (bActive || bCompleted));
	ReportCardB->SetVisibility(bReportStation && bCompleted);
	ReportCardC->SetVisibility(bReportStation && bCompleted);
	ApplyMaterial(ReportCardA, FLinearColor(0.18f, 0.72f, 0.86f), TEXT("ReportCardAMat"));
	ApplyMaterial(ReportCardB, FLinearColor(0.20f, 0.95f, 0.46f), TEXT("ReportCardBMat"));
	ApplyMaterial(ReportCardC, FLinearColor(0.92f, 0.96f, 0.96f), TEXT("ReportCardCMat"));
}

void AMissionDebriefObjectiveStation::SetupMesh(UStaticMeshComponent* Component, const TCHAR* MeshPath) const
{
	if (!Component)
	{
		return;
	}

	Component->SetStaticMesh(LoadBasicMesh(MeshPath));
}

void AMissionDebriefObjectiveStation::ApplyMaterial(UStaticMeshComponent* Component, const FLinearColor& Color, const FString& Name) const
{
	if (Component)
	{
		Component->SetMaterial(0, CreateMaterial(Color, Name));
	}
}

UMaterialInterface* AMissionDebriefObjectiveStation::CreateMaterial(const FLinearColor& Color, const FString& Name) const
{
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")), GetTransientPackage(), *Name);
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
	return Material;
}

UStaticMesh* AMissionDebriefObjectiveStation::LoadBasicMesh(const TCHAR* Path) const
{
	return LoadObject<UStaticMesh>(nullptr, Path);
}
