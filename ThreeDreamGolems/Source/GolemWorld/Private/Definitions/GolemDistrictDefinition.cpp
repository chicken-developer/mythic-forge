#include "Definitions/GolemDistrictDefinition.h"

#include "Misc/DataValidation.h"
#include "Types/GolemStableIds.h"

namespace
{
	FGolemResult GolemValidateDifficulties(const TArray<FGolemDifficultyRow>& Difficulties)
	{
		if (Difficulties.IsEmpty() || Difficulties.Num() > 8)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("DistrictDifficulties"), FText::GetEmpty());
		}
		for (const FGolemDifficultyRow& Row : Difficulties)
		{
			if (!FMath::IsFinite(Row.XenonHealthScale) || Row.XenonHealthScale < 0.1f || !FMath::IsFinite(Row.XenonDamageScale)
				|| Row.XenonDamageScale < 0.1f || !FMath::IsFinite(Row.MixedVoidChance) || Row.MixedVoidChance < 0.0f
				|| Row.MixedVoidChance > 1.0f || Row.Arenas.IsEmpty())
			{
				return FGolemResult::Failure(EGolemError::InvalidData, TEXT("DistrictDifficultyRow"), FText::GetEmpty());
			}
			for (const FGolemArenaEncounter& Arena : Row.Arenas)
			{
				// DEV_SPEC section 6: every arena holds one to three Xenons.
				if (Arena.Xenons.IsEmpty() || Arena.Xenons.Num() > 3)
				{
					return FGolemResult::Failure(EGolemError::InvalidData, TEXT("DistrictArenaSize"), FText::GetEmpty());
				}
				for (const FGolemArenaXenon& Xenon : Arena.Xenons)
				{
					if (!GolemIdentity::IsValidDefinitionId(Xenon.XenonId))
					{
						return FGolemResult::Failure(EGolemError::InvalidId, TEXT("DistrictArenaXenon"), FText::GetEmpty());
					}
				}
			}
		}
		return FGolemResult::Success();
	}

	bool GolemIsFraction(const float Value)
	{
		return FMath::IsFinite(Value) && Value >= 0.0f && Value <= 1.0f;
	}
}

UGolemDistrictDefinition::UGolemDistrictDefinition()
{
	DefinitionType = TEXT("GolemDistrict");
}

const FGolemDifficultyRow* UGolemDistrictDefinition::FindDifficulty(const int32 Difficulty) const
{
	return Difficulties.IsValidIndex(Difficulty - 1) ? &Difficulties[Difficulty - 1] : nullptr;
}

FGolemDistrictSetup UGolemDistrictDefinition::MakeSetup() const
{
	FGolemDistrictSetup Setup;
	Setup.DistrictId = GetDistrictId();
	Setup.FrameId = GuardianFrameId.PrimaryAssetName;
	Setup.Shape = GuardianShape;
	return Setup;
}

FGolemResult UGolemDistrictDefinition::ValidateDistrict() const
{
	const FGolemResult Identity = ValidateIdentity();
	if (!Identity.IsSuccess())
	{
		return Identity;
	}
	if (GetDefinitionType() != FName(TEXT("GolemDistrict")))
	{
		return FGolemResult::Failure(EGolemError::TypeMismatch, GetDefinitionId(), FText::GetEmpty());
	}
	if (!GolemIdentity::IsValidDefinitionId(GuardianFrameId) || ArenaVolumeCount < 1 || ArenaVolumeCount > 32
		|| ForgeMaxTier < 1 || !FMath::IsFinite(DayFunction.WeakenedPriceScale) || DayFunction.WeakenedPriceScale < 0.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("DistrictDefinition"), FText::GetEmpty());
	}
	const FGolemResult Shape = GuardianShape.Validate();
	return Shape.IsSuccess() ? GolemValidateDifficulties(Difficulties) : Shape;
}

FGolemResult UGolemDistrictDefinition::TrySetDistrict(const FPrimaryAssetId& InGuardianFrameId, const FGolemGuardianShape& InShape,
	const int32 InArenaVolumeCount, const int32 InForgeMaxTier, const FGolemDayFunction& InDayFunction,
	const TArray<FGolemDifficultyRow>& InDifficulties)
{
	const FGolemResult Shape = InShape.Validate();
	if (!Shape.IsSuccess())
	{
		return Shape;
	}
	const FGolemResult Rows = GolemValidateDifficulties(InDifficulties);
	if (!Rows.IsSuccess())
	{
		return Rows;
	}
	if (!GolemIdentity::IsValidDefinitionId(InGuardianFrameId) || InArenaVolumeCount < 1 || InArenaVolumeCount > 32
		|| InForgeMaxTier < 1 || !FMath::IsFinite(InDayFunction.WeakenedPriceScale) || InDayFunction.WeakenedPriceScale < 0.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("DistrictDefinition"), FText::GetEmpty());
	}
	GuardianFrameId = InGuardianFrameId;
	GuardianShape = InShape;
	ArenaVolumeCount = InArenaVolumeCount;
	ForgeMaxTier = InForgeMaxTier;
	DayFunction = InDayFunction;
	Difficulties = InDifficulties;
	return FGolemResult::Success();
}

#if WITH_EDITOR
EDataValidationResult UGolemDistrictDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Parent = Super::IsDataValid(Context);
	const FGolemResult Result = ValidateDistrict();
	if (!Result.IsSuccess())
	{
		Context.AddError(FText::FromName(Result.Context));
		return EDataValidationResult::Invalid;
	}
	return Parent == EDataValidationResult::Invalid ? Parent : EDataValidationResult::Valid;
}
#endif

UGolemWorldRulesDefinition::UGolemWorldRulesDefinition()
{
	DefinitionType = TEXT("GolemWorldRules");
}

float UGolemWorldRulesDefinition::GetSaturation(const EGolemDistrictState State) const
{
	switch (State)
	{
	case EGolemDistrictState::Normal:
		return NormalSaturation;
	case EGolemDistrictState::Weakened:
		return WeakenedSaturation;
	case EGolemDistrictState::Critical:
		return CriticalSaturation;
	default:
		return LockedSaturation;
	}
}

FGolemResult UGolemWorldRulesDefinition::ValidateRules() const
{
	const FGolemResult Identity = ValidateIdentity();
	if (!Identity.IsSuccess())
	{
		return Identity;
	}
	if (GetDefinitionType() != FName(TEXT("GolemWorldRules")) || HoursPerDay < 0 || HoursPerDay > 24 || DistrictOrder.IsEmpty()
		|| !GolemIsFraction(NormalSaturation) || !GolemIsFraction(WeakenedSaturation) || !GolemIsFraction(CriticalSaturation)
		|| !GolemIsFraction(LockedSaturation) || !FMath::IsFinite(SaturationBlendSeconds) || SaturationBlendSeconds < 0.0f
		|| !FMath::IsFinite(WakeLeaveDistance) || WakeLeaveDistance < 0.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WorldRules"), FText::GetEmpty());
	}
	TSet<FName> Seen;
	for (const FName District : DistrictOrder)
	{
		if (!GolemIdentity::IsValidIdentifier(District) || Seen.Contains(District))
		{
			return FGolemResult::Failure(EGolemError::InvalidId, TEXT("WorldRulesDistrictOrder"), FText::GetEmpty());
		}
		Seen.Add(District);
	}
	return FGolemResult::Success();
}

FGolemResult UGolemWorldRulesDefinition::TrySetRules(const int32 InHoursPerDay, const TArray<FName>& InDistrictOrder,
	const float InNormalSaturation, const float InWeakenedSaturation, const float InCriticalSaturation,
	const float InLockedSaturation, const float InBlendSeconds, const float InWakeLeaveDistance)
{
	TSet<FName> Seen;
	for (const FName District : InDistrictOrder)
	{
		if (!GolemIdentity::IsValidIdentifier(District) || Seen.Contains(District))
		{
			return FGolemResult::Failure(EGolemError::InvalidId, TEXT("WorldRulesDistrictOrder"), FText::GetEmpty());
		}
		Seen.Add(District);
	}
	if (InHoursPerDay < 0 || InHoursPerDay > 24 || InDistrictOrder.IsEmpty() || !GolemIsFraction(InNormalSaturation)
		|| !GolemIsFraction(InWeakenedSaturation) || !GolemIsFraction(InCriticalSaturation) || !GolemIsFraction(InLockedSaturation)
		|| !FMath::IsFinite(InBlendSeconds) || InBlendSeconds < 0.0f || !FMath::IsFinite(InWakeLeaveDistance)
		|| InWakeLeaveDistance < 0.0f)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WorldRules"), FText::GetEmpty());
	}
	HoursPerDay = InHoursPerDay;
	DistrictOrder = InDistrictOrder;
	NormalSaturation = InNormalSaturation;
	WeakenedSaturation = InWeakenedSaturation;
	CriticalSaturation = InCriticalSaturation;
	LockedSaturation = InLockedSaturation;
	SaturationBlendSeconds = InBlendSeconds;
	WakeLeaveDistance = InWakeLeaveDistance;
	return FGolemResult::Success();
}

#if WITH_EDITOR
EDataValidationResult UGolemWorldRulesDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Parent = Super::IsDataValid(Context);
	const FGolemResult Result = ValidateRules();
	if (!Result.IsSuccess())
	{
		Context.AddError(FText::FromName(Result.Context));
		return EDataValidationResult::Invalid;
	}
	return Parent == EDataValidationResult::Invalid ? Parent : EDataValidationResult::Valid;
}
#endif
