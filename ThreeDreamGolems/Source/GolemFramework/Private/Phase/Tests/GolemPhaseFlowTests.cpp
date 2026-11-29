#include "Phase/GolemGamePhase.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Definitions/GolemPhaseRulesDefinition.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/GolemGameState.h"
#include "Misc/AutomationTest.h"
#include "Types/GolemSeed.h"

namespace GolemPhaseFlowTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemPhaseOrderTest, "Golem.Phase.EightStatesInOrder", GolemPhaseFlowTests::Flags)

bool FGolemPhaseOrderTest::RunTest(const FString& Parameters)
{
	const FGolemPhaseTuning Tuning;
	FGolemPhaseSnapshot Phase = GolemPhaseFlow::StartDay(1, Tuning, 100.0);
	TestEqual(TEXT("A day opens on Morning"), Phase.Phase, EGolemGamePhase::Morning);
	TestEqual(TEXT("Morning lasts 30 s"), Phase.PhaseEndServerTime, 130.0);
	TestEqual(TEXT("First revision"), Phase.Revision, 1);

	// DEV_SPEC section 2, in order: Morning, Day, DreamGate, DreamHall, Arena x 3, RestPoint, Guardian, Wake.
	const EGolemGamePhase Expected[] =
	{
		EGolemGamePhase::Day, EGolemGamePhase::DreamGate, EGolemGamePhase::DreamHall, EGolemGamePhase::Arena,
		EGolemGamePhase::Arena, EGolemGamePhase::Arena, EGolemGamePhase::RestPoint, EGolemGamePhase::Guardian,
		EGolemGamePhase::Wake
	};
	const int32 ExpectedArena[] = { INDEX_NONE, INDEX_NONE, INDEX_NONE, 0, 1, 2, INDEX_NONE, INDEX_NONE, INDEX_NONE };
	double Now = 200.0;
	for (int32 Step = 0; Step < UE_ARRAY_COUNT(Expected); ++Step)
	{
		const int32 RevisionBefore = Phase.Revision;
		TestTrue(TEXT("Advance succeeds"), GolemPhaseFlow::TryAdvance(Phase, Tuning, Now).IsSuccess());
		TestEqual(FString::Printf(TEXT("Step %d phase"), Step), Phase.Phase, Expected[Step]);
		TestEqual(FString::Printf(TEXT("Step %d arena"), Step), Phase.ArenaIndex, ExpectedArena[Step]);
		TestEqual(TEXT("Every change is one revision"), Phase.Revision, RevisionBefore + 1);
		TestEqual(TEXT("The phase starts at the host time given"), Phase.PhaseStartServerTime, Now);
		Now += 50.0;
	}
	TestEqual(TEXT("Three arenas were passed"), Phase.ArenasCleared, 3);
	TestEqual(TEXT("Filling the white core wins the night"), Phase.Outcome, EGolemNightOutcome::Won);
	TestEqual(TEXT("Wake lasts 30 s"), Phase.PhaseEndServerTime - Phase.PhaseStartServerTime, 30.0);
	TestEqual(TEXT("Day, DreamHall, Arena, RestPoint and Guardian wait for a condition"),
		GolemPhaseFlow::TimerSeconds(EGolemGamePhase::DreamHall, Tuning) + GolemPhaseFlow::TimerSeconds(EGolemGamePhase::Day, Tuning)
			+ GolemPhaseFlow::TimerSeconds(EGolemGamePhase::Arena, Tuning) + GolemPhaseFlow::TimerSeconds(EGolemGamePhase::RestPoint, Tuning)
			+ GolemPhaseFlow::TimerSeconds(EGolemGamePhase::Guardian, Tuning), 0.0f);
	TestEqual(TEXT("The dream gate takes 20 s"), GolemPhaseFlow::TimerSeconds(EGolemGamePhase::DreamGate, Tuning), 20.0f);

	TestTrue(TEXT("Wake turns into the next morning"), GolemPhaseFlow::TryAdvance(Phase, Tuning, Now).IsSuccess());
	TestEqual(TEXT("Next phase is Morning"), Phase.Phase, EGolemGamePhase::Morning);
	TestEqual(TEXT("The day counter moved"), Phase.DayNumber, 2);
	TestEqual(TEXT("The night's result is cleared"), Phase.Outcome, EGolemNightOutcome::Pending);
	TestEqual(TEXT("The night's arena count is cleared"), Phase.ArenasCleared, 0);

	FGolemPhaseTuning Bad;
	Bad.ArenaCount = 0;
	FGolemPhaseSnapshot Untouched = Phase;
	TestFalse(TEXT("Invalid tuning is rejected"), GolemPhaseFlow::TryAdvance(Untouched, Bad, Now).IsSuccess());
	TestEqual(TEXT("A rejected advance changes nothing"), Untouched.Revision, Phase.Revision);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemPhaseLossTest, "Golem.Phase.LossJoinAndInterruptedNight", GolemPhaseFlowTests::Flags)

bool FGolemPhaseLossTest::RunTest(const FString& Parameters)
{
	const FGolemPhaseTuning Tuning;
	// A defeat in steps 5 to 7 jumps straight to Wake; nowhere else can the night be lost.
	for (int32 Steps = 0; Steps <= 8; ++Steps)
	{
		FGolemPhaseSnapshot Phase = GolemPhaseFlow::StartDay(4, Tuning, 0.0);
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			GolemPhaseFlow::TryAdvance(Phase, Tuning, 10.0 * (Step + 1));
		}
		const EGolemGamePhase Before = Phase.Phase;
		const int32 Cleared = Phase.ArenasCleared;
		const bool bExpected = Before == EGolemGamePhase::Arena || Before == EGolemGamePhase::RestPoint
			|| Before == EGolemGamePhase::Guardian;
		const FGolemResult Result = GolemPhaseFlow::TryLose(Phase, Tuning, 500.0);
		TestEqual(FString::Printf(TEXT("Loss allowed in phase %d"), static_cast<int32>(Before)), Result.IsSuccess(), bExpected);
		if (bExpected)
		{
			TestEqual(TEXT("A loss goes to Wake"), Phase.Phase, EGolemGamePhase::Wake);
			TestEqual(TEXT("With a lost outcome"), Phase.Outcome, EGolemNightOutcome::Lost);
			TestEqual(TEXT("Arenas already passed still count"), Phase.ArenasCleared, Cleared);
			TestEqual(TEXT("The day does not change at a loss"), Phase.DayNumber, 4);
		}
		else
		{
			TestEqual(TEXT("A refused loss leaves the phase alone"), Phase.Phase, Before);
		}
	}

	// Players may enter only in Day, DreamHall and RestPoint.
	TestTrue(TEXT("Join in Day"), GolemPhaseFlow::AllowsJoin(EGolemGamePhase::Day));
	TestTrue(TEXT("Join in DreamHall"), GolemPhaseFlow::AllowsJoin(EGolemGamePhase::DreamHall));
	TestTrue(TEXT("Join at RestPoint"), GolemPhaseFlow::AllowsJoin(EGolemGamePhase::RestPoint));
	for (const EGolemGamePhase Closed : { EGolemGamePhase::Morning, EGolemGamePhase::DreamGate, EGolemGamePhase::Arena,
		EGolemGamePhase::Guardian, EGolemGamePhase::Wake })
	{
		TestFalse(TEXT("No join in the other phases"), GolemPhaseFlow::AllowsJoin(Closed));
	}

	// The night-in-progress flag covers the dream gate up to the guardian.
	TestFalse(TEXT("Day is not night"), GolemPhaseFlow::IsNightInProgress(EGolemGamePhase::Day));
	TestTrue(TEXT("The gate starts the night"), GolemPhaseFlow::IsNightInProgress(EGolemGamePhase::DreamGate));
	TestTrue(TEXT("The guardian is still night"), GolemPhaseFlow::IsNightInProgress(EGolemGamePhase::Guardian));
	TestFalse(TEXT("Wake ends the night"), GolemPhaseFlow::IsNightInProgress(EGolemGamePhase::Wake));

	// Quitting during a night: the next launch opens on Wake, lost, with the arenas already passed.
	const FGolemPhaseSnapshot Resumed = GolemPhaseFlow::ResumeInterruptedNight(7, 2, Tuning, 40.0);
	TestEqual(TEXT("Resume opens on Wake"), Resumed.Phase, EGolemGamePhase::Wake);
	TestEqual(TEXT("Resume counts as lost"), Resumed.Outcome, EGolemNightOutcome::Lost);
	TestEqual(TEXT("Resume keeps the day"), Resumed.DayNumber, 7);
	TestEqual(TEXT("Resume keeps the arenas passed"), Resumed.ArenasCleared, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemNightRulesTest, "Golem.Phase.NightNumbersAndSecondFallLoses", GolemPhaseFlowTests::Flags)

bool FGolemNightRulesTest::RunTest(const FString& Parameters)
{
	// DEV_SPEC section 10, as the starting values of the rules asset.
	const FGolemNightTuning Night;
	TestTrue(TEXT("The starting values are valid"), Night.Validate().IsSuccess());
	TestEqual(TEXT("20 s to be rescued"), Night.BleedoutSeconds, 20.0f);
	TestEqual(TEXT("3 s hold"), Night.ReviveHoldSeconds, 3.0f);
	TestTrue(TEXT("A hit on the rescuer starts the hold over"), Night.bHitOnRescuerRestartsHold);
	TestEqual(TEXT("Raised with 30%"), Night.ReviveHealthFraction, 0.3f);
	TestEqual(TEXT("Back at the next arena with 30%"), Night.RestReturnHealthFraction, 0.3f);
	TestEqual(TEXT("Little Princess raises the team to 50%"), Night.PrincessRescueHealthFraction, 0.5f);
	TestEqual(TEXT("Enemies are stunned 2 s by the rescue"), Night.PrincessRescueStunSeconds, 2.0f);
	TestEqual(TEXT("The rest point tops up to 50%"), Night.RestPointMinHealthFraction, 0.5f);

	// All three down: the first time Little Princess pulls the team up, the second time the night is lost.
	FGolemWipeTracker Tracker;
	TestEqual(TEXT("First fall of the night"), Tracker.OnPartyDown(Night), EGolemWipeOutcome::PrincessRescue);
	TestEqual(TEXT("Second fall of the night"), Tracker.OnPartyDown(Night), EGolemWipeOutcome::NightLost);
	TestEqual(TEXT("And every one after it"), Tracker.OnPartyDown(Night), EGolemWipeOutcome::NightLost);
	Tracker.ResetForNight();
	TestEqual(TEXT("A new night has its rescue again"), Tracker.OnPartyDown(Night), EGolemWipeOutcome::PrincessRescue);
	FGolemNightTuning NoRescue = Night;
	NoRescue.PrincessRescuesPerNight = 0;
	FGolemWipeTracker Harsh;
	TestEqual(TEXT("With no rescue in the data the first fall loses"), Harsh.OnPartyDown(NoRescue), EGolemWipeOutcome::NightLost);

	FGolemNightTuning Bad = Night;
	Bad.ReviveHealthFraction = 0.0f;
	TestFalse(TEXT("A Golem cannot be raised with no health"), Bad.Validate().IsSuccess());
	UGolemPhaseRulesDefinition* Rules = NewObject<UGolemPhaseRulesDefinition>();
	Rules->TrySetIdentity(TEXT("NightRules"), TEXT("GolemPhaseRules"));
	TestFalse(TEXT("The asset refuses it"), Rules->TrySetNightTuning(Bad).IsSuccess());
	TestEqual(TEXT("And keeps its values"), Rules->GetNightTuning().ReviveHealthFraction, 0.3f);
	FGolemNightTuning Longer = Night;
	Longer.BleedoutSeconds = 25.0f;
	TestTrue(TEXT("A designer can change a number"), Rules->TrySetNightTuning(Longer).IsSuccess());
	TestEqual(TEXT("The asset holds it"), Rules->GetNightTuning().BleedoutSeconds, 25.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemPhaseHostTest, "Golem.Phase.HostCommitsAndRulesAsset", GolemPhaseFlowTests::Flags)

bool FGolemPhaseHostTest::RunTest(const FString& Parameters)
{
	const UWorld::InitializationValues Values = UWorld::InitializationValues()
		.AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	AGolemGameState* State = World->SpawnActor<AGolemGameState>();
	TestNotNull(TEXT("Game state spawned"), State);
	if (State != nullptr)
	{
		const FGolemPhaseTuning Tuning;
		int32 Changes = 0;
		EGolemGamePhase SeenPrevious = EGolemGamePhase::Wake;
		State->OnPhaseChanged.AddLambda([&Changes, &SeenPrevious](const FGolemPhaseSnapshot& Previous, const FGolemPhaseSnapshot&)
		{
			++Changes;
			SeenPrevious = Previous.Phase;
		});
		FGolemPhaseSnapshot Phase = GolemPhaseFlow::StartDay(1, Tuning, 0.0);
		TestTrue(TEXT("The host commits the first phase"), State->CommitPhase(Phase).IsSuccess());
		TestEqual(TEXT("A stale revision is refused"), State->CommitPhase(Phase).Error, EGolemError::InvalidRevision);
		GolemPhaseFlow::TryAdvance(Phase, Tuning, 30.0);
		TestTrue(TEXT("The host commits the next phase"), State->CommitPhase(Phase).IsSuccess());
		TestEqual(TEXT("Listeners heard both changes"), Changes, 2);
		TestEqual(TEXT("Listeners get the previous phase"), SeenPrevious, EGolemGamePhase::Morning);
		TestEqual(TEXT("The state holds the Day phase"), State->GetPhase().Phase, EGolemGamePhase::Day);
		State->OnPhaseChanged.Clear();
	}
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);

	UGolemPhaseRulesDefinition* Rules = NewObject<UGolemPhaseRulesDefinition>();
	Rules->TrySetIdentity(TEXT("TestRules"), TEXT("GolemPhaseRules"));
	TestTrue(TEXT("Default rules are valid"), Rules->ValidateRules().IsSuccess());
	FGolemPhaseTuning Bad;
	Bad.WakeSeconds = -1.0f;
	TestFalse(TEXT("A negative duration is rejected"), Rules->TrySetTuning(Bad).IsSuccess());
	TestEqual(TEXT("A rejected change leaves the asset alone"), Rules->GetTuning().WakeSeconds, 30.0f);

	// The shared seed helper: same inputs, same numbers; a different day gives a different stream.
	TestEqual(TEXT("Hash repeats"), GolemSeed::Hash(77, 3, TEXT("Market")), GolemSeed::Hash(77, 3, TEXT("Market")));
	TestEqual(TEXT("Hash ignores letter case"), GolemSeed::Hash(77, 3, TEXT("Market")), GolemSeed::Hash(77, 3, TEXT("market")));
	TestNotEqual(TEXT("Hash depends on the day"), GolemSeed::Hash(77, 3, TEXT("Market")), GolemSeed::Hash(77, 4, TEXT("Market")));
	TestNotEqual(TEXT("Hash depends on the district"), GolemSeed::Hash(77, 3, TEXT("Market")), GolemSeed::Hash(77, 3, TEXT("Plaza")));
	FGolemSeedStream First(1234);
	FGolemSeedStream Second(1234);
	bool bSame = true;
	bool bInRange = true;
	for (int32 Index = 0; Index < 200; ++Index)
	{
		const int32 A = First.RandRange(2, 9);
		bSame &= A == Second.RandRange(2, 9);
		bInRange &= A >= 2 && A <= 9;
		const float F = First.Fraction();
		bSame &= F == Second.Fraction();
		bInRange &= F >= 0.0f && F < 1.0f;
	}
	TestTrue(TEXT("Two streams of one seed agree"), bSame);
	TestTrue(TEXT("Stream values stay in range"), bInRange);
	return true;
}

#endif
