#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Screens/GolemScreenModel.h"
#include "GolemFrontendUI.generated.h"

class UGolemScreenWidget;

/**
 * The room screen (DEV_SPEC section 15, "Phòng chơi") on the map a player is on when in no room:
 * open a room, look for rooms, pick one and a Golem, go in. It shows the room model of the player's
 * controller and passes the chosen buttons on to it; it is the same on the local network and on a platform.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemFrontendUI : public AHUD
{
	GENERATED_BODY()

public:
	AGolemFrontendUI();

	virtual void Tick(float DeltaSeconds) override;

	/** The model the screen shows right now. */
	FGolemScreenModel BuildModel() const;

	/** As if the player chose a button of the room screen. */
	bool ChooseAction(FName ActionId, int32 Argument = INDEX_NONE);

	UGolemScreenWidget* GetScreenWidget() const { return ScreenWidget; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleAction(FName ActionId, int32 Argument);
	void Refresh();

	UPROPERTY(Transient)
	TObjectPtr<UGolemScreenWidget> ScreenWidget;

	FDelegateHandle ActionHandle;
	FDelegateHandle ModelHandle;
	FString ShownLanguage;
	bool bDirty = true;
};
