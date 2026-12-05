#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Widgets/GolemHudTypes.h"
#include "GolemVoidIndicatorWidget.generated.h"

class UBorder;
class UProgressBar;
class UTextBlock;

/** The indicator a void carries in the world: the colour it needs, the symbols still missing, its clock. */
UCLASS()
class GOLEMUI_API UGolemVoidIndicatorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetView(const FGolemVoidIndicatorView& InView);
	const FGolemVoidIndicatorView& GetView() const { return View; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void Refresh();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Frame;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Symbols;
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Clock;

	FGolemVoidIndicatorView View;
};
