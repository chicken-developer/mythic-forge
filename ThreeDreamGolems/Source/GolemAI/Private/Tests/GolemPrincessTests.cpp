#include "Princess/GolemLittlePrincess.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/GolemAbilitySystemComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Voids/GolemColorVoidComponent.h"
#include "Voids/GolemVoidHostComponent.h"
#include "Xenon/GolemXenon.h"
#include "Xenon/GolemXenonBrainComponent.h"
#include "Xenon/GolemXenonDefinition.h"

namespace GolemPrincessTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr uint8 Orange = GolemElements::Mask(EGolemElement::Earth, EGolemElement::Sky);

	class FWorld final : public FNoncopyable
	{
	public:
		FWorld()
			: GameInstance(NewObject<UGameInstance>(GEngine))
		{
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			World->SetShouldTick(false);
			World->GetWorldSettings()->DefaultGameMode = AGameModeBase::StaticClass();
			FURL URL;
			URL.Map = TEXT("GolemPrincessTest");
			URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
			World->SetGameMode(URL);
			World->InitializeActorsForPlay(URL);
			World->BeginPlay();
		}

		~FWorld()
		{
			if (World.IsValid() && World->HasBegunPlay())
			{
				World->EndPlay(EEndPlayReason::Quit);
			}
			UWorld* OwnedWorld = World.Get();
			GameInstance->Shutdown();
			if (OwnedWorld != nullptr)
			{
				OwnedWorld->DestroyWorld(false);
				GEngine->DestroyWorldContext(OwnedWorld);
			}
			World.Reset();
		}

		TWeakObjectPtr<UWorld> World;

	private:
		TStrongObjectPtr<UGameInstance> GameInstance;
	};

	/** A Xenon whose voids all need two elements, one shown at a time. */
	AGolemXenon* SpawnMixedXenon(UWorld* World)
	{
		UGolemXenonDefinition* Definition = NewObject<UGolemXenonDefinition>(GetTransientPackage());
		Definition->TrySetIdentity(TEXT("PrincessGrunt"), TEXT("GolemXenon"));
		FGolemVoidHostTuning Voids;
		Voids.VoidsToFill = 4;
		Voids.MaxOpenVoids = 1;
		TArray<FGolemXenonVoidSlot> Slots;
		Slots.SetNum(2);
		Definition->TrySetXenon(400.0f, 20.0f, 2.5f, Voids, Slots, 1.0f, false);
		AGolemXenon* Xenon = World->SpawnActor<AGolemXenon>();
		if (Xenon == nullptr || !Xenon->InitializeXenon(Definition, 31).IsSuccess())
		{
			return nullptr;
		}
		return Xenon;
	}

	EGolemElement FirstOf(const uint8 Mask)
	{
		return (Mask & GolemElements::Mask(EGolemElement::Earth)) != 0 ? EGolemElement::Earth
			: (Mask & GolemElements::Mask(EGolemElement::Sky)) != 0 ? EGolemElement::Sky : EGolemElement::Sea;
	}

	EGolemElement NotIn(const uint8 Mask)
	{
		return (Mask & GolemElements::Mask(EGolemElement::Earth)) == 0 ? EGolemElement::Earth
			: (Mask & GolemElements::Mask(EGolemElement::Sky)) == 0 ? EGolemElement::Sky : EGolemElement::Sea;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemPrincessBlendTest, "Golem.Princess.BlendsTheLastColourOncePerEncounter", GolemPrincessTests::Flags)

bool FGolemPrincessBlendTest::RunTest(const FString& Parameters)
{
	using namespace GolemPrincessTests;
	const FGolemAssistTuning Tuning;
	EGolemElement Element = EGolemElement::Earth;
	const uint8 Sky = GolemElements::Mask(EGolemElement::Sky);
	// DEV_SPEC section 12: Primed, exactly one colour missing, less than 1 s on the clock, never the white core.
	TestTrue(TEXT("0.8 s left and one colour missing: she blends"),
		GolemPrincessRules::ShouldBlend(true, Orange, Sky, 10.0, 9.2, Tuning, Element));
	TestEqual(TEXT("She places the colour that is missing"), Element, EGolemElement::Sky);
	TestFalse(TEXT("1.1 s left: not yet"), GolemPrincessRules::ShouldBlend(true, Orange, Sky, 10.0, 8.9, Tuning, Element));
	TestFalse(TEXT("A void nobody started is not hers to start"), GolemPrincessRules::ShouldBlend(false, Orange, Orange, 0.0, 9.2, Tuning, Element));
	TestFalse(TEXT("The clock already ran out"), GolemPrincessRules::ShouldBlend(true, Orange, Sky, 10.0, 10.0, Tuning, Element));
	TestFalse(TEXT("Never the white core"),
		GolemPrincessRules::ShouldBlend(true, GolemElements::AllMask, Sky, 10.0, 9.5, Tuning, Element));
	TestFalse(TEXT("Not when two colours are missing"),
		GolemPrincessRules::ShouldBlend(true, GolemElements::AllMask, Orange, 10.0, 9.5, Tuning, Element));

	FWorld Context;
	UWorld* World = Context.World.Get();
	AGolemXenon* Xenon = SpawnMixedXenon(World);
	AGolemLittlePrincess* Princess = World->SpawnActor<AGolemLittlePrincess>(FVector(200.0, 0.0, 150.0), FRotator::ZeroRotator);
	if (Xenon == nullptr || Princess == nullptr)
	{
		AddError(TEXT("The fixtures did not spawn."));
		return false;
	}
	// She is nothing an enemy can target: with only her around the Xenon stays idle.
	TestNull(TEXT("She has no ability system"), Princess->FindComponentByClass<UGolemAbilitySystemComponent>());
	Xenon->GetBrain()->Step(0.1f, 1.0);
	TestEqual(TEXT("A Xenon does not see her"), Xenon->GetBrain()->GetAction(), EGolemXenonAction::Idle);
	TestNull(TEXT("And has no target"), Xenon->GetBrain()->GetTarget());
	Xenon->GetBrain()->SetBrainEnabled(false);

	UGolemVoidHostComponent* Host = Xenon->GetVoidHost();
	Princess->ConfigurePrincess(Tuning);
	TArray<UGolemColorVoidComponent*> Open = Host->GetOpenVoids();
	TestEqual(TEXT("One void is open"), Open.Num(), 1);
	if (Open.Num() != 1)
	{
		return false;
	}
	// Outside an encounter she leaves a closing window alone.
	Host->AdvanceTo(100.0);
	Open[0]->ApplyElementAt(FirstOf(Open[0]->GetRequiredMask()), 0.0f, Xenon, 100.0);
	TestEqual(TEXT("The void is primed"), Open[0]->GetVoidState(), EGolemVoidState::Primed);
	Princess->StepAssist(103.5);
	TestEqual(TEXT("With no fight declared she does nothing"), Open[0]->GetVoidState(), EGolemVoidState::Primed);

	Princess->BeginEncounter();
	Princess->StepAssist(102.0);
	TestEqual(TEXT("2 s left: she waits"), Open[0]->GetVoidState(), EGolemVoidState::Primed);
	Princess->StepAssist(103.2);
	TestEqual(TEXT("0.8 s left: she adds the missing colour"), Open[0]->GetVoidState(), EGolemVoidState::Filled);
	TestEqual(TEXT("The Xenon lost a void"), Host->GetFilledCount(), 1);
	TestEqual(TEXT("That was her one blend"), Princess->GetBlendsThisEncounter(), 1);
	TestFalse(TEXT("She says so"), Princess->GetLine().IsEmpty());

	// Second window of the same arena: she has nothing left.
	Host->AdvanceTo(107.0);
	Open = Host->GetOpenVoids();
	TestEqual(TEXT("The next void is open"), Open.Num(), 1);
	Open[0]->ApplyElementAt(FirstOf(Open[0]->GetRequiredMask()), 0.0f, Xenon, 110.0);
	Princess->StepAssist(113.5);
	TestEqual(TEXT("Once per arena: this window is the team's"), Open[0]->GetVoidState(), EGolemVoidState::Primed);
	Host->AdvanceTo(114.1);
	TestEqual(TEXT("It runs out"), Open[0]->GetVoidState(), EGolemVoidState::Open);

	// The next arena, or the guardian fight, gives her one more.
	Princess->BeginEncounter();
	Open[0]->ApplyElementAt(FirstOf(Open[0]->GetRequiredMask()), 0.0f, Xenon, 120.0);
	Princess->StepAssist(123.5);
	TestEqual(TEXT("A new encounter: she blends again"), Open[0]->GetVoidState(), EGolemVoidState::Filled);
	TestEqual(TEXT("Two voids filled in all"), Host->GetFilledCount(), 2);

	FGolemAssistTuning None = Tuning;
	None.PrincessBlendsPerEncounter = 0;
	Princess->ConfigurePrincess(None);
	Princess->BeginEncounter();
	Host->AdvanceTo(130.0);
	Open = Host->GetOpenVoids();
	if (Open.Num() == 1)
	{
		Open[0]->ApplyElementAt(FirstOf(Open[0]->GetRequiredMask()), 0.0f, Xenon, 130.0);
		Princess->StepAssist(133.5);
		TestEqual(TEXT("With zero blends in the data she never blends"), Open[0]->GetVoidState(), EGolemVoidState::Primed);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemPrincessReminderTest, "Golem.Princess.RemindsAfterTwoWrongColours", GolemPrincessTests::Flags)

bool FGolemPrincessReminderTest::RunTest(const FString& Parameters)
{
	using namespace GolemPrincessTests;
	const FGolemAssistTuning Tuning;
	FGolemPrincessReminder Reminder;
	TestFalse(TEXT("One wrong colour: silence"), Reminder.OnWrongColor(1, 0.0, Tuning));
	TestTrue(TEXT("Two in a row on the same void: she speaks"), Reminder.OnWrongColor(1, 5.0, Tuning));
	TestFalse(TEXT("The count starts over"), Reminder.OnWrongColor(1, 6.0, Tuning));
	TestFalse(TEXT("Two more, but less than 20 s after her last words"), Reminder.OnWrongColor(1, 7.0, Tuning));
	TestTrue(TEXT("After 20 s she may speak again"), Reminder.OnWrongColor(1, 26.0, Tuning));
	FGolemPrincessReminder Mixed;
	Mixed.OnWrongColor(1, 0.0, Tuning);
	Mixed.OnRightColor(1);
	TestFalse(TEXT("A right colour in between resets the count"), Mixed.OnWrongColor(1, 2.0, Tuning));
	FGolemPrincessReminder TwoVoids;
	TwoVoids.OnWrongColor(1, 0.0, Tuning);
	TestFalse(TEXT("Wrong colours on different voids do not add up"), TwoVoids.OnWrongColor(2, 1.0, Tuning));

	// In the world: the same void is dulled twice.
	FWorld Context;
	UWorld* World = Context.World.Get();
	AGolemXenon* Xenon = SpawnMixedXenon(World);
	AGolemLittlePrincess* Princess = World->SpawnActor<AGolemLittlePrincess>();
	if (Xenon == nullptr || Princess == nullptr)
	{
		AddError(TEXT("The fixtures did not spawn."));
		return false;
	}
	Xenon->GetBrain()->SetBrainEnabled(false);
	UGolemVoidHostComponent* Host = Xenon->GetVoidHost();
	Princess->ConfigurePrincess(Tuning);
	Princess->BeginEncounter();
	TArray<UGolemColorVoidComponent*> Open = Host->GetOpenVoids();
	if (Open.Num() != 1)
	{
		AddError(TEXT("No void was open."));
		return false;
	}
	const EGolemElement Wrong = NotIn(Open[0]->GetRequiredMask());
	Princess->StepAssist(200.0);
	TestEqual(TEXT("The wrong colour dulls the void"), Open[0]->ApplyElementAt(Wrong, 0.0f, Xenon, 200.0), EGolemVoidHit::Dulled);
	Princess->StepAssist(200.1);
	TestEqual(TEXT("After one mistake she is quiet"), Princess->GetReminderCount(), 0);
	Host->AdvanceTo(203.1);
	Princess->StepAssist(203.1);
	TestEqual(TEXT("The lock ends"), Open[0]->GetVoidState(), EGolemVoidState::Open);
	Open[0]->ApplyElementAt(Wrong, 0.0f, Xenon, 204.0);
	Princess->StepAssist(204.1);
	TestEqual(TEXT("After the second mistake in a row she reminds the team"), Princess->GetReminderCount(), 1);
	TestFalse(TEXT("With a line everybody sees"), Princess->GetLine().IsEmpty());
	Host->AdvanceTo(207.2);
	Princess->StepAssist(207.2);
	Open[0]->ApplyElementAt(Wrong, 0.0f, Xenon, 208.0);
	Princess->StepAssist(208.1);
	Host->AdvanceTo(211.2);
	Princess->StepAssist(211.2);
	Open[0]->ApplyElementAt(Wrong, 0.0f, Xenon, 212.0);
	Princess->StepAssist(212.1);
	TestEqual(TEXT("Not again within 20 s"), Princess->GetReminderCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemCompanionBooksTest, "Golem.Princess.CompanionUsesOnlyHealingAndRescueBooks", GolemPrincessTests::Flags)

bool FGolemCompanionBooksTest::RunTest(const FString& Parameters)
{
	const FGolemAssistTuning Tuning;
	const TArray<EGolemBookEffect> Bag = { EGolemBookEffect::ColorShockwave, EGolemBookEffect::HealSelf, EGolemBookEffect::ReviveAlly,
		EGolemBookEffect::HealAlly };
	TestEqual(TEXT("Healthy team: the AI uses nothing"), GolemBookAssist::ChooseBook(Bag, 0.9f, false, 0.9f, Tuning), INDEX_NONE);
	TestEqual(TEXT("A fallen team-mate comes first"), GolemBookAssist::ChooseBook(Bag, 0.2f, true, 0.2f, Tuning), 2);
	TestEqual(TEXT("Below half health it drinks its tonic"), GolemBookAssist::ChooseBook(Bag, 0.4f, false, 0.9f, Tuning), 1);
	TestEqual(TEXT("A team-mate below half gets the healing drop"), GolemBookAssist::ChooseBook(Bag, 0.8f, false, 0.3f, Tuning), 3);
	TestEqual(TEXT("At exactly half it waits"), GolemBookAssist::ChooseBook(Bag, 0.5f, false, 0.5f, Tuning), INDEX_NONE);
	const TArray<EGolemBookEffect> Offence = { EGolemBookEffect::ColorShockwave, EGolemBookEffect::Taunt, EGolemBookEffect::SlowTrap,
		EGolemBookEffect::PiercingColorShot };
	TestEqual(TEXT("It never uses any other book by itself"), GolemBookAssist::ChooseBook(Offence, 0.1f, true, 0.1f, Tuning), INDEX_NONE);
	const TArray<EGolemBookEffect> OnlyTonic = { EGolemBookEffect::HealSelf };
	TestEqual(TEXT("Without a rescue book it looks after itself"), GolemBookAssist::ChooseBook(OnlyTonic, 0.2f, true, 0.2f, Tuning), 0);
	TestEqual(TEXT("An empty bag gives nothing"), GolemBookAssist::ChooseBook(TArray<EGolemBookEffect>(), 0.1f, true, 0.1f, Tuning), INDEX_NONE);
	FGolemAssistTuning Bad = Tuning;
	Bad.PrincessReminderWrongHits = 0;
	TestFalse(TEXT("A reminder needs at least one mistake"), Bad.Validate().IsSuccess());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemPrincessDayPointerTest, "Golem.Princess.PointsAtCluesThenStoriesByDay", GolemPrincessTests::Flags)

bool FGolemPrincessDayPointerTest::RunTest(const FString& Parameters)
{
	// DEV_SPEC section 12, day: she points at clue points and at Golems with a story.
	const auto Place = [](const bool bClue, const bool bUseful, const double Distance)
	{
		FGolemDayPointerCandidate Candidate;
		Candidate.bClue = bClue;
		Candidate.bUseful = bUseful;
		Candidate.DistanceSquared = Distance * Distance;
		return Candidate;
	};
	const TArray<FGolemDayPointerCandidate> Places = { Place(false, true, 100.0), Place(true, true, 900.0), Place(true, true, 400.0),
		Place(true, false, 50.0) };
	TestEqual(TEXT("A clue point with something left comes before a nearer story, and the nearer clue point wins"),
		GolemPrincessRules::ChooseDayPointer(Places, 3), 2);
	TestEqual(TEXT("With no free hour left she points nowhere"), GolemPrincessRules::ChooseDayPointer(Places, 0), INDEX_NONE);
	const TArray<FGolemDayPointerCandidate> OnlyStories = { Place(true, false, 50.0), Place(false, true, 800.0), Place(false, true, 300.0) };
	TestEqual(TEXT("Once every clue is known she points at the nearest story not heard yet"),
		GolemPrincessRules::ChooseDayPointer(OnlyStories, 1), 2);
	const TArray<FGolemDayPointerCandidate> Nothing = { Place(true, false, 50.0), Place(false, false, 80.0) };
	TestEqual(TEXT("Nothing left to find or hear: she stays with the host"), GolemPrincessRules::ChooseDayPointer(Nothing, 2), INDEX_NONE);
	TestEqual(TEXT("An empty district"), GolemPrincessRules::ChooseDayPointer(TArray<FGolemDayPointerCandidate>(), 2), INDEX_NONE);
	FGolemAssistTuning Bad;
	Bad.PrincessDayPointInterval = 0.0f;
	TestFalse(TEXT("She cannot point without pause"), Bad.Validate().IsSuccess());
	return true;
}

#endif
