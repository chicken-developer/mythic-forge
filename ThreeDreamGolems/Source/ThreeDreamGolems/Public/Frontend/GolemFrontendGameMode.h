#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GolemFrontendGameMode.generated.h"

/**
 * The map a player is on when in no room: nothing is played here. The room screen opens a room or
 * enters one through the session subsystem, which then travels to the game map; a guest whose host
 * went away comes back here.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemFrontendGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGolemFrontendGameMode();
};
