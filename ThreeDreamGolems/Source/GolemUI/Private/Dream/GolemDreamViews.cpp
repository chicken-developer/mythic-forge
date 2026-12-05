#include "Dream/GolemDreamViews.h"

#include "Text/GolemText.h"

namespace
{
	FString GolemNumber(const int32 Value)
	{
		return FString::FromInt(Value);
	}

	FString GolemDistrictName(const FName DistrictId)
	{
		return GolemText::GetOr(FName(*(FString(TEXT("District.")) + DistrictId.ToString())), DistrictId.ToString()).ToString();
	}

	FGolemGuardianWords GolemDescribe(const FGolemDescribeGuardian& Describe, const FGolemGuardianPlan& Plan)
	{
		if (Describe.IsBound())
		{
			return Describe.Execute(Plan);
		}
		// Without frame data the indices are still better than nothing.
		FGolemGuardianWords Words;
		Words.Colors = GolemText::Format(TEXT("View.Guardian.SetNumber"), { GolemNumber(Plan.ColorSet + 1) }).ToString();
		Words.WeakLayout = GolemText::Format(TEXT("View.Guardian.LayoutNumber"), { GolemNumber(Plan.WeakLayout + 1) }).ToString();
		Words.Moves = GolemText::Format(TEXT("View.Guardian.MoveSetNumber"), { GolemNumber(Plan.MoveSet + 1) }).ToString();
		return Words;
	}

	FText GolemGuardianLine(const FGolemGuardianPlan& Plan, const int32 PartsKnown, const FGolemDescribeGuardian& Describe)
	{
		const FGolemGuardianWords Words = GolemDescribe(Describe, Plan);
		const FString Unknown(TEXT("?"));
		return GolemText::Format(TEXT("View.Notebook.Parts"), {
			GolemDistrictName(Plan.DistrictId),
			PartsKnown > static_cast<int32>(EGolemCluePart::ColorSet) ? Words.Colors : Unknown,
			PartsKnown > static_cast<int32>(EGolemCluePart::WeakLayout) ? Words.WeakLayout : Unknown,
			PartsKnown > static_cast<int32>(EGolemCluePart::MoveSet) ? Words.Moves : Unknown });
	}
}

FText GolemDreamViews::StateName(const EGolemDistrictState State)
{
	switch (State)
	{
	case EGolemDistrictState::Normal:
		return GolemText::Get(TEXT("View.State.Normal"));
	case EGolemDistrictState::Weakened:
		return GolemText::Get(TEXT("View.State.Weakened"));
	case EGolemDistrictState::Critical:
		return GolemText::Get(TEXT("View.State.Critical"));
	default:
		return GolemText::Get(TEXT("View.State.Locked"));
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

FText GolemDreamViews::StoryLine(const FName StoryFlag)
{
	return GolemText::GetOr(FName(*(FString(TEXT("Story.")) + StoryFlag.ToString())), StoryFlag.ToString());
}

TArray<FText> GolemDreamViews::NightResultLines(const FGolemNightResult& Result)
{
	TArray<FText> Lines;
	if (!Result.bValid)
	{
		return Lines;
	}
	if (Result.bIntro)
	{
		Lines.Add(GolemText::Get(TEXT("View.Result.Intro")));
		Lines.Add(GolemText::Get(TEXT("View.Result.IntroNext")));
		return Lines;
	}
	Lines.Add(GolemText::Get(Result.bInterrupted ? TEXT("View.Result.Interrupted") : Result.bWon ? TEXT("View.Result.Won") : TEXT("View.Result.Lost")));
	Lines.Add(GolemText::Format(TEXT("View.Result.Arenas"), { GolemNumber(Result.DayNumber), GolemNumber(Result.ArenasCleared), GolemNumber(Result.ArenaCount) }));
	Lines.Add(GolemText::Format(TEXT("View.Result.Coins"), { GolemNumber(Result.CoinsPerGolem) }));
	Lines.Add(Result.StateBefore == Result.StateAfter
		? GolemText::Format(TEXT("View.Result.StateSame"), { GolemDistrictName(Result.DistrictId), StateName(Result.StateAfter).ToString() })
		: GolemText::Format(TEXT("View.Result.StateChange"), { GolemDistrictName(Result.DistrictId), StateName(Result.StateBefore).ToString(),
			StateName(Result.StateAfter).ToString() }));
	if (!Result.UnlockedDistrict.IsNone())
	{
		Lines.Add(GolemText::Format(TEXT("View.Result.Unlocked"), { GolemDistrictName(Result.UnlockedDistrict) }));
	}
	if (Result.bGuardianMet)
	{
		Lines.Add(GolemText::Get(TEXT("View.Result.Notebook")));
	}
	return Lines;
}

TArray<FText> GolemDreamViews::NotebookLines(const FGolemWorldProgress& World, const FGolemNotebook& Notebook,
	const FGolemDescribeGuardian& Describe)
{
	TArray<FText> Lines;
	Lines.Add(GolemText::Format(TEXT("View.Notebook.Today"), { GolemNumber(World.DayNumber) }));
	for (const FGolemGuardianPlan& Plan : World.TodayGuardians)
	{
		Lines.Add(GolemGuardianLine(Plan, World.GetCluesKnown(Plan.DistrictId), Describe));
	}
	if (World.TodayGuardians.IsEmpty())
	{
		Lines.Add(GolemText::Get(TEXT("View.Notebook.NoGuardian")));
	}
	Lines.Add(GolemText::Get(TEXT("View.Notebook.Met")));
	if (Notebook.Pages.IsEmpty())
	{
		Lines.Add(GolemText::Get(TEXT("View.Notebook.NoneMet")));
	}
	for (const FGolemNotebookPage& Page : Notebook.Pages)
	{
		// A guardian that was fought is fully known afterwards; only its outcome differs.
		Lines.Add(GolemText::Format(TEXT("View.Notebook.Page"), { GolemNumber(Page.Guardian.DayNumber),
			GolemGuardianLine(Page.Guardian, GolemCluePartCount, Describe).ToString(),
			GolemText::GetString(Page.bDefeated ? TEXT("View.Notebook.PageWon") : TEXT("View.Notebook.PageLost")) }));
	}
	Lines.Add(GolemText::Get(TEXT("View.Notebook.Story")));
	if (World.StoryFlags.IsEmpty())
	{
		Lines.Add(GolemText::Get(TEXT("View.Notebook.NoStory")));
	}
	for (const FName Flag : World.StoryFlags)
	{
		Lines.Add(StoryLine(Flag));
	}
	return Lines;
}
