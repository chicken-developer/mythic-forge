#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GolemEnvironmentGameMode.generated.h"

/** Third person walk through an environment map: no party, no phases, no save. Set it in a map's World Settings. */
UCLASS()
class THREEDREAMGOLEMS_API AGolemEnvironmentGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGolemEnvironmentGameMode();
};
