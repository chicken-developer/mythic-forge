#include "Districts/GolemDistrictTypes.h"

#include "Types/GolemSeed.h"

namespace
{
	int32 GolemDistrictSeverity(const EGolemDistrictState State)
	{
		switch (State)
		{
		case EGolemDistrictState::Critical:
			return 2;
		case EGolemDistrictState::Weakened:
			return 1;
		case EGolemDistrictState::Normal:
			return 0;
		default:
			return -1;
		}
	}

	/** Position of the day's guardian among all combinations of the frame. */
	int32 GolemGuardianCombination(const int32 WorldSeed, const int32 DayNumber, const FGolemDistrictSetup& District)
	{
		const int32 Count = District.Shape.Combinations();
		if (Count <= 1)
		{
			return 0;
		}
		// Day 1 takes any combination; every later day steps 1 to Count - 1 places on from the day before,
		// so the same combination never comes twice in a row and the result still follows from the seed alone.
		int32 Combination = static_cast<int32>(GolemSeed::Hash(WorldSeed, 1, District.DistrictId) % static_cast<uint32>(Count));
		for (int32 Day = 2; Day <= DayNumber; ++Day)
		{
			const int32 Step = 1 + static_cast<int32>(GolemSeed::Hash(WorldSeed, Day, District.DistrictId)
				% static_cast<uint32>(Count - 1));
			Combination = (Combination + Step) % Count;
		}
		return Combination;
	}
}

FGolemResult FGolemGuardianShape::Validate() const
{
	if (ColorSets < 1 || ColorSets > 64 || Moves < 2 || Moves > 16 || WeakLayouts < 1 || WeakLayouts > 64)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("GuardianShape"), FText::GetEmpty());
	}
	return FGolemResult::Success();
}

FGolemDistrictProgress* FGolemWorldProgress::FindDistrict(const FName DistrictId)
{
	return Districts.FindByPredicate([DistrictId](const FGolemDistrictProgress& Entry)
	{
		return Entry.DistrictId == DistrictId;
	});
}

const FGolemDistrictProgress* FGolemWorldProgress::FindDistrict(const FName DistrictId) const
{
	return Districts.FindByPredicate([DistrictId](const FGolemDistrictProgress& Entry)
	{
		return Entry.DistrictId == DistrictId;
	});
}

const FGolemGuardianPlan* FGolemWorldProgress::FindGuardian(const FName DistrictId) const
{
	return TodayGuardians.FindByPredicate([DistrictId](const FGolemGuardianPlan& Plan)
	{
		return Plan.DistrictId == DistrictId;
	});
}

int32 FGolemWorldProgress::GetCluesKnown(const FName DistrictId) const
{
	const FGolemClueProgress* Clues = CluesFound.FindByPredicate([DistrictId](const FGolemClueProgress& Entry)
	{
		return Entry.DistrictId == DistrictId;
	});
	return Clues != nullptr ? FMath::Clamp(Clues->PartsKnown, 0, GolemCluePartCount) : 0;
}

bool FGolemWorldProgress::KnowsPart(const FName DistrictId, const EGolemCluePart Part) const
{
	return GetCluesKnown(DistrictId) > static_cast<int32>(Part);
}

EGolemDistrictState GolemDistrictRules::AfterWin(const EGolemDistrictState State)
{
	switch (State)
	{
	case EGolemDistrictState::Critical:
		return EGolemDistrictState::Weakened;
	case EGolemDistrictState::Weakened:
		return EGolemDistrictState::Normal;
	default:
		return State;
	}
}

EGolemDistrictState GolemDistrictRules::AfterLoss(const EGolemDistrictState State)
{
	switch (State)
	{
	case EGolemDistrictState::Normal:
		return EGolemDistrictState::Weakened;
	case EGolemDistrictState::Weakened:
		return EGolemDistrictState::Critical;
	default:
		return State;
	}
}

bool GolemDistrictRules::IsOpen(const EGolemDistrictState State)
{
	return State != EGolemDistrictState::Locked;
}

FGolemGuardianPlan GolemGuardianGenerator::Generate(const int32 WorldSeed, const int32 DayNumber,
	const FGolemDistrictSetup& District)
{
	FGolemGuardianPlan Plan;
	Plan.DistrictId = District.DistrictId;
	Plan.FrameId = District.FrameId;
	Plan.DayNumber = FMath::Max(DayNumber, 1);
	if (!District.Shape.Validate().IsSuccess())
	{
		return Plan;
	}
	int32 Combination = GolemGuardianCombination(WorldSeed, Plan.DayNumber, District);
	Plan.ColorSet = Combination % District.Shape.ColorSets;
	Combination /= District.Shape.ColorSets;
	Plan.MoveSet = Combination % District.Shape.MoveSetCount();
	Combination /= District.Shape.MoveSetCount();
	Plan.WeakLayout = Combination % District.Shape.WeakLayouts;
	return Plan;
}

bool GolemGuardianGenerator::MovesOfSet(const int32 MoveSet, const int32 MoveCount, int32& OutFirst, int32& OutSecond)
{
	int32 Index = 0;
	for (int32 First = 0; First < MoveCount; ++First)
	{
		for (int32 Second = First + 1; Second < MoveCount; ++Second)
		{
			if (Index == MoveSet)
			{
				OutFirst = First;
				OutSecond = Second;
				return true;
			}
			++Index;
		}
	}
	OutFirst = INDEX_NONE;
	OutSecond = INDEX_NONE;
	return false;
}

int32 GolemNightPlan::NightSeed(const int32 WorldSeed, const int32 DayNumber, const FName DistrictId)
{
	// Never 0: a zero seed reads as "no night" in the phase snapshot.
	const uint32 Seed = GolemSeed::Mix(GolemSeed::Hash(WorldSeed, DayNumber, DistrictId), 0x4E494748u);
	return static_cast<int32>(Seed & 0x7FFFFFFFu) | 1;
}

TArray<int32> GolemNightPlan::ChooseArenas(const int32 NightSeed, const int32 TotalVolumes, const int32 Pick)
{
	TArray<int32> Volumes;
	for (int32 Index = 0; Index < TotalVolumes; ++Index)
	{
		Volumes.Add(Index);
	}
	FGolemSeedStream Stream(GolemSeed::Mix(static_cast<uint32>(NightSeed), 0x4152454Eu));
	Stream.Shuffle(Volumes);
	Volumes.SetNum(FMath::Clamp(Pick, 0, Volumes.Num()));
	return Volumes;
}

FGolemWorldProgress GolemWorldRules::NewWorld(const int32 WorldSeed, const TArray<FName>& DistrictOrder)
{
	FGolemWorldProgress Progress;
	Progress.WorldSeed = WorldSeed;
	Progress.DayNumber = 1;
	for (int32 Index = 0; Index < DistrictOrder.Num(); ++Index)
	{
		FGolemDistrictProgress& District = Progress.Districts.AddDefaulted_GetRef();
		District.DistrictId = DistrictOrder[Index];
		District.State = Index == 0 ? EGolemDistrictState::Weakened : EGolemDistrictState::Locked;
		District.UnlockedOnDay = Index == 0 ? 1 : 0;
	}
	return Progress;
}

void GolemWorldRules::BeginDay(FGolemWorldProgress& Progress, const int32 HoursPerDay, const TArray<FGolemDistrictSetup>& Districts)
{
	Progress.HoursLeft = FMath::Max(HoursPerDay, 0);
	Progress.CluesFound.Reset();
	Progress.TodayGuardians.Reset();
	for (const FGolemDistrictSetup& Setup : Districts)
	{
		const FGolemDistrictProgress* District = Progress.FindDistrict(Setup.DistrictId);
		if (District != nullptr && GolemDistrictRules::IsOpen(District->State))
		{
			Progress.TodayGuardians.Add(GolemGuardianGenerator::Generate(Progress.WorldSeed, Progress.DayNumber, Setup));
		}
	}
}

FGolemResult GolemWorldRules::ApplyNightResult(FGolemWorldProgress& Progress, const FName DistrictId, const bool bWon,
	const int32 Difficulty, const TArray<FName>& DistrictOrder, FGolemNightChange& OutChange)
{
	OutChange = FGolemNightChange();
	FGolemDistrictProgress* District = Progress.FindDistrict(DistrictId);
	if (District == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotFound, DistrictId, FText::GetEmpty());
	}
	if (!GolemDistrictRules::IsOpen(District->State) || Difficulty < 1)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("NightResultDistrict"), FText::GetEmpty());
	}
	OutChange.Before = District->State;
	if (!bWon)
	{
		District->State = GolemDistrictRules::AfterLoss(District->State);
		OutChange.After = District->State;
		return FGolemResult::Success();
	}
	OutChange.bFirstWin = District->ClearedDifficulty == 0;
	District->State = GolemDistrictRules::AfterWin(District->State);
	District->ClearedDifficulty = FMath::Max(District->ClearedDifficulty, Difficulty);
	OutChange.After = District->State;
	if (OutChange.bFirstWin)
	{
		const int32 OrderIndex = DistrictOrder.IndexOfByKey(DistrictId);
		if (OrderIndex != INDEX_NONE && DistrictOrder.IsValidIndex(OrderIndex + 1))
		{
			FGolemDistrictProgress* Next = Progress.FindDistrict(DistrictOrder[OrderIndex + 1]);
			if (Next != nullptr && Next->State == EGolemDistrictState::Locked)
			{
				Next->State = EGolemDistrictState::Weakened;
				Next->UnlockedOnDay = Progress.DayNumber;
				OutChange.UnlockedDistrict = Next->DistrictId;
			}
		}
	}
	return FGolemResult::Success();
}

FName GolemWorldRules::SuggestDistrict(const FGolemWorldProgress& Progress)
{
	const FGolemDistrictProgress* Best = nullptr;
	for (const FGolemDistrictProgress& District : Progress.Districts)
	{
		if (!GolemDistrictRules::IsOpen(District.State))
		{
			continue;
		}
		if (Best == nullptr || GolemDistrictSeverity(District.State) > GolemDistrictSeverity(Best->State)
			|| (GolemDistrictSeverity(District.State) == GolemDistrictSeverity(Best->State)
				&& District.UnlockedOnDay >= Best->UnlockedOnDay))
		{
			Best = &District;
		}
	}
	return Best != nullptr ? Best->DistrictId : NAME_None;
}

FGolemResult GolemWorldRules::Validate(const FGolemWorldProgress& Progress)
{
	if (Progress.DayNumber < 1 || Progress.HoursLeft < 0 || Progress.Districts.IsEmpty())
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WorldProgress"), FText::GetEmpty());
	}
	TSet<FName> Seen;
	for (const FGolemDistrictProgress& District : Progress.Districts)
	{
		if (District.DistrictId.IsNone() || Seen.Contains(District.DistrictId) || District.ClearedDifficulty < 0
			|| static_cast<uint8>(District.State) > static_cast<uint8>(EGolemDistrictState::Critical))
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WorldProgressDistrict"), FText::GetEmpty());
		}
		Seen.Add(District.DistrictId);
	}
	for (const FGolemClueProgress& Clues : Progress.CluesFound)
	{
		if (!Seen.Contains(Clues.DistrictId) || Clues.PartsKnown < 0 || Clues.PartsKnown > GolemCluePartCount)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WorldProgressClues"), FText::GetEmpty());
		}
	}
	for (const FGolemGuardianPlan& Plan : Progress.TodayGuardians)
	{
		if (!Seen.Contains(Plan.DistrictId) || Plan.ColorSet < 0 || Plan.MoveSet < 0 || Plan.WeakLayout < 0)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("WorldProgressGuardian"), FText::GetEmpty());
		}
	}
	return FGolemResult::Success();
}
