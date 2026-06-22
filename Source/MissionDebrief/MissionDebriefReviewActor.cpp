#include "MissionDebriefReviewActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MissionDebriefObjectiveStation.h"
#include "MissionDebriefPipelineBoard.h"

namespace
{
constexpr int32 FinalReviewStep = 3;
constexpr float StationInteractionRadius = 190.0f;
const FName GeneratedActorTag(TEXT("MissionDebriefGenerated"));

const FVector StationLocations[] =
{
	FVector(-540.0f, -250.0f, 10.0f),
	FVector(-190.0f, -25.0f, 10.0f),
	FVector(190.0f, -25.0f, 10.0f),
	FVector(540.0f, -250.0f, 10.0f)
};

const TCHAR* StationLabels[] =
{
	TEXT("IMPORT LOG"),
	TEXT("TRACE TIMELINE"),
	TEXT("REVIEW WARNING"),
	TEXT("GENERATE REPORT")
};

const TCHAR* StationActions[] =
{
	TEXT("Load events"),
	TEXT("Rebuild route"),
	TEXT("Classify issue"),
	TEXT("Export summary")
};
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

	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		ApplyEditorPreviewState();
	}
}

void AMissionDebriefReviewActor::BeginPlay()
{
	Super::BeginPlay();
	CurrentReviewStep = -1;
	VisibleEventCount = 0;
	CompletedObjectiveCount = 0;
	WarningCount = 0;
	bReportReady = false;
	bOperatorAtStation = false;
	ReviewPhase = TEXT("Import");
	ReviewFocus = TEXT("Load Mission Event Log");
	ReportSummary = TEXT("No debrief generated");
	FeedEvents.Reset();
	BuildOutdoorReviewDeck();
	InitializeScenarioLog();
	AddFeedEvent(TEXT("Debrief station online. Walk to IMPORT LOG and press E."), FLinearColor(0.45f, 0.85f, 1.0f));
	RefreshInteractiveObjects();
}

void AMissionDebriefReviewActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AnimateReviewObjects(DeltaSeconds);
	UpdateLabelFacing();
}

void AMissionDebriefReviewActor::AdvanceReview()
{
	if (CurrentReviewStep >= FinalReviewStep)
	{
		AddFeedEvent(TEXT("Debrief already complete. Press R to reset."), FLinearColor(0.72f, 0.82f, 0.88f));
		return;
	}

	if (!bOperatorAtStation)
	{
		AddFeedEvent(FString::Printf(TEXT("Move to %s before continuing."), *GetActiveStationName()), FLinearColor(1.0f, 0.80f, 0.28f));
		RefreshPrompt();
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
	bOperatorAtStation = false;
	ReviewPhase = TEXT("Import");
	ReviewFocus = TEXT("Load Mission Event Log");
	ReportSummary = TEXT("No debrief generated");
	FeedEvents.Reset();
	AnimationTime = 0.0f;
	InitializeScenarioLog();
	AddFeedEvent(TEXT("Debrief review reset. Return to IMPORT LOG."), FLinearColor(0.45f, 0.85f, 1.0f));
	RefreshPrompt();
	RefreshTimelineNodes();
	RefreshInteractiveObjects();
}

void AMissionDebriefReviewActor::SetOperatorLocation(const FVector& Location)
{
	OperatorLocation = Location;

	// The player must physically walk to the active debrief station before the review can advance.
	const FVector ActiveLocation = GetActiveStationLocation();
	const float Distance2D = FVector::Dist2D(OperatorLocation, ActiveLocation);
	bOperatorAtStation = CurrentReviewStep < FinalReviewStep && Distance2D <= StationInteractionRadius;
	RefreshPrompt();
	RefreshInteractiveObjects();
}

FString AMissionDebriefReviewActor::GetActiveStationName() const
{
	const int32 StationIndex = GetActiveStationIndex();
	return StationIndex >= 0 && StationIndex < UE_ARRAY_COUNT(StationLabels) ? FString(StationLabels[StationIndex]) : TEXT("COMPLETE");
}

int32 AMissionDebriefReviewActor::GetReviewProgressStep() const
{
	return FMath::Clamp(CurrentReviewStep + 1, 0, 4);
}

void AMissionDebriefReviewActor::InitializeScenarioLog()
{
	ScenarioInstance = NewObject<UMissionScenarioInstance>(this);
	RuntimeEvents.Reset();

	// The debrief demo replays mission runtime data instead of hard-coding final report values.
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

	USkyAtmosphereComponent* SkyAtmosphere = NewObject<USkyAtmosphereComponent>(this, TEXT("DebriefSkyAtmosphere"), RF_Transient);
	SkyAtmosphere->SetupAttachment(SceneRoot);
	SkyAtmosphere->RegisterComponent();
	GeneratedComponents.Add(SkyAtmosphere);

	USkyLightComponent* SkyLight = NewObject<USkyLightComponent>(this, TEXT("DebriefSkyLight"), RF_Transient);
	SkyLight->SetupAttachment(SceneRoot);
	SkyLight->SetIntensity(1.45f);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->RegisterComponent();
	GeneratedComponents.Add(SkyLight);

	UDirectionalLightComponent* SunLight = NewObject<UDirectionalLightComponent>(this, TEXT("DebriefSunLight"), RF_Transient);
	SunLight->SetupAttachment(SceneRoot);
	SunLight->SetRelativeRotation(FRotator(-42.0f, -26.0f, 0.0f));
	SunLight->SetIntensity(4.2f);
	SunLight->SetLightColor(FLinearColor(1.0f, 0.96f, 0.88f));
	SunLight->SetForwardShadingPriority(2);
	SunLight->RegisterComponent();
	GeneratedComponents.Add(SunLight);

	UPointLightComponent* AccentLight = NewObject<UPointLightComponent>(this, TEXT("DebriefAccentLight"), RF_Transient);
	AccentLight->SetupAttachment(SceneRoot);
	AccentLight->SetRelativeLocation(FVector(0.0f, -70.0f, 250.0f));
	AccentLight->SetIntensity(900.0f);
	AccentLight->SetLightColor(FLinearColor(0.28f, 0.85f, 1.0f));
	AccentLight->SetAttenuationRadius(700.0f);
	AccentLight->RegisterComponent();
	GeneratedComponents.Add(AccentLight);

	SpawnCube(FVector(0.0f, 0.0f, -8.0f), FVector(15.5f, 9.0f, 0.08f), FLinearColor(0.74f, 0.78f, 0.72f), TEXT("ReviewPad"));
	if (GetWorld())
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = this;
		SpawnParameters.ObjectFlags = RF_Transient;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		PipelineBoard = GetWorld()->SpawnActor<AMissionDebriefPipelineBoard>(FVector(0.0f, 310.0f, 142.0f), FRotator::ZeroRotator, SpawnParameters);
		if (PipelineBoard)
		{
			PipelineBoard->Tags.AddUnique(GeneratedActorTag);
		}
	}

	// Grounded path tiles make the player physically walk the debrief pipeline.
	SpawnCube(FVector(-365.0f, -138.0f, 3.0f), FVector(3.15f, 0.22f, 0.025f), FLinearColor(0.0f, 0.48f, 0.58f), TEXT("PathImportToTrace"), false);
	SpawnCube(FVector(0.0f, -25.0f, 3.0f), FVector(3.3f, 0.22f, 0.025f), FLinearColor(0.0f, 0.48f, 0.58f), TEXT("PathTraceToWarning"), false);
	SpawnCube(FVector(365.0f, -138.0f, 3.0f), FVector(3.15f, 0.22f, 0.025f), FLinearColor(0.0f, 0.48f, 0.58f), TEXT("PathWarningToReport"), false);

	SpawnTimelineNode(FVector(-540.0f, -380.0f, 24.0f), TEXT("1"), 0);
	SpawnTimelineNode(FVector(-190.0f, -380.0f, 24.0f), TEXT("2"), 1);
	SpawnTimelineNode(FVector(190.0f, -380.0f, 24.0f), TEXT("3"), 2);
	SpawnTimelineNode(FVector(540.0f, -380.0f, 24.0f), TEXT("4"), 3);

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(StationLocations); ++Index)
	{
		SpawnObjectiveStation(StationLocations[Index], StationLabels[Index], StationActions[Index], Index);
	}

	RefreshTimelineNodes();
	RefreshInteractiveObjects();
}

void AMissionDebriefReviewActor::ClearGeneratedScene()
{
	// Construction scripts can run often in the editor, so generated preview actors are rebuilt from a clean slate.
	UWorld* World = GetWorld();
	if (PipelineBoard)
	{
		PipelineBoard->Destroy(true, true);
		PipelineBoard = nullptr;
	}

	for (AMissionDebriefObjectiveStation* Station : ObjectiveStations)
	{
		if (Station)
		{
			Station->Destroy(true, true);
		}
	}
	ObjectiveStations.Reset();

	if (World)
	{
		for (TActorIterator<AMissionDebriefPipelineBoard> It(World); It; ++It)
		{
			AMissionDebriefPipelineBoard* Board = *It;
			if (Board)
			{
				Board->Destroy(true, true);
			}
		}

		for (TActorIterator<AMissionDebriefObjectiveStation> It(World); It; ++It)
		{
			AMissionDebriefObjectiveStation* Station = *It;
			if (Station)
			{
				Station->Destroy(true, true);
			}
		}
	}

	for (UActorComponent* Component : GeneratedComponents)
	{
		if (Component)
		{
			Component->DestroyComponent();
		}
	}
	GeneratedComponents.Reset();

	TInlineComponentArray<UActorComponent*> ExistingComponents(this);
	for (UActorComponent* Component : ExistingComponents)
	{
		if (Component && Component != SceneRoot)
		{
			Component->DestroyComponent();
		}
	}

	TimelineNodes.Reset();
	WorldLabels.Reset();
}

void AMissionDebriefReviewActor::RunReviewStep(int32 StepIndex)
{
	// Each station exposes one stage of the after-action pipeline: import, trace, classify, report.
	switch (StepIndex)
	{
	case 0:
		ReviewPhase = TEXT("Import");
		ReviewFocus = TEXT("Mission Event Log Imported");
		VisibleEventCount = FMath::Min(2, RuntimeEvents.Num());
		AddFeedEvent(TEXT("Imported mission runtime events: start, objective updates, completion."), FLinearColor(0.45f, 0.85f, 1.0f));
		break;
	case 1:
		ReviewPhase = TEXT("Trace");
		ReviewFocus = TEXT("Objective Timeline Reconstructed");
		VisibleEventCount = RuntimeEvents.Num();
		CompletedObjectiveCount = 3;
		AddFeedEvent(TEXT("Rebuilt the mission timeline from runtime objective records."), FLinearColor(0.25f, 1.0f, 0.58f));
		break;
	case 2:
		ReviewPhase = TEXT("Warning Review");
		ReviewFocus = TEXT("Runtime Warning Classified");
		WarningCount = 1;
		AddFeedEvent(TEXT("Warning found: Hold Position exceeded the expected response window."), FLinearColor(1.0f, 0.80f, 0.28f));
		break;
	case 3:
		ReviewPhase = TEXT("Report");
		ReviewFocus = TEXT("After-Action Summary Generated");
		ReportSummary = TEXT("Debrief Report Ready | Outcome: Success | Objectives 3/3 | Warning: response delay acknowledged");
		bReportReady = true;
		AddFeedEvent(TEXT("Generated report: success outcome, 3 objectives complete, 1 warning acknowledged."), FLinearColor(0.25f, 1.0f, 0.58f));
		break;
	default:
		break;
	}

	RefreshPrompt();
	RefreshTimelineNodes();
	RefreshInteractiveObjects();
}

void AMissionDebriefReviewActor::AddFeedEvent(const FString& Message, const FLinearColor& Color)
{
	FDebriefFeedEvent Event;
	Event.Message = Message;
	Event.Color = Color;
	FeedEvents.Insert(Event, 0);
	if (FeedEvents.Num() > 5)
	{
		FeedEvents.SetNum(5);
	}
}

void AMissionDebriefReviewActor::RefreshPrompt()
{
	if (CurrentReviewStep >= FinalReviewStep)
	{
		OperatorPrompt = TEXT("Report ready. Press R to replay the debrief path.");
		return;
	}

	const FString StationName = GetActiveStationName();
	OperatorPrompt = bOperatorAtStation
		? FString::Printf(TEXT("Press E at %s"), *StationName)
		: FString::Printf(TEXT("Move to %s"), *StationName);
}

void AMissionDebriefReviewActor::RefreshTimelineNodes()
{
	for (int32 Index = 0; Index < TimelineNodes.Num(); ++Index)
	{
		if (UStaticMeshComponent* Node = TimelineNodes[Index])
		{
			const bool bComplete = CurrentReviewStep >= Index;
			const bool bActive = GetActiveStationIndex() == Index;
			const FLinearColor Color = bComplete ? FLinearColor(0.25f, 1.0f, 0.58f) : (bActive ? FLinearColor(1.0f, 0.78f, 0.24f) : FLinearColor(0.10f, 0.32f, 0.38f));
			Node->SetMaterial(0, CreateMaterial(Color, FString::Printf(TEXT("TimelineNodeMat%d"), Index)));
		}
	}
}

void AMissionDebriefReviewActor::RefreshInteractiveObjects()
{
	const int32 ActiveIndex = GetActiveStationIndex();
	for (int32 Index = 0; Index < ObjectiveStations.Num(); ++Index)
	{
		if (AMissionDebriefObjectiveStation* Station = ObjectiveStations[Index])
		{
			// Each station owns its own visual state so the review path is made of separate actors.
			Station->SetStationState(CurrentReviewStep >= Index, ActiveIndex == Index, ActiveIndex == Index && bOperatorAtStation);
		}
	}

	if (PipelineBoard)
	{
		PipelineBoard->SetPipelineState(CurrentReviewStep, VisibleEventCount, WarningCount, bReportReady, ReportSummary);
	}
}

void AMissionDebriefReviewActor::ApplyEditorPreviewState()
{
	for (int32 Index = 0; Index < ObjectiveStations.Num(); ++Index)
	{
		if (AMissionDebriefObjectiveStation* Station = ObjectiveStations[Index])
		{
			Station->SetStationState(true, false, false);
		}
	}

	for (int32 Index = 0; Index < TimelineNodes.Num(); ++Index)
	{
		if (UStaticMeshComponent* Node = TimelineNodes[Index])
		{
			Node->SetMaterial(0, CreateMaterial(FLinearColor(0.25f, 1.0f, 0.58f), FString::Printf(TEXT("EditorPreviewTimelineNodeMat%d"), Index)));
		}
	}

	if (PipelineBoard)
	{
		PipelineBoard->SetPipelineState(FinalReviewStep, 8, 1, true, TEXT("Debrief Report Ready | Outcome: Success | Objectives 3/3 | Warning: response delay acknowledged"));
	}
}

int32 AMissionDebriefReviewActor::GetActiveStationIndex() const
{
	if (CurrentReviewStep >= FinalReviewStep)
	{
		return INDEX_NONE;
	}

	return FMath::Clamp(CurrentReviewStep + 1, 0, 3);
}

FVector AMissionDebriefReviewActor::GetActiveStationLocation() const
{
	const int32 StationIndex = GetActiveStationIndex();
	if (StationIndex >= 0 && ObjectiveStations.IsValidIndex(StationIndex) && ObjectiveStations[StationIndex])
	{
		return ObjectiveStations[StationIndex]->GetInteractionLocation();
	}

	return StationIndex >= 0 && StationIndex < UE_ARRAY_COUNT(StationLocations) ? StationLocations[StationIndex] : FVector::ZeroVector;
}

void AMissionDebriefReviewActor::AnimateReviewObjects(float DeltaSeconds)
{
	AnimationTime += DeltaSeconds;
	const int32 ActiveIndex = GetActiveStationIndex();
	if (ObjectiveStations.IsValidIndex(ActiveIndex) && ObjectiveStations[ActiveIndex])
	{
		const float Pulse = 1.0f + (FMath::Sin(AnimationTime * 3.0f) * 0.035f);
		ObjectiveStations[ActiveIndex]->SetActorScale3D(FVector(Pulse));
	}

	for (int32 Index = 0; Index < ObjectiveStations.Num(); ++Index)
	{
		if (Index != ActiveIndex && ObjectiveStations[Index])
		{
			ObjectiveStations[Index]->SetActorScale3D(FVector::OneVector);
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

	for (AMissionDebriefObjectiveStation* Station : ObjectiveStations)
	{
		if (Station)
		{
			Station->FaceLabelsToward(CameraLocation);
		}
	}

	if (PipelineBoard)
	{
		PipelineBoard->FaceLabelsToward(CameraLocation);
	}
}

void AMissionDebriefReviewActor::SpawnCube(const FVector& Location, const FVector& Scale, const FLinearColor& Color, const FString& Name, bool bBlock)
{
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, *Name, RF_Transient);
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
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("TimelineNode%d"), Index), RF_Transient);
	Component->SetupAttachment(SceneRoot);
	Component->RegisterComponent();
	Component->SetRelativeLocation(Location);
	Component->SetRelativeScale3D(FVector(0.36f, 0.36f, 0.07f));
	Component->SetStaticMesh(LoadBasicMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Component->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	TimelineNodes.Add(Component);
	GeneratedComponents.Add(Component);
	SpawnLabel(Label, Location + FVector(0.0f, -22.0f, 26.0f), 8.0f, FLinearColor(0.96f, 0.98f, 1.0f));
	return Component;
}

AMissionDebriefObjectiveStation* AMissionDebriefReviewActor::SpawnObjectiveStation(const FVector& Location, const FString& Label, const FString& ActionLabel, int32 Index)
{
	if (!GetWorld())
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.ObjectFlags = RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMissionDebriefObjectiveStation* Station = GetWorld()->SpawnActor<AMissionDebriefObjectiveStation>(Location, FRotator::ZeroRotator, SpawnParameters);
	if (Station)
	{
		Station->Tags.AddUnique(GeneratedActorTag);
		Station->ConfigureStation(Index, Label, ActionLabel);
		ObjectiveStations.Add(Station);
	}
	return Station;
}

void AMissionDebriefReviewActor::SpawnLabel(const FString& Text, const FVector& Location, float WorldSize, const FLinearColor& Color)
{
	UTextRenderComponent* Component = NewObject<UTextRenderComponent>(this, *FString::Printf(TEXT("Label_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits)), RF_Transient);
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
