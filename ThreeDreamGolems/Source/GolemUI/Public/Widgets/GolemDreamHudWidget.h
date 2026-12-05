#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Widgets/GolemHudTypes.h"
#include "GolemDreamHudWidget.generated.h"

class UCanvasPanel;
class UHorizontalBox;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/** The HUD of the day and night loop in the working style: it draws an FGolemHudView and nothing else. */
UCLASS()
class GOLEMUI_API UGolemDreamHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetView(const FGolemHudView& InView);
	const FGolemHudView& GetView() const { return View; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void Refresh();
	UTextBlock* MakeText(int32 Size, const FLinearColor& Color);

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Root;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BannerText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ObjectiveText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoticeText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PrincessText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FeedbackText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CornerText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> KitText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SignalText;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> PartyNames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProgressBar>> PartyBars;

	FGolemHudView View;
};
