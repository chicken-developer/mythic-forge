#pragma once

#include "CoreMinimal.h"
#include "PartyArena/GolemArenaPlayerController.h"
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

	void ToggleNotebook();
	bool IsNotebookOpen() const { return bNotebookOpen; }
	const FGolemResult& GetLastDreamResult() const { return LastDreamResult; }

protected:
	virtual void SetupInputComponent() override;
	virtual void BeginPlay() override;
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

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DreamMappings;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> DreamActions;

	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> DreamMappingSubsystem;
	TWeakObjectPtr<UEnhancedInputComponent> BoundDreamInput;
	TArray<uint32> DreamBindingHandles;
	FGolemResult LastDreamResult;
	bool bNotebookOpen = false;
};
