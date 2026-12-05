#pragma once

#include "CoreMinimal.h"
#include "Dream/GolemDreamUIViews.h"
#include "GameFramework/HUD.h"
#include "GolemDreamUI.generated.h"

class UGolemColorVoidComponent;
class UGolemDreamHudWidget;
class UGolemScreenWidget;
class UGolemVoidIndicatorWidget;
class UWidgetComponent;

/** The screens a player can have open over the day and night loop. */
UENUM()
enum class EGolemDreamScreen : uint8
{
	None,
	Shop,
	Forge,
	Notebook,
	CityMap,
	NightResult,
	Pause,
	/** The conversation everybody in the room reads; it opens and closes with the conversation. */
	Dialogue
};

/**
 * One player's interface of the day and night loop (DEV_SPEC section 15), made of the widgets of
 * GolemUI: the HUD, the indicator every exposed void carries in the world, and one screen at a time
 * (witch Princess's shop, forge, notebook, city map, night result, pause). It replaces the text
 * HUD of the grey-box milestone: this class draws nothing on the canvas.
 *
 * It lives on the machine of the player it belongs to and reads replicated state only. Whatever a
 * screen asks for goes to the host through the player's controller; the host answers.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemDreamUI : public AHUD
{
	GENERATED_BODY()

public:
	AGolemDreamUI();

	virtual void Tick(float DeltaSeconds) override;

	void OpenScreen(EGolemDreamScreen Screen);
	void CloseScreen();
	EGolemDreamScreen GetOpenScreen() const { return OpenedScreen; }

	/** Opens the screen of the post the Golem stands at (shop, forge). False when the post has none. */
	bool TryOpenScreenForPoint();

	/** The model a screen shows right now; an empty model when it cannot be built. */
	FGolemScreenModel BuildModel(EGolemDreamScreen Screen) const;

	/** As if the player chose a button of the open screen. False when there is no such enabled button. */
	bool ChooseAction(FName ActionId, int32 Argument = INDEX_NONE);

	const FGolemHudView& GetHudView() const { return HudView; }
	UGolemScreenWidget* GetScreenWidget() const { return ScreenWidget; }

	/** The book or tarot slot the gamepad's "use" button acts on: 0 to 3 books, 4 to 6 cards. */
	int32 GetSelectedItem() const { return SelectedItem; }
	void StepSelectedItem(int32 Direction);
	void UseSelectedItem();

	/** How many voids carry an indicator right now. */
	int32 GetIndicatorCount() const { return Indicators.Num(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleAction(FName ActionId, int32 Argument);
	void HandleCommandResult(const FGolemResult& Result);
	void UpdateScreen(const FGolemDreamUIContext& Context);
	void UpdateIndicators(const FGolemDreamUIContext& Context);
	void RestoreGameInput();

	UPROPERTY(Transient)
	TObjectPtr<UGolemDreamHudWidget> HudWidget;

	UPROPERTY(Transient)
	TObjectPtr<UGolemScreenWidget> ScreenWidget;

	/** The indicator of each void that is shown, by the void. */
	UPROPERTY(Transient)
	TMap<TObjectPtr<UGolemColorVoidComponent>, TObjectPtr<UWidgetComponent>> Indicators;

	FGolemHudView HudView;
	FGolemResult LastRefusal;
	FString ShownSignature;
	FDelegateHandle ActionHandle;
	FDelegateHandle CommandHandle;
	EGolemDreamScreen OpenedScreen = EGolemDreamScreen::None;
	double RefusalTime = -1000.0;
	int32 SelectedItem = 0;

	/** The phase revision whose night result was shown already, so it opens once. */
	int32 ResultShownRevision = INDEX_NONE;
};
