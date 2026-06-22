#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MissionDebriefPipelineBoard.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class MISSIONDEBRIEF_API AMissionDebriefPipelineBoard : public AActor
{
	GENERATED_BODY()

public:
	AMissionDebriefPipelineBoard();

	virtual void OnConstruction(const FTransform& Transform) override;

	void SetPipelineState(int32 CurrentStep, int32 VisibleEventCount, int32 WarningCount, bool bReportReady, const FString& ReportSummary);
	void FaceLabelsToward(const FVector& CameraLocation);

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Backplate;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> EventPanel;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> TimelinePanel;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> WarningPanel;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ReportPanel;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> TitleText;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> EventText;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> TimelineText;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> WarningText;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> ReportText;

	TArray<TObjectPtr<UTextRenderComponent>> BoardLabels;

	void RefreshText(int32 CurrentStep, int32 VisibleEventCount, int32 WarningCount, bool bReportReady, const FString& ReportSummary);
	void SetupPanel(UStaticMeshComponent* Component, const FVector& Location, const FVector& Scale, const FLinearColor& Color, const FString& Name) const;
	void SetupText(UTextRenderComponent* Component, const FVector& Location, float WorldSize, const FLinearColor& Color, const FString& Text);
	void ApplyMaterial(UStaticMeshComponent* Component, const FLinearColor& Color, const FString& Name) const;
	UMaterialInterface* CreateMaterial(const FLinearColor& Color, const FString& Name) const;
	UStaticMesh* LoadBasicMesh(const TCHAR* Path) const;
};
