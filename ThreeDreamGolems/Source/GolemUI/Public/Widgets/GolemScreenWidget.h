#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Screens/GolemScreenModel.h"
#include "GolemScreenWidget.generated.h"

class UBorder;
class UGolemButton;
class UScrollBox;
class UTextBlock;
class UVerticalBox;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGolemScreenAction, FName /*ActionId*/, int32 /*Argument*/);

/**
 * Draws any screen model (shop, forge, notebook, city map, night result, room, pause) as a framed
 * column of lines and buttons, and turns a chosen button into the model's action. It is a CommonUI
 * layer: while it is active the game's own controls are off, mouse, keyboard and gamepad move
 * through its buttons, and Escape or the gamepad's back button closes it.
 */
UCLASS()
class GOLEMUI_API UGolemScreenWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UGolemScreenWidget();

	/** Shows a model. The row that had the focus keeps it when the new model still has that action. */
	void SetModel(const FGolemScreenModel& InModel);
	const FGolemScreenModel& GetModel() const { return Model; }

	/** As if the player chose the button of this action. False for a missing or disabled button. */
	bool ChooseAction(FName ActionId, int32 Argument = INDEX_NONE);

	/** As if the player pressed back. False when the screen cannot be closed by the player. */
	bool RequestClose();

	/** Buttons as built for the current model, in the model's order. */
	int32 GetBuiltButtonCount() const { return Buttons.Num(); }

	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	FOnGolemScreenAction OnAction;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual bool NativeOnHandleBackAction() override;

private:
	void Rebuild();
	void HandleButton(int32 ElementIndex);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Body;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> Scroll;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGolemButton>> Buttons;

	/** For each built button, the index of its element in the model. */
	TArray<int32> ButtonElements;
	FGolemScreenModel Model;

	/** The action that had the focus before the last rebuild. */
	FName FocusAction;
	int32 FocusArgument = INDEX_NONE;
};
