#include "Books/GolemBookEffects.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Attributes/GolemAttributeSet.h"
#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemDreamKitComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Components/SceneComponent.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Tags/GolemGameplayTags.h"
#include "Types/GolemElement.h"
#include "UObject/StrongObjectPtr.h"
#include "Voids/GolemColorVoidComponent.h"
#include "Voids/GolemVoidHostComponent.h"
#include "Xenon/GolemXenon.h"
#include "Xenon/GolemXenonBrainComponent.h"
#include "Xenon/GolemXenonDefinition.h"

namespace GolemBookEffectTests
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
			URL.Map = TEXT("GolemBookEffectTest");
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

	template <typename ComponentType>
	ComponentType* AddComponent(AActor* Actor)
	{
		ComponentType* Component = NewObject<ComponentType>(Actor);
		Actor->AddInstanceComponent(Component);
		Component->RegisterComponent();
		return Component;
	}

	/** A stand-in party Golem with one element, like Mars, Jupiter or Neptune. */
	FGolem SpawnGolem(UWorld* World, const EGolemElement Element, const FVector& Location, const float Yaw = 0.0f)
	{
		FGolem Golem;
		Golem.Actor = World->SpawnActor<AActor>();
		USceneComponent* Root = NewObject<USceneComponent>(Golem.Actor);
		Golem.Actor->AddInstanceComponent(Root);
		Golem.Actor->SetRootComponent(Root);
		Root->RegisterComponent();
		Golem.Actor->SetActorLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
		Golem.ASC = AddComponent<UGolemAbilitySystemComponent>(Golem.Actor);
		Golem.Attributes = NewObject<UGolemAttributeSet>(Golem.Actor);
		Golem.Life = AddComponent<UGolemLifeComponent>(Golem.Actor);
		Golem.Status = AddComponent<UGolemStatusComponent>(Golem.Actor);
		FGolemAttributeDefaults Defaults;
		Defaults.MaxHealth = 100.0f;
		Golem.ASC->InitializeGolemActor(Golem.Actor, Golem.Attributes, Golem.Life, FGolemEntityId::Create(), Defaults, true);
		Golem.ASC->SetLooseGameplayTagCount(GolemElements::ToTag(Element), 1, EGameplayTagReplicationState::TagAndCountToAll);
		return Golem;
	}

	/** An ordinary Xenon: three single-colour voids, one shown at a time, front and back. */
	UGolemXenonDefinition* MakeXenon(const bool bWithMove)
	{
		UGolemXenonDefinition* Definition = NewObject<UGolemXenonDefinition>(GetTransientPackage());
		Definition->TrySetIdentity(bWithMove ? TEXT("BookGrunt") : TEXT("BookWalker"), TEXT("GolemXenon"));
		FGolemVoidHostTuning Voids;
		Voids.VoidsToFill = 3;
		Voids.MaxOpenVoids = 1;
		TArray<FGolemXenonVoidSlot> Slots;
		Slots.SetNum(2);
		Slots[1].Offset = FVector(-45.0, 0.0, 30.0);
		Definition->TrySetXenon(300.0f, 20.0f, 2.5f, Voids, Slots, 0.0f, false);
		FGolemXenonBehavior Behavior;
		Behavior.MoveSpeed = 200.0f;
		if (bWithMove)
		{
			FGolemXenonMove& Sweep = Behavior.Moves.AddDefaulted_GetRef();
			Sweep.MoveId = TEXT("Sweep");
			Sweep.StartRange = 290.0f;
			Sweep.TelegraphSeconds = 1.0f;
			Sweep.RecoverSeconds = 1.4f;
			Sweep.Range = 340.0f;
			Sweep.HalfAngleDegrees = 80.0f;
		}
		Definition->TrySetBehavior(Behavior);
		return Definition;
	}

	/** The books of DEV_SPEC section 8 with their starting numbers. */
	FGolemSkillBookRow Book(const TCHAR* Id, const EGolemBookEffect Effect, const float Radius, const float Range, const float Duration,
		const float Magnitude, const float Lifetime = 0.0f)
	{
		FGolemSkillBookRow Row;
		Row.BookId = Id;
		Row.ClassTag = GolemGameplayTags::Class_Any;
		Row.Effect = Effect;
		Row.Radius = Radius;
		Row.Range = Range;
		Row.Duration = Duration;
		Row.Magnitude = Magnitude;
		Row.Lifetime = Lifetime;
		return Row;
	}

	EGolemElement ElementOf(const uint8 Mask)
	{
		return (Mask & GolemElements::Mask(EGolemElement::Earth)) != 0 ? EGolemElement::Earth
			: (Mask & GolemElements::Mask(EGolemElement::Sky)) != 0 ? EGolemElement::Sky : EGolemElement::Sea;
	}

	EGolemElement OtherThan(const uint8 Mask)
	{
		return (Mask & GolemElements::Mask(EGolemElement::Earth)) == 0 ? EGolemElement::Earth
			: (Mask & GolemElements::Mask(EGolemElement::Sky)) == 0 ? EGolemElement::Sky : EGolemElement::Sea;
	}

	AGolemBookZone* FindZone(UWorld* World)
	{
		for (TActorIterator<AGolemBookZone> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsActorBeingDestroyed())
			{
				return *It;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemColourBooksTest, "Golem.Books.ColourBooksPlaceTheUsersOwnColour", GolemBookEffectTests::Flags)

bool FGolemColourBooksTest::RunTest(const FString& Parameters)
{
	using namespace GolemBookEffectTests;
	FWorld Context;
	UWorld* World = Context.World.Get();
	AGolemXenon* Xenon = World->SpawnActor<AGolemXenon>();
	if (Xenon == nullptr || !Xenon->InitializeXenon(MakeXenon(false), 77).IsSuccess())
	{
		AddError(TEXT("The Xenon did not initialize."));
		return false;
	}
	Xenon->GetBrain()->SetBrainEnabled(false);
	UGolemVoidHostComponent* Host = Xenon->GetVoidHost();
	const FGolemSkillBookRow GroundSlam = Book(TEXT("GroundSlam"), EGolemBookEffect::ColorShockwave, 400.0f, 0.0f, 0.0f, 0.0f);
	const FGolemSkillBookRow WaterOrb = Book(TEXT("WaterOrb"), EGolemBookEffect::HomingColorShot, 0.0f, 2500.0f, 0.0f, 0.0f);
	const FGolemSkillBookRow WindArrow = Book(TEXT("WindArrow"), EGolemBookEffect::PiercingColorShot, 0.0f, 4000.0f, 0.0f, 0.0f);

	// Ground Slam: every open void within 4 m takes the user's colour.
	TArray<UGolemColorVoidComponent*> Open = Host->GetOpenVoids();
	TestEqual(TEXT("One void is open"), Open.Num(), 1);
	if (Open.Num() != 1)
	{
		return false;
	}
	const FGolem Far = SpawnGolem(World, ElementOf(Open[0]->GetRequiredMask()), FVector(3000.0, 0.0, 0.0));
	TestEqual(TEXT("Out of reach the shockwave finds nothing"), GolemBookEffects::Execute(Far.Actor, GroundSlam).Error, EGolemError::NotFound);
	TestEqual(TEXT("And changes nothing"), Open[0]->GetVoidState(), EGolemVoidState::Open);
	const FGolem Right = SpawnGolem(World, ElementOf(Open[0]->GetRequiredMask()), FVector(350.0, 0.0, 0.0));
	TestTrue(TEXT("Within 4 m the shockwave lands"), GolemBookEffects::Execute(Right.Actor, GroundSlam).IsSuccess());
	TestEqual(TEXT("A single-colour void is filled by its colour"), Host->GetFilledCount(), 1);

	// The next void appears after the stun; a wrong colour from the same book locks it like a heavy attack would.
	Host->AdvanceTo(World->GetTimeSeconds() + 2.6);
	Open = Host->GetOpenVoids();
	TestEqual(TEXT("The second void is open"), Open.Num(), 1);
	const FGolem Wrong = SpawnGolem(World, OtherThan(Open[0]->GetRequiredMask()), FVector(-350.0, 0.0, 0.0));
	TestTrue(TEXT("The book is used even though its colour is wrong"), GolemBookEffects::Execute(Wrong.Actor, GroundSlam).IsSuccess());
	TestEqual(TEXT("A wrong colour dulls the void"), Open[0]->GetVoidState(), EGolemVoidState::Dulled);

	// Water Orb only looks for a void that still needs the user's colour, so it never dulls one.
	const FGolem Seeker = SpawnGolem(World, ElementOf(Open[0]->GetRequiredMask()), FVector(-900.0, 300.0, 0.0));
	TestEqual(TEXT("A locked void is not a target"), GolemBookEffects::Execute(Seeker.Actor, WaterOrb).Error, EGolemError::NotFound);
	Host->AdvanceTo(World->GetTimeSeconds() + 6.0);
	TestEqual(TEXT("The lock ends"), Open[0]->GetVoidState(), EGolemVoidState::Open);
	TestEqual(TEXT("No void needs the other colour"), GolemBookEffects::Execute(Wrong.Actor, WaterOrb).Error, EGolemError::NotFound);
	TestEqual(TEXT("And the void is untouched"), Open[0]->GetVoidState(), EGolemVoidState::Open);
	TestTrue(TEXT("The orb finds the void that needs its colour"), GolemBookEffects::Execute(Seeker.Actor, WaterOrb).IsSuccess());
	TestEqual(TEXT("Second void filled"), Host->GetFilledCount(), 2);
	const FGolem TooFar = SpawnGolem(World, EGolemElement::Sea, FVector(9000.0, 0.0, 0.0));
	Host->AdvanceTo(World->GetTimeSeconds() + 9.0);
	Open = Host->GetOpenVoids();
	TestEqual(TEXT("The third void is open"), Open.Num(), 1);
	TestEqual(TEXT("Beyond its reach the orb finds nothing"), GolemBookEffects::Execute(TooFar.Actor, WaterOrb).Error, EGolemError::NotFound);

	// Wind Arrow: along the aim, through the body, onto the first void in the line.
	const FVector VoidLocation = Open[0]->GetComponentLocation();
	const FGolem Away = SpawnGolem(World, ElementOf(Open[0]->GetRequiredMask()), VoidLocation + FVector(1500.0, 0.0, 0.0), 0.0f);
	TestEqual(TEXT("Facing away there is nothing to hit"), GolemBookEffects::Execute(Away.Actor, WindArrow).Error, EGolemError::NotFound);
	// From the far side of the Xenon the grey body is in the way; the arrow goes through it.
	const FVector BehindBody = FVector(-VoidLocation.X, 0.0, VoidLocation.Z) + FVector(VoidLocation.X > 0.0 ? -1500.0 : 1500.0, 0.0, 0.0);
	const FGolem Archer = SpawnGolem(World, ElementOf(Open[0]->GetRequiredMask()), BehindBody,
		static_cast<float>((VoidLocation - BehindBody).Rotation().Yaw));
	TestTrue(TEXT("Aimed at the void the arrow reaches it through the body"), GolemBookEffects::Execute(Archer.Actor, WindArrow).IsSuccess());
	TestEqual(TEXT("Third void filled"), Host->GetFilledCount(), 3);
	TestTrue(TEXT("The Xenon is restored"), Xenon->IsRestored());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemControlBooksTest, "Golem.Books.TauntStoneSkinTrapMistAndEagleEye", GolemBookEffectTests::Flags)

bool FGolemControlBooksTest::RunTest(const FString& Parameters)
{
	using namespace GolemBookEffectTests;
	FWorld Context;
	UWorld* World = Context.World.Get();
	World->TimeSeconds = 50.0;
	AGolemXenon* Walker = World->SpawnActor<AGolemXenon>();
	if (Walker == nullptr || !Walker->InitializeXenon(MakeXenon(false), 5).IsSuccess())
	{
		AddError(TEXT("The Xenon did not initialize."));
		return false;
	}
	UGolemXenonBrainComponent* Brain = Walker->GetBrain();
	const FGolem Near = SpawnGolem(World, EGolemElement::Earth, FVector(400.0, 0.0, 0.0));
	const FGolem Distant = SpawnGolem(World, EGolemElement::Sky, FVector(0.0, 900.0, 0.0));

	// Provoke: every enemy targets the user for 6 s.
	Brain->Step(0.1f, 50.0);
	TestTrue(TEXT("A Xenon goes for the nearest Golem"), Brain->GetTarget() == Near.Actor);
	const FGolemSkillBookRow Provoke = Book(TEXT("Provoke"), EGolemBookEffect::Taunt, 0.0f, 0.0f, 6.0f, 0.0f);
	TestTrue(TEXT("Provoke is used"), GolemBookEffects::Execute(Distant.Actor, Provoke).IsSuccess());
	Brain->Step(0.1f, 50.1);
	TestTrue(TEXT("It turns to the Golem that provoked it"), Brain->GetTarget() == Distant.Actor);
	Distant.Status->AdvanceTo(55.9, 0.0f);
	Brain->Step(0.1f, 55.9);
	TestTrue(TEXT("Still provoked at 5.9 s"), Brain->GetTarget() == Distant.Actor);
	Distant.Status->AdvanceTo(56.0, 0.0f);
	Brain->Step(0.1f, 56.0);
	TestTrue(TEXT("After 6 s it goes for the nearest again"), Brain->GetTarget() == Near.Actor);

	// A Golem under The Hermit is never chosen.
	Near.Status->ApplyStatusAt(EGolemStatus::Untargetable, 1.0f, 30.0f, TEXT("TheHermit"), 56.0);
	Brain->Step(0.1f, 56.1);
	TestTrue(TEXT("An untargetable Golem is passed over"), Brain->GetTarget() == Distant.Actor);
	Near.Status->RemoveStatusesFrom(TEXT("TheHermit"));

	// Stone Skin: half damage for 8 s.
	const FGolemSkillBookRow StoneSkin = Book(TEXT("StoneSkin"), EGolemBookEffect::DamageReduction, 0.0f, 0.0f, 8.0f, 0.5f);
	TestTrue(TEXT("Stone Skin is used"), GolemBookEffects::Execute(Near.Actor, StoneSkin).IsSuccess());
	TestEqual(TEXT("Damage taken is halved"), Near.Status->GetStatusScale(EGolemStatus::DamageTaken), 0.5f);
	Near.Status->AdvanceTo(57.9, 0.0f);
	TestTrue(TEXT("Still on just before 8 s"), Near.Status->HasStatus(EGolemStatus::DamageTaken));
	Near.Status->AdvanceTo(58.0, 0.0f);
	TestFalse(TEXT("Gone after 8 s"), Near.Status->HasStatus(EGolemStatus::DamageTaken));

	// Snare Trap: the first enemy to step on it walks at half speed for 5 s; then the trap is gone.
	const FGolemSkillBookRow SnareTrap = Book(TEXT("SnareTrap"), EGolemBookEffect::SlowTrap, 150.0f, 0.0f, 5.0f, 0.5f, 30.0f);
	TestTrue(TEXT("The trap is laid"), GolemBookEffects::Execute(Near.Actor, SnareTrap).IsSuccess());
	AGolemBookZone* Trap = FindZone(World);
	TestNotNull(TEXT("A trap lies on the ground"), Trap);
	if (Trap == nullptr)
	{
		return false;
	}
	TestTrue(TEXT("It springs once"), Trap->IsOneShot());
	Trap->StepZone(50.0);
	TestFalse(TEXT("An enemy 4 m away has not stepped on it"), Walker->GetStatus()->HasStatus(EGolemStatus::MoveSpeed));
	Walker->SetActorLocation(FVector(300.0, 0.0, 0.0));
	Trap->StepZone(50.0);
	TestEqual(TEXT("Stepping on it halves the walking speed"), Walker->GetStatus()->GetStatusScale(EGolemStatus::MoveSpeed), 0.5f);
	TestNull(TEXT("A sprung trap is gone"), FindZone(World));
	Near.Actor->SetActorLocation(FVector(2500.0, 0.0, 0.0));
	Distant.Actor->SetActorLocation(FVector(2600.0, 500.0, 0.0));
	Brain->Step(0.1f, 50.0);
	TestTrue(TEXT("The Xenon chases at half speed"), FMath::IsNearlyEqual(Walker->GetCharacterMovement()->MaxWalkSpeed, 100.0f, 0.01f));
	Walker->GetStatus()->AdvanceTo(55.0, 0.0f);
	Brain->Step(0.1f, 55.0);
	TestTrue(TEXT("After 5 s it walks normally"), FMath::IsNearlyEqual(Walker->GetCharacterMovement()->MaxWalkSpeed, 200.0f, 0.01f));

	// Eagle Eye: every void still to come on the nearest enemy shows for 10 s, then one at a time again.
	UGolemVoidHostComponent* Host = Walker->GetVoidHost();
	Host->AdvanceTo(50.0);
	TestEqual(TEXT("An ordinary Xenon shows one void"), Host->GetOpenVoids().Num(), 1);
	const FGolemSkillBookRow EagleEye = Book(TEXT("EagleEye"), EGolemBookEffect::RevealVoids, 0.0f, 3000.0f, 10.0f, 0.0f);
	FGolemSkillBookRow ShortSight = EagleEye;
	ShortSight.Range = 500.0f;
	TestEqual(TEXT("With no enemy in reach the book is kept"), GolemBookEffects::Execute(Near.Actor, ShortSight).Error, EGolemError::NotFound);
	TestTrue(TEXT("Eagle Eye is used"), GolemBookEffects::Execute(Near.Actor, EagleEye).IsSuccess());
	TestEqual(TEXT("Both places show a void"), Host->GetOpenVoids().Num(), 2);
	Host->AdvanceTo(59.9);
	TestEqual(TEXT("Still both just before 10 s"), Host->GetOpenVoids().Num(), 2);
	Host->AdvanceTo(60.1);
	TestEqual(TEXT("One at a time again after 10 s"), Host->GetOpenVoids().Num(), 1);
	TestFalse(TEXT("The white core is never shown by it"), Host->IsWhiteCoreRevealed());

	// Mist: enemies inside need 30% longer for every attack while the mist lasts (6 s).
	AGolemXenon* Grunt = World->SpawnActor<AGolemXenon>(FVector(0.0, 6000.0, 0.0), FRotator::ZeroRotator);
	Grunt->InitializeXenon(MakeXenon(true), 9);
	const FGolem Caster = SpawnGolem(World, EGolemElement::Sea, FVector(250.0, 6000.0, 0.0));
	const FGolemSkillBookRow Mist = Book(TEXT("Mist"), EGolemBookEffect::SlowField, 600.0f, 0.0f, 6.0f, 1.3f);
	TestTrue(TEXT("The mist is cast"), GolemBookEffects::Execute(Caster.Actor, Mist).IsSuccess());
	AGolemBookZone* Field = FindZone(World);
	TestNotNull(TEXT("A mist lies on the ground"), Field);
	if (Field == nullptr)
	{
		return false;
	}
	TestFalse(TEXT("It stays while it lasts"), Field->IsOneShot());
	Field->StepZone(50.0);
	TestEqual(TEXT("An enemy in the mist is slowed by 30%"), Grunt->GetStatus()->GetStatusScale(EGolemStatus::ActionTime), 1.3f);
	TestFalse(TEXT("An enemy 60 m away is not"), Walker->GetStatus()->HasStatus(EGolemStatus::ActionTime));
	Grunt->GetBrain()->Step(0.1f, 50.0);
	TestEqual(TEXT("The slowed Xenon shows its attack"), Grunt->GetBrain()->GetAction(), EGolemXenonAction::Telegraph);
	TestTrue(TEXT("For 1.3 s instead of 1.0 s"), FMath::IsNearlyEqual(Grunt->GetBrain()->GetActionEndServerTime(), 51.3, 0.001));
	Field->StepZone(51.3);
	Grunt->GetBrain()->Step(0.1f, 51.3);
	TestTrue(TEXT("Its recovery is 30% longer too"), FMath::IsNearlyEqual(Grunt->GetBrain()->GetActionEndServerTime(), 51.3 + 1.4 * 1.3, 0.001));
	World->TimeSeconds = 56.1;
	Field->StepZone(56.1);
	TestNull(TEXT("After 6 s the mist is gone"), FindZone(World));
	Grunt->GetStatus()->AdvanceTo(57.0, 0.0f);
	TestFalse(TEXT("And the slow ends with it"), Grunt->GetStatus()->HasStatus(EGolemStatus::ActionTime));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemHealBooksTest, "Golem.Books.HealAndGetUpThroughTheKit", GolemBookEffectTests::Flags)

bool FGolemHealBooksTest::RunTest(const FString& Parameters)
{
	using namespace GolemBookEffectTests;
	FWorld Context;
	UWorld* World = Context.World.Get();
	const FGolem Mars = SpawnGolem(World, EGolemElement::Earth, FVector::ZeroVector);
	const FGolem Jupiter = SpawnGolem(World, EGolemElement::Sky, FVector(300.0, 0.0, 0.0));
	const FGolem Neptune = SpawnGolem(World, EGolemElement::Sea, FVector(0.0, 300.0, 0.0));
	const FGolemSkillBookRow HealingDrop = Book(TEXT("HealingDrop"), EGolemBookEffect::HealAlly, 0.0f, 2500.0f, 0.0f, 0.3f);
	const FGolemSkillBookRow Tonic = Book(TEXT("Tonic"), EGolemBookEffect::HealSelf, 0.0f, 0.0f, 0.0f, 0.4f);
	const FGolemSkillBookRow GetUp = Book(TEXT("GetUp"), EGolemBookEffect::ReviveAlly, 0.0f, 2500.0f, 0.0f, 0.3f);

	// Healing Drop: 30% of maximum health to the most hurt team-mate.
	TestEqual(TEXT("With nobody hurt the drop is kept"), GolemBookEffects::Execute(Neptune.Actor, HealingDrop).Error, EGolemError::NotFound);
	UGolemAbilitySystemComponent::ApplyDamage(Mars.Actor, Mars.Actor, 60.0f);
	UGolemAbilitySystemComponent::ApplyDamage(Jupiter.Actor, Jupiter.Actor, 30.0f);
	TestTrue(TEXT("The drop is used"), GolemBookEffects::Execute(Neptune.Actor, HealingDrop).IsSuccess());
	TestTrue(TEXT("The most hurt team-mate gets 30%"), FMath::IsNearlyEqual(Mars.Attributes->GetHealth(), 70.0f, 0.01f));
	TestTrue(TEXT("The other one gets nothing"), FMath::IsNearlyEqual(Jupiter.Attributes->GetHealth(), 70.0f, 0.01f));
	UGolemAbilitySystemComponent::ApplyDamage(Neptune.Actor, Neptune.Actor, 50.0f);
	GolemBookEffects::Execute(Neptune.Actor, HealingDrop);
	TestTrue(TEXT("It never heals its user"), FMath::IsNearlyEqual(Neptune.Attributes->GetHealth(), 50.0f, 0.01f));

	// Tonic: 40% of maximum health to the user, never above the maximum.
	TestTrue(TEXT("The tonic is used"), GolemBookEffects::Execute(Neptune.Actor, Tonic).IsSuccess());
	TestTrue(TEXT("50% becomes 90%"), FMath::IsNearlyEqual(Neptune.Attributes->GetHealth(), 90.0f, 0.01f));
	GolemBookEffects::Execute(Neptune.Actor, Tonic);
	TestEqual(TEXT("Healing stops at the maximum"), Neptune.Attributes->GetHealth(), 100.0f);
	TestEqual(TEXT("A Golem that is not hurt keeps its tonic"), GolemBookEffects::Execute(Neptune.Actor, Tonic).Error, EGolemError::NotFound);

	// Get Up: a downed team-mate stands at once with 30% health.
	TestEqual(TEXT("With nobody down the book is kept"), GolemBookEffects::Execute(Mars.Actor, GetUp).Error, EGolemError::NotFound);
	UGolemAbilitySystemComponent::ApplyDamage(Jupiter.Actor, Jupiter.Actor, 500.0f);
	TestTrue(TEXT("Jupiter is down"), Jupiter.Life->IsDowned());
	FGolemSkillBookRow ShortReach = GetUp;
	ShortReach.Range = 100.0f;
	TestEqual(TEXT("Out of reach the book is kept"), GolemBookEffects::Execute(Mars.Actor, ShortReach).Error, EGolemError::NotFound);
	TestTrue(TEXT("Get Up is used"), GolemBookEffects::Execute(Mars.Actor, GetUp).IsSuccess());
	TestTrue(TEXT("Jupiter stands"), Jupiter.Life->IsAlive());
	TestTrue(TEXT("With 30% health"), FMath::IsNearlyEqual(Jupiter.Attributes->GetHealth(), 30.0f, 0.01f));

	// Through a Golem's kit: a book that did nothing stays in the bag, a used one is gone.
	TStrongObjectPtr<UGolemEconomyDefinition> Economy(NewObject<UGolemEconomyDefinition>());
	Economy->TrySetIdentity(TEXT("BookTestEconomy"), TEXT("GolemEconomy"));
	Economy->TrySetEconomy(FGolemCoinSources(), FGolemBookRules(), FGolemTarotRules(), { FGolemWeaponTierRow() });
	UDataTable* Books = NewObject<UDataTable>(Economy.Get());
	Books->RowStruct = FGolemSkillBookRow::StaticStruct();
	Books->AddRow(Tonic.BookId, Tonic);
	UDataTable* Cards = NewObject<UDataTable>(Economy.Get());
	Cards->RowStruct = FGolemTarotCardRow::StaticStruct();
	Economy->TrySetTables(Books, Cards);
	UGolemDreamKitComponent* Kit = AddComponent<UGolemDreamKitComponent>(Neptune.Actor);
	TestTrue(TEXT("The kit is set up"), Kit->ConfigureKit(Economy.Get()).IsSuccess());
	GolemBookEffects::BindKit(*Kit);
	Kit->TryAddBook(TEXT("Tonic"));
	Kit->TryAddBook(TEXT("Tonic"));
	TestEqual(TEXT("At full health the tonic is refused"), Kit->TryUseBook(0).Error, EGolemError::NotFound);
	TestEqual(TEXT("And both tonics are still there"), Kit->GetBooks().Num(), 2);
	UGolemAbilitySystemComponent::ApplyDamage(Neptune.Actor, Neptune.Actor, 70.0f);
	TestTrue(TEXT("Hurt, the tonic is drunk"), Kit->TryUseBook(0).IsSuccess());
	TestTrue(TEXT("30% becomes 70%"), FMath::IsNearlyEqual(Neptune.Attributes->GetHealth(), 70.0f, 0.01f));
	TestEqual(TEXT("One tonic is left"), Kit->GetBooks().Num(), 1);
	return true;
}

#endif
