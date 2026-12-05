#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GolemFrontendPlayerController.generated.h"

class UGolemRoomModel;

/**
 * The player in no room: owns the room model that the room screen shows. Opening or entering a room
 * makes the session subsystem travel to the game map.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemFrontendPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AGolemFrontendPlayerController();

	UGolemRoomModel* GetRoomModel() const { return RoomModel; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UGolemRoomModel> RoomModel;
};
