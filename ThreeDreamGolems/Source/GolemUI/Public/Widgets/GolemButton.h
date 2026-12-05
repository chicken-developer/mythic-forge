#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "GolemButton.generated.h"

class UBorder;
class UDataTable;
class UTextBlock;

/**
 * The one button of the working style: a caption on a framed box that lights up under the mouse and
 * under gamepad or keyboard focus. Built in code, so it needs no asset; the art track replaces its
 * look through the widget style slots (DEV_M5).
 */
UCLASS()
class GOLEMUI_API UGolemButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	UGolemButton();
	virtual bool Initialize() override;

	void SetCaption(const FText& InCaption);
	const FText& GetCaption() const { return CaptionText; }

	/** The row the player's choice sits on in a list. */
	void SetChosen(bool bInChosen);
	void SetFontSize(int32 InSize);

protected:
	virtual void NativeDestruct() override;
	virtual void NativeOnHovered() override;
	virtual void NativeOnUnhovered() override;
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnEnabled() override;
	virtual void NativeOnDisabled() override;

private:
	void RefreshStyle();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Caption;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Background;

	/** The "accept" action of a focused button, made here because the project has no CommonUI input asset. */
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> AcceptInputTable;

	FText CaptionText;
	int32 FontSize = 18;
	bool bChosen = false;
	bool bPointed = false;
	bool bFocused = false;
};
