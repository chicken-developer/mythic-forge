#include "Components/GolemLifeComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/GolemAbilitySystemComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Status/GolemStatusComponent.h"
#include "Tags/GolemGameplayTags.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"

namespace GolemNightLifeTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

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
			URL.Map = TEXT("GolemNightLifeTest");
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

	struct FGolem
	{
		AActor* Actor = nullptr;
		UGolemAbilitySystemComponent* ASC = nullptr;
		UGolemAttributeSet* Attributes = nullptr;
		UGolemLifeComponent* Life = nullptr;
		UGolemStatusComponent* Status = nullptr;
	};

	/**
	 * One step of the world's timers. The timer manager refuses a second step in the same engine frame
	 * and starts a new timer only on the step after it was set, so the test moves the frame counter
	 * on for the call and puts it back.
	 */
	void StepTimers(UWorld* World, const float Seconds)
	{
		static uint64 FramesAhead = 0;
		++FramesAhead;
		GFrameCounter += FramesAhead;
		World->GetTimerManager().Tick(Seconds);
		GFrameCounter -= FramesAhead;
	}

	FGolem SpawnGolem(UWorld* World, const FVector& Location, const float MaxHealth = 100.0f)
	{
		FGolem Golem;
		Golem.Actor = World->SpawnActor<AActor>();
		USceneComponent* Root = NewObject<USceneComponent>(Golem.Actor);
		Golem.Actor->AddInstanceComponent(Root);
		Golem.Actor->SetRootComponent(Root);
		Root->RegisterComponent();
		Golem.Actor->SetActorLocation(Location);
		Golem.ASC = NewObject<UGolemAbilitySystemComponent>(Golem.Actor);
		Golem.Actor->AddInstanceComponent(Golem.ASC);
		Golem.ASC->RegisterComponent();
		Golem.Attributes = NewObject<UGolemAttributeSet>(Golem.Actor);
		Golem.Life = NewObject<UGolemLifeComponent>(Golem.Actor);
		Golem.Actor->AddInstanceComponent(Golem.Life);
		Golem.Life->RegisterComponent();
		Golem.Status = NewObject<UGolemStatusComponent>(Golem.Actor);
		Golem.Actor->AddInstanceComponent(Golem.Status);
		Golem.Status->RegisterComponent();
		FGolemAttributeDefaults Defaults;
		Defaults.MaxHealth = MaxHealth;
		Defaults.Power = 10.0f;
		Golem.ASC->InitializeGolemActor(Golem.Actor, Golem.Attributes, Golem.Life, FGolemEntityId::Create(), Defaults, true);
		return Golem;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemNightDownTest, "Golem.Night.DownRestReturnAndRescueHealth", GolemNightLifeTests::Flags)

bool FGolemNightDownTest::RunTest(const FString& Parameters)
{
	using namespace GolemNightLifeTests;
	FWorld Fixture;
	UWorld* World = Fixture.World.Get();
	FGolem Mars = SpawnGolem(World, FVector::ZeroVector, 140.0f);
	// DEV_SPEC section 10: 20 s to be rescued, 3 s hold, up with 30% health.
	TestTrue(TEXT("The night's numbers are accepted"), Mars.Life->TrySetLifeTuning(20.0f, 3.0f, 300.0f, 0.3f).IsSuccess());
	TestFalse(TEXT("Outside the night a hit on the rescuer leaves the hold alone"), Mars.Life->DoesHitRestartRevive());
	Mars.Life->SetHitRestartsRevive(true);
	TestTrue(TEXT("The night's rule can be turned on"), Mars.Life->DoesHitRestartRevive());

	UGolemAbilitySystemComponent::ApplyDamage(Mars.Actor, Mars.Actor, 500.0f);
	TestTrue(TEXT("A Golem out of health goes down"), Mars.Life->IsDowned());
	TestEqual(TEXT("A standing-only heal is refused while down"),
		UGolemAbilitySystemComponent::ApplyHeal(Mars.Actor, 50.0f).Error, EGolemError::InvalidState);
	TestEqual(TEXT("Topping up is for standing Golems"), Mars.Life->EnsureHealthFraction(0.5f).Error, EGolemError::InvalidState);

	// Nobody comes: after 20 s it rests until the next arena. The timer manager steps once per engine
	// frame, so the wait is one step here; the end time it publishes is checked against the 20 s.
	TestTrue(TEXT("The rescue window is 20 s long"),
		FMath::IsNearlyEqual(Mars.Life->GetBleedoutEndServerTime() - World->GetTimeSeconds(), 20.0, 0.001));
	StepTimers(World, 0.0f);
	StepTimers(World, 19.9f);
	TestTrue(TEXT("Still waiting for a rescue at 19.9 s"), Mars.Life->IsDowned());
	StepTimers(World, 0.2f);
	TestTrue(TEXT("After 20 s the Golem rests"), Mars.Life->IsDead());

	// Next arena: back on its feet with 30% health.
	TestTrue(TEXT("A resting Golem returns"), Mars.Life->RestoreToLife(0.3f).IsSuccess());
	TestTrue(TEXT("It stands"), Mars.Life->IsAlive());
	TestTrue(TEXT("With 30% of its health"), FMath::IsNearlyEqual(Mars.Attributes->GetHealth(), 42.0f, 0.01f));
	TestTrue(TEXT("Its life tags follow"), Mars.ASC->HasMatchingGameplayTag(GolemGameplayTags::State_Life_Alive)
		&& !Mars.ASC->HasMatchingGameplayTag(GolemGameplayTags::State_Life_Dead));
	TestEqual(TEXT("A standing Golem cannot be raised"), Mars.Life->RestoreToLife(0.3f).Error, EGolemError::InvalidState);
	TestEqual(TEXT("A share above 1 is refused"), Mars.Life->RestoreToLife(1.5f).Error, EGolemError::InvalidData);

	// Rest point: everybody is brought up to at least half, nobody is lowered.
	TestTrue(TEXT("The rest point tops up"), Mars.Life->EnsureHealthFraction(0.5f).IsSuccess());
	TestTrue(TEXT("30% becomes 50%"), FMath::IsNearlyEqual(Mars.Attributes->GetHealth(), 70.0f, 0.01f));
	UGolemAbilitySystemComponent::ApplyHeal(Mars.Actor, 40.0f);
	TestTrue(TEXT("Healing adds"), FMath::IsNearlyEqual(Mars.Attributes->GetHealth(), 110.0f, 0.01f));
	Mars.Life->EnsureHealthFraction(0.5f);
	TestTrue(TEXT("A Golem above half is left alone"), FMath::IsNearlyEqual(Mars.Attributes->GetHealth(), 110.0f, 0.01f));
	UGolemAbilitySystemComponent::ApplyHeal(Mars.Actor, 500.0f);
	TestEqual(TEXT("Healing stops at maximum health"), Mars.Attributes->GetHealth(), 140.0f);

	// Little Princess's rescue raises a downed Golem straight away, with half its health.
	UGolemAbilitySystemComponent::ApplyDamage(Mars.Actor, Mars.Actor, 500.0f);
	TestTrue(TEXT("Down again"), Mars.Life->IsDowned());
	TestTrue(TEXT("The rescue raises it"), Mars.Life->RestoreToLife(0.5f).IsSuccess());
	TestTrue(TEXT("With 50% of its health"), FMath::IsNearlyEqual(Mars.Attributes->GetHealth(), 70.0f, 0.01f));
	TestEqual(TEXT("A standing Golem has no rescue countdown"), Mars.Life->GetBleedoutEndServerTime(), 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemNightReviveHoldTest, "Golem.Night.ReviveHoldRestartsWhenHit", GolemNightLifeTests::Flags)

bool FGolemNightReviveHoldTest::RunTest(const FString& Parameters)
{
	using namespace GolemNightLifeTests;
	FWorld Fixture;
	UWorld* World = Fixture.World.Get();
	FGolem Jupiter = SpawnGolem(World, FVector::ZeroVector, 90.0f);
	FGolem Neptune = SpawnGolem(World, FVector(150.0, 0.0, 0.0), 80.0f);
	Neptune.Life->TrySetLifeTuning(20.0f, 3.0f, 300.0f, 0.3f);
	UGolemAbilitySystemComponent::ApplyDamage(Jupiter.Actor, Neptune.Actor, 500.0f);
	TestTrue(TEXT("Neptune is down"), Neptune.Life->IsDowned());
	TestEqual(TEXT("The hold takes 3 s"), Neptune.Life->GetReviveDuration(), 3.0f);

	World->TimeSeconds = 100.0;
	FGuid Token;
	TestTrue(TEXT("Jupiter starts the rescue"), Neptune.Life->TryBeginRevive(Jupiter.Actor, Token).IsSuccess());
	World->TimeSeconds = 102.0;
	TestFalse(TEXT("Two seconds are not enough"), Neptune.Life->TryCompleteRevive(Jupiter.Actor, Token).IsSuccess());
	// Jupiter is hit: the hold starts again from zero.
	TestTrue(TEXT("A hit restarts the hold"), Neptune.Life->RestartRevive(Jupiter.Actor, Token).IsSuccess());
	World->TimeSeconds = 103.1;
	TestFalse(TEXT("Three seconds after the start, but only 1.1 s after the hit"),
		Neptune.Life->TryCompleteRevive(Jupiter.Actor, Token).IsSuccess());
	TestTrue(TEXT("Neptune is still down"), Neptune.Life->IsDowned());
	World->TimeSeconds = 105.05;
	TestTrue(TEXT("Three seconds after the hit the rescue completes"),
		Neptune.Life->TryCompleteRevive(Jupiter.Actor, Token).IsSuccess());
	TestTrue(TEXT("Neptune stands"), Neptune.Life->IsAlive());
	TestTrue(TEXT("With 30% of its health"), FMath::IsNearlyEqual(Neptune.Attributes->GetHealth(), 24.0f, 0.01f));

	// Somebody who does not hold the rescue cannot restart it.
	UGolemAbilitySystemComponent::ApplyDamage(Jupiter.Actor, Neptune.Actor, 500.0f);
	FGuid Second;
	Neptune.Life->TryBeginRevive(Jupiter.Actor, Second);
	TestEqual(TEXT("A stale token is refused"), Neptune.Life->RestartRevive(Jupiter.Actor, Token).Error, EGolemError::NotOwned);
	TestEqual(TEXT("Another actor is refused"), Neptune.Life->RestartRevive(Neptune.Actor, Second).Error, EGolemError::NotOwned);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemNightStatsTest, "Golem.Night.WeaponStatsKeepHealthShareAndStatuses", GolemNightLifeTests::Flags)

bool FGolemNightStatsTest::RunTest(const FString& Parameters)
{
	using namespace GolemNightLifeTests;
	FWorld Fixture;
	UWorld* World = Fixture.World.Get();
	FGolem Mars = SpawnGolem(World, FVector::ZeroVector, 140.0f);
	UGolemAbilitySystemComponent::ApplyDamage(Mars.Actor, Mars.Actor, 70.0f);
	TestEqual(TEXT("Mars is at half health"), Mars.Attributes->GetHealth(), 70.0f);

	// A weapon tier changes the base stats; the Golem keeps the share of health it had.
	FGolemAttributeDefaults TierThree = Mars.ASC->GetAttributeDefaults();
	TierThree.MaxHealth = 140.0f * 1.16f;
	TierThree.Power = 12.0f * 1.2f;
	TestTrue(TEXT("New base stats are accepted"), Mars.ASC->SetAttributeDefaults(TierThree).IsSuccess());
	TestTrue(TEXT("Maximum health follows the tier"), FMath::IsNearlyEqual(Mars.Attributes->GetMaxHealth(), 162.4f, 0.01f));
	TestTrue(TEXT("Health keeps its share"), FMath::IsNearlyEqual(Mars.Attributes->GetHealth(), 81.2f, 0.01f));
	TestTrue(TEXT("Power follows the tier"), FMath::IsNearlyEqual(Mars.Attributes->GetPower(), 14.4f, 0.01f));
	Mars.ASC->ResetAttributesForCheckpoint();
	TestTrue(TEXT("A new day starts at the new maximum"), FMath::IsNearlyEqual(Mars.Attributes->GetHealth(), 162.4f, 0.01f));
	FGolemAttributeDefaults Bad = TierThree;
	Bad.MaxHealth = -1.0f;
	TestFalse(TEXT("Invalid stats are refused"), Mars.ASC->SetAttributeDefaults(Bad).IsSuccess());
	TestTrue(TEXT("And change nothing"), FMath::IsNearlyEqual(Mars.Attributes->GetMaxHealth(), 162.4f, 0.01f));

	// Timed statuses: the host applies them with numbers from data and ends them on time.
	Mars.Status->ApplyStatusAt(EGolemStatus::DamageTaken, 0.5f, 8.0f, TEXT("StoneSkin"), 10.0);
	Mars.Status->ApplyStatusAt(EGolemStatus::MoveSpeed, 0.5f, 5.0f, TEXT("SnareTrap"), 10.0);
	Mars.Status->ApplyStatusAt(EGolemStatus::MoveSpeed, 1.3f, 30.0f, TEXT("TheChariot"), 10.0);
	TestEqual(TEXT("Damage taken is halved"), Mars.Status->GetStatusScale(EGolemStatus::DamageTaken), 0.5f);
	TestTrue(TEXT("Two speed effects multiply"), FMath::IsNearlyEqual(Mars.Status->GetStatusScale(EGolemStatus::MoveSpeed), 0.65f, 0.0001f));
	TestTrue(TEXT("The helper reads the same"), UGolemStatusComponent::ActorHas(Mars.Actor, EGolemStatus::DamageTaken)
		&& !UGolemStatusComponent::ActorHas(Mars.Actor, EGolemStatus::Taunting));
	Mars.Status->AdvanceTo(15.0, 0.0f);
	TestEqual(TEXT("The trap's slow ends after 5 s"), Mars.Status->GetStatusScale(EGolemStatus::MoveSpeed), 1.3f);
	Mars.Status->AdvanceTo(18.0, 0.0f);
	TestFalse(TEXT("Stone skin ends after 8 s"), Mars.Status->HasStatus(EGolemStatus::DamageTaken));
	// The same book used again renews its status instead of stacking it.
	Mars.Status->ApplyStatusAt(EGolemStatus::Taunting, 1.0f, 6.0f, TEXT("Provoke"), 20.0);
	Mars.Status->ApplyStatusAt(EGolemStatus::Taunting, 1.0f, 6.0f, TEXT("Provoke"), 23.0);
	int32 Taunts = 0;
	for (const FGolemStatusEntry& Entry : Mars.Status->GetStatuses())
	{
		Taunts += Entry.Kind == EGolemStatus::Taunting ? 1 : 0;
	}
	TestEqual(TEXT("One taunt entry"), Taunts, 1);
	Mars.Status->AdvanceTo(28.0, 0.0f);
	TestTrue(TEXT("The renewed taunt runs from its second use"), Mars.Status->HasStatus(EGolemStatus::Taunting));
	Mars.Status->AdvanceTo(29.0, 0.0f);
	TestFalse(TEXT("And ends 6 s after it"), Mars.Status->HasStatus(EGolemStatus::Taunting));
	Mars.Status->RemoveStatusesFrom(TEXT("TheChariot"));
	TestEqual(TEXT("A card can take its statuses back"), Mars.Status->GetStatuses().Num(), 0);
	Mars.Status->ApplyStatusAt(EGolemStatus::MoveSpeed, 1.3f, 0.0f, TEXT("Nothing"), 30.0);
	TestEqual(TEXT("A status needs a duration"), Mars.Status->GetStatuses().Num(), 0);
	return true;
}

#endif
