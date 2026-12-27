#include "Environment/GolemEnvironmentGameMode.h"

#include "Environment/GolemEnvironmentCharacter.h"
#include "Environment/GolemEnvironmentPlayerController.h"

AGolemEnvironmentGameMode::AGolemEnvironmentGameMode()
{
	DefaultPawnClass = AGolemEnvironmentCharacter::StaticClass();
	PlayerControllerClass = AGolemEnvironmentPlayerController::StaticClass();
}
