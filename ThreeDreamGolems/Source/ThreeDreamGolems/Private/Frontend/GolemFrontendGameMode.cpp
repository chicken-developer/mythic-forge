#include "Frontend/GolemFrontendGameMode.h"

#include "Frontend/GolemFrontendHUD.h"
#include "Frontend/GolemFrontendPlayerController.h"

AGolemFrontendGameMode::AGolemFrontendGameMode()
{
	// No Golem and no fight here: the player only has a controller that shows the room screen.
	DefaultPawnClass = nullptr;
	HUDClass = AGolemFrontendHUD::StaticClass();
	PlayerControllerClass = AGolemFrontendPlayerController::StaticClass();
}
