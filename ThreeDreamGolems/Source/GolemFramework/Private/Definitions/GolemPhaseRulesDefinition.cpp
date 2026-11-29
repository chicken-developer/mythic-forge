#include "Definitions/GolemPhaseRulesDefinition.h"

#include "Misc/DataValidation.h"

UGolemPhaseRulesDefinition::UGolemPhaseRulesDefinition()
{
	DefinitionType = TEXT("GolemPhaseRules");
}

FGolemResult UGolemPhaseRulesDefinition::ValidateRules() const
{
	const FGolemResult Identity = ValidateIdentity();
	if (!Identity.IsSuccess())
	{
		return Identity;
	}
	if (GetDefinitionType() != FName(TEXT("GolemPhaseRules")))
	{
		return FGolemResult::Failure(EGolemError::TypeMismatch, GetDefinitionId(), FText::GetEmpty());
	}
	const FGolemResult TuningResult = Tuning.Validate();
	return TuningResult.IsSuccess() ? Night.Validate() : TuningResult;
}

FGolemResult UGolemPhaseRulesDefinition::TrySetNightTuning(const FGolemNightTuning& InNight)
{
	const FGolemResult Result = InNight.Validate();
	if (Result.IsSuccess())
	{
		Night = InNight;
	}
	return Result;
}

FGolemResult UGolemPhaseRulesDefinition::TrySetTuning(const FGolemPhaseTuning& InTuning)
{
	const FGolemResult Result = InTuning.Validate();
	if (Result.IsSuccess())
	{
		Tuning = InTuning;
	}
	return Result;
}

#if WITH_EDITOR
EDataValidationResult UGolemPhaseRulesDefinition::IsDataValid(FDataValidationContext& Context) const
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
