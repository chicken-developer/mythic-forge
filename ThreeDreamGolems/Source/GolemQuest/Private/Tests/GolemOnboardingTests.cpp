#include "Onboarding/GolemOnboarding.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Day/GolemDayActions.h"
#include "Misc/AutomationTest.h"

namespace GolemOnboardingTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	TArray<FGolemIntroStep> Steps()
	{
		TArray<FGolemIntroStep> Result;
		Result.Add({ TEXT("LightAttack"), 3 });
		Result.Add({ TEXT("HeavyAttack"), 2 });
		Result.Add({ TEXT("Dodge"), 2 });
		Result.Add({ TEXT("RestoreXenon"), 1 });
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemOnboardingIntroTest, "Golem.Onboarding.IntroStepsThenXerosTakesTheTeam", GolemOnboardingTests::Flags)

bool FGolemOnboardingIntroTest::RunTest(const FString& Parameters)
{
	using namespace GolemOnboardingTests;
	// DEV_SPEC section 16: light attack, heavy attack, dodge, one Xenon with a one-colour void, then Xeros.
	const TArray<FGolemIntroStep> Script = Steps();
	FGolemIntroState State = GolemOnboarding::StartIntro(Script);
	TestTrue(TEXT("The opening dream starts with the light attack"), State.bActive && State.StepIndex == 0 && State.StepId == TEXT("LightAttack")
		&& State.Required == 3 && State.Done == 0);
	TestFalse(TEXT("A heavy attack does not count while the light attack is asked for"), GolemOnboarding::CountIntroAction(State, Script, TEXT("HeavyAttack")));
	TestTrue(TEXT("A light attack counts"), GolemOnboarding::CountIntroAction(State, Script, TEXT("LightAttack")) && State.Done == 1);
	GolemOnboarding::CountIntroAction(State, Script, TEXT("LightAttack"));
	TestEqual(TEXT("Two of three: still the first step"), State.StepIndex, 0);
	GolemOnboarding::CountIntroAction(State, Script, TEXT("LightAttack"));
	TestTrue(TEXT("Three of three moves on to the heavy attack, counted from zero"), State.StepIndex == 1 && State.StepId == TEXT("HeavyAttack")
		&& State.Done == 0 && State.Required == 2);
	GolemOnboarding::CountIntroAction(State, Script, TEXT("HeavyAttack"));
	GolemOnboarding::CountIntroAction(State, Script, TEXT("HeavyAttack"));
	GolemOnboarding::CountIntroAction(State, Script, TEXT("Dodge"));
	TestFalse(TEXT("Xeros does not come before the last step"), GolemOnboarding::IsXerosDue(State, Script));
	GolemOnboarding::CountIntroAction(State, Script, TEXT("Dodge"));
	TestEqual(TEXT("The last step is the Xenon with a one-colour void"), State.StepId, FName(TEXT("RestoreXenon")));
	GolemOnboarding::CountIntroAction(State, Script, TEXT("RestoreXenon"));
	TestTrue(TEXT("With every step done Xeros is due"), GolemOnboarding::IsXerosDue(State, Script) && State.StepId.IsNone());
	State.bXeros = true;
	TestFalse(TEXT("Once he is there nothing is counted any more"), GolemOnboarding::CountIntroAction(State, Script, TEXT("LightAttack")));
	TestFalse(TEXT("And he is not due a second time"), GolemOnboarding::IsXerosDue(State, Script));

	// The team is certain to fall after 60 to 90 seconds.
	TestEqual(TEXT("At 59 s nobody has fallen for good"), GolemOnboarding::GolemsXerosTakes(59.0, 60.0f, 90.0f, 3), 0);
	TestEqual(TEXT("At 60 s the first one falls"), GolemOnboarding::GolemsXerosTakes(60.0, 60.0f, 90.0f, 3), 1);
	TestEqual(TEXT("At 74 s still one"), GolemOnboarding::GolemsXerosTakes(74.0, 60.0f, 90.0f, 3), 1);
	TestEqual(TEXT("At 75 s the second"), GolemOnboarding::GolemsXerosTakes(75.0, 60.0f, 90.0f, 3), 2);
	TestEqual(TEXT("At 90 s all three"), GolemOnboarding::GolemsXerosTakes(90.0, 60.0f, 90.0f, 3), 3);
	TestEqual(TEXT("And never more than the team"), GolemOnboarding::GolemsXerosTakes(500.0, 60.0f, 90.0f, 3), 3);

	// Data that cannot work is refused.
	UGolemOnboardingDefinition* Definition = NewObject<UGolemOnboardingDefinition>();
	const FPrimaryAssetId Practice(TEXT("GolemXenon"), TEXT("Grunt"));
	const FPrimaryAssetId Xeros(TEXT("GolemXenon"), TEXT("Xeros"));
	TestTrue(TEXT("The spec's values are accepted"), Definition->TrySetIntro(Script, Practice, Xeros, 60.0f, 90.0f, 0.2f).IsSuccess());
	TestFalse(TEXT("A maximum before the minimum is refused"), Definition->TrySetIntro(Script, Practice, Xeros, 90.0f, 60.0f, 0.2f).IsSuccess());
	TestFalse(TEXT("An opening dream without steps is refused"), Definition->TrySetIntro(TArray<FGolemIntroStep>(), Practice, Xeros, 60.0f, 90.0f, 0.2f).IsSuccess());
	TestEqual(TEXT("A refusal leaves the earlier values"), Definition->GetXerosMaxSeconds(), 90.0f);
	TestFalse(TEXT("Without the first morning's conversation the definition is not complete"), Definition->ValidateOnboarding().IsSuccess());
	TestTrue(TEXT("With it, it is"), Definition->TrySetConversations(FPrimaryAssetId(TEXT("GolemConversation"), TEXT("PrincessWake"))).IsSuccess()
		&& Definition->ValidateOnboarding().IsSuccess());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemOnboardingFirstDayTest, "Golem.Onboarding.FirstDayIsClueThenTalkThenGate", GolemOnboardingTests::Flags)

bool FGolemOnboardingFirstDayTest::RunTest(const FString& Parameters)
{
	const FName Market(TEXT("Market"));
	const TArray<FName> Elders{ TEXT("Story_Market_Elder") };
	FGolemWorldProgress World = GolemWorldRules::NewWorld(7, { Market });
	FGolemDistrictSetup Setup;
	Setup.DistrictId = Market;
	Setup.FrameId = TEXT("Sentinel");
	GolemWorldRules::BeginDay(World, 3, { Setup });

	TestTrue(TEXT("A new world plays the opening dream"), GolemOnboarding::ShouldPlayIntro(World));
	TestEqual(TEXT("Before the opening dream no day is guided"), GolemOnboarding::FirstDayStep(World, Market, Elders), EGolemGuideStep::None);
	GolemDayActions::AddStoryFlag(World, UGolemOnboardingDefinition::IntroFlag);
	TestFalse(TEXT("It is played once"), GolemOnboarding::ShouldPlayIntro(World));
	TestTrue(TEXT("The day after it is the guided one, and the coming night the first night"), GolemOnboarding::IsFirstDayGuided(World)
		&& GolemOnboarding::IsFirstNight(World));

	// DEV_SPEC section 16: one clue, one talk, then the dream gate.
	TestEqual(TEXT("First a clue"), GolemOnboarding::FirstDayStep(World, Market, Elders), EGolemGuideStep::Investigate);
	EGolemCluePart Part = EGolemCluePart::ColorSet;
	TestTrue(TEXT("The team investigates"), GolemDayActions::TryInvestigate(World, Market, Part).IsSuccess());
	TestEqual(TEXT("Then a talk"), GolemOnboarding::FirstDayStep(World, Market, Elders), EGolemGuideStep::Talk);
	TestTrue(TEXT("The team talks to the old Golem"), GolemDayActions::TryTalk(World, Elders[0]).IsSuccess());
	TestEqual(TEXT("Then the dream gate"), GolemOnboarding::FirstDayStep(World, Market, Elders), EGolemGuideStep::Gate);
	TestEqual(TEXT("A district without a Golem to talk to goes from the clue to the gate"),
		GolemOnboarding::FirstDayStep(World, Market, TArray<FName>()), EGolemGuideStep::Gate);

	// A day without hours left goes to the gate, whatever was done.
	FGolemWorldProgress NoHours = GolemWorldRules::NewWorld(7, { Market });
	GolemWorldRules::BeginDay(NoHours, 3, { Setup });
	GolemDayActions::AddStoryFlag(NoHours, UGolemOnboardingDefinition::IntroFlag);
	NoHours.HoursLeft = 0;
	TestEqual(TEXT("No hour left: the gate"), GolemOnboarding::FirstDayStep(NoHours, Market, Elders), EGolemGuideStep::Gate);

	// Once the first night began the guiding is over; once it ended the first-night rules are too.
	GolemDayActions::AddStoryFlag(World, UGolemOnboardingDefinition::FirstDayFlag);
	TestEqual(TEXT("After the first day nothing is guided"), GolemOnboarding::FirstDayStep(World, Market, Elders), EGolemGuideStep::None);
	TestTrue(TEXT("The night that follows is still the first night"), GolemOnboarding::IsFirstNight(World));
	GolemDayActions::AddStoryFlag(World, UGolemOnboardingDefinition::FirstNightFlag);
	TestFalse(TEXT("After it, no night is"), GolemOnboarding::IsFirstNight(World));

	// A world from before the opening dream existed is not sent back to it.
	FGolemWorldProgress Old = GolemWorldRules::NewWorld(7, { Market });
	Old.DayNumber = 4;
	TestFalse(TEXT("A world on day 4 skips the opening dream"), GolemOnboarding::ShouldPlayIntro(Old));
	return true;
}

#endif
