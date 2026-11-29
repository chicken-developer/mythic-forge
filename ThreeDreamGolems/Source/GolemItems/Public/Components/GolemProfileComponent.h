#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Economy/GolemEconomyTypes.h"
#include "GolemProfileComponent.generated.h"

/** New balance, change, and the stable name of what caused it. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnGolemWalletChanged, int32, int32, FName);
DECLARE_MULTICAST_DELEGATE(FOnGolemProfileChanged);

/**
 * One player's wallet and weapons while they are in a room. It sits on the player state; the host
 * runs every transaction and each client receives the result. Saving it is the save module's job.
 */
UCLASS(ClassGroup = Golem, meta = (BlueprintSpawnableComponent))
class GOLEMITEMS_API UGolemProfileComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGolemProfileComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	const FGolemPlayerProfile& GetProfile() const { return Profile; }
	int32 GetDreamCoin() const { return Profile.Wallet.DreamCoin; }

	/** Authority only. Replaces the profile with a loaded or received one. */
	FGolemResult SetProfile(const FGolemPlayerProfile& InProfile);

	/** Authority only. Reason is a stable name such as NightReward, never display text. */
	FGolemResult Earn(int32 Amount, FName Reason);
	FGolemResult TrySpend(int32 Amount, FName Reason);

	/** Authority only. One tier for the weapon of a Golem slot; pays or changes nothing. */
	FGolemResult TryUpgradeWeapon(int32 GolemSlot, const TArray<FGolemWeaponTierRow>& Tiers, int32 ForgeMaxTier, float PriceScale);

	/** Authority only. Records an unlock condition this player has met; false when it was already there. */
	bool UnlockTarot(FName Condition);
	bool UnlockBook(FName Condition);

	FOnGolemWalletChanged OnWalletChanged;
	FOnGolemProfileChanged OnProfileChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool IsAuthority() const;
	void Publish(int32 Delta, FName Reason);

	UFUNCTION()
	void OnRep_Profile();

	UPROPERTY(ReplicatedUsing = OnRep_Profile)
	FGolemPlayerProfile Profile;
};
