#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "Components/ActorComponent.h"
#include "Economy/GolemEconomyTypes.h"
#include "GolemDreamKitComponent.generated.h"

class UGolemAbilitySystemComponent;
class UGolemEconomyDefinition;
class UGolemProfileComponent;
class UGolemStatusComponent;

DECLARE_MULTICAST_DELEGATE(FOnGolemKitChanged);

/** Runs the effect of one book for the Golem that uses it. Combat code binds it; the kit only owns the bag. */
DECLARE_DELEGATE_RetVal_TwoParams(FGolemResult, FGolemBookExecutor, AActor*, const FGolemSkillBookRow&);

/**
 * What one Golem carries through a night (DEV_SPEC sections 8 and 9): up to four skill books, each
 * good for one use, up to three tarot cards, one of them active at a time, and the shelf the witch
 * Princess shows it. Everything is gone on waking. The host changes it; clients receive it.
 */
UCLASS(ClassGroup = Golem, meta = (BlueprintSpawnableComponent))
class GOLEMITEMS_API UGolemDreamKitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGolemDreamKitComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Authority only. The economy asset supplies bag sizes, prices and the two tables. */
	FGolemResult ConfigureKit(const UGolemEconomyDefinition* InEconomy);

	const TArray<FName>& GetBooks() const { return Books; }
	const TArray<FName>& GetCards() const { return Cards; }
	const TArray<FName>& GetShopOffer() const { return ShopOffer; }
	bool IsOfferPurchased(int32 OfferIndex) const { return (ShopPurchasedMask & (1u << OfferIndex)) != 0; }
	FName GetActiveCard() const { return ActiveCard; }
	double GetActiveCardEndServerTime() const { return ActiveCardEndServerTime; }

	/** Authority only. Fails with CapacityExceeded when the bag is full. */
	FGolemResult TryAddBook(FName BookId);

	/** Authority only. Puts a new shelf up for this Golem; nothing on it is bought yet. */
	FGolemResult SetShopOffer(const TArray<FName>& Offer);
	void ClearShopOffer();

	/** Authority only. Buys one book off the shelf with Payer's DreamCoin: paid and in the bag, or nothing changed. */
	FGolemResult TryBuyOffer(int32 OfferIndex, UGolemProfileComponent* Payer);

	/** Authority only. Uses the book in a bag slot. A downed Golem cannot; a book whose effect fails is kept. */
	FGolemResult TryUseBook(int32 BagSlot);

	FGolemBookExecutor BookExecutor;

	/** Authority only. Fails with CapacityExceeded when the Golem already holds its limit. */
	FGolemResult TryAddCard(FName CardId);

	/** Authority only. Turns a held card on for its duration; one card at a time. */
	FGolemResult TryActivateCard(int32 HoldSlot);
	FGolemResult TryActivateCardAt(int32 HoldSlot, double Now);

	/** Ends the active card when its time is up. The tick calls it. */
	void AdvanceTo(double Now);

	/** Authority only. Waking: books, cards, the active card and the shelf are all gone. */
	void ClearForWake();

	FOnGolemKitChanged OnKitChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool IsAuthority() const;
	bool IsOwnerStanding() const;
	void EndActiveCard();
	void Publish();

	UFUNCTION()
	void OnRep_Kit();

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	TArray<FName> Books;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	TArray<FName> Cards;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	TArray<FName> ShopOffer;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	uint8 ShopPurchasedMask = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	FName ActiveCard;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	double ActiveCardEndServerTime = 0.0;

	UPROPERTY(Transient)
	TObjectPtr<const UGolemEconomyDefinition> Economy;

	FActiveGameplayEffectHandle ActiveCardEffect;
};
