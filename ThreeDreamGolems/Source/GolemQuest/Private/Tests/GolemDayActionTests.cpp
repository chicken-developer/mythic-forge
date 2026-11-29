#include "Day/GolemDayActions.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

namespace GolemDayActionTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FGolemWorldProgress MakeDay()
	{
		FGolemWorldProgress Progress = GolemWorldRules::NewWorld(4242, { TEXT("Market"), TEXT("Plaza") });
		FGolemDistrictSetup Market;
		Market.DistrictId = TEXT("Market");
		Market.FrameId = TEXT("Sentinel");
		FGolemDistrictSetup Plaza;
		Plaza.DistrictId = TEXT("Plaza");
		Plaza.FrameId = TEXT("Sentinel");
		GolemWorldRules::BeginDay(Progress, 3, { Market, Plaza });
		return Progress;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDayHoursTest, "Golem.Day.ThreeHoursAndClueOrder", GolemDayActionTests::Flags)

bool FGolemDayHoursTest::RunTest(const FString& Parameters)
{
	FGolemWorldProgress Progress = GolemDayActionTests::MakeDay();
	TestEqual(TEXT("A day starts with three free hours"), Progress.HoursLeft, 3);
	TestEqual(TEXT("Nothing is known in the morning"), Progress.GetCluesKnown(TEXT("Market")), 0);

	// Each investigation costs one hour and reveals colours, then weak layout, then moves.
	const EGolemCluePart Order[] = { EGolemCluePart::ColorSet, EGolemCluePart::WeakLayout, EGolemCluePart::MoveSet };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		EGolemCluePart Part = EGolemCluePart::MoveSet;
		TestTrue(TEXT("Investigation succeeds"), GolemDayActions::TryInvestigate(Progress, TEXT("Market"), Part).IsSuccess());
		TestEqual(FString::Printf(TEXT("Clue %d part"), Index), Part, Order[Index]);
		TestEqual(TEXT("One hour is spent"), Progress.HoursLeft, 2 - Index);
		TestTrue(TEXT("The team now knows that part"), Progress.KnowsPart(TEXT("Market"), Order[Index]));
	}
	TestFalse(TEXT("A part that was not reached stays unknown elsewhere"), Progress.KnowsPart(TEXT("Plaza"), EGolemCluePart::ColorSet));

	// Knowing all three parts used the whole day: nothing is left for the forge.
	EGolemCluePart Part = EGolemCluePart::ColorSet;
	const FGolemWorldProgress Before = Progress;
	TestFalse(TEXT("A fourth investigation is refused"), GolemDayActions::TryInvestigate(Progress, TEXT("Market"), Part).IsSuccess());
	TestEqual(TEXT("No hours can go below zero"), Progress.HoursLeft, 0);
	TestEqual(TEXT("A refused action changes nothing"), Progress.GetCluesKnown(TEXT("Market")), Before.GetCluesKnown(TEXT("Market")));
	TestEqual(TEXT("The forge needs an hour too"), GolemDayActions::CanUseForge(Progress, TEXT("Market"), true).Error,
		EGolemError::InsufficientResources);
	TestEqual(TEXT("Spending with no hour left fails"), GolemDayActions::TrySpendHour(Progress).Error, EGolemError::InsufficientResources);

	// A fully known guardian cannot be investigated further even with hours left.
	Progress.HoursLeft = 2;
	TestEqual(TEXT("Nothing more to find out"), GolemDayActions::TryInvestigate(Progress, TEXT("Market"), Part).Error,
		EGolemError::CapacityExceeded);
	TestEqual(TEXT("And no hour was taken for it"), Progress.HoursLeft, 2);

	// A locked district has no clue point to use.
	TestEqual(TEXT("Locked district"), GolemDayActions::TryInvestigate(Progress, TEXT("Plaza"), Part).Error, EGolemError::InvalidState);
	TestEqual(TEXT("Unknown district"), GolemDayActions::TryInvestigate(Progress, TEXT("Nowhere"), Part).Error, EGolemError::NotFound);
	TestEqual(TEXT("Refusals cost no hour"), Progress.HoursLeft, 2);

	// A new day voids yesterday's clues and refills the hours.
	++Progress.DayNumber;
	FGolemDistrictSetup Market;
	Market.DistrictId = TEXT("Market");
	Market.FrameId = TEXT("Sentinel");
	GolemWorldRules::BeginDay(Progress, 3, { Market });
	TestEqual(TEXT("Hours are refilled"), Progress.HoursLeft, 3);
	TestEqual(TEXT("Old clues are void"), Progress.GetCluesKnown(TEXT("Market")), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDayTalkTest, "Golem.Day.TalkForgeAndNotebook", GolemDayActionTests::Flags)

bool FGolemDayTalkTest::RunTest(const FString& Parameters)
{
	FGolemWorldProgress Progress = GolemDayActionTests::MakeDay();
	TestTrue(TEXT("Talking opens a piece of story"), GolemDayActions::TryTalk(Progress, TEXT("Story_Market_Elder")).IsSuccess());
	TestEqual(TEXT("Talking costs an hour"), Progress.HoursLeft, 2);
	TestTrue(TEXT("The story flag is recorded"), GolemDayActions::HasStoryFlag(Progress, TEXT("Story_Market_Elder")));
	TestEqual(TEXT("The same piece is not told twice"), GolemDayActions::TryTalk(Progress, TEXT("Story_Market_Elder")).Error,
		EGolemError::DuplicateId);
	TestEqual(TEXT("And costs nothing the second time"), Progress.HoursLeft, 2);
	TestFalse(TEXT("A nameless flag is refused"), GolemDayActions::TryTalk(Progress, NAME_None).IsSuccess());
	TestFalse(TEXT("Adding an existing flag reports no change"), GolemDayActions::AddStoryFlag(Progress, TEXT("Story_Market_Elder")));
	TestTrue(TEXT("A flag can be set without an hour, for scripted beats"), GolemDayActions::AddStoryFlag(Progress, TEXT("Story_Opening")));
	TestEqual(TEXT("Scripted flags cost no hour"), Progress.HoursLeft, 2);

	// The forge is open while the district has colour; a district that closes its function at Critical refuses.
	TestTrue(TEXT("Forge open in a Weakened district"), GolemDayActions::CanUseForge(Progress, TEXT("Market"), false).IsSuccess());
	Progress.FindDistrict(TEXT("Market"))->State = EGolemDistrictState::Critical;
	TestEqual(TEXT("Forge closed at Critical when its day function says so"),
		GolemDayActions::CanUseForge(Progress, TEXT("Market"), false).Error, EGolemError::InvalidState);
	TestTrue(TEXT("Forge open at Critical when its day function allows it"),
		GolemDayActions::CanUseForge(Progress, TEXT("Market"), true).IsSuccess());
	TestEqual(TEXT("No forge in a locked district"), GolemDayActions::CanUseForge(Progress, TEXT("Plaza"), true).Error,
		EGolemError::InvalidState);

	// Notebook: one page per guardian met; a later win on the same guardian updates the page.
	FGolemNotebook Notebook;
	const FGolemGuardianPlan* Today = Progress.FindGuardian(TEXT("Market"));
	TestNotNull(TEXT("Today's guardian exists"), Today);
	if (Today != nullptr)
	{
		Notebook.RecordGuardian(*Today, 1, false);
		Notebook.RecordGuardian(*Today, 2, true);
		TestEqual(TEXT("One page per guardian"), Notebook.Pages.Num(), 1);
		TestTrue(TEXT("The page remembers the win"), Notebook.Pages[0].bDefeated);
		TestEqual(TEXT("The page keeps the most that was known"), Notebook.Pages[0].PartsKnown, 2);
		FGolemGuardianPlan Tomorrow = *Today;
		++Tomorrow.DayNumber;
		Notebook.RecordGuardian(Tomorrow, 0, false);
		TestEqual(TEXT("Another day is another page"), Notebook.Pages.Num(), 2);
	}
	Notebook.RecordGuardian(FGolemGuardianPlan(), 0, false);
	TestEqual(TEXT("An empty plan is not recorded"), Notebook.Pages.Num(), Today != nullptr ? 2 : 0);
	return true;
}

#endif
