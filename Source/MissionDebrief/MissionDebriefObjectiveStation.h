#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MissionDebriefObjectiveStation.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class MISSIONDEBRIEF_API AMissionDebriefObjectiveStation : public AActor
{
	GENERATED_BODY()

public:
	AMissionDebriefObjectiveStation();

	virtual void OnConstruction(const FTransform& Transform) override;

	void ConfigureStation(int32 InStationIndex, const FString& InStationLabel, const FString& InActionLabel);
	void SetStationState(bool bInCompleted, bool bInActive, bool bInOperatorInRange);
	void FaceLabelsToward(const FVector& CameraLocation);

	FVector GetInteractionLocation() const;
	FString GetStationLabel() const { return StationLabel; }

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BaseDisc;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> SignalBeacon;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ConsoleBlock;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> EvidencePillarA;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> EvidencePillarB;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ReportCardA;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ReportCardB;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ReportCardC;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> StationText;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> ActionText;

	FString StationLabel = TEXT("Station");
	FString ActionLabel = TEXT("Press E");
	int32 StationIndex = 0;
	bool bCompleted = false;
	bool bActive = false;
	bool bOperatorInRange = false;

	void RefreshVisualState();
	void SetupMesh(UStaticMeshComponent* Component, const TCHAR* MeshPath) const;
	void ApplyMaterial(UStaticMeshComponent* Component, const FLinearColor& Color, const FString& Name) const;
	UMaterialInterface* CreateMaterial(const FLinearColor& Color, const FString& Name) const;
	UStaticMesh* LoadBasicMesh(const TCHAR* Path) const;
};
