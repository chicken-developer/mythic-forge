#include "Components/GolemProfileComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UGolemProfileComponent::UGolemProfileComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UGolemProfileComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UGolemProfileComponent, Profile);
}

void UGolemProfileComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnWalletChanged.Clear();
	OnProfileChanged.Clear();
	Super::EndPlay(EndPlayReason);
}

bool UGolemProfileComponent::IsAuthority() const
{
	return GetOwner() != nullptr && GetOwner()->HasAuthority();
}

void UGolemProfileComponent::Publish(const int32 Delta, const FName Reason)
{
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
	if (Delta != 0)
	{
		OnWalletChanged.Broadcast(Profile.Wallet.DreamCoin, Delta, Reason);
	}
	OnProfileChanged.Broadcast();
}

FGolemResult UGolemProfileComponent::SetProfile(const FGolemPlayerProfile& InProfile)
{
	if (!IsAuthority())
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("SetProfile"), FText::GetEmpty());
	}
	const FGolemResult Validation = InProfile.Validate();
	if (!Validation.IsSuccess())
	{
		return Validation;
	}
	const int32 Revision = Profile.Wallet.Revision;
	Profile = InProfile;
	Profile.Wallet.Revision = Revision + 1;
	Publish(0, NAME_None);
	return FGolemResult::Success();
}

FGolemResult UGolemProfileComponent::Earn(const int32 Amount, const FName Reason)
{
	if (!IsAuthority())
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("WalletEarn"), FText::GetEmpty());
	}
	const FGolemResult Result = Profile.Wallet.Earn(Amount);
	if (Result.IsSuccess())
	{
		Publish(Amount, Reason);
	}
	return Result;
}

FGolemResult UGolemProfileComponent::TrySpend(const int32 Amount, const FName Reason)
{
	if (!IsAuthority())
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("WalletSpend"), FText::GetEmpty());
	}
	const FGolemResult Result = Profile.Wallet.TrySpend(Amount);
	if (Result.IsSuccess())
	{
		Publish(-Amount, Reason);
	}
	return Result;
}

FGolemResult UGolemProfileComponent::TryUpgradeWeapon(const int32 GolemSlot, const TArray<FGolemWeaponTierRow>& Tiers,
	const int32 ForgeMaxTier, const float PriceScale)
{
	if (!IsAuthority())
	{
		return FGolemResult::Failure(EGolemError::NotAuthority, TEXT("WeaponUpgrade"), FText::GetEmpty());
	}
	if (!Profile.WeaponTiers.IsValidIndex(GolemSlot))
	{
		return FGolemResult::Failure(EGolemError::OutOfRange, TEXT("WeaponSlot"), FText::GetEmpty());
	}
	const int32 Before = Profile.Wallet.DreamCoin;
	const FGolemResult Result = GolemWeaponRules::TryUpgrade(Profile.Wallet, Profile.WeaponTiers[GolemSlot], Tiers, ForgeMaxTier,
		PriceScale);
	if (Result.IsSuccess())
	{
		Publish(Profile.Wallet.DreamCoin - Before, TEXT("WeaponUpgrade"));
	}
	return Result;
}

bool UGolemProfileComponent::UnlockTarot(const FName Condition)
{
	if (!IsAuthority() || Condition.IsNone() || Profile.UnlockedTarot.Contains(Condition))
	{
		return false;
	}
	Profile.UnlockedTarot.Add(Condition);
	Publish(0, NAME_None);
	return true;
}

bool UGolemProfileComponent::UnlockBook(const FName Condition)
{
	if (!IsAuthority() || Condition.IsNone() || Profile.UnlockedBooks.Contains(Condition))
	{
		return false;
	}
	Profile.UnlockedBooks.Add(Condition);
	Publish(0, NAME_None);
	return true;
}

void UGolemProfileComponent::OnRep_Profile()
{
	OnProfileChanged.Broadcast();
}
