#include "Dream/GolemDreamPlayerController.h"

#include "Dream/GolemDreamGameMode.h"
#include "Dream/GolemDreamState.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

namespace
{
	/** Key order: four book slots, three card slots, six shelf places, the notebook. */
	constexpr int32 GolemDreamBookKeys = 4;
	constexpr int32 GolemDreamCardKeys = 3;
	constexpr int32 GolemDreamShelfKeys = 6;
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
		const TArray<FKey> Keys{EKeys::F1, EKeys::F2, EKeys::F3, EKeys::F4, EKeys::F5, EKeys::F6, EKeys::F7,
			EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero, EKeys::G};
		for (const FKey& Key : Keys)
		{
			UInputAction* Action = NewObject<UInputAction>(this);
			Action->ValueType = EInputActionValueType::Boolean;
			DreamActions.Add(Action);
			DreamMappings->MapKey(Action, Key);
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
			&ThisClass::HandleDreamKey, Index).GetHandle());
	}
}

void AGolemDreamPlayerController::HandleDreamKey(const int32 KeyIndex)
{
	if (KeyIndex < GolemDreamBookKeys)
	{
		RequestUseBook(KeyIndex);
	}
	else if (KeyIndex < GolemDreamBookKeys + GolemDreamCardKeys)
	{
		RequestActivateCard(KeyIndex - GolemDreamBookKeys);
	}
	else if (KeyIndex < GolemDreamBookKeys + GolemDreamCardKeys + GolemDreamShelfKeys)
	{
		RequestBuyBook(KeyIndex - GolemDreamBookKeys - GolemDreamCardKeys);
	}
	else
	{
		ToggleNotebook();
	}
}

void AGolemDreamPlayerController::ToggleNotebook()
{
	bNotebookOpen = !bNotebookOpen;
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
