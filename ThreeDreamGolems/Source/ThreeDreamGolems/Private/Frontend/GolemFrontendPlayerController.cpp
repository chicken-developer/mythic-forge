#include "Frontend/GolemFrontendPlayerController.h"

#include "Engine/GameInstance.h"
#include "Rooms/GolemRoomModel.h"
#include "Session/GolemSessionSubsystem.h"

AGolemFrontendPlayerController::AGolemFrontendPlayerController()
{
	bShowMouseCursor = true;
}

void AGolemFrontendPlayerController::BeginPlay()
{
	// The model exists before the room screen of the HUD asks for it.
	if (IsLocalController() && GetGameInstance() != nullptr)
	{
		RoomModel = NewObject<UGolemRoomModel>(this);
		RoomModel->Initialize(GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>());
	}
	Super::BeginPlay();
	if (RoomModel != nullptr)
	{
		// A player who arrives here sees at once which rooms there are.
		RoomModel->Refresh();
	}
}
