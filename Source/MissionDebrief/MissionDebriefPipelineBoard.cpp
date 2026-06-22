#include "MissionDebriefPipelineBoard.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

AMissionDebriefPipelineBoard::AMissionDebriefPipelineBoard()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Backplate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Backplate"));
	Backplate->SetupAttachment(SceneRoot);

	EventPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EventPanel"));
	EventPanel->SetupAttachment(SceneRoot);

	TimelinePanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TimelinePanel"));
	TimelinePanel->SetupAttachment(SceneRoot);

	WarningPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WarningPanel"));
	WarningPanel->SetupAttachment(SceneRoot);

	ReportPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReportPanel"));
	ReportPanel->SetupAttachment(SceneRoot);

	TitleText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TitleText"));
	TitleText->SetupAttachment(SceneRoot);

	EventText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("EventText"));
	EventText->SetupAttachment(SceneRoot);

	TimelineText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TimelineText"));
	TimelineText->SetupAttachment(SceneRoot);

	WarningText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("WarningText"));
	WarningText->SetupAttachment(SceneRoot);

	ReportText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ReportText"));
	ReportText->SetupAttachment(SceneRoot);
}

void AMissionDebriefPipelineBoard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	SetupPanel(Backplate, FVector::ZeroVector, FVector(7.2f, 0.07f, 1.25f), FLinearColor(0.025f, 0.055f, 0.065f), TEXT("BoardBackplate"));
	SetupPanel(EventPanel, FVector(-280.0f, -9.0f, 8.0f), FVector(1.55f, 0.035f, 0.76f), FLinearColor(0.08f, 0.18f, 0.21f), TEXT("EventPanel"));
	SetupPanel(TimelinePanel, FVector(-92.0f, -9.0f, 8.0f), FVector(1.55f, 0.035f, 0.76f), FLinearColor(0.08f, 0.18f, 0.21f), TEXT("TimelinePanel"));
	SetupPanel(WarningPanel, FVector(96.0f, -9.0f, 8.0f), FVector(1.55f, 0.035f, 0.76f), FLinearColor(0.13f, 0.11f, 0.05f), TEXT("WarningPanel"));
	SetupPanel(ReportPanel, FVector(284.0f, -9.0f, 8.0f), FVector(1.55f, 0.035f, 0.76f), FLinearColor(0.07f, 0.16f, 0.11f), TEXT("ReportPanel"));

	BoardLabels.Reset();
	SetupText(TitleText, FVector(0.0f, -20.0f, 92.0f), 18.0f, FLinearColor(0.12f, 0.92f, 1.0f), TEXT("RAW EVENTS  ->  DEBRIEF ANALYSIS  ->  REPORT"));
	SetupText(EventText, FVector(-280.0f, -20.0f, 36.0f), 8.2f, FLinearColor(0.90f, 0.96f, 0.98f), TEXT("Runtime Events\nWaiting for import"));
	SetupText(TimelineText, FVector(-92.0f, -20.0f, 36.0f), 8.2f, FLinearColor(0.90f, 0.96f, 0.98f), TEXT("Timeline\nPending"));
	SetupText(WarningText, FVector(96.0f, -20.0f, 36.0f), 8.2f, FLinearColor(1.0f, 0.84f, 0.30f), TEXT("Warning Review\nPending"));
	SetupText(ReportText, FVector(284.0f, -20.0f, 36.0f), 8.2f, FLinearColor(0.90f, 0.96f, 0.98f), TEXT("Generated Report\nPending"));
}

void AMissionDebriefPipelineBoard::SetPipelineState(int32 CurrentStep, int32 VisibleEventCount, int32 WarningCount, bool bReportReady, const FString& ReportSummary)
{
	RefreshText(CurrentStep, VisibleEventCount, WarningCount, bReportReady, ReportSummary);

	// Panel colors mirror the review state so the board can be understood at a glance.
	ApplyMaterial(EventPanel, CurrentStep >= 0 ? FLinearColor(0.06f, 0.36f, 0.43f) : FLinearColor(0.08f, 0.18f, 0.21f), TEXT("EventPanelStateMat"));
	ApplyMaterial(TimelinePanel, CurrentStep >= 1 ? FLinearColor(0.06f, 0.36f, 0.43f) : FLinearColor(0.08f, 0.18f, 0.21f), TEXT("TimelinePanelStateMat"));
	ApplyMaterial(WarningPanel, WarningCount > 0 ? FLinearColor(0.38f, 0.26f, 0.05f) : FLinearColor(0.13f, 0.11f, 0.05f), TEXT("WarningPanelStateMat"));
	ApplyMaterial(ReportPanel, bReportReady ? FLinearColor(0.07f, 0.34f, 0.18f) : FLinearColor(0.07f, 0.16f, 0.11f), TEXT("ReportPanelStateMat"));
}

void AMissionDebriefPipelineBoard::FaceLabelsToward(const FVector& CameraLocation)
{
	for (UTextRenderComponent* Label : BoardLabels)
	{
		if (Label)
		{
			Label->SetWorldRotation((CameraLocation - Label->GetComponentLocation()).Rotation());
		}
	}
}

void AMissionDebriefPipelineBoard::RefreshText(int32 CurrentStep, int32 VisibleEventCount, int32 WarningCount, bool bReportReady, const FString& ReportSummary)
{
	const FString EventCopy = CurrentStep >= 0
		? FString::Printf(TEXT("Runtime Events\n%d events imported\nStart received\nObjectives updated"), VisibleEventCount)
		: TEXT("Runtime Events\nWaiting for import");

	const FString TimelineCopy = CurrentStep >= 1
		? TEXT("Timeline\n1 Reach Alpha\n2 Hold Position\n3 Extract Report")
		: TEXT("Timeline\nPending reconstruction");

	const FString WarningCopy = WarningCount > 0
		? TEXT("Warning Review\nResponse delay detected\nHold Position flagged")
		: TEXT("Warning Review\nNo warning classified");

	const FString ReportCopy = bReportReady
		? FString::Printf(TEXT("Generated Report\n%s"), *ReportSummary.Replace(TEXT(" | "), TEXT("\n")))
		: TEXT("Generated Report\nPending");

	EventText->SetText(FText::FromString(EventCopy));
	TimelineText->SetText(FText::FromString(TimelineCopy));
	WarningText->SetText(FText::FromString(WarningCopy));
	ReportText->SetText(FText::FromString(ReportCopy));
}

void AMissionDebriefPipelineBoard::SetupPanel(UStaticMeshComponent* Component, const FVector& Location, const FVector& Scale, const FLinearColor& Color, const FString& Name) const
{
	if (!Component)
	{
		return;
	}

	Component->SetStaticMesh(LoadBasicMesh(TEXT("/Engine/BasicShapes/Cube.Cube")));
	Component->SetRelativeLocation(Location);
	Component->SetRelativeScale3D(Scale);
	Component->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	ApplyMaterial(Component, Color, Name + TEXT("Mat"));
}

void AMissionDebriefPipelineBoard::SetupText(UTextRenderComponent* Component, const FVector& Location, float WorldSize, const FLinearColor& Color, const FString& Text)
{
	if (!Component)
	{
		return;
	}

	Component->SetRelativeLocation(Location);
	Component->SetHorizontalAlignment(EHTA_Center);
	Component->SetVerticalAlignment(EVRTA_TextCenter);
	Component->SetWorldSize(WorldSize);
	Component->SetText(FText::FromString(Text));
	Component->SetTextRenderColor(Color.ToFColor(true));
	Component->SetCastShadow(false);
	BoardLabels.Add(Component);
}

void AMissionDebriefPipelineBoard::ApplyMaterial(UStaticMeshComponent* Component, const FLinearColor& Color, const FString& Name) const
{
	if (Component)
	{
		Component->SetMaterial(0, CreateMaterial(Color, Name));
	}
}

UMaterialInterface* AMissionDebriefPipelineBoard::CreateMaterial(const FLinearColor& Color, const FString& Name) const
{
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")), GetTransientPackage(), *Name);
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
	return Material;
}

UStaticMesh* AMissionDebriefPipelineBoard::LoadBasicMesh(const TCHAR* Path) const
{
	return LoadObject<UStaticMesh>(nullptr, Path);
}
