#include "Frontend/GolemFrontendPlayerController.h"

#include "Components/InputComponent.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "Rooms/GolemRoomModel.h"
#include "Session/GolemSessionSubsystem.h"

void AGolemFrontendPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController() || GetGameInstance() == nullptr)
	{
		return;
	}
	RoomModel = NewObject<UGolemRoomModel>(this);
	RoomModel->Initialize(GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>());
	// A player who arrives here sees at once which rooms there are.
	RoomModel->Refresh();
}

void AGolemFrontendPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (InputComponent == nullptr)
	{
		return;
	}
	const auto Bind = [this](const FKey& Key, void (AGolemFrontendPlayerController::*Handler)())
	{
		InputComponent->BindKey(Key, IE_Pressed, this, Handler);
	};
	Bind(EKeys::H, &ThisClass::HandleHost);
	Bind(EKeys::Gamepad_FaceButton_Top, &ThisClass::HandleHost);
	Bind(EKeys::R, &ThisClass::HandleRefresh);
	Bind(EKeys::Gamepad_FaceButton_Left, &ThisClass::HandleRefresh);
	Bind(EKeys::Enter, &ThisClass::HandleEnter);
	Bind(EKeys::Gamepad_FaceButton_Bottom, &ThisClass::HandleEnter);
	Bind(EKeys::Up, &ThisClass::HandlePreviousRoom);
	Bind(EKeys::Gamepad_DPad_Up, &ThisClass::HandlePreviousRoom);
	Bind(EKeys::Down, &ThisClass::HandleNextRoom);
	Bind(EKeys::Gamepad_DPad_Down, &ThisClass::HandleNextRoom);
	Bind(EKeys::Left, &ThisClass::HandlePreviousGolem);
	Bind(EKeys::Gamepad_DPad_Left, &ThisClass::HandlePreviousGolem);
	Bind(EKeys::Right, &ThisClass::HandleNextGolem);
	Bind(EKeys::Gamepad_DPad_Right, &ThisClass::HandleNextGolem);
}

void AGolemFrontendPlayerController::HandleHost()
{
	if (RoomModel != nullptr)
	{
		RoomModel->Host();
	}
}

void AGolemFrontendPlayerController::HandleRefresh()
{
	if (RoomModel != nullptr)
	{
		RoomModel->Refresh();
	}
}

void AGolemFrontendPlayerController::HandleEnter()
{
	if (RoomModel != nullptr)
	{
		RoomModel->Enter();
	}
}

void AGolemFrontendPlayerController::HandlePreviousRoom()
{
	if (RoomModel != nullptr && RoomModel->GetRooms().Num() > 0)
	{
		RoomModel->SelectRoom(FMath::Max(RoomModel->GetSelectedRoom() - 1, 0));
	}
}

void AGolemFrontendPlayerController::HandleNextRoom()
{
	if (RoomModel != nullptr && RoomModel->GetRooms().Num() > 0)
	{
		RoomModel->SelectRoom(FMath::Min(RoomModel->GetSelectedRoom() + 1, RoomModel->GetRooms().Num() - 1));
	}
}

void AGolemFrontendPlayerController::HandlePreviousGolem()
{
	StepGolem(-1);
}

void AGolemFrontendPlayerController::HandleNextGolem()
{
	StepGolem(1);
}

void AGolemFrontendPlayerController::StepGolem(const int32 Direction)
{
	if (RoomModel == nullptr || !RoomModel->GetRooms().IsValidIndex(RoomModel->GetSelectedRoom()))
	{
		return;
	}
	// The choices in order: any free Golem, then each free slot of the selected room.
	TArray<int32> Choices{ INDEX_NONE };
	Choices.Append(UGolemRoomModel::FreeGolems(RoomModel->GetRooms()[RoomModel->GetSelectedRoom()]));
	const int32 Current = FMath::Max(Choices.IndexOfByKey(RoomModel->GetSelectedGolem()), 0);
	RoomModel->SelectGolem(Choices[(Current + Direction + Choices.Num()) % Choices.Num()]);
}
