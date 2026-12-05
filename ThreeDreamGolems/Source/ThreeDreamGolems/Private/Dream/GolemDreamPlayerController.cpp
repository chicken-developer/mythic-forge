#include "Dream/GolemDreamPlayerController.h"

#include "Dream/GolemDreamGameMode.h"
#include "Dream/GolemDreamState.h"
#include "Dream/GolemDreamUI.h"
#include "Engine/GameInstance.h"
#include "Runtime/GolemDialogueComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

const TArray<FGolemDreamControl>& GolemDreamInput::Controls()
{
	static const TArray<FGolemDreamControl> Table = {
		// Shared controls, mapped by UGolemInputConfig and the arena controller; listed here to be shown and checked.
		{ TEXT("Move"), { EKeys::W, EKeys::A, EKeys::S, EKeys::D }, { EKeys::Gamepad_Left2D } },
		{ TEXT("Look"), { EKeys::MouseX, EKeys::MouseY }, { EKeys::Gamepad_Right2D } },
		{ TEXT("LightAttack"), { EKeys::LeftMouseButton }, { EKeys::Gamepad_RightTrigger } },
		{ TEXT("HeavyAttack"), { EKeys::RightMouseButton }, { EKeys::Gamepad_LeftTrigger } },
		{ TEXT("Dodge"), { EKeys::LeftShift }, { EKeys::Gamepad_FaceButton_Right } },
		{ TEXT("ClassMove"), { EKeys::Q }, { EKeys::Gamepad_LeftShoulder } },
		{ TEXT("Signal"), { EKeys::X }, { EKeys::Gamepad_DPad_Up } },
		{ TEXT("SwitchGolem"), { EKeys::Tab }, { EKeys::Gamepad_RightShoulder } },
		{ TEXT("Revive"), { EKeys::E }, { EKeys::Gamepad_FaceButton_Left } },
		// The loop's own controls, mapped from this table below.
		{ TEXT("Interact"), { EKeys::F }, { EKeys::Gamepad_FaceButton_Bottom } },
		{ TEXT("UseBook1"), { EKeys::F1 }, {} },
		{ TEXT("UseBook2"), { EKeys::F2 }, {} },
		{ TEXT("UseBook3"), { EKeys::F3 }, {} },
		{ TEXT("UseBook4"), { EKeys::F4 }, {} },
		{ TEXT("UseCard1"), { EKeys::F5 }, {} },
		{ TEXT("UseCard2"), { EKeys::F6 }, {} },
		{ TEXT("UseCard3"), { EKeys::F7 }, {} },
		{ TEXT("ItemPrevious"), { EKeys::MouseScrollUp }, { EKeys::Gamepad_DPad_Left } },
		{ TEXT("ItemNext"), { EKeys::MouseScrollDown }, { EKeys::Gamepad_DPad_Right } },
		{ TEXT("ItemUse"), { EKeys::MiddleMouseButton }, { EKeys::Gamepad_DPad_Down } },
		{ TEXT("Notebook"), { EKeys::G }, { EKeys::Gamepad_Special_Left } },
		{ TEXT("CityMap"), { EKeys::M }, { EKeys::Gamepad_RightThumbstick } },
		{ TEXT("Pause"), { EKeys::Escape }, { EKeys::Gamepad_Special_Right } }
	};
	return Table;
}

namespace
{
	/** The first control of the table that this controller maps itself; the rows before it belong to the shared input config. */
	const FName GolemFirstDreamControl(TEXT("Interact"));
}

void AGolemDreamPlayerController::SetPlayer(UPlayer* InPlayer)
{
	RemoveDreamMappings();
	Super::SetPlayer(InPlayer);
	InstallDreamMappings();
}

void AGolemDreamPlayerController::BeginPlay()
{
	Super::BeginPlay();
	InstallDreamMappings();
	SubmitPlayerSaveIfNeeded();
}

void AGolemDreamPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	SubmitPlayerSaveIfNeeded();
}

void AGolemDreamPlayerController::SubmitPlayerSaveIfNeeded()
{
	// The host reads its own file itself; this is the guest's side.
	if (bSaveSubmitted || HasAuthority() || !IsLocalController() || PlayerState == nullptr || GetGameInstance() == nullptr)
	{
		return;
	}
	UGolemSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UGolemSaveSubsystem>();
	if (Saves == nullptr)
	{
		return;
	}
	Saves->SetSlotPrefix(UGolemSaveSubsystem::ResolveSlotPrefix(GetWorld()));
	FGolemPlayerSaveData Data;
	const FGolemResult Loaded = Saves->LoadPlayer(Data);
	if (!Loaded.IsSuccess() && Loaded.Error != EGolemError::NotFound)
	{
		// A file that cannot be read is left alone: the guest plays this room with an empty wallet and nothing is written over it.
		LastDreamResult = FGolemResult::Failure(Loaded.Error, TEXT("PlayerSaveUnreadable"), FText::GetEmpty());
		OnCommandResult.Broadcast(LastDreamResult);
		bSaveSubmitted = true;
		return;
	}
	bSaveSubmitted = true;
	ServerSubmitPlayerSave(Loaded.IsSuccess() ? Data : FGolemPlayerSaveData());
}

void AGolemDreamPlayerController::ServerSubmitPlayerSave_Implementation(const FGolemPlayerSaveData Data)
{
	AGolemDreamGameMode* Mode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AGolemDreamGameMode>() : nullptr;
	const FGolemResult Result = Mode != nullptr ? Mode->AcceptPlayerSave(this, Data)
		: FGolemResult::Failure(EGolemError::InvalidState, TEXT("PlayerSave"), FText::GetEmpty());
	if (!Result.IsSuccess())
	{
		ClientReceiveDreamResult(Result);
	}
}

void AGolemDreamPlayerController::ClientStorePlayerSave_Implementation(const FGolemPlayerSaveData Data)
{
	UGolemSaveSubsystem* Saves = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UGolemSaveSubsystem>() : nullptr;
	if (Saves == nullptr || HasAuthority())
	{
		return;
	}
	Saves->SetSlotPrefix(UGolemSaveSubsystem::ResolveSlotPrefix(GetWorld()));
	const FGolemResult Written = Saves->SavePlayer(Data);
	if (Written.IsSuccess())
	{
		++StoredSaveCount;
	}
	else
	{
		LastDreamResult = FGolemResult::Failure(Written.Error, TEXT("PlayerSaveWrite"), FText::GetEmpty());
		OnCommandResult.Broadcast(LastDreamResult);
	}
}

void AGolemDreamPlayerController::InstallDreamMappings()
{
	if (DreamMappings == nullptr)
	{
		DreamMappings = NewObject<UInputMappingContext>(this, TEXT("DreamKeys"));
		bool bOwn = false;
		for (const FGolemDreamControl& Control : GolemDreamInput::Controls())
		{
			bOwn |= Control.ActionId == GolemFirstDreamControl;
			if (!bOwn)
			{
				continue;
			}
			UInputAction* Action = NewObject<UInputAction>(this);
			Action->ValueType = EInputActionValueType::Boolean;
			// The loop's keys win over older uses of the same buttons (jump, the companion command wheel).
			Action->bConsumeInput = true;
			DreamActions.Add(Action);
			DreamActionIds.Add(Control.ActionId);
			for (const FKey& Key : Control.Desktop)
			{
				// F is already the interact key of the shared input config.
				if (Control.ActionId != GolemFirstDreamControl)
				{
					DreamMappings->MapKey(Action, Key);
				}
			}
			for (const FKey& Key : Control.Gamepad)
			{
				DreamMappings->MapKey(Action, Key);
			}
		}
	}
	if (IsLocalController() && GetLocalPlayer() != nullptr)
	{
		UEnhancedInputLocalPlayerSubsystem* Subsystem = GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
		if (Subsystem != nullptr && DreamMappingSubsystem.Get() != Subsystem)
		{
			RemoveDreamMappings();
			Subsystem->AddMappingContext(DreamMappings, 21);
			DreamMappingSubsystem = Subsystem;
		}
	}
}

void AGolemDreamPlayerController::RemoveDreamMappings()
{
	if (DreamMappingSubsystem.IsValid() && DreamMappings != nullptr)
	{
		DreamMappingSubsystem->RemoveMappingContext(DreamMappings);
	}
	DreamMappingSubsystem.Reset();
}

void AGolemDreamPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InstallDreamMappings();
	UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
	if (Enhanced == nullptr || (BoundDreamInput.Get() == Enhanced && !DreamBindingHandles.IsEmpty()))
	{
		return;
	}
	if (BoundDreamInput.IsValid())
	{
		for (const uint32 Handle : DreamBindingHandles)
		{
			BoundDreamInput->RemoveBindingByHandle(Handle);
		}
	}
	DreamBindingHandles.Reset();
	BoundDreamInput = Enhanced;
	for (int32 Index = 0; Index < DreamActions.Num(); ++Index)
	{
		DreamBindingHandles.Add(Enhanced->BindAction(DreamActions[Index], ETriggerEvent::Started, this,
			&ThisClass::HandleDreamControl, DreamActionIds[Index]).GetHandle());
	}
}

void AGolemDreamPlayerController::HandleDreamControl(const FName ControlId)
{
	const FString Id = ControlId.ToString();
	AGolemDreamUI* UI = Cast<AGolemDreamUI>(GetHUD());
	if (Id.StartsWith(TEXT("UseBook")))
	{
		RequestUseBook(FCString::Atoi(*Id.RightChop(7)) - 1);
	}
	else if (Id.StartsWith(TEXT("UseCard")))
	{
		RequestActivateCard(FCString::Atoi(*Id.RightChop(7)) - 1);
	}
	else if (ControlId == GolemFirstDreamControl)
	{
		RequestInteract();
	}
	else if (UI == nullptr)
	{
		return;
	}
	else if (ControlId == TEXT("ItemPrevious"))
	{
		UI->StepSelectedItem(-1);
	}
	else if (ControlId == TEXT("ItemNext"))
	{
		UI->StepSelectedItem(1);
	}
	else if (ControlId == TEXT("ItemUse"))
	{
		UI->UseSelectedItem();
	}
	else
	{
		ToggleScreen(ControlId);
	}
}

void AGolemDreamPlayerController::ToggleScreen(const FName ControlId)
{
	AGolemDreamUI* UI = Cast<AGolemDreamUI>(GetHUD());
	if (UI == nullptr)
	{
		return;
	}
	const EGolemDreamScreen Screen = ControlId == TEXT("Notebook") ? EGolemDreamScreen::Notebook
		: ControlId == TEXT("CityMap") ? EGolemDreamScreen::CityMap : ControlId == TEXT("Pause") ? EGolemDreamScreen::Pause : EGolemDreamScreen::None;
	if (Screen == EGolemDreamScreen::None)
	{
		return;
	}
	if (UI->GetOpenScreen() == Screen)
	{
		UI->CloseScreen();
	}
	else
	{
		UI->OpenScreen(Screen);
	}
}

void AGolemDreamPlayerController::RequestInteract()
{
	// A post with a screen of its own opens it on this machine; its buttons then ask the host.
	AGolemDreamUI* UI = IsLocalController() ? Cast<AGolemDreamUI>(GetHUD()) : nullptr;
	if (UI != nullptr && UI->TryOpenScreenForPoint())
	{
		return;
	}
	Super::RequestInteract();
}

void AGolemDreamPlayerController::RequestInteractWithHost()
{
	Super::RequestInteract();
}

void AGolemDreamPlayerController::RequestBuyBook(const int32 OfferIndex)
{
	ServerBuyBook(OfferIndex);
}

void AGolemDreamPlayerController::RequestUseBook(const int32 BagSlot)
{
	ServerUseBook(BagSlot);
}

void AGolemDreamPlayerController::RequestActivateCard(const int32 HoldSlot)
{
	ServerActivateCard(HoldSlot);
}

void AGolemDreamPlayerController::RequestAdvanceDialogue(const FName ChoiceId)
{
	const AGolemDreamGameState* State = GetWorld() != nullptr ? GetWorld()->GetGameState<AGolemDreamGameState>() : nullptr;
	if (State != nullptr && State->GetDialogue() != nullptr)
	{
		ServerAdvanceDialogue(State->GetDialogue()->GetSnapshot().Revision, ChoiceId);
	}
}

void AGolemDreamPlayerController::ServerAdvanceDialogue_Implementation(const int64 ExpectedRevision, const FName ChoiceId)
{
	AGolemDreamGameMode* Mode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AGolemDreamGameMode>() : nullptr;
	const FGolemResult Result = Mode != nullptr ? Mode->RequestAdvanceDialogue(this, ExpectedRevision, ChoiceId)
		: FGolemResult::Failure(EGolemError::InvalidState, TEXT("Dialogue"), FText::GetEmpty());
	if (!Result.IsSuccess())
	{
		ClientReceiveDreamResult(Result);
	}
}

void AGolemDreamPlayerController::ServerBuyBook_Implementation(const int32 OfferIndex)
{
	AGolemDreamGameMode* Mode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AGolemDreamGameMode>() : nullptr;
	ClientReceiveDreamResult(Mode != nullptr ? Mode->RequestBuyBook(this, OfferIndex)
		: FGolemResult::Failure(EGolemError::InvalidState, TEXT("BuyBook"), FText::GetEmpty()));
}

void AGolemDreamPlayerController::ServerUseBook_Implementation(const int32 BagSlot)
{
	AGolemDreamGameMode* Mode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AGolemDreamGameMode>() : nullptr;
	ClientReceiveDreamResult(Mode != nullptr ? Mode->RequestUseBook(this, BagSlot)
		: FGolemResult::Failure(EGolemError::InvalidState, TEXT("UseBook"), FText::GetEmpty()));
}

void AGolemDreamPlayerController::ServerActivateCard_Implementation(const int32 HoldSlot)
{
	AGolemDreamGameMode* Mode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AGolemDreamGameMode>() : nullptr;
	ClientReceiveDreamResult(Mode != nullptr ? Mode->RequestActivateCard(this, HoldSlot)
		: FGolemResult::Failure(EGolemError::InvalidState, TEXT("ActivateCard"), FText::GetEmpty()));
}

void AGolemDreamPlayerController::ClientReceiveDreamResult_Implementation(const FGolemResult Result)
{
	LastDreamResult = Result;
	// A refusal is shown on the same feedback line as every other command of this controller.
	OnCommandResult.Broadcast(Result);
}

void AGolemDreamPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveDreamMappings();
	if (BoundDreamInput.IsValid())
	{
		for (const uint32 Handle : DreamBindingHandles)
		{
			BoundDreamInput->RemoveBindingByHandle(Handle);
		}
	}
	DreamBindingHandles.Reset();
	BoundDreamInput.Reset();
	Super::EndPlay(EndPlayReason);
}
