#include "Frontend/GolemFrontendUI.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Frontend/GolemFrontendPlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Rooms/GolemRoomModel.h"
#include "Settings/GolemGameUserSettings.h"
#include "Text/GolemText.h"
#include "Widgets/GolemScreenWidget.h"

AGolemFrontendUI::AGolemFrontendUI()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AGolemFrontendUI::BeginPlay()
{
	Super::BeginPlay();
	AGolemFrontendPlayerController* Player = Cast<AGolemFrontendPlayerController>(GetOwningPlayerController());
	if (Player == nullptr || !Player->IsLocalController())
	{
		return;
	}
	UGolemGameUserSettings::ApplyLanguage();
	ScreenWidget = CreateWidget<UGolemScreenWidget>(Player, UGolemScreenWidget::StaticClass());
	if (ScreenWidget == nullptr)
	{
		return;
	}
	ActionHandle = ScreenWidget->OnAction.AddUObject(this, &ThisClass::HandleAction);
	if (UGolemRoomModel* Model = Player->GetRoomModel())
	{
		ModelHandle = Model->OnChanged.AddWeakLambda(this, [this]() { bDirty = true; });
	}
	Refresh();
	if (GetWorld()->GetGameViewport() != nullptr)
	{
		ScreenWidget->AddToPlayerScreen(100);
		ScreenWidget->ActivateWidget();
	}
}

void AGolemFrontendUI::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const AGolemFrontendPlayerController* Player = Cast<AGolemFrontendPlayerController>(GetOwningPlayerController()))
	{
		if (UGolemRoomModel* Model = Player->GetRoomModel())
		{
			Model->OnChanged.Remove(ModelHandle);
		}
	}
	if (ScreenWidget != nullptr)
	{
		ScreenWidget->OnAction.Remove(ActionHandle);
		if (ScreenWidget->IsActivated())
		{
			ScreenWidget->DeactivateWidget();
		}
		ScreenWidget->RemoveFromParent();
	}
	Super::EndPlay(EndPlayReason);
}

void AGolemFrontendUI::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDirty || ShownLanguage != GolemText::GetLanguage())
	{
		Refresh();
	}
}

FGolemScreenModel AGolemFrontendUI::BuildModel() const
{
	const AGolemFrontendPlayerController* Player = Cast<AGolemFrontendPlayerController>(GetOwningPlayerController());
	const UGolemRoomModel* Model = Player != nullptr ? Player->GetRoomModel() : nullptr;
	return Model != nullptr ? GolemScreens::Room(*Model) : FGolemScreenModel();
}

void AGolemFrontendUI::Refresh()
{
	bDirty = false;
	ShownLanguage = GolemText::GetLanguage();
	if (ScreenWidget != nullptr)
	{
		ScreenWidget->SetModel(BuildModel());
	}
}

bool AGolemFrontendUI::ChooseAction(const FName ActionId, const int32 Argument)
{
	return ScreenWidget != nullptr && ScreenWidget->ChooseAction(ActionId, Argument);
}

void AGolemFrontendUI::HandleAction(const FName ActionId, const int32 Argument)
{
	AGolemFrontendPlayerController* Player = Cast<AGolemFrontendPlayerController>(GetOwningPlayerController());
	UGolemRoomModel* Model = Player != nullptr ? Player->GetRoomModel() : nullptr;
	if (Model == nullptr)
	{
		return;
	}
	if (ActionId == GolemScreens::HostRoom)
	{
		Model->Host();
	}
	else if (ActionId == GolemScreens::RefreshRooms)
	{
		Model->Refresh();
	}
	else if (ActionId == GolemScreens::SelectRoom)
	{
		Model->SelectRoom(Argument);
	}
	else if (ActionId == GolemScreens::SelectGolem)
	{
		Model->SelectGolem(Argument);
	}
	else if (ActionId == GolemScreens::EnterRoom)
	{
		Model->Enter();
	}
	else if (ActionId == GolemScreens::ToggleLanguage)
	{
		UGolemGameUserSettings::CycleLanguage();
	}
	else if (ActionId == GolemScreens::Quit)
	{
		UKismetSystemLibrary::QuitGame(this, Player, EQuitPreference::Quit, false);
	}
	bDirty = true;
}
