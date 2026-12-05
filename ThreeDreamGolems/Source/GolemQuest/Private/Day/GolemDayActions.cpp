#include "Day/GolemDayActions.h"

void FGolemNotebook::RecordGuardian(const FGolemGuardianPlan& Guardian, const int32 PartsKnown, const bool bDefeated)
{
	if (!Guardian.IsValid())
	{
		return;
	}
	FGolemNotebookPage* Existing = Pages.FindByPredicate([&Guardian](const FGolemNotebookPage& Page)
	{
		return Page.Guardian.DistrictId == Guardian.DistrictId && Page.Guardian.DayNumber == Guardian.DayNumber;
	});
	if (Existing == nullptr)
	{
		Existing = &Pages.AddDefaulted_GetRef();
		Existing->Guardian = Guardian;
	}
	Existing->PartsKnown = FMath::Clamp(FMath::Max(Existing->PartsKnown, PartsKnown), 0, GolemCluePartCount);
	Existing->bDefeated |= bDefeated;
}

FGolemResult GolemDayActions::TrySpendHour(FGolemWorldProgress& Progress)
{
	if (Progress.HoursLeft <= 0)
	{
		return FGolemResult::Failure(EGolemError::InsufficientResources, TEXT("FreeHours"), FText::GetEmpty());
	}
	--Progress.HoursLeft;
	return FGolemResult::Success();
}

FGolemResult GolemDayActions::TryInvestigate(FGolemWorldProgress& Progress, const FName DistrictId, EGolemCluePart& OutPart)
{
	OutPart = EGolemCluePart::ColorSet;
	const FGolemDistrictProgress* District = Progress.FindDistrict(DistrictId);
	if (District == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotFound, DistrictId, FText::GetEmpty());
	}
	if (!GolemDistrictRules::IsOpen(District->State) || Progress.FindGuardian(DistrictId) == nullptr)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("InvestigateDistrict"), FText::GetEmpty());
	}
	const int32 Known = Progress.GetCluesKnown(DistrictId);
	if (Known >= GolemCluePartCount)
	{
		return FGolemResult::Failure(EGolemError::CapacityExceeded, TEXT("InvestigateComplete"), FText::GetEmpty());
	}
	const FGolemResult Hour = TrySpendHour(Progress);
	if (!Hour.IsSuccess())
	{
		return Hour;
	}
	FGolemClueProgress* Clues = Progress.CluesFound.FindByPredicate([DistrictId](const FGolemClueProgress& Entry)
	{
		return Entry.DistrictId == DistrictId;
	});
	if (Clues == nullptr)
	{
		Clues = &Progress.CluesFound.AddDefaulted_GetRef();
		Clues->DistrictId = DistrictId;
	}
	OutPart = static_cast<EGolemCluePart>(Known);
	Clues->PartsKnown = Known + 1;
	return FGolemResult::Success();
}

FGolemResult GolemDayActions::CanTalk(const FGolemWorldProgress& Progress, const FName StoryFlag)
{
	if (StoryFlag.IsNone())
	{
		return FGolemResult::Failure(EGolemError::InvalidId, TEXT("TalkFlag"), FText::GetEmpty());
	}
	if (HasStoryFlag(Progress, StoryFlag))
	{
		return FGolemResult::Failure(EGolemError::DuplicateId, TEXT("TalkAlreadyHeard"), FText::GetEmpty());
	}
	if (Progress.HoursLeft <= 0)
	{
		return FGolemResult::Failure(EGolemError::InsufficientResources, TEXT("FreeHours"), FText::GetEmpty());
	}
	return FGolemResult::Success();
}

FGolemResult GolemDayActions::TryTalk(FGolemWorldProgress& Progress, const FName StoryFlag)
{
	if (StoryFlag.IsNone())
	{
		return FGolemResult::Failure(EGolemError::InvalidId, TEXT("TalkFlag"), FText::GetEmpty());
	}
	if (HasStoryFlag(Progress, StoryFlag))
	{
		return FGolemResult::Failure(EGolemError::DuplicateId, TEXT("TalkAlreadyHeard"), FText::GetEmpty());
	}
	const FGolemResult Hour = TrySpendHour(Progress);
	if (!Hour.IsSuccess())
	{
		return Hour;
	}
	Progress.StoryFlags.Add(StoryFlag);
	return FGolemResult::Success();
}

FGolemResult GolemDayActions::CanUseForge(const FGolemWorldProgress& Progress, const FName DistrictId, const bool bOpenWhenCritical)
{
	const FGolemDistrictProgress* District = Progress.FindDistrict(DistrictId);
	if (District == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotFound, DistrictId, FText::GetEmpty());
	}
	if (!GolemDistrictRules::IsOpen(District->State)
		|| (District->State == EGolemDistrictState::Critical && !bOpenWhenCritical))
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ForgeClosed"), FText::GetEmpty());
	}
	if (Progress.HoursLeft <= 0)
	{
		return FGolemResult::Failure(EGolemError::InsufficientResources, TEXT("FreeHours"), FText::GetEmpty());
	}
	return FGolemResult::Success();
}

bool GolemDayActions::HasStoryFlag(const FGolemWorldProgress& Progress, const FName StoryFlag)
{
	return Progress.StoryFlags.Contains(StoryFlag);
}

bool GolemDayActions::AddStoryFlag(FGolemWorldProgress& Progress, const FName StoryFlag)
{
	if (StoryFlag.IsNone() || Progress.StoryFlags.Contains(StoryFlag))
	{
		return false;
	}
	Progress.StoryFlags.Add(StoryFlag);
	return true;
}
