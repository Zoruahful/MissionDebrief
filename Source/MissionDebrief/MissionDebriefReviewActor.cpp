#include "MissionDebriefReviewActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr int32 FinalReviewStep = 4;

FString EventTypeLabel(const EMissionScenarioEventType EventType)
{
	switch (EventType)
	{
	case EMissionScenarioEventType::Initialized:
		return TEXT("Initialized");
	case EMissionScenarioEventType::Started:
		return TEXT("Started");
	case EMissionScenarioEventType::ObjectiveCompleted:
		return TEXT("Objective Complete");
	case EMissionScenarioEventType::ObjectiveAdvanced:
		return TEXT("Objective Advanced");
	case EMissionScenarioEventType::Completed:
		return TEXT("Scenario Complete");
	default:
		return TEXT("Runtime Event");
	}
}
}

AMissionDebriefReviewActor::AMissionDebriefReviewActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ScenarioJson = TEXT(R"json({
  "schemaVersion": "msl.scenario.v1",
  "scenarioId": "debrief_review_demo",
  "displayName": "Debrief Review Demo",
  "briefing": "Replay mission runtime events and generate an after-action report.",
  "phases": [
    {
      "phaseId": "phase_insert",
      "displayName": "Insertion",
      "objectives": [
        {
          "objectiveId": "reach_alpha",
          "displayName": "Reach Alpha",
          "type": "ReachLocation",
          "targetTag": "nav.alpha"
        },
        {
          "objectiveId": "hold_position",
          "displayName": "Hold Position",
          "type": "Wait",
          "timeLimitSeconds": 5
        }
      ]
    },
    {
      "phaseId": "phase_extract",
      "displayName": "Extraction",
      "objectives": [
        {
          "objectiveId": "interact_console",
          "displayName": "Extract Report",
          "type": "Interact",
          "targetTag": "console.extract"
        }
      ]
    }
  ]
})json");
}

void AMissionDebriefReviewActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildOutdoorReviewDeck();
}

void AMissionDebriefReviewActor::BeginPlay()
{
	Super::BeginPlay();
	BuildOutdoorReviewDeck();
	InitializeScenarioLog();
	AddFeedEvent(TEXT("Review station online. Mission event log ready."), FLinearColor(0.45f, 0.85f, 1.0f));
}

void AMissionDebriefReviewActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateLabelFacing();
}

void AMissionDebriefReviewActor::AdvanceReview()
{
	if (CurrentReviewStep >= FinalReviewStep)
	{
		AddFeedEvent(TEXT("Debrief already complete. Press R to reset."), FLinearColor(0.72f, 0.82f, 0.88f));
		return;
	}

	++CurrentReviewStep;
	RunReviewStep(CurrentReviewStep);
}

void AMissionDebriefReviewActor::ResetReview()
{
	CurrentReviewStep = -1;
	VisibleEventCount = 0;
	CompletedObjectiveCount = 0;
	WarningCount = 0;
	bReportReady = false;
	ReviewPhase = TEXT("Import");
	ReviewFocus = TEXT("Load Mission Event Log");
	ReportSummary = TEXT("No debrief generated");
	FeedEvents.Reset();
	InitializeScenarioLog();
	AddFeedEvent(TEXT("Debrief review reset."), FLinearColor(0.45f, 0.85f, 1.0f));
	RefreshPrompt();
	RefreshTimelineNodes();
}

void AMissionDebriefReviewActor::InitializeScenarioLog()
{
	ScenarioInstance = NewObject<UMissionScenarioInstance>(this);
	RuntimeEvents.Reset();

	FString Error;
	if (!ScenarioInstance || !ScenarioInstance->InitializeFromJson(ScenarioJson, Error) || !ScenarioInstance->StartScenario(Error))
	{
		AddFeedEvent(Error.IsEmpty() ? TEXT("Mission log initialization failed.") : Error, FLinearColor(1.0f, 0.28f, 0.22f));
		return;
	}

	for (int32 Index = 0; Index < 3 && ScenarioInstance->IsRunning(); ++Index)
	{
		ScenarioInstance->CompleteCurrentObjective(Error);
	}

	RuntimeEvents = ScenarioInstance->GetEventLog();
	RefreshPrompt();
}

void AMissionDebriefReviewActor::BuildOutdoorReviewDeck()
{
	ClearGeneratedScene();

	USkyAtmosphereComponent* SkyAtmosphere = NewObject<USkyAtmosphereComponent>(this, TEXT("DebriefSkyAtmosphere"));
	SkyAtmosphere->SetupAttachment(SceneRoot);
	SkyAtmosphere->RegisterComponent();
	GeneratedComponents.Add(SkyAtmosphere);

	USkyLightComponent* SkyLight = NewObject<USkyLightComponent>(this, TEXT("DebriefSkyLight"));
	SkyLight->SetupAttachment(SceneRoot);
	SkyLight->SetIntensity(1.35f);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->RegisterComponent();
	GeneratedComponents.Add(SkyLight);

	UDirectionalLightComponent* SunLight = NewObject<UDirectionalLightComponent>(this, TEXT("DebriefSunLight"));
	SunLight->SetupAttachment(SceneRoot);
	SunLight->SetRelativeRotation(FRotator(-38.0f, -28.0f, 0.0f));
	SunLight->SetIntensity(4.8f);
	SunLight->SetLightColor(FLinearColor(1.0f, 0.96f, 0.88f));
	SunLight->RegisterComponent();
	GeneratedComponents.Add(SunLight);

	UPointLightComponent* AccentLight = NewObject<UPointLightComponent>(this, TEXT("DebriefAccentLight"));
	AccentLight->SetupAttachment(SceneRoot);
	AccentLight->SetRelativeLocation(FVector(0.0f, -80.0f, 240.0f));
	AccentLight->SetIntensity(1400.0f);
	AccentLight->SetLightColor(FLinearColor(0.28f, 0.9f, 1.0f));
	AccentLight->SetAttenuationRadius(760.0f);
	AccentLight->RegisterComponent();
	GeneratedComponents.Add(AccentLight);

	SpawnCube(FVector(0.0f, 0.0f, -8.0f), FVector(12.0f, 8.0f, 0.08f), FLinearColor(0.74f, 0.78f, 0.72f), TEXT("ReviewPad"));
	SpawnCube(FVector(0.0f, 305.0f, 42.0f), FVector(5.6f, 0.08f, 0.72f), FLinearColor(0.10f, 0.15f, 0.18f), TEXT("ReviewWall"));
	SpawnCube(FVector(0.0f, 285.0f, 156.0f), FVector(4.6f, 0.04f, 0.55f), FLinearColor(0.02f, 0.06f, 0.08f), TEXT("ReportBoard"));
	SpawnCube(FVector(0.0f, -76.0f, 44.0f), FVector(3.6f, 1.25f, 0.16f), FLinearColor(0.10f, 0.15f, 0.17f), TEXT("ReviewTable"));
	SpawnCube(FVector(0.0f, -122.0f, 62.0f), FVector(3.0f, 0.34f, 0.04f), FLinearColor(0.0f, 0.58f, 0.68f), TEXT("TimelineSurface"), false);

	SpawnLabel(TEXT("MISSION DEBRIEF PIPELINE"), FVector(0.0f, 278.0f, 206.0f), 30.0f, FLinearColor(0.12f, 0.92f, 1.0f));
	SpawnLabel(TEXT("IMPORT  TIMELINE  WARNINGS  REPORT"), FVector(0.0f, -130.0f, 82.0f), 15.0f, FLinearColor(1.0f, 0.88f, 0.30f));

	SpawnTimelineNode(FVector(-255.0f, -136.0f, 92.0f), TEXT("IMPORT"), 0);
	SpawnTimelineNode(FVector(-85.0f, -136.0f, 92.0f), TEXT("TIMELINE"), 1);
	SpawnTimelineNode(FVector(85.0f, -136.0f, 92.0f), TEXT("WARN"), 2);
	SpawnTimelineNode(FVector(255.0f, -136.0f, 92.0f), TEXT("REPORT"), 3);
	RefreshTimelineNodes();
}

void AMissionDebriefReviewActor::ClearGeneratedScene()
{
	for (UActorComponent* Component : GeneratedComponents)
	{
		if (Component)
		{
			Component->DestroyComponent();
		}
	}
	GeneratedComponents.Reset();
	TimelineNodes.Reset();
	WorldLabels.Reset();
}

void AMissionDebriefReviewActor::RunReviewStep(int32 StepIndex)
{
	switch (StepIndex)
	{
	case 0:
		ReviewPhase = TEXT("Import");
		ReviewFocus = TEXT("Mission Event Log Imported");
		VisibleEventCount = FMath::Min(2, RuntimeEvents.Num());
		AddFeedEvent(TEXT("Imported mission runtime event log."), FLinearColor(0.45f, 0.85f, 1.0f));
		break;
	case 1:
		ReviewPhase = TEXT("Timeline");
		ReviewFocus = TEXT("Objective Timeline Reconstructed");
		VisibleEventCount = RuntimeEvents.Num();
		CompletedObjectiveCount = 3;
		AddFeedEvent(TEXT("Objective sequence reconstructed from runtime events."), FLinearColor(0.25f, 1.0f, 0.58f));
		break;
	case 2:
		ReviewPhase = TEXT("Warnings");
		ReviewFocus = TEXT("Runtime Warnings Reviewed");
		WarningCount = 1;
		AddFeedEvent(TEXT("Warning classified: hold objective exceeded expected response window."), FLinearColor(1.0f, 0.80f, 0.28f));
		break;
	case 3:
		ReviewPhase = TEXT("Report");
		ReviewFocus = TEXT("Debrief Summary Generated");
		ReportSummary = TEXT("Complete | Objectives 3/3 | Warnings 1 | Outcome: Success");
		bReportReady = true;
		AddFeedEvent(TEXT("After-action debrief report generated."), FLinearColor(0.25f, 1.0f, 0.58f));
		break;
	case 4:
		AddFeedEvent(TEXT("Review complete. Press R to reset."), FLinearColor(0.72f, 0.82f, 0.88f));
		break;
	default:
		break;
	}

	RefreshPrompt();
	RefreshTimelineNodes();
}

void AMissionDebriefReviewActor::AddFeedEvent(const FString& Message, const FLinearColor& Color)
{
	FDebriefFeedEvent Event;
	Event.Message = Message;
	Event.Color = Color;
	FeedEvents.Insert(Event, 0);
	if (FeedEvents.Num() > 7)
	{
		FeedEvents.SetNum(7);
	}
}

void AMissionDebriefReviewActor::RefreshPrompt()
{
	switch (CurrentReviewStep)
	{
	case -1:
		OperatorPrompt = TEXT("Press E to import mission events");
		break;
	case 0:
		OperatorPrompt = TEXT("Press E to reconstruct timeline");
		break;
	case 1:
		OperatorPrompt = TEXT("Press E to review warnings");
		break;
	case 2:
		OperatorPrompt = TEXT("Press E to generate report");
		break;
	default:
		OperatorPrompt = TEXT("Press R to reset debrief");
		break;
	}
}

void AMissionDebriefReviewActor::RefreshTimelineNodes()
{
	for (int32 Index = 0; Index < TimelineNodes.Num(); ++Index)
	{
		if (UStaticMeshComponent* Node = TimelineNodes[Index])
		{
			const bool bComplete = CurrentReviewStep >= Index;
			Node->SetMaterial(0, CreateMaterial(bComplete ? FLinearColor(0.25f, 1.0f, 0.58f) : FLinearColor(0.10f, 0.32f, 0.38f), FString::Printf(TEXT("TimelineNodeMat%d"), Index)));
		}
	}
}

void AMissionDebriefReviewActor::UpdateLabelFacing()
{
	const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!CameraManager)
	{
		return;
	}

	const FVector CameraLocation = CameraManager->GetCameraLocation();
	for (UTextRenderComponent* Label : WorldLabels)
	{
		if (Label)
		{
			Label->SetWorldRotation((CameraLocation - Label->GetComponentLocation()).Rotation());
		}
	}
}

void AMissionDebriefReviewActor::SpawnCube(const FVector& Location, const FVector& Scale, const FLinearColor& Color, const FString& Name, bool bBlock)
{
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, *Name);
	Component->SetupAttachment(SceneRoot);
	Component->RegisterComponent();
	Component->SetRelativeLocation(Location);
	Component->SetRelativeScale3D(Scale);
	Component->SetStaticMesh(LoadBasicMesh(TEXT("/Engine/BasicShapes/Cube.Cube")));
	Component->SetMaterial(0, CreateMaterial(Color, Name + TEXT("Mat")));
	Component->SetCollisionProfileName(bBlock ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	GeneratedComponents.Add(Component);
}

UStaticMeshComponent* AMissionDebriefReviewActor::SpawnTimelineNode(const FVector& Location, const FString& Label, int32 Index)
{
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("TimelineNode%d"), Index));
	Component->SetupAttachment(SceneRoot);
	Component->RegisterComponent();
	Component->SetRelativeLocation(Location);
	Component->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.08f));
	Component->SetStaticMesh(LoadBasicMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Component->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	TimelineNodes.Add(Component);
	GeneratedComponents.Add(Component);
	SpawnLabel(Label, Location + FVector(0.0f, -24.0f, 22.0f), 8.5f, FLinearColor(0.96f, 0.98f, 1.0f));
	return Component;
}

void AMissionDebriefReviewActor::SpawnLabel(const FString& Text, const FVector& Location, float WorldSize, const FLinearColor& Color)
{
	UTextRenderComponent* Component = NewObject<UTextRenderComponent>(this, *FString::Printf(TEXT("Label_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits)));
	Component->SetupAttachment(SceneRoot);
	Component->RegisterComponent();
	Component->SetRelativeLocation(Location);
	Component->SetHorizontalAlignment(EHTA_Center);
	Component->SetVerticalAlignment(EVRTA_TextCenter);
	Component->SetWorldSize(WorldSize);
	Component->SetText(FText::FromString(Text));
	Component->SetTextRenderColor(Color.ToFColor(true));
	Component->SetCastShadow(false);
	WorldLabels.Add(Component);
	GeneratedComponents.Add(Component);
}

UMaterialInterface* AMissionDebriefReviewActor::CreateMaterial(const FLinearColor& Color, const FString& Name)
{
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")), this, *Name);
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
	return Material;
}

UStaticMesh* AMissionDebriefReviewActor::LoadBasicMesh(const TCHAR* Path) const
{
	return LoadObject<UStaticMesh>(nullptr, Path);
}
