#include "Dream/GolemDreamViews.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Text/GolemText.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamViewsTest, "Golem.UI.NightResultNotebookAndHourSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamViewsTest::RunTest(const FString& Parameters)
{
	// The lines come from the text table; the checks below read the English column.
	const FString LanguageBefore = GolemText::GetLanguage();
	GolemText::SetLanguage(TEXT("en"));
	// Free-hour slots: one mark per hour, switched off as they are spent.
	TestEqual(TEXT("A fresh day"), GolemDreamViews::HourSlots(3, 3), FString(TEXT("[#][#][#]")));
	TestEqual(TEXT("One hour spent"), GolemDreamViews::HourSlots(2, 3), FString(TEXT("[#][#][ ]")));
	TestEqual(TEXT("All spent"), GolemDreamViews::HourSlots(0, 3), FString(TEXT("[ ][ ][ ]")));
	TestEqual(TEXT("Never more marks than hours"), GolemDreamViews::HourSlots(9, 3), FString(TEXT("[#][#][#]")));

	// Night result: outcome, arenas, coins, district change, what opened, the notebook page.
	FGolemNightResult Result;
	TestEqual(TEXT("No night ended yet: nothing to show"), GolemDreamViews::NightResultLines(Result).Num(), 0);
	Result.bValid = true;
	Result.DayNumber = 3;
	Result.bWon = true;
	Result.ArenasCleared = 3;
	Result.CoinsPerGolem = 106;
	Result.DistrictId = TEXT("Market");
	Result.StateBefore = EGolemDistrictState::Weakened;
	Result.StateAfter = EGolemDistrictState::Normal;
	Result.UnlockedDistrict = TEXT("Plaza");
	Result.bFirstWin = true;
	Result.bGuardianMet = true;
	TArray<FText> Lines = GolemDreamViews::NightResultLines(Result);
	TestEqual(TEXT("A first win shows six lines"), Lines.Num(), 6);
	if (Lines.Num() == 6)
	{
		TestTrue(TEXT("Outcome first"), Lines[0].ToString().Contains(TEXT("WON")));
		TestTrue(TEXT("Arenas passed"), Lines[1].ToString().Contains(TEXT("3 / 3")));
		TestTrue(TEXT("DreamCoin"), Lines[2].ToString().Contains(TEXT("106")));
		TestTrue(TEXT("District change"), Lines[3].ToString().Contains(TEXT("Weakened")) && Lines[3].ToString().Contains(TEXT("Normal")));
		TestTrue(TEXT("What opened"), Lines[4].ToString().Contains(TEXT("Plaza")));
		TestTrue(TEXT("Notebook page"), Lines[5].ToString().Contains(TEXT("notebook")));
	}
	Result.bWon = false;
	Result.ArenasCleared = 1;
	Result.CoinsPerGolem = 22;
	Result.StateAfter = EGolemDistrictState::Critical;
	Result.UnlockedDistrict = NAME_None;
	Result.bGuardianMet = false;
	Lines = GolemDreamViews::NightResultLines(Result);
	TestEqual(TEXT("A loss before the guardian shows four lines"), Lines.Num(), 4);
	TestTrue(TEXT("It says lost"), Lines.Num() > 0 && Lines[0].ToString().Contains(TEXT("LOST")));
	Result.bInterrupted = true;
	Lines = GolemDreamViews::NightResultLines(Result);
	TestTrue(TEXT("A closed game is named as the reason"), Lines.Num() > 0 && Lines[0].ToString().Contains(TEXT("closed")));

	// Notebook: unknown parts stay "?", known ones are spelled out in the order colours, weak points, moves.
	FGolemWorldProgress World = GolemWorldRules::NewWorld(1, { TEXT("Market") });
	FGolemDistrictSetup Market;
	Market.DistrictId = TEXT("Market");
	Market.FrameId = TEXT("Sentinel");
	GolemWorldRules::BeginDay(World, 3, { Market });
	const FGolemDescribeGuardian Describe = FGolemDescribeGuardian::CreateLambda([](const FGolemGuardianPlan&)
	{
		FGolemGuardianWords Words;
		Words.Colors = TEXT("orange, orange, purple, red");
		Words.WeakLayout = TEXT("front and back");
		Words.Moves = TEXT("Slam + Thrust");
		return Words;
	});
	FGolemNotebook Notebook;
	Lines = GolemDreamViews::NotebookLines(World, Notebook, Describe);
	TestTrue(TEXT("With no clue everything is a question mark"), Lines.Num() > 1 && Lines[1].ToString().Contains(TEXT("colours ?"))
		&& Lines[1].ToString().Contains(TEXT("weak points ?")) && Lines[1].ToString().Contains(TEXT("moves ?")));
	EGolemCluePart Part;
	GolemDayActions::TryInvestigate(World, TEXT("Market"), Part);
	Lines = GolemDreamViews::NotebookLines(World, Notebook, Describe);
	TestTrue(TEXT("The first clue shows the colours"), Lines.Num() > 1 && Lines[1].ToString().Contains(TEXT("orange, orange, purple, red"))
		&& Lines[1].ToString().Contains(TEXT("weak points ?")));
	GolemDayActions::TryInvestigate(World, TEXT("Market"), Part);
	GolemDayActions::TryInvestigate(World, TEXT("Market"), Part);
	Lines = GolemDreamViews::NotebookLines(World, Notebook, Describe);
	TestTrue(TEXT("Three clues show all three parts"), Lines.Num() > 1 && Lines[1].ToString().Contains(TEXT("front and back"))
		&& Lines[1].ToString().Contains(TEXT("Slam + Thrust")));
	TestTrue(TEXT("No guardian met yet"), Lines.ContainsByPredicate([](const FText& Line) { return Line.ToString().Contains(TEXT("None yet")); }));
	Notebook.RecordGuardian(World.TodayGuardians[0], 3, true);
	GolemDayActions::AddStoryFlag(World, TEXT("Story_Market_Elder"));
	Lines = GolemDreamViews::NotebookLines(World, Notebook, Describe);
	TestTrue(TEXT("A met guardian has its page"), Lines.ContainsByPredicate([](const FText& Line)
	{
		return Line.ToString().Contains(TEXT("Day 1")) && Line.ToString().Contains(TEXT("restored"));
	}));
	TestTrue(TEXT("Story heard is listed"), Lines.ContainsByPredicate([](const FText& Line)
	{
		return Line.ToString().Contains(TEXT("old Golem remembers"));
	}));
	TestEqual(TEXT("A piece of story without a row shows its flag"), GolemDreamViews::StoryLine(TEXT("Story_Unwritten")).ToString(),
		FString(TEXT("Story_Unwritten")));
	GolemText::SetLanguage(TEXT("vi"));
	TestTrue(TEXT("The same notebook reads in Vietnamese"), GolemDreamViews::NotebookLines(World, Notebook, Describe)[0].ToString().Contains(TEXT("SỔ TAY")));
	GolemText::SetLanguage(TEXT("en"));
	// With no describer the indices are shown instead of nothing.
	Lines = GolemDreamViews::NotebookLines(World, Notebook, FGolemDescribeGuardian());
	TestTrue(TEXT("Without frame data the page falls back to numbers"), Lines.Num() > 1 && Lines[1].ToString().Contains(TEXT("set ")));
	GolemText::SetLanguage(LanguageBefore);
	return true;
}

#endif
