#include "Economy/GolemEconomyTypes.h"

#include "Abilities/GameplayAbility.h"
#include "GameplayEffect.h"
#include "Tags/GolemGameplayTags.h"

#define LOCTEXT_NAMESPACE "GolemEconomy"

namespace
{
	/** Takes Count ids out of Pool in a seeded order; a pool that is too small is gone through again. */
	void GolemTakeFromPool(FGolemSeedStream& Stream, TArray<FName> Pool, const int32 Count, TArray<FName>& OutOffer)
	{
		if (Pool.IsEmpty())
		{
			return;
		}
		Stream.Shuffle(Pool);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			OutOffer.Add(Pool[Index % Pool.Num()]);
		}
	}
}

FGolemResult FGolemWallet::Earn(const int32 Amount)
{
	if (Amount < 0 || Amount > 100000000 - DreamCoin)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WalletEarn"), FText::GetEmpty());
	}
	DreamCoin += Amount;
	++Revision;
	return FGolemResult::Success();
}

FGolemResult FGolemWallet::TrySpend(const int32 Amount)
{
	if (Amount < 0)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WalletSpend"), FText::GetEmpty());
	}
	if (Amount > DreamCoin)
	{
		return FGolemResult::Failure(EGolemError::InsufficientResources, TEXT("WalletSpend"),
			LOCTEXT("NotEnoughCoin", "Not enough DreamCoin."));
	}
	DreamCoin -= Amount;
	++Revision;
	return FGolemResult::Success();
}

FGolemResult FGolemSkillBookRow::Validate() const
{
	const bool bClass = ClassTag == GolemGameplayTags::Class_Warrior || ClassTag == GolemGameplayTags::Class_Hunter
		|| ClassTag == GolemGameplayTags::Class_Mage || ClassTag == GolemGameplayTags::Class_Any;
	if (BookId.IsNone() || !bClass || Tier < 1 || Tier > 3 || !FMath::IsFinite(Radius) || Radius < 0.0f
		|| !FMath::IsFinite(Range) || Range < 0.0f || !FMath::IsFinite(Duration) || Duration < 0.0f || !FMath::IsFinite(Magnitude)
		|| !FMath::IsFinite(Lifetime) || Lifetime < 0.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, BookId, FText::GetEmpty());
	}
	return FGolemResult::Success();
}

FGolemResult FGolemTarotCardRow::Validate() const
{
	if (CardId.IsNone() || !FMath::IsFinite(PowerScale) || PowerScale < 0.1f || !FMath::IsFinite(ColorHoldBonus)
		|| !FMath::IsFinite(MoveSpeedScale) || MoveSpeedScale < 0.1f || !FMath::IsFinite(RegenPerSecond) || RegenPerSecond < 0.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, CardId, FText::GetEmpty());
	}
	return FGolemResult::Success();
}

FGolemResult FGolemPlayerProfile::Validate() const
{
	if (Wallet.DreamCoin < 0 || WeaponTiers.Num() != 3)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("PlayerProfile"), FText::GetEmpty());
	}
	for (const int32 Tier : WeaponTiers)
	{
		if (Tier < 1 || Tier > 16)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("PlayerProfileWeapon"), FText::GetEmpty());
		}
	}
	return FGolemResult::Success();
}

int32 GolemEconomyRules::NightCoinsPerGolem(const FGolemCoinSources& Sources, const bool bGatePassed, const int32 ArenasCleared,
	const bool bGuardianDefeated, const int32 Difficulty)
{
	const int32 Base = (bGatePassed ? Sources.DreamGate : 0) + FMath::Max(ArenasCleared, 0) * Sources.PerArena
		+ (bGuardianDefeated ? Sources.Guardian : 0);
	const float Scale = Sources.DifficultyScale.IsValidIndex(Difficulty - 1) ? Sources.DifficultyScale[Difficulty - 1] : 1.0f;
	return FMath::Max(FMath::RoundToInt(static_cast<float>(Base) * Scale), 0);
}

bool GolemBookShop::IsOnShelf(const FGolemSkillBookRow& Row, const TArray<FName>& UnlockedBooks)
{
	return Row.UnlockCondition.IsNone() || UnlockedBooks.Contains(Row.UnlockCondition);
}

int32 GolemBookShop::PriceOf(const FGolemSkillBookRow& Row, const FGolemBookRules& Rules)
{
	return Rules.TierPrices.IsValidIndex(Row.Tier - 1) ? Rules.TierPrices[Row.Tier - 1] : INDEX_NONE;
}

TArray<FName> GolemBookShop::BuildOffer(const int32 NightSeed, const int32 Visit, const int32 GolemSlot,
	const FGameplayTag& ClassTag, const TArray<FGolemSkillBookRow>& Rows, const FGolemBookRules& Rules,
	const TArray<FName>& UnlockedBooks)
{
	TArray<FName> ClassPool;
	TArray<FName> CommonPool;
	TArray<FName> AnyPool;
	for (const FGolemSkillBookRow& Row : Rows)
	{
		// A shelf only shows books this Golem can use: its own class and the common ones.
		if (!IsOnShelf(Row, UnlockedBooks) || PriceOf(Row, Rules) == INDEX_NONE)
		{
			continue;
		}
		if (Row.ClassTag == ClassTag)
		{
			ClassPool.Add(Row.BookId);
			AnyPool.Add(Row.BookId);
		}
		else if (Row.ClassTag == GolemGameplayTags::Class_Any)
		{
			CommonPool.Add(Row.BookId);
			AnyPool.Add(Row.BookId);
		}
	}
	FGolemSeedStream Stream(GolemSeed::Mix(GolemSeed::Mix(static_cast<uint32>(NightSeed), static_cast<uint32>(Visit) + 0x53484F50u),
		static_cast<uint32>(GolemSlot)));
	TArray<FName> Offer;
	GolemTakeFromPool(Stream, ClassPool, Rules.ClassOffers, Offer);
	GolemTakeFromPool(Stream, CommonPool, Rules.CommonOffers, Offer);
	GolemTakeFromPool(Stream, AnyPool, Rules.AnyOffers, Offer);
	return Offer;
}

FName GolemBookShop::FreeBook(const int32 NightSeed, const int32 GolemSlot, const FGameplayTag& ClassTag,
	const TArray<FGolemSkillBookRow>& Rows, const TArray<FName>& UnlockedBooks)
{
	TArray<FName> Pool;
	for (const FGolemSkillBookRow& Row : Rows)
	{
		if (Row.Tier == 1 && Row.ClassTag == ClassTag && IsOnShelf(Row, UnlockedBooks))
		{
			Pool.Add(Row.BookId);
		}
	}
	if (Pool.IsEmpty())
	{
		return NAME_None;
	}
	FGolemSeedStream Stream(GolemSeed::Mix(GolemSeed::Mix(static_cast<uint32>(NightSeed), 0x46524545u), static_cast<uint32>(GolemSlot)));
	return Pool[Stream.RandRange(0, Pool.Num() - 1)];
}

const FGolemSkillBookRow* GolemBookShop::FindRow(const TArray<FGolemSkillBookRow>& Rows, const FName BookId)
{
	return Rows.FindByPredicate([BookId](const FGolemSkillBookRow& Row) { return Row.BookId == BookId; });
}

bool GolemTarotRules::RollDrop(FGolemSeedStream& Stream, const bool bElite, const FGolemTarotRules& Rules)
{
	return Stream.Fraction() < (bElite ? Rules.EliteDropChance : Rules.NormalDropChance);
}

FName GolemTarotRules::PickCard(FGolemSeedStream& Stream, const TArray<FGolemTarotCardRow>& Rows, const TArray<FName>& UnlockedTarot)
{
	TArray<FName> Pool;
	for (const FGolemTarotCardRow& Row : Rows)
	{
		if (Row.UnlockCondition.IsNone() || UnlockedTarot.Contains(Row.UnlockCondition))
		{
			Pool.Add(Row.CardId);
		}
	}
	return Pool.IsEmpty() ? NAME_None : Pool[Stream.RandRange(0, Pool.Num() - 1)];
}

int32 GolemTarotRules::ChooseReceiver(const TConstArrayView<int32> HeldCounts, const int32 HoldSize)
{
	int32 Best = INDEX_NONE;
	for (int32 Slot = 0; Slot < HeldCounts.Num(); ++Slot)
	{
		if (HeldCounts[Slot] < HoldSize && (Best == INDEX_NONE || HeldCounts[Slot] < HeldCounts[Best]))
		{
			Best = Slot;
		}
	}
	return Best;
}

const FGolemTarotCardRow* GolemTarotRules::FindRow(const TArray<FGolemTarotCardRow>& Rows, const FName CardId)
{
	return Rows.FindByPredicate([CardId](const FGolemTarotCardRow& Row) { return Row.CardId == CardId; });
}

const FGolemWeaponTierRow* GolemWeaponRules::FindTier(const TArray<FGolemWeaponTierRow>& Tiers, const int32 Tier)
{
	return Tiers.IsValidIndex(Tier - 1) ? &Tiers[Tier - 1] : nullptr;
}

FGolemResult GolemWeaponRules::GetUpgradePrice(const TArray<FGolemWeaponTierRow>& Tiers, const int32 CurrentTier,
	const int32 ForgeMaxTier, const float PriceScale, int32& OutPrice)
{
	OutPrice = 0;
	const FGolemWeaponTierRow* Next = FindTier(Tiers, CurrentTier + 1);
	if (FindTier(Tiers, CurrentTier) == nullptr || !FMath::IsFinite(PriceScale) || PriceScale < 0.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WeaponTier"), FText::GetEmpty());
	}
	if (Next == nullptr)
	{
		return FGolemResult::Failure(EGolemError::CapacityExceeded, TEXT("WeaponMaxTier"),
			LOCTEXT("WeaponMax", "This weapon cannot be improved further."));
	}
	if (CurrentTier + 1 > ForgeMaxTier)
	{
		return FGolemResult::Failure(EGolemError::CapacityExceeded, TEXT("ForgeMaxTier"),
			LOCTEXT("ForgeMax", "This forge cannot make a higher tier."));
	}
	OutPrice = FMath::RoundToInt(static_cast<float>(Next->UpgradeCost) * PriceScale);
	return FGolemResult::Success();
}

FGolemResult GolemWeaponRules::TryUpgrade(FGolemWallet& Wallet, int32& InOutTier, const TArray<FGolemWeaponTierRow>& Tiers,
	const int32 ForgeMaxTier, const float PriceScale)
{
	int32 Price = 0;
	const FGolemResult PriceResult = GetUpgradePrice(Tiers, InOutTier, ForgeMaxTier, PriceScale, Price);
	if (!PriceResult.IsSuccess())
	{
		return PriceResult;
	}
	const FGolemResult Payment = Wallet.TrySpend(Price);
	if (!Payment.IsSuccess())
	{
		return Payment;
	}
	++InOutTier;
	return FGolemResult::Success();
}

FGolemAttributeDefaults GolemWeaponRules::ApplyTier(const FGolemAttributeDefaults& Base, const FGolemWeaponTierRow& Tier)
{
	FGolemAttributeDefaults Result = Base;
	Result.Power = Base.Power * Tier.PowerScale;
	Result.MaxHealth = Base.MaxHealth * Tier.HealthScale;
	return Result;
}

#undef LOCTEXT_NAMESPACE
