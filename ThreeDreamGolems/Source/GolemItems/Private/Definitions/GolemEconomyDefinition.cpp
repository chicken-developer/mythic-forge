#include "Definitions/GolemEconomyDefinition.h"

#include "Attributes/GolemAttributeSet.h"
#include "Engine/DataTable.h"
#include "Misc/DataValidation.h"
#include "Tags/GolemGameplayTags.h"

UGolemTarotEffect::UGolemTarotEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	FSetByCallerFloat Duration;
	Duration.DataTag = GolemGameplayTags::Data_Tarot_Duration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(Duration);

	// A multiplier of 1 and a bonus of 0 change nothing, so one effect serves every card.
	FGameplayModifierInfo& Power = Modifiers.AddDefaulted_GetRef();
	Power.Attribute = UGolemAttributeSet::GetPowerAttribute();
	Power.ModifierOp = EGameplayModOp::MultiplyAdditive;
	FSetByCallerFloat PowerScale;
	PowerScale.DataTag = GolemGameplayTags::Data_Tarot_PowerScale;
	Power.ModifierMagnitude = FGameplayEffectModifierMagnitude(PowerScale);

	FGameplayModifierInfo& ColorHold = Modifiers.AddDefaulted_GetRef();
	ColorHold.Attribute = UGolemAttributeSet::GetColorHoldAttribute();
	ColorHold.ModifierOp = EGameplayModOp::AddBase;
	FSetByCallerFloat ColorHoldBonus;
	ColorHoldBonus.DataTag = GolemGameplayTags::Data_Tarot_ColorHoldBonus;
	ColorHold.ModifierMagnitude = FGameplayEffectModifierMagnitude(ColorHoldBonus);
}

UGolemEconomyDefinition::UGolemEconomyDefinition()
{
	DefinitionType = TEXT("GolemEconomy");
}

TArray<FGolemSkillBookRow> UGolemEconomyDefinition::GetSkillBooks() const
{
	TArray<FGolemSkillBookRow> Rows;
	if (SkillBooks != nullptr && SkillBooks->GetRowStruct() == FGolemSkillBookRow::StaticStruct())
	{
		TArray<FName> Names = SkillBooks->GetRowNames();
		Names.Sort(FNameLexicalLess());
		for (const FName Name : Names)
		{
			if (const FGolemSkillBookRow* Row = SkillBooks->FindRow<FGolemSkillBookRow>(Name, TEXT("GolemEconomy"), false))
			{
				Rows.Add(*Row);
			}
		}
	}
	return Rows;
}

TArray<FGolemTarotCardRow> UGolemEconomyDefinition::GetTarotCards() const
{
	TArray<FGolemTarotCardRow> Rows;
	if (TarotCards != nullptr && TarotCards->GetRowStruct() == FGolemTarotCardRow::StaticStruct())
	{
		TArray<FName> Names = TarotCards->GetRowNames();
		Names.Sort(FNameLexicalLess());
		for (const FName Name : Names)
		{
			if (const FGolemTarotCardRow* Row = TarotCards->FindRow<FGolemTarotCardRow>(Name, TEXT("GolemEconomy"), false))
			{
				Rows.Add(*Row);
			}
		}
	}
	return Rows;
}

FGolemResult UGolemEconomyDefinition::ValidateNumbers(const FGolemCoinSources& InCoinSources, const FGolemBookRules& InBookRules,
	const FGolemTarotRules& InTarotRules, const TArray<FGolemWeaponTierRow>& InWeaponTiers)
{
	if (InCoinSources.DreamGate < 0 || InCoinSources.PerArena < 0 || InCoinSources.Guardian < 0
		|| InCoinSources.DifficultyScale.IsEmpty())
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyCoinSources"), FText::GetEmpty());
	}
	for (const float Scale : InCoinSources.DifficultyScale)
	{
		if (!FMath::IsFinite(Scale) || Scale <= 0.0f)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyDifficultyScale"), FText::GetEmpty());
		}
	}
	if (InBookRules.BagSize < 1 || InBookRules.BagSize > 8 || InBookRules.TierPrices.IsEmpty() || InBookRules.ClassOffers < 0
		|| InBookRules.CommonOffers < 0 || InBookRules.AnyOffers < 0 || InBookRules.OfferCount() < 1 || InBookRules.OfferCount() > 8)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyBookRules"), FText::GetEmpty());
	}
	for (const int32 Price : InBookRules.TierPrices)
	{
		if (Price < 0)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyBookPrice"), FText::GetEmpty());
		}
	}
	if (InTarotRules.HoldSize < 1 || InTarotRules.HoldSize > 8 || !FMath::IsFinite(InTarotRules.ActiveSeconds)
		|| InTarotRules.ActiveSeconds <= 0.0f || InTarotRules.NormalDropChance < 0.0f || InTarotRules.NormalDropChance > 1.0f
		|| InTarotRules.EliteDropChance < 0.0f || InTarotRules.EliteDropChance > 1.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyTarotRules"), FText::GetEmpty());
	}
	if (InWeaponTiers.IsEmpty() || InWeaponTiers[0].UpgradeCost != 0)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyWeaponTiers"), FText::GetEmpty());
	}
	for (const FGolemWeaponTierRow& Tier : InWeaponTiers)
	{
		if (Tier.UpgradeCost < 0 || !FMath::IsFinite(Tier.PowerScale) || Tier.PowerScale < 0.1f
			|| !FMath::IsFinite(Tier.HealthScale) || Tier.HealthScale < 0.1f || Tier.StoneSlots < 0)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyWeaponTier"), FText::GetEmpty());
		}
	}
	return FGolemResult::Success();
}

FGolemResult UGolemEconomyDefinition::ValidateEconomy() const
{
	const FGolemResult Identity = ValidateIdentity();
	if (!Identity.IsSuccess())
	{
		return Identity;
	}
	if (GetDefinitionType() != FName(TEXT("GolemEconomy")))
	{
		return FGolemResult::Failure(EGolemError::TypeMismatch, GetDefinitionId(), FText::GetEmpty());
	}
	const FGolemResult Numbers = ValidateNumbers(CoinSources, BookRules, TarotRules, WeaponTiers);
	if (!Numbers.IsSuccess())
	{
		return Numbers;
	}
	if (SkillBooks == nullptr || SkillBooks->GetRowStruct() != FGolemSkillBookRow::StaticStruct()
		|| TarotCards == nullptr || TarotCards->GetRowStruct() != FGolemTarotCardRow::StaticStruct())
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyTables"), FText::GetEmpty());
	}
	TSet<FName> Seen;
	for (const FGolemSkillBookRow& Row : GetSkillBooks())
	{
		const FGolemResult RowResult = Row.Validate();
		if (!RowResult.IsSuccess() || Seen.Contains(Row.BookId))
		{
			return RowResult.IsSuccess() ? FGolemResult::Failure(EGolemError::DuplicateId, Row.BookId, FText::GetEmpty()) : RowResult;
		}
		Seen.Add(Row.BookId);
	}
	Seen.Reset();
	for (const FGolemTarotCardRow& Row : GetTarotCards())
	{
		const FGolemResult RowResult = Row.Validate();
		if (!RowResult.IsSuccess() || Seen.Contains(Row.CardId))
		{
			return RowResult.IsSuccess() ? FGolemResult::Failure(EGolemError::DuplicateId, Row.CardId, FText::GetEmpty()) : RowResult;
		}
		Seen.Add(Row.CardId);
	}
	return FGolemResult::Success();
}

FGolemResult UGolemEconomyDefinition::TrySetEconomy(const FGolemCoinSources& InCoinSources, const FGolemBookRules& InBookRules,
	const FGolemTarotRules& InTarotRules, const TArray<FGolemWeaponTierRow>& InWeaponTiers)
{
	const FGolemResult Result = ValidateNumbers(InCoinSources, InBookRules, InTarotRules, InWeaponTiers);
	if (Result.IsSuccess())
	{
		CoinSources = InCoinSources;
		BookRules = InBookRules;
		TarotRules = InTarotRules;
		WeaponTiers = InWeaponTiers;
	}
	return Result;
}

FGolemResult UGolemEconomyDefinition::TrySetTables(UDataTable* InSkillBooks, UDataTable* InTarotCards)
{
	if (InSkillBooks == nullptr || InSkillBooks->GetRowStruct() != FGolemSkillBookRow::StaticStruct()
		|| InTarotCards == nullptr || InTarotCards->GetRowStruct() != FGolemTarotCardRow::StaticStruct())
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("EconomyTables"), FText::GetEmpty());
	}
	SkillBooks = InSkillBooks;
	TarotCards = InTarotCards;
	return FGolemResult::Success();
}

#if WITH_EDITOR
EDataValidationResult UGolemEconomyDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Parent = Super::IsDataValid(Context);
	const FGolemResult Result = ValidateEconomy();
	if (!Result.IsSuccess())
	{
		Context.AddError(FText::FromName(Result.Context));
		return EDataValidationResult::Invalid;
	}
	return Parent == EDataValidationResult::Invalid ? Parent : EDataValidationResult::Valid;
}
#endif
