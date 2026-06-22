#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MissionScenarioInstance.h"
#include "MissionDebriefReviewActor.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;
class UMissionScenarioInstance;
class AMissionDebriefObjectiveStation;
class AMissionDebriefPipelineBoard;

USTRUCT()
struct FDebriefFeedEvent
{
	GENERATED_BODY()

	UPROPERTY()
	FString Message;

	UPROPERTY()
	FLinearColor Color = FLinearColor::White;
};

UCLASS()
class MISSIONDEBRIEF_API AMissionDebriefReviewActor : public AActor
{
	GENERATED_BODY()

public:
	AMissionDebriefReviewActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void AdvanceReview();
	void ResetReview();
	void SetOperatorLocation(const FVector& Location);

	FString GetReviewPhase() const { return ReviewPhase; }
	FString GetReviewFocus() const { return ReviewFocus; }
	FString GetReportSummary() const { return ReportSummary; }
	FString GetOperatorPrompt() const { return OperatorPrompt; }
	FString GetActiveStationName() const;
	int32 GetReviewProgressStep() const;
	int32 GetVisibleEventCount() const { return VisibleEventCount; }
	int32 GetTotalEventCount() const { return RuntimeEvents.Num(); }
	int32 GetCompletedObjectiveCount() const { return CompletedObjectiveCount; }
	int32 GetWarningCount() const { return WarningCount; }
	bool IsReportReady() const { return bReportReady; }
	bool IsOperatorAtStation() const { return bOperatorAtStation; }
	const TArray<FDebriefFeedEvent>& GetFeedEvents() const { return FeedEvents; }

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UMissionScenarioInstance> ScenarioInstance;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UActorComponent>> GeneratedComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> TimelineNodes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AMissionDebriefObjectiveStation>> ObjectiveStations;

	UPROPERTY(Transient)
	TObjectPtr<AMissionDebriefPipelineBoard> PipelineBoard;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> WorldLabels;

	UPROPERTY()
	TArray<FMissionScenarioEventRecord> RuntimeEvents;

	UPROPERTY()
	TArray<FDebriefFeedEvent> FeedEvents;

	FString ScenarioJson;
	FString ReviewPhase = TEXT("Import");
	FString ReviewFocus = TEXT("Load Mission Event Log");
	FString ReportSummary = TEXT("No debrief generated");
	FString OperatorPrompt = TEXT("Press E to import mission events");
	int32 CurrentReviewStep = -1;
	int32 VisibleEventCount = 0;
	int32 CompletedObjectiveCount = 0;
	int32 WarningCount = 0;
	bool bReportReady = false;
	bool bOperatorAtStation = false;
	float AnimationTime = 0.0f;
	FVector OperatorLocation = FVector::ZeroVector;

	void InitializeScenarioLog();
	void BuildOutdoorReviewDeck();
	void ClearGeneratedScene();
	void RunReviewStep(int32 StepIndex);
	void AddFeedEvent(const FString& Message, const FLinearColor& Color);
	void RefreshPrompt();
	void RefreshTimelineNodes();
	void RefreshInteractiveObjects();
	void ApplyEditorPreviewState();
	int32 GetActiveStationIndex() const;
	FVector GetActiveStationLocation() const;
	void UpdateLabelFacing();
	void AnimateReviewObjects(float DeltaSeconds);

	void SpawnCube(const FVector& Location, const FVector& Scale, const FLinearColor& Color, const FString& Name, bool bBlock = true);
	UStaticMeshComponent* SpawnTimelineNode(const FVector& Location, const FString& Label, int32 Index);
	AMissionDebriefObjectiveStation* SpawnObjectiveStation(const FVector& Location, const FString& Label, const FString& ActionLabel, int32 Index);
	void SpawnLabel(const FString& Text, const FVector& Location, float WorldSize, const FLinearColor& Color);
	UMaterialInterface* CreateMaterial(const FLinearColor& Color, const FString& Name);
	UStaticMesh* LoadBasicMesh(const TCHAR* Path) const;
};
