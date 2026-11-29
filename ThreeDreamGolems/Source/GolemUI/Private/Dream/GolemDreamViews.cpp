#include "Dream/GolemDreamViews.h"

#define LOCTEXT_NAMESPACE "GolemDreamViews"

namespace
{
	FGolemGuardianWords GolemDescribe(const FGolemDescribeGuardian& Describe, const FGolemGuardianPlan& Plan)
	{
		if (Describe.IsBound())
		{
			return Describe.Execute(Plan);
		}
		// Without frame data the indices are still better than nothing.
		FGolemGuardianWords Words;
		Words.Colors = FString::Printf(TEXT("set %d"), Plan.ColorSet + 1);
		Words.WeakLayout = FString::Printf(TEXT("layout %d"), Plan.WeakLayout + 1);
		Words.Moves = FString::Printf(TEXT("move set %d"), Plan.MoveSet + 1);
		return Words;
	}

	FText GolemGuardianLine(const FGolemGuardianPlan& Plan, const int32 PartsKnown, const FGolemDescribeGuardian& Describe)
	{
		const FGolemGuardianWords Words = GolemDescribe(Describe, Plan);
		const FString Unknown(TEXT("?"));
		return FText::Format(LOCTEXT("GuardianParts", "{0}: colours {1} | weak points {2} | moves {3}"),
			FText::FromName(Plan.DistrictId),
			FText::FromString(PartsKnown > static_cast<int32>(EGolemCluePart::ColorSet) ? Words.Colors : Unknown),
			FText::FromString(PartsKnown > static_cast<int32>(EGolemCluePart::WeakLayout) ? Words.WeakLayout : Unknown),
			FText::FromString(PartsKnown > static_cast<int32>(EGolemCluePart::MoveSet) ? Words.Moves : Unknown));
	}
}

FText GolemDreamViews::StateName(const EGolemDistrictState State)
{
	switch (State)
	{
	case EGolemDistrictState::Normal:
		return LOCTEXT("StateNormal", "Normal");
	case EGolemDistrictState::Weakened:
		return LOCTEXT("StateWeakened", "Weakened");
	case EGolemDistrictState::Critical:
		return LOCTEXT("StateCritical", "Critical");
	default:
		return LOCTEXT("StateLocked", "Locked");
	}
}

FString GolemDreamViews::HourSlots(const int32 HoursLeft, const int32 HoursPerDay)
{
	FString Slots;
	const int32 Total = FMath::Max(HoursPerDay, 0);
	const int32 Left = FMath::Clamp(HoursLeft, 0, Total);
	for (int32 Index = 0; Index < Total; ++Index)
	{
		Slots += Index < Left ? TEXT("[#]") : TEXT("[ ]");
	}
	return Slots;
}

TArray<FText> GolemDreamViews::NightResultLines(const FGolemNightResult& Result)
{
	TArray<FText> Lines;
	if (!Result.bValid)
	{
		return Lines;
	}
	Lines.Add(Result.bInterrupted
		? LOCTEXT("ResultInterrupted", "The dream broke off: the game was closed during the night. It counts as lost.")
		: Result.bWon ? LOCTEXT("ResultWon", "NIGHT WON: the guardian has its colour back.")
		: LOCTEXT("ResultLost", "NIGHT LOST: the team fell twice."));
	Lines.Add(FText::Format(LOCTEXT("ResultArenas", "Day {0} | arenas passed: {1} / {2}"), FText::AsNumber(Result.DayNumber),
		FText::AsNumber(Result.ArenasCleared), FText::AsNumber(Result.ArenaCount)));
	Lines.Add(FText::Format(LOCTEXT("ResultCoins", "DreamCoin for each Golem: {0}"), FText::AsNumber(Result.CoinsPerGolem)));
	Lines.Add(Result.StateBefore == Result.StateAfter
		? FText::Format(LOCTEXT("ResultStateSame", "{0} stays {1}."), FText::FromName(Result.DistrictId), StateName(Result.StateAfter))
		: FText::Format(LOCTEXT("ResultStateChange", "{0}: {1} -> {2}"), FText::FromName(Result.DistrictId),
			StateName(Result.StateBefore), StateName(Result.StateAfter)));
	if (!Result.UnlockedDistrict.IsNone())
	{
		Lines.Add(FText::Format(LOCTEXT("ResultUnlocked", "New district open: {0}"), FText::FromName(Result.UnlockedDistrict)));
	}
	if (Result.bGuardianMet)
	{
		Lines.Add(LOCTEXT("ResultNotebook", "New notebook page: the guardian you met tonight."));
	}
	return Lines;
}

TArray<FText> GolemDreamViews::NotebookLines(const FGolemWorldProgress& World, const FGolemNotebook& Notebook,
	const FGolemDescribeGuardian& Describe)
{
	TArray<FText> Lines;
	Lines.Add(FText::Format(LOCTEXT("NotebookToday", "NOTEBOOK - day {0}, clues of today"), FText::AsNumber(World.DayNumber)));
	for (const FGolemGuardianPlan& Plan : World.TodayGuardians)
	{
		Lines.Add(GolemGuardianLine(Plan, World.GetCluesKnown(Plan.DistrictId), Describe));
	}
	if (World.TodayGuardians.IsEmpty())
	{
		Lines.Add(LOCTEXT("NotebookNoGuardian", "No guardian is known for today."));
	}
	Lines.Add(LOCTEXT("NotebookMet", "Guardians met"));
	if (Notebook.Pages.IsEmpty())
	{
		Lines.Add(LOCTEXT("NotebookNoneMet", "None yet."));
	}
	for (const FGolemNotebookPage& Page : Notebook.Pages)
	{
		// A guardian that was fought is fully known afterwards; only its outcome differs.
		Lines.Add(FText::Format(LOCTEXT("NotebookPage", "Day {0} - {1} - {2}"), FText::AsNumber(Page.Guardian.DayNumber),
			GolemGuardianLine(Page.Guardian, GolemCluePartCount, Describe),
			Page.bDefeated ? LOCTEXT("PageWon", "restored") : LOCTEXT("PageLost", "not restored")));
	}
	Lines.Add(LOCTEXT("NotebookStory", "Story"));
	if (World.StoryFlags.IsEmpty())
	{
		Lines.Add(LOCTEXT("NotebookNoStory", "Nothing heard yet."));
	}
	for (const FName Flag : World.StoryFlags)
	{
		Lines.Add(FText::FromName(Flag));
	}
	return Lines;
}

#undef LOCTEXT_NAMESPACE
