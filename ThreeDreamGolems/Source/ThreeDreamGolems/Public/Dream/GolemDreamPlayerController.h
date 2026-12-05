#pragma once

#include "CoreMinimal.h"
#include "PartyArena/GolemArenaPlayerController.h"
#include "Saves/GolemSaveSubsystem.h"
#include "GolemDreamPlayerController.generated.h"

class UEnhancedInputComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;

/**
 * Input of the day and night loop on top of the arena controls: F1-F4 use the book in that bag slot,
 * F5-F7 turn the tarot card in that slot, 5-0 buy the book in that place of the witch Princess's
 * shelf, G opens the notebook. Grey-box bindings; the full input screen is part of M2. Every request
 * goes to the host, which checks it and answers.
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

	void ToggleNotebook();
	bool IsNotebookOpen() const { return bNotebookOpen; }
	const FGolemResult& GetLastDreamResult() const { return LastDreamResult; }

protected:
	virtual void SetupInputComponent() override;
	virtual void BeginPlay() override;
	virtual void OnRep_PlayerState() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void InstallDreamMappings();
	void RemoveDreamMappings();
	void HandleDreamKey(int32 KeyIndex);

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

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DreamMappings;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> DreamActions;

	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> DreamMappingSubsystem;
	TWeakObjectPtr<UEnhancedInputComponent> BoundDreamInput;
	TArray<uint32> DreamBindingHandles;
	FGolemResult LastDreamResult;
	int32 StoredSaveCount = 0;
	bool bNotebookOpen = false;
	bool bSaveSubmitted = false;
};
