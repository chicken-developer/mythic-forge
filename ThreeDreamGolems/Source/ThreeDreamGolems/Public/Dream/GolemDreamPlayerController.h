#pragma once

#include "CoreMinimal.h"
#include "PartyArena/GolemArenaPlayerController.h"
#include "Saves/GolemSaveSubsystem.h"
#include "GolemDreamPlayerController.generated.h"

class UEnhancedInputComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;

/** One action of the day and night loop with the keys that reach it on each device. */
struct THREEDREAMGOLEMS_API FGolemDreamControl
{
	/** Row of the text table that names the action ("Control.<id>"). */
	FName ActionId;
	TArray<FKey> Desktop;
	TArray<FKey> Gamepad;
};

namespace GolemDreamInput
{
	/**
	 * Every action a player has in the day and night loop with its keys on keyboard and mouse and on
	 * a gamepad (DEV_SPEC section 15: both from the start). The loop's own actions are mapped from
	 * this table; the rows of the shared controls (move, attacks, dodge) repeat what the input
	 * config maps, so that one list can be shown and checked. The gamepad layout is a working choice.
	 */
	THREEDREAMGOLEMS_API const TArray<FGolemDreamControl>& Controls();
}

/**
 * Input of the day and night loop on top of the arena controls. Books and tarot cards: F1-F4 and
 * F5-F7 use a slot directly; a gamepad steps through the seven slots (D-pad left and right) and uses
 * the chosen one (D-pad down). The interact button opens the screen of the post the Golem stands at
 * when that post has one (forge, witch Princess's shelf). Notebook, city map and pause have a key
 * and a gamepad button each. Every request goes to the host, which checks it and answers.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemDreamPlayerController : public AGolemArenaPlayerController
{
	GENERATED_BODY()

public:
	virtual void SetPlayer(UPlayer* InPlayer) override;

	void RequestBuyBook(int32 OfferIndex);
	void RequestUseBook(int32 BagSlot);
	void RequestActivateCard(int32 HoldSlot);

	/**
	 * On a guest's machine: reads the guest's own player file and hands it to the host, once per stay
	 * in the room. Called when the player state arrives; safe to call again.
	 */
	void SubmitPlayerSaveIfNeeded();

	/** How often the host has had this machine write the player's file; tests wait for it. */
	int32 GetStoredSaveCount() const { return StoredSaveCount; }

	/** Host to guest: this is your file now, keep it (DEV_SPEC section 14: at the same moments the host saves). */
	UFUNCTION(Client, Reliable)
	void ClientStorePlayerSave(FGolemPlayerSaveData Data);

	/** At a forge or at the witch Princess's shelf this opens their screen; everywhere else it asks the host. */
	virtual void RequestInteract() override;

	/** Asks the host, whatever the post: the screens' own buttons use it. */
	void RequestInteractWithHost();

	/** Moves the shared conversation on, with an answer where the line offers some. The host's request counts. */
	void RequestAdvanceDialogue(FName ChoiceId);

	/** The player's keys for the loop: opens or closes that screen. */
	void ToggleScreen(FName ControlId);
	const FGolemResult& GetLastDreamResult() const { return LastDreamResult; }

protected:
	virtual void SetupInputComponent() override;
	virtual void BeginPlay() override;
	virtual void OnRep_PlayerState() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void InstallDreamMappings();
	void RemoveDreamMappings();
	void HandleDreamControl(FName ControlId);

	UFUNCTION(Server, Reliable)
	void ServerBuyBook(int32 OfferIndex);

	UFUNCTION(Server, Reliable)
	void ServerUseBook(int32 BagSlot);

	UFUNCTION(Server, Reliable)
	void ServerActivateCard(int32 HoldSlot);

	UFUNCTION(Client, Reliable)
	void ClientReceiveDreamResult(FGolemResult Result);

	UFUNCTION(Server, Reliable)
	void ServerSubmitPlayerSave(FGolemPlayerSaveData Data);

	UFUNCTION(Server, Reliable)
	void ServerAdvanceDialogue(int64 ExpectedRevision, FName ChoiceId);

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DreamMappings;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> DreamActions;

	/** The control each action of DreamActions stands for. */
	TArray<FName> DreamActionIds;

	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> DreamMappingSubsystem;
	TWeakObjectPtr<UEnhancedInputComponent> BoundDreamInput;
	TArray<uint32> DreamBindingHandles;
	FGolemResult LastDreamResult;
	int32 StoredSaveCount = 0;
	bool bSaveSubmitted = false;
};
