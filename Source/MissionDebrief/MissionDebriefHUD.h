#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MissionDebriefHUD.generated.h"

class AMissionDebriefReviewActor;

UCLASS()
class MISSIONDEBRIEF_API AMissionDebriefHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	TWeakObjectPtr<AMissionDebriefReviewActor> CachedReviewActor;

	AMissionDebriefReviewActor* GetReviewActor();
	void DrawPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Stroke);
	void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale = 1.0f);
	void DrawWrappedLabel(const FString& Text, float X, float Y, float MaxWidth, const FLinearColor& Color, float Scale = 1.0f);
	TArray<FString> WrapText(const FString& Text, int32 MaxCharsPerLine) const;
};
