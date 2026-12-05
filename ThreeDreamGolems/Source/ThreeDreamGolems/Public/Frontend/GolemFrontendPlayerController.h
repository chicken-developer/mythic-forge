#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GolemFrontendPlayerController.generated.h"

class UGolemRoomModel;

/**
 * The player in no room: owns the room model the room screen shows and passes the player's keys to
 * it. Opening or entering a room makes the session subsystem travel to the game map.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemFrontendPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UGolemRoomModel* GetRoomModel() const { return RoomModel; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void HandleHost();
	void HandleRefresh();
	void HandleEnter();
	void HandlePreviousRoom();
	void HandleNextRoom();
	void HandlePreviousGolem();
	void HandleNextGolem();
	void StepGolem(int32 Direction);

	UPROPERTY(Transient)
	TObjectPtr<UGolemRoomModel> RoomModel;
};
