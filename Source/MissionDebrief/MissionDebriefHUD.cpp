#include "MissionDebriefHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "MissionDebriefReviewActor.h"

namespace
{
const FLinearColor PanelFill(0.025f, 0.04f, 0.055f, 0.94f);
const FLinearColor PanelStroke(0.0f, 0.78f, 0.95f, 0.95f);
const FLinearColor TextPrimary(0.92f, 0.96f, 0.96f, 1.0f);
const FLinearColor TextMuted(0.74f, 0.84f, 0.88f, 1.0f);
const FLinearColor AccentYellow(1.0f, 0.82f, 0.28f, 1.0f);
}

void AMissionDebriefHUD::DrawHUD()
{
	Super::DrawHUD();

	AMissionDebriefReviewActor* ReviewActor = GetReviewActor();
	if (!Canvas || !ReviewActor)
	{
		return;
	}

	const float Pad = 24.0f;
	const float LeftW = 390.0f;
	const float RightW = 460.0f;
	const float BottomH = 138.0f;
	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;

	DrawPanel(Pad, Pad, LeftW, 188.0f, PanelFill, PanelStroke);
	DrawLabel(TEXT("CURRENT TASK"), Pad + 18.0f, Pad + 16.0f, PanelStroke, 1.08f);
	DrawLabel(FString::Printf(TEXT("Marker: %s"), *ReviewActor->GetActiveStationName()), Pad + 18.0f, Pad + 56.0f, TextPrimary);
	DrawWrappedLabel(ReviewActor->GetOperatorPrompt(), Pad + 18.0f, Pad + 88.0f, LeftW - 36.0f, ReviewActor->IsOperatorAtStation() ? FLinearColor(0.20f, 0.95f, 0.46f, 1.0f) : AccentYellow, 0.95f);
	DrawLabel(FString::Printf(TEXT("Debrief progress: %d / 4"), ReviewActor->GetReviewProgressStep()), Pad + 18.0f, Pad + 144.0f, TextMuted);

	DrawPanel(W - RightW - Pad, Pad, RightW, 218.0f, PanelFill, PanelStroke);
	DrawLabel(TEXT("DEBRIEF CARD"), W - RightW - Pad + 18.0f, Pad + 16.0f, PanelStroke, 1.08f);
	DrawLabel(FString::Printf(TEXT("Phase: %s"), *ReviewActor->GetReviewPhase()), W - RightW - Pad + 18.0f, Pad + 56.0f, TextPrimary);
	DrawLabel(FString::Printf(TEXT("Events: %d / %d"), ReviewActor->GetVisibleEventCount(), ReviewActor->GetTotalEventCount()), W - RightW - Pad + 18.0f, Pad + 86.0f, TextMuted);
	DrawLabel(FString::Printf(TEXT("Warnings: %d"), ReviewActor->GetWarningCount()), W - RightW - Pad + 18.0f, Pad + 116.0f, ReviewActor->GetWarningCount() > 0 ? AccentYellow : TextMuted);
	if (ReviewActor->IsReportReady())
	{
		DrawWrappedLabel(TEXT("Debrief Report Ready"), W - RightW - Pad + 18.0f, Pad + 146.0f, RightW - 36.0f, FLinearColor(0.20f, 0.95f, 0.46f, 1.0f), 0.92f);
		DrawWrappedLabel(ReviewActor->GetReportSummary(), W - RightW - Pad + 18.0f, Pad + 174.0f, RightW - 36.0f, TextPrimary, 0.78f);
	}
	else
	{
		DrawWrappedLabel(TEXT("Report pending"), W - RightW - Pad + 18.0f, Pad + 146.0f, RightW - 36.0f, TextMuted, 0.92f);
	}

	DrawPanel(Pad, H - BottomH - Pad, W - (Pad * 2.0f), BottomH, PanelFill, PanelStroke);
	DrawLabel(TEXT("REVIEW LOG"), Pad + 18.0f, H - BottomH - Pad + 14.0f, PanelStroke, 1.02f);

	const TArray<FDebriefFeedEvent>& Events = ReviewActor->GetFeedEvents();
	for (int32 Index = 0; Index < Events.Num(); ++Index)
	{
		DrawWrappedLabel(Events[Index].Message, Pad + 18.0f, H - BottomH - Pad + 43.0f + (Index * 19.0f), W - (Pad * 2.0f) - 36.0f, Events[Index].Color, 0.82f);
	}
}

AMissionDebriefReviewActor* AMissionDebriefHUD::GetReviewActor()
{
	if (CachedReviewActor.IsValid())
	{
		return CachedReviewActor.Get();
	}

	for (TActorIterator<AMissionDebriefReviewActor> It(GetWorld()); It; ++It)
	{
		CachedReviewActor = *It;
		return CachedReviewActor.Get();
	}

	return nullptr;
}

void AMissionDebriefHUD::DrawPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Stroke)
{
	DrawRect(Fill, X, Y, W, H);
	DrawRect(Stroke, X, Y, 3.0f, H);
	DrawRect(Stroke, X, Y, W, 2.0f);
}

void AMissionDebriefHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale)
{
	FCanvasTextItem TextItem(FVector2D(X, Y), FText::FromString(Text), GEngine->GetSmallFont(), Color);
	TextItem.Scale = FVector2D(Scale, Scale);
	TextItem.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	Canvas->DrawItem(TextItem);
}

void AMissionDebriefHUD::DrawWrappedLabel(const FString& Text, float X, float Y, float MaxWidth, const FLinearColor& Color, float Scale)
{
	const int32 MaxChars = FMath::Max(18, FMath::FloorToInt(MaxWidth / (8.0f * Scale)));
	const TArray<FString> Lines = WrapText(Text, MaxChars);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		DrawLabel(Lines[Index], X, Y + (Index * 19.0f * Scale), Color, Scale);
	}
}

TArray<FString> AMissionDebriefHUD::WrapText(const FString& Text, int32 MaxCharsPerLine) const
{
	TArray<FString> Lines;
	TArray<FString> Words;
	Text.ParseIntoArrayWS(Words);

	FString CurrentLine;
	for (const FString& Word : Words)
	{
		const FString Candidate = CurrentLine.IsEmpty() ? Word : CurrentLine + TEXT(" ") + Word;
		if (Candidate.Len() > MaxCharsPerLine && !CurrentLine.IsEmpty())
		{
			Lines.Add(CurrentLine);
			CurrentLine = Word;
		}
		else
		{
			CurrentLine = Candidate;
		}
	}

	if (!CurrentLine.IsEmpty())
	{
		Lines.Add(CurrentLine);
	}

	return Lines;
}
