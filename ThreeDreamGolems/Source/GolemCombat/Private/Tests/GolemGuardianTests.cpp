#include "Xenon/GolemXenonDefinition.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Attributes/GolemAttributeSet.h"
#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Status/GolemStatusComponent.h"
#include "Tags/GolemGameplayTags.h"
#include "UObject/StrongObjectPtr.h"
#include "Voids/GolemColorVoidComponent.h"
#include "Voids/GolemVoidHostComponent.h"
#include "Xenon/GolemXenon.h"
#include "Xenon/GolemXenonBrainComponent.h"

namespace GolemGuardianTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr uint8 Red = GolemElements::Mask(EGolemElement::Earth);
	constexpr uint8 Yellow = GolemElements::Mask(EGolemElement::Sky);
	constexpr uint8 Blue = GolemElements::Mask(EGolemElement::Sea);
	constexpr uint8 Orange = GolemElements::Mask(EGolemElement::Earth, EGolemElement::Sky);
	constexpr uint8 Green = GolemElements::Mask(EGolemElement::Sky, EGolemElement::Sea);
	constexpr uint8 Purple = GolemElements::Mask(EGolemElement::Earth, EGolemElement::Sea);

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
			URL.Map = TEXT("GolemGuardianTest");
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

	/** A stand-in party Golem: abilities, health and statuses, no body. */
	AActor* SpawnGolem(UWorld* World, const FVector& Location, const float MaxHealth = 100000.0f)
	{
		AActor* Actor = World->SpawnActor<AActor>();
		USceneComponent* Root = NewObject<USceneComponent>(Actor);
		Actor->AddInstanceComponent(Root);
		Actor->SetRootComponent(Root);
		Root->RegisterComponent();
		Actor->SetActorLocation(Location);
		UGolemAbilitySystemComponent* ASC = NewObject<UGolemAbilitySystemComponent>(Actor);
		Actor->AddInstanceComponent(ASC);
		ASC->RegisterComponent();
		UGolemAttributeSet* Attributes = NewObject<UGolemAttributeSet>(Actor);
		UGolemLifeComponent* Life = NewObject<UGolemLifeComponent>(Actor);
		Actor->AddInstanceComponent(Life);
		Life->RegisterComponent();
		UGolemStatusComponent* Status = NewObject<UGolemStatusComponent>(Actor);
		Actor->AddInstanceComponent(Status);
		Status->RegisterComponent();
		FGolemAttributeDefaults Defaults;
		Defaults.MaxHealth = MaxHealth;
		ASC->InitializeGolemActor(Actor, Attributes, Life, FGolemEntityId::Create(), Defaults, true);
		return Actor;
	}

	FGolemXenonMove Move(const TCHAR* Id, const float StartRange, const float Telegraph, const float Recover, const float Range,
		const float HalfAngle)
	{
		FGolemXenonMove Result;
		Result.MoveId = Id;
		Result.StartRange = StartRange;
		Result.TelegraphSeconds = Telegraph;
		Result.RecoverSeconds = Recover;
		Result.Range = Range;
		Result.HalfAngleDegrees = HalfAngle;
		return Result;
	}

	FGolemGuardianLayout Layout(const double Height)
	{
		FGolemGuardianLayout Result;
		const FVector Offsets[] = { FVector(45.0, 0.0, Height), FVector(-45.0, 0.0, Height), FVector(0.0, 45.0, Height),
			FVector(0.0, -45.0, Height) };
		for (const FVector& Offset : Offsets)
		{
			FGolemXenonVoidSlot& Slot = Result.Slots.AddDefaulted_GetRef();
			Slot.Offset = Offset;
			Slot.Radius = 22.0f;
		}
		return Result;
	}

	FGolemVoidHostTuning GuardianVoids()
	{
		// DEV_SPEC section 7: four ordinary voids, two shown at once, 4 s after each move, then the white core.
		FGolemVoidHostTuning Voids;
		Voids.VoidsToFill = 4;
		Voids.MaxOpenVoids = 2;
		Voids.bHasWhiteCore = true;
		Voids.StaggerSeconds = 1.5f;
		Voids.ExposeSecondsAfterMove = 4.0f;
		return Voids;
	}

	FGolemGuardianFrame Frame()
	{
		FGolemGuardianFrame Result;
		const uint8 Sets[4][4] = { { Orange, Orange, Purple, Red }, { Orange, Purple, Red, Green }, { Green, Blue, Orange, Yellow },
			{ Purple, Green, Yellow, Orange } };
		for (const auto& Set : Sets)
		{
			FGolemGuardianColorSet& ColorSet = Result.ColorSets.AddDefaulted_GetRef();
			ColorSet.Masks = { Set[0], Set[1], Set[2], Set[3] };
		}
		Result.WeakLayouts = { Layout(-30.0), Layout(0.0), Layout(30.0) };
		Result.PhaseTwoMove = Move(TEXT("Quake"), 600.0f, 1.5f, 1.5f, 700.0f, 180.0f);
		Result.PhaseTwoMoveEvery = 2;
		Result.ClueTelegraphBonus = 0.3f;
		return Result;
	}

	UGolemXenonDefinition* MakeFrame(FAutomationTestBase& Test)
	{
		UGolemXenonDefinition* Definition = NewObject<UGolemXenonDefinition>(GetTransientPackage());
		Definition->TrySetIdentity(TEXT("TestSentinel"), TEXT("GolemXenon"));
		TArray<FGolemXenonVoidSlot> Slots;
		Slots.SetNum(4);
		Test.TestTrue(TEXT("Guardian numbers accepted"),
			Definition->TrySetXenon(1000.0f, 10.0f, 3.0f, GuardianVoids(), Slots, 0.0f, false).IsSuccess());
		FGolemXenonBehavior Behavior;
		Behavior.MoveSpeed = 200.0f;
		Behavior.TurnRateDegrees = 120.0f;
		Behavior.SpeedGainPerFill = 0.1f;
		Behavior.Moves = { Move(TEXT("Slam"), 300.0f, 1.0f, 1.0f, 350.0f, 60.0f), Move(TEXT("Sweep"), 320.0f, 1.2f, 1.0f, 380.0f, 90.0f),
			Move(TEXT("Thrust"), 400.0f, 0.8f, 1.2f, 450.0f, 25.0f), Move(TEXT("Stomp"), 280.0f, 1.4f, 0.8f, 330.0f, 120.0f) };
		Test.TestTrue(TEXT("Guardian moves accepted"), Definition->TrySetBehavior(Behavior).IsSuccess());
		Test.TestTrue(TEXT("Guardian frame accepted"), Definition->TrySetGuardianFrame(Frame()).IsSuccess());
		return Definition;
	}

	/** Places every element a void still needs, each from a Golem of that element. */
	void Fill(UGolemColorVoidComponent* Void, AActor* Instigator, const double Now)
	{
		for (const EGolemElement Element : { EGolemElement::Earth, EGolemElement::Sky, EGolemElement::Sea })
		{
			if ((Void->GetMissingMask() & GolemElements::Mask(Element)) != 0)
			{
				Void->ApplyElementAt(Element, 0.0f, Instigator, Now);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemGuardianFrameTest, "Golem.Guardian.FrameDataAndBuildValidation", GolemGuardianTests::Flags)

bool FGolemGuardianFrameTest::RunTest(const FString& Parameters)
{
	using namespace GolemGuardianTests;
	UGolemXenonDefinition* Definition = MakeFrame(*this);
	TestTrue(TEXT("The definition is a guardian frame"), Definition->IsGuardianFrame());
	TestTrue(TEXT("The frame validates as a whole"), Definition->ValidateXenon().IsSuccess());
	TestEqual(TEXT("Four colour sets"), Definition->GetGuardianFrame().ColorSets.Num(), 4);
	TestEqual(TEXT("Three weak layouts"), Definition->GetGuardianFrame().WeakLayouts.Num(), 3);
	TestEqual(TEXT("Four moves to pick two from"), Definition->GetBehavior().Moves.Num(), 4);

	FGolemGuardianFrame Short = Frame();
	Short.ColorSets[0].Masks.SetNum(3);
	TestFalse(TEXT("A colour set must name every void to fill"), Definition->TrySetGuardianFrame(Short).IsSuccess());
	FGolemGuardianFrame White = Frame();
	White.ColorSets[2].Masks[1] = GolemElements::AllMask;
	TestFalse(TEXT("Three elements belong to the white core alone"), Definition->TrySetGuardianFrame(White).IsSuccess());
	FGolemGuardianFrame Thin = Frame();
	Thin.WeakLayouts[1].Slots.SetNum(1);
	TestFalse(TEXT("A layout needs a place for every void shown at once"), Definition->TrySetGuardianFrame(Thin).IsSuccess());
	FGolemGuardianFrame Sudden = Frame();
	Sudden.PhaseTwoMove.TelegraphSeconds = 0.3f;
	TestFalse(TEXT("The wide attack is shown at least 0.6 s like every attack"), Definition->TrySetGuardianFrame(Sudden).IsSuccess());
	TestEqual(TEXT("Rejected frames leave the definition alone"), Definition->GetGuardianFrame().ColorSets[0].Masks.Num(), 4);

	// A frame without a white core is not a guardian.
	UGolemXenonDefinition* NoCore = NewObject<UGolemXenonDefinition>(GetTransientPackage());
	NoCore->TrySetIdentity(TEXT("NoCore"), TEXT("GolemXenon"));
	FGolemVoidHostTuning Voids = GuardianVoids();
	Voids.bHasWhiteCore = false;
	TArray<FGolemXenonVoidSlot> Slots;
	Slots.SetNum(4);
	NoCore->TrySetXenon(1000.0f, 10.0f, 3.0f, Voids, Slots, 0.0f, false);
	NoCore->TrySetBehavior(Definition->GetBehavior());
	TestFalse(TEXT("A guardian frame needs a white core"), NoCore->TrySetGuardianFrame(Frame()).IsSuccess());
	TestFalse(TEXT("So it stays an ordinary Xenon"), NoCore->IsGuardianFrame());

	FGolemGuardianBuild Build;
	Build.ColorSet = 1;
	Build.FirstMove = 0;
	Build.SecondMove = 2;
	Build.WeakLayout = 2;
	TestTrue(TEXT("A build inside the frame's data is valid"), Definition->ValidateGuardianBuild(Build).IsSuccess());
	FGolemGuardianBuild Twice = Build;
	Twice.SecondMove = 0;
	TestFalse(TEXT("A guardian has two different moves"), Definition->ValidateGuardianBuild(Twice).IsSuccess());
	FGolemGuardianBuild Outside = Build;
	Outside.ColorSet = 4;
	TestFalse(TEXT("A colour set the frame does not have"), Definition->ValidateGuardianBuild(Outside).IsSuccess());
	Outside = Build;
	Outside.WeakLayout = 3;
	TestFalse(TEXT("A layout the frame does not have"), Definition->ValidateGuardianBuild(Outside).IsSuccess());
	TestFalse(TEXT("An ordinary Xenon cannot be built as a guardian"), NoCore->ValidateGuardianBuild(Build).IsSuccess());

	FWorld Context;
	AGolemXenon* Ordinary = Context.World->SpawnActor<AGolemXenon>();
	TestFalse(TEXT("InitializeGuardian refuses a definition that is not a frame"),
		Ordinary->InitializeGuardian(NoCore, Build, FGolemXenonScale()).IsSuccess());
	AGolemXenon* Scaled = Context.World->SpawnActor<AGolemXenon>(FVector(0.0, 2000.0, 0.0), FRotator::ZeroRotator);
	FGolemXenonScale Hard;
	Hard.Health = 1.3f;
	Hard.Damage = 1.2f;
	TestTrue(TEXT("A guardian initializes with difficulty multipliers"), Scaled->InitializeGuardian(Definition, Build, Hard).IsSuccess());
	TestTrue(TEXT("It is marked as a guardian"), Scaled->IsGuardian());
	TestTrue(TEXT("Health x 1.3"), FMath::IsNearlyEqual(Scaled->GetGolemAttributeSet()->GetMaxHealth(), 1300.0f, 0.01f));
	TestTrue(TEXT("Damage x 1.2"), FMath::IsNearlyEqual(Scaled->GetGolemAttributeSet()->GetPower(), 12.0f, 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemGuardianExposureTest, "Golem.Guardian.VoidsOpenAfterItsMovesThenWhiteCore", GolemGuardianTests::Flags)

bool FGolemGuardianExposureTest::RunTest(const FString& Parameters)
{
	using namespace GolemGuardianTests;
	UGolemXenonDefinition* Definition = MakeFrame(*this);
	FWorld Context;
	UWorld* World = Context.World.Get();
	AActor* Golem = SpawnGolem(World, FVector(250.0, 0.0, 0.0));
	AGolemXenon* Guardian = World->SpawnActor<AGolemXenon>();
	FGolemGuardianBuild Build;
	Build.ColorSet = 1;
	Build.FirstMove = 1;
	Build.SecondMove = 3;
	Build.WeakLayout = 2;
	Build.bLayoutKnown = true;
	if (Guardian == nullptr || !Guardian->InitializeGuardian(Definition, Build, FGolemXenonScale()).IsSuccess())
	{
		AddError(TEXT("The guardian did not initialize."));
		return false;
	}
	UGolemVoidHostComponent* Host = Guardian->GetVoidHost();
	Guardian->GetBrain()->SetBrainEnabled(false);

	// The weak layout picked by the generator decides where the voids sit.
	TestEqual(TEXT("Four places for voids"), Host->GetSlots().Num(), 4);
	TestTrue(TEXT("The places follow weak layout 3"), Host->GetSlots().Num() == 4
		&& Host->GetSlots()[0]->GetRelativeLocation().Equals(FVector(45.0, 0.0, 30.0), 0.01)
		&& Host->GetSlots()[3]->GetRelativeLocation().Equals(FVector(0.0, -45.0, 30.0), 0.01));
	TestTrue(TEXT("With the weak-layout clue the coming voids are marked"), Host->AreHiddenVoidsMarked());

	// Phase 1: nothing to hit until the guardian has made a move.
	TestEqual(TEXT("No void is open before its first move"), Host->GetOpenVoids().Num(), 0);
	TestFalse(TEXT("It is not exposed"), Host->IsExposedAt(5.0));
	Host->NotifyMoveFinished(10.0);
	TArray<UGolemColorVoidComponent*> Open = Host->GetOpenVoids();
	TestEqual(TEXT("After a move two voids open"), Open.Num(), 2);
	if (Open.Num() != 2)
	{
		return false;
	}
	TestEqual(TEXT("First void: first colour of the set"), Open[0]->GetRequiredMask(), Orange);
	TestEqual(TEXT("Second void: second colour of the set"), Open[1]->GetRequiredMask(), Purple);
	Host->AdvanceTo(13.9);
	TestEqual(TEXT("Still open 3.9 s after the move"), Host->GetOpenVoids().Num(), 2);
	Host->AdvanceTo(14.0);
	TestEqual(TEXT("Closed again 4 s after the move"), Host->GetOpenVoids().Num(), 0);

	// A mix that was started is allowed to finish; an untouched void goes dark with the window.
	Host->NotifyMoveFinished(20.0);
	Open = Host->GetOpenVoids();
	TestEqual(TEXT("The same two voids come back"), Open.Num(), 2);
	Host->AdvanceTo(21.0);
	TestEqual(TEXT("Earth primes the orange void"), Open[0]->ApplyElementAt(EGolemElement::Earth, 0.0f, Golem, 21.0), EGolemVoidHit::Primed);
	Host->AdvanceTo(24.1);
	TestEqual(TEXT("The primed void stays, the untouched one hides"), Host->GetOpenVoids().Num(), 1);
	TestEqual(TEXT("It is still primed"), Open[0]->GetVoidState(), EGolemVoidState::Primed);
	Host->AdvanceTo(25.01);
	TestEqual(TEXT("When its 4 s run out it hides as well"), Host->GetOpenVoids().Num(), 0);
	TestEqual(TEXT("Nothing was filled"), Host->GetFilledCount(), 0);

	// Four fills, each worth a fifth of its health (the white core is the fifth) and a 1.5 s stun.
	Host->NotifyMoveFinished(30.0);
	Host->AdvanceTo(30.5);
	Open = Host->GetOpenVoids();
	Fill(Open[0], Golem, 30.5);
	TestEqual(TEXT("First void filled"), Host->GetFilledCount(), 1);
	TestTrue(TEXT("One fifth of its health is gone"), FMath::IsNearlyEqual(Guardian->GetGolemAttributeSet()->GetHealth(), 800.0f, 0.01f));
	TestTrue(TEXT("A guardian is stunned for 1.5 s"), FMath::IsNearlyEqual(Host->GetStaggerEndServerTime(), 32.0, 0.001));
	Host->AdvanceTo(31.9);
	TestTrue(TEXT("Still stunned at 1.4 s"), Host->IsStaggered());
	Host->AdvanceTo(32.0);
	TestFalse(TEXT("The stun is over"), Host->IsStaggered());
	Open = Host->GetOpenVoids();
	TestEqual(TEXT("The next void appears while the window is still open"), Open.Num(), 2);
	bool bHasRed = false;
	for (UGolemColorVoidComponent* Void : Open)
	{
		bHasRed |= Void->GetRequiredMask() == Red;
		if (Void->GetRequiredMask() == Purple)
		{
			Host->AdvanceTo(32.5);
			Fill(Void, Golem, 32.5);
		}
	}
	TestTrue(TEXT("It has the third colour of the set"), bHasRed);
	TestEqual(TEXT("Second void filled"), Host->GetFilledCount(), 2);
	Host->AdvanceTo(34.0);
	TestEqual(TEXT("The window closed during the stun: nothing is open"), Host->GetOpenVoids().Num(), 0);
	Host->NotifyMoveFinished(40.0);
	Open = Host->GetOpenVoids();
	TestEqual(TEXT("The last two voids open after the next move"), Open.Num(), 2);
	Host->AdvanceTo(40.5);
	Fill(Open[0], Golem, 40.5);
	Host->AdvanceTo(42.0);
	Open = Host->GetOpenVoids();
	TestEqual(TEXT("One ordinary void is left"), Open.Num(), 1);
	TestFalse(TEXT("The white core is hidden while an ordinary void remains"), Host->IsWhiteCoreRevealed());
	Host->AdvanceTo(42.5);
	Fill(Open[0], Golem, 42.5);
	TestEqual(TEXT("All four ordinary voids are filled"), Host->GetFilledCount(), 4);
	TestTrue(TEXT("Four fifths of its health are gone"), FMath::IsNearlyEqual(Guardian->GetGolemAttributeSet()->GetHealth(), 200.0f, 0.01f));
	TestFalse(TEXT("It is not restored yet"), Guardian->IsRestored());

	// Phase 2: the white core, shown without waiting for a move, 5 s for all three elements.
	Host->AdvanceTo(44.0);
	TestTrue(TEXT("The white core is out"), Host->IsWhiteCoreRevealed());
	Host->AdvanceTo(55.0);
	TestTrue(TEXT("It stays out without a move"), Host->GetCoreSlot()->AcceptsHits());
	UGolemColorVoidComponent* Core = Host->GetCoreSlot();
	Core->ApplyElementAt(EGolemElement::Earth, 0.0f, Golem, 55.0);
	Host->AdvanceTo(59.5);
	TestEqual(TEXT("The core's window is longer than 4 s"), Core->GetVoidState(), EGolemVoidState::Primed);
	Host->AdvanceTo(60.01);
	TestEqual(TEXT("It closes after 5 s"), Core->GetVoidState(), EGolemVoidState::Open);
	Core->ApplyElementAt(EGolemElement::Earth, 0.0f, Golem, 61.0);
	Core->ApplyElementAt(EGolemElement::Sky, 0.0f, Golem, 62.0);
	TestFalse(TEXT("Two elements are not enough"), Guardian->IsRestored());
	TestEqual(TEXT("The third element fills the core"), Core->ApplyElementAt(EGolemElement::Sea, 0.0f, Golem, 65.5), EGolemVoidHit::Filled);
	TestTrue(TEXT("Filling the white core restores the guardian"), Guardian->IsRestored());
	TestEqual(TEXT("Its health is gone"), Guardian->GetGolemAttributeSet()->GetHealth(), 0.0f);
	TestEqual(TEXT("Five fills in all"), Host->GetFilledCount(), 5);

	// Without the clue nothing is marked.
	AGolemXenon* Unknown = World->SpawnActor<AGolemXenon>(FVector(0.0, 3000.0, 0.0), FRotator::ZeroRotator);
	Build.bLayoutKnown = false;
	Unknown->InitializeGuardian(Definition, Build, FGolemXenonScale());
	TestFalse(TEXT("Without the weak-layout clue the team has to find the voids"), Unknown->GetVoidHost()->AreHiddenVoidsMarked());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemGuardianBrainTest, "Golem.Guardian.TwoMovesInTurnFasterPerFillAndWideAttack", GolemGuardianTests::Flags)

bool FGolemGuardianBrainTest::RunTest(const FString& Parameters)
{
	using namespace GolemGuardianTests;
	UGolemXenonDefinition* Definition = MakeFrame(*this);
	FWorld Context;
	UWorld* World = Context.World.Get();
	AActor* Golem = SpawnGolem(World, FVector(250.0, 0.0, 0.0));
	AGolemXenon* Guardian = World->SpawnActor<AGolemXenon>();
	FGolemGuardianBuild Build;
	Build.ColorSet = 0;
	Build.FirstMove = 0;
	Build.SecondMove = 2;
	Build.WeakLayout = 0;
	Build.bMovesKnown = true;
	if (Guardian == nullptr || !Guardian->InitializeGuardian(Definition, Build, FGolemXenonScale()).IsSuccess())
	{
		AddError(TEXT("The guardian did not initialize."));
		return false;
	}
	UGolemXenonBrainComponent* Brain = Guardian->GetBrain();
	UGolemVoidHostComponent* Host = Guardian->GetVoidHost();

	// The generator's two moves, each shown 0.3 s longer because the team knows the move set.
	TestEqual(TEXT("It fights with two moves"), Brain->GetBehavior().Moves.Num(), 2);
	TestTrue(TEXT("They are the picked ones"), Brain->GetBehavior().Moves.Num() == 2
		&& Brain->GetBehavior().Moves[0].MoveId == FName(TEXT("Slam")) && Brain->GetBehavior().Moves[1].MoveId == FName(TEXT("Thrust")));
	TestTrue(TEXT("Known moves warn 0.3 s longer"), Brain->GetBehavior().Moves.Num() == 2
		&& FMath::IsNearlyEqual(Brain->GetBehavior().Moves[0].TelegraphSeconds, 1.3f, 0.001f)
		&& FMath::IsNearlyEqual(Brain->GetBehavior().Moves[1].TelegraphSeconds, 1.1f, 0.001f));

	Brain->Step(0.1f, 1.0);
	TestEqual(TEXT("It shows its first move"), Brain->GetAction(), EGolemXenonAction::Telegraph);
	TestEqual(TEXT("Which is the Slam"), Brain->GetCurrentMoveId(), FName(TEXT("Slam")));
	TestTrue(TEXT("For 1.3 s"), FMath::IsNearlyEqual(Brain->GetActionEndServerTime(), 2.3, 0.001));
	TestEqual(TEXT("No void is open during the warning"), Host->GetOpenVoids().Num(), 0);
	// Steps land a hundredth of a second after each boundary, so no check depends on float equality.
	Brain->Step(0.1f, 2.31);
	TestEqual(TEXT("The hit lands and it recovers"), Brain->GetAction(), EGolemXenonAction::Recover);
	TestEqual(TEXT("It struck once"), Brain->GetStrikeCount(), 1);
	TestTrue(TEXT("Recovery of the Slam is 1.0 s"), FMath::IsNearlyEqual(Brain->GetActionEndServerTime(), 3.31, 0.001));
	TestEqual(TEXT("The move opened two voids"), Host->GetOpenVoids().Num(), 2);
	TestTrue(TEXT("For 4 s"), FMath::IsNearlyEqual(Host->GetExposureEndServerTime(), 6.31, 0.001));
	Brain->Step(0.1f, 3.32);
	TestEqual(TEXT("The second move follows"), Brain->GetCurrentMoveId(), FName(TEXT("Thrust")));
	TestTrue(TEXT("Shown for 1.1 s"), FMath::IsNearlyEqual(Brain->GetActionEndServerTime(), 4.42, 0.001));
	Brain->Step(0.1f, 4.43);
	Brain->Step(0.1f, 5.64);
	TestEqual(TEXT("Then the first one again"), Brain->GetCurrentMoveId(), FName(TEXT("Slam")));

	// A fill interrupts the shown attack and makes the guardian 10% faster.
	TestEqual(TEXT("Speed before any fill"), Brain->GetSpeedFactor(), 1.0f);
	Host->AdvanceTo(5.7);
	TArray<UGolemColorVoidComponent*> Open = Host->GetOpenVoids();
	if (Open.IsEmpty())
	{
		AddError(TEXT("No void was open to fill."));
		return false;
	}
	Fill(Open[0], Golem, 5.7);
	Brain->Step(0.1f, 5.8);
	TestEqual(TEXT("The fill stuns it out of its attack"), Brain->GetAction(), EGolemXenonAction::Staggered);
	TestEqual(TEXT("The cancelled attack never landed"), Brain->GetStrikeCount(), 2);
	TestTrue(TEXT("One fill: 10% faster"), FMath::IsNearlyEqual(Brain->GetSpeedFactor(), 1.1f, 0.0001f));
	Host->AdvanceTo(7.21);
	Brain->Step(0.1f, 7.3);
	TestEqual(TEXT("After the stun it attacks again"), Brain->GetAction(), EGolemXenonAction::Telegraph);
	TestEqual(TEXT("With the move after the cancelled one"), Brain->GetCurrentMoveId(), FName(TEXT("Thrust")));
	TestTrue(TEXT("The warning does not get shorter with speed"), FMath::IsNearlyEqual(Brain->GetActionEndServerTime(), 8.4, 0.001));
	Brain->Step(0.1f, 8.41);
	TestTrue(TEXT("Its recovery does: 1.2 s / 1.1"), FMath::IsNearlyEqual(Brain->GetActionEndServerTime(), 8.41 + 1.2 / 1.1, 0.001));

	// Walking speed follows the same factor.
	Golem->SetActorLocation(FVector(3000.0, 0.0, 0.0));
	Brain->Step(0.1f, 10.0);
	TestEqual(TEXT("Out of reach it chases"), Brain->GetAction(), EGolemXenonAction::Chase);
	TestTrue(TEXT("At 110% of its speed"), FMath::IsNearlyEqual(Guardian->GetCharacterMovement()->MaxWalkSpeed, 220.0f, 0.01f));

	// Fill the other three ordinary voids; every one adds 10%.
	double Now = 20.0;
	for (int32 Remaining = 3; Remaining > 0; --Remaining)
	{
		Host->NotifyMoveFinished(Now);
		Host->AdvanceTo(Now + 0.1);
		Open = Host->GetOpenVoids();
		if (Open.IsEmpty())
		{
			AddError(TEXT("A void that should be open was not."));
			return false;
		}
		Fill(Open[0], Golem, Now + 0.1);
		Host->AdvanceTo(Now + 2.0);
		Now += 10.0;
	}
	TestEqual(TEXT("Four ordinary voids are filled"), Host->GetFilledCount(), 4);
	TestTrue(TEXT("Four fills: 40% faster"), FMath::IsNearlyEqual(Brain->GetSpeedFactor(), 1.4f, 0.0001f));
	TestTrue(TEXT("The white core is out: phase 2"), Host->IsWhiteCoreRevealed());

	// Phase 2: every second attack is the wide one, which also reaches a Golem behind it.
	Golem->SetActorLocation(FVector(250.0, 0.0, 0.0));
	AActor* Behind = SpawnGolem(World, FVector(-300.0, 0.0, 0.0));
	Brain->Step(0.1f, 100.0);
	TestEqual(TEXT("First attack of phase 2 is one of its two moves"), Brain->GetAction(), EGolemXenonAction::Telegraph);
	TestNotEqual(TEXT("Not the wide one yet"), Brain->GetCurrentMoveId(), FName(TEXT("Quake")));
	TestFalse(TEXT("A Golem behind it is safe from a frontal move"), Brain->IsThreatening(Behind->GetActorLocation()));
	Brain->Step(0.1f, 105.0);
	Brain->Step(0.1f, 110.0);
	TestEqual(TEXT("The second attack is the wide one"), Brain->GetCurrentMoveId(), FName(TEXT("Quake")));
	TestEqual(TEXT("It covers the full circle"), Brain->GetZoneHalfAngleDegrees(), 180.0f);
	TestTrue(TEXT("So the Golem behind it is in the zone"), Brain->IsThreatening(Behind->GetActorLocation()));
	TestTrue(TEXT("It is shown 1.5 s, without a clue bonus"), FMath::IsNearlyEqual(Brain->GetActionEndServerTime(), 111.5, 0.001));
	const float BehindBefore = Behind->FindComponentByClass<UGolemAbilitySystemComponent>()->GetGolemAttributes()->GetHealth();
	Brain->Step(0.1f, 111.51);
	TestTrue(TEXT("The wide attack hits behind as well"),
		Behind->FindComponentByClass<UGolemAbilitySystemComponent>()->GetGolemAttributes()->GetHealth() < BehindBefore);
	Brain->Step(0.1f, 120.0);
	TestNotEqual(TEXT("The third attack is an ordinary move again"), Brain->GetCurrentMoveId(), FName(TEXT("Quake")));

	// A guardian whose moves the team did not find out warns for the plain time.
	AGolemXenon* Unknown = World->SpawnActor<AGolemXenon>(FVector(0.0, 5000.0, 0.0), FRotator::ZeroRotator);
	Build.bMovesKnown = false;
	Unknown->InitializeGuardian(Definition, Build, FGolemXenonScale());
	TestTrue(TEXT("Without the move clue there is no extra warning"), Unknown->GetBrain()->GetBehavior().Moves.Num() == 2
		&& FMath::IsNearlyEqual(Unknown->GetBrain()->GetBehavior().Moves[0].TelegraphSeconds, 1.0f, 0.001f));
	return true;
}

#endif
