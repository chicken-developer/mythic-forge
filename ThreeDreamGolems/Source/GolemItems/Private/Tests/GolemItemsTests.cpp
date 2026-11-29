#include "Economy/GolemEconomyTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemDreamKitComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Components/GolemProfileComponent.h"
#include "Components/SceneComponent.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Status/GolemStatusComponent.h"
#include "Tags/GolemGameplayTags.h"
#include "UObject/StrongObjectPtr.h"

namespace GolemItemsTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FGolemSkillBookRow Book(const TCHAR* Id, const FGameplayTag& ClassTag, const EGolemBookEffect Effect, const int32 Tier = 1)
	{
		FGolemSkillBookRow Row;
		Row.BookId = Id;
		Row.ClassTag = ClassTag;
		Row.Tier = Tier;
		Row.Effect = Effect;
		Row.Magnitude = 0.3f;
		return Row;
	}

	/** The eleven tier-1 books of DEV_SPEC section 8: three per class and two common. */
	TArray<FGolemSkillBookRow> TierOneBooks()
	{
		using namespace GolemGameplayTags;
		return {
			Book(TEXT("GroundSlam"), Class_Warrior, EGolemBookEffect::ColorShockwave),
			Book(TEXT("Provoke"), Class_Warrior, EGolemBookEffect::Taunt),
			Book(TEXT("StoneSkin"), Class_Warrior, EGolemBookEffect::DamageReduction),
			Book(TEXT("WindArrow"), Class_Hunter, EGolemBookEffect::PiercingColorShot),
			Book(TEXT("SnareTrap"), Class_Hunter, EGolemBookEffect::SlowTrap),
			Book(TEXT("EagleEye"), Class_Hunter, EGolemBookEffect::RevealVoids),
			Book(TEXT("WaterOrb"), Class_Mage, EGolemBookEffect::HomingColorShot),
			Book(TEXT("Mist"), Class_Mage, EGolemBookEffect::SlowField),
			Book(TEXT("HealingDrop"), Class_Mage, EGolemBookEffect::HealAlly),
			Book(TEXT("Tonic"), Class_Any, EGolemBookEffect::HealSelf),
			Book(TEXT("GetUp"), Class_Any, EGolemBookEffect::ReviveAlly)
		};
	}

	FGolemTarotCardRow Card(const TCHAR* Id)
	{
		FGolemTarotCardRow Row;
		Row.CardId = Id;
		Row.Effect = UGolemTarotEffect::StaticClass();
		return Row;
	}

	TArray<FGolemWeaponTierRow> WeaponTiers()
	{
		// DEV_SPEC section 11: cost, Power, Health, sockets for tiers 1 to 5.
		const int32 Costs[] = { 0, 80, 160, 280, 450 };
		const float Power[] = { 1.0f, 1.1f, 1.2f, 1.3f, 1.4f };
		const float Health[] = { 1.0f, 1.08f, 1.16f, 1.24f, 1.32f };
		const int32 Slots[] = { 1, 1, 2, 2, 3 };
		TArray<FGolemWeaponTierRow> Tiers;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			FGolemWeaponTierRow& Tier = Tiers.AddDefaulted_GetRef();
			Tier.UpgradeCost = Costs[Index];
			Tier.PowerScale = Power[Index];
			Tier.HealthScale = Health[Index];
			Tier.StoneSlots = Slots[Index];
		}
		return Tiers;
	}

	/** An economy asset built in memory with the starting values and small tables. */
	UGolemEconomyDefinition* MakeEconomy()
	{
		UGolemEconomyDefinition* Economy = NewObject<UGolemEconomyDefinition>();
		Economy->TrySetIdentity(TEXT("TestEconomy"), TEXT("GolemEconomy"));
		Economy->TrySetEconomy(FGolemCoinSources(), FGolemBookRules(), FGolemTarotRules(), WeaponTiers());
		UDataTable* Books = NewObject<UDataTable>(Economy);
		Books->RowStruct = FGolemSkillBookRow::StaticStruct();
		for (const FGolemSkillBookRow& Row : TierOneBooks())
		{
			Books->AddRow(Row.BookId, Row);
		}
		UDataTable* Cards = NewObject<UDataTable>(Economy);
		Cards->RowStruct = FGolemTarotCardRow::StaticStruct();
		FGolemTarotCardRow Strength = Card(TEXT("Strength"));
		Strength.PowerScale = 1.5f;
		FGolemTarotCardRow Star = Card(TEXT("TheStar"));
		Star.ColorHoldBonus = 2.0f;
		FGolemTarotCardRow Chariot = Card(TEXT("TheChariot"));
		Chariot.MoveSpeedScale = 1.3f;
		FGolemTarotCardRow Empress = Card(TEXT("TheEmpress"));
		Empress.RegenPerSecond = 0.02f;
		FGolemTarotCardRow Hermit = Card(TEXT("TheHermit"));
		Hermit.bUntargetable = true;
		FGolemTarotCardRow Sun = Card(TEXT("TheSun"));
		Sun.bNoDull = true;
		for (const FGolemTarotCardRow& Row : { Strength, Star, Chariot, Empress, Hermit, Sun })
		{
			Cards->AddRow(Row.CardId, Row);
		}
		Economy->TrySetTables(Books, Cards);
		return Economy;
	}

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
			URL.Map = TEXT("GolemItemsTest");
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
		UGolemDreamKitComponent* Kit = nullptr;
	};

	template <typename ComponentType>
	ComponentType* AddComponent(AActor* Actor)
	{
		ComponentType* Component = NewObject<ComponentType>(Actor);
		Actor->AddInstanceComponent(Component);
		Component->RegisterComponent();
		return Component;
	}

	FGolem SpawnGolem(UWorld* World, const UGolemEconomyDefinition* Economy)
	{
		FGolem Golem;
		Golem.Actor = World->SpawnActor<AActor>();
		USceneComponent* Root = NewObject<USceneComponent>(Golem.Actor);
		Golem.Actor->AddInstanceComponent(Root);
		Golem.Actor->SetRootComponent(Root);
		Root->RegisterComponent();
		Golem.ASC = AddComponent<UGolemAbilitySystemComponent>(Golem.Actor);
		Golem.Attributes = NewObject<UGolemAttributeSet>(Golem.Actor);
		Golem.Life = AddComponent<UGolemLifeComponent>(Golem.Actor);
		Golem.Status = AddComponent<UGolemStatusComponent>(Golem.Actor);
		Golem.Kit = AddComponent<UGolemDreamKitComponent>(Golem.Actor);
		FGolemAttributeDefaults Defaults;
		Defaults.MaxHealth = 100.0f;
		Defaults.Power = 10.0f;
		Defaults.ColorHold = 0.5f;
		Golem.ASC->InitializeGolemActor(Golem.Actor, Golem.Attributes, Golem.Life, FGolemEntityId::Create(), Defaults, true);
		Golem.Kit->ConfigureKit(Economy);
		return Golem;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamCoinTest, "Golem.Items.DreamCoinSourcesAndWallet", GolemItemsTests::Flags)

bool FGolemDreamCoinTest::RunTest(const FString& Parameters)
{
	const FGolemCoinSources Sources;
	// DEV_SPEC section 11: 15 at the gate, 7 per arena, 70 for the guardian.
	TestEqual(TEXT("A won night"), GolemEconomyRules::NightCoinsPerGolem(Sources, true, 3, true, 1), 106);
	TestEqual(TEXT("Lost at the guardian"), GolemEconomyRules::NightCoinsPerGolem(Sources, true, 3, false, 1), 36);
	TestEqual(TEXT("Lost in the first arena"), GolemEconomyRules::NightCoinsPerGolem(Sources, true, 0, false, 1), 15);
	TestEqual(TEXT("Lost in the second arena"), GolemEconomyRules::NightCoinsPerGolem(Sources, true, 1, false, 1), 22);
	TestEqual(TEXT("Never passed the gate"), GolemEconomyRules::NightCoinsPerGolem(Sources, false, 0, false, 1), 0);
	TestEqual(TEXT("Difficulty 2 pays x 1.25"), GolemEconomyRules::NightCoinsPerGolem(Sources, true, 3, true, 2), 133);
	TestEqual(TEXT("Difficulty 3 pays x 1.5"), GolemEconomyRules::NightCoinsPerGolem(Sources, true, 3, true, 3), 159);
	TestEqual(TEXT("An unknown difficulty pays the base amount"), GolemEconomyRules::NightCoinsPerGolem(Sources, true, 3, true, 9), 106);

	FGolemWallet Wallet;
	TestTrue(TEXT("Earning adds"), Wallet.Earn(106).IsSuccess());
	TestEqual(TEXT("Balance after earning"), Wallet.DreamCoin, 106);
	TestEqual(TEXT("Spending more than there is fails"), Wallet.TrySpend(200).Error, EGolemError::InsufficientResources);
	TestEqual(TEXT("A failed payment takes nothing"), Wallet.DreamCoin, 106);
	const int32 Revision = Wallet.Revision;
	TestTrue(TEXT("An affordable payment succeeds"), Wallet.TrySpend(70).IsSuccess());
	TestEqual(TEXT("Balance after the average book set"), Wallet.DreamCoin, 36);
	TestEqual(TEXT("Every transaction is one revision"), Wallet.Revision, Revision + 1);
	TestFalse(TEXT("A negative amount cannot be earned"), Wallet.Earn(-5).IsSuccess());
	TestFalse(TEXT("A negative amount cannot be spent"), Wallet.TrySpend(-5).IsSuccess());
	TestEqual(TEXT("Rejected amounts change nothing"), Wallet.DreamCoin, 36);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemBookShopTest, "Golem.Items.WitchShopShelfOfSix", GolemItemsTests::Flags)

bool FGolemBookShopTest::RunTest(const FString& Parameters)
{
	using namespace GolemItemsTests;
	const TArray<FGolemSkillBookRow> Rows = TierOneBooks();
	const FGolemBookRules Rules;
	TestEqual(TEXT("Eleven tier-1 books"), Rows.Num(), 11);
	const FGameplayTag Classes[] = { GolemGameplayTags::Class_Warrior, GolemGameplayTags::Class_Hunter, GolemGameplayTags::Class_Mage };
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		const TArray<FName> Offer = GolemBookShop::BuildOffer(9001, 0, Slot, Classes[Slot], Rows, Rules, {});
		TestEqual(TEXT("The shelf shows six books"), Offer.Num(), 6);
		if (Offer.Num() != 6)
		{
			return false;
		}
		TSet<FName> ClassBooks;
		TSet<FName> CommonBooks;
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const FGolemSkillBookRow* Row = GolemBookShop::FindRow(Rows, Offer[Index]);
			TestNotNull(TEXT("Every offered book exists"), Row);
			if (Row == nullptr)
			{
				return false;
			}
			if (Index < 3)
			{
				TestTrue(TEXT("The first three are of the Golem's class"), Row->ClassTag == Classes[Slot]);
				ClassBooks.Add(Row->BookId);
			}
			else if (Index < 5)
			{
				TestTrue(TEXT("The next two are common books"), Row->ClassTag == GolemGameplayTags::Class_Any);
				CommonBooks.Add(Row->BookId);
			}
			else
			{
				TestTrue(TEXT("The last one is any book this Golem can use"),
					Row->ClassTag == Classes[Slot] || Row->ClassTag == GolemGameplayTags::Class_Any);
			}
			TestEqual(TEXT("A tier-1 book costs 10"), GolemBookShop::PriceOf(*Row, Rules), 10);
		}
		TestEqual(TEXT("Three different class books while the class has three"), ClassBooks.Num(), 3);
		TestEqual(TEXT("Two different common books while there are two"), CommonBooks.Num(), 2);
		TestTrue(TEXT("The same night gives the same shelf"),
			Offer == GolemBookShop::BuildOffer(9001, 0, Slot, Classes[Slot], Rows, Rules, {}));
		const FName Free = GolemBookShop::FreeBook(9001, Slot, Classes[Slot], Rows, {});
		const FGolemSkillBookRow* FreeRow = GolemBookShop::FindRow(Rows, Free);
		TestTrue(TEXT("The free book is a tier-1 book of the Golem's own class"),
			FreeRow != nullptr && FreeRow->Tier == 1 && FreeRow->ClassTag == Classes[Slot]);
	}
	// The two openings of one night and different nights do not always show the same last book.
	TSet<FName> LastBooks;
	for (int32 Night = 0; Night < 40; ++Night)
	{
		LastBooks.Add(GolemBookShop::BuildOffer(100 + Night, 0, 0, Classes[0], Rows, Rules, {})[5]);
		LastBooks.Add(GolemBookShop::BuildOffer(100 + Night, 1, 0, Classes[0], Rows, Rules, {})[5]);
	}
	TestTrue(TEXT("The free-choice book varies"), LastBooks.Num() >= 3);

	// A book behind an unlock condition is not shown until the player has met it.
	TArray<FGolemSkillBookRow> WithLocked = Rows;
	FGolemSkillBookRow Locked = Book(TEXT("Landslide"), GolemGameplayTags::Class_Warrior, EGolemBookEffect::ColorShockwave, 3);
	Locked.UnlockCondition = TEXT("Story_Market_Elder");
	WithLocked.Add(Locked);
	bool bSeenLocked = false;
	bool bSeenUnlocked = false;
	for (int32 Night = 0; Night < 60; ++Night)
	{
		bSeenLocked |= GolemBookShop::BuildOffer(Night, 0, 0, Classes[0], WithLocked, Rules, {}).Contains(TEXT("Landslide"));
		bSeenUnlocked |= GolemBookShop::BuildOffer(Night, 0, 0, Classes[0], WithLocked, Rules,
			{ TEXT("Story_Market_Elder") }).Contains(TEXT("Landslide"));
	}
	TestFalse(TEXT("A locked book never appears"), bSeenLocked);
	TestTrue(TEXT("Once unlocked it can appear"), bSeenUnlocked);
	TestEqual(TEXT("Tier 3 costs 60"), GolemBookShop::PriceOf(Locked, Rules), 60);
	Locked.Tier = 2;
	TestEqual(TEXT("Tier 2 costs 25"), GolemBookShop::PriceOf(Locked, Rules), 25);
	TestTrue(TEXT("All eleven rows are valid data"), Rows.FindByPredicate([](const FGolemSkillBookRow& Row)
	{
		return !Row.Validate().IsSuccess();
	}) == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemBookBagTest, "Golem.Items.BookBagBuyUseAndWake", GolemItemsTests::Flags)

bool FGolemBookBagTest::RunTest(const FString& Parameters)
{
	using namespace GolemItemsTests;
	FWorld Fixture;
	TStrongObjectPtr<UGolemEconomyDefinition> Economy(MakeEconomy());
	TestTrue(TEXT("The test economy is valid"), Economy->ValidateEconomy().IsSuccess());
	FGolem Golem = SpawnGolem(Fixture.World.Get(), Economy.Get());
	AActor* Player = Fixture.World->SpawnActor<AActor>();
	UGolemProfileComponent* Profile = AddComponent<UGolemProfileComponent>(Player);
	Profile->Earn(25, TEXT("Test"));

	// The free book of the dream hall, then the shelf.
	TestTrue(TEXT("The free book goes into the bag"), Golem.Kit->TryAddBook(TEXT("GroundSlam")).IsSuccess());
	TestEqual(TEXT("An unknown book is refused"), Golem.Kit->TryAddBook(TEXT("NoSuchBook")).Error, EGolemError::NotFound);
	Golem.Kit->SetShopOffer({ TEXT("Provoke"), TEXT("StoneSkin"), TEXT("GroundSlam"), TEXT("Tonic"), TEXT("GetUp"), TEXT("Tonic") });
	TestTrue(TEXT("Buying a book"), Golem.Kit->TryBuyOffer(3, Profile).IsSuccess());
	TestEqual(TEXT("It cost 10 DreamCoin"), Profile->GetDreamCoin(), 15);
	TestEqual(TEXT("The same shelf slot cannot be bought twice"), Golem.Kit->TryBuyOffer(3, Profile).Error, EGolemError::Conflict);
	TestTrue(TEXT("The other copy of the same book can"), Golem.Kit->TryBuyOffer(5, Profile).IsSuccess());
	TestEqual(TEXT("Two of a kind take two slots"), Golem.Kit->GetBooks().Num(), 3);
	TestEqual(TEXT("With 5 DreamCoin a 10-coin book is refused"), Golem.Kit->TryBuyOffer(0, Profile).Error,
		EGolemError::InsufficientResources);
	TestEqual(TEXT("A refused purchase takes no coin"), Profile->GetDreamCoin(), 5);
	TestEqual(TEXT("A refused purchase adds no book"), Golem.Kit->GetBooks().Num(), 3);
	TestFalse(TEXT("And the shelf slot stays for sale"), Golem.Kit->IsOfferPurchased(0));
	Profile->Earn(100, TEXT("Test"));
	TestTrue(TEXT("Fourth book"), Golem.Kit->TryBuyOffer(0, Profile).IsSuccess());
	TestEqual(TEXT("A full bag refuses a fifth book"), Golem.Kit->TryBuyOffer(1, Profile).Error, EGolemError::CapacityExceeded);
	TestEqual(TEXT("A full bag takes no coin"), Profile->GetDreamCoin(), 95);
	TestEqual(TEXT("The bag holds four"), Golem.Kit->GetBooks().Num(), 4);
	TestEqual(TEXT("An offer that does not exist"), Golem.Kit->TryBuyOffer(7, Profile).Error, EGolemError::OutOfRange);

	// Using a book: once, and only while standing. A book whose effect fails is kept.
	int32 Uses = 0;
	bool bEffectWorks = true;
	FName LastUsed;
	Golem.Kit->BookExecutor.BindLambda([&Uses, &bEffectWorks, &LastUsed](AActor*, const FGolemSkillBookRow& Row)
	{
		if (!bEffectWorks)
		{
			return FGolemResult::Failure(EGolemError::NotFound, TEXT("NoTarget"), FText::GetEmpty());
		}
		++Uses;
		LastUsed = Row.BookId;
		return FGolemResult::Success();
	});
	bEffectWorks = false;
	TestFalse(TEXT("A book with nothing to act on is not used up"), Golem.Kit->TryUseBook(0).IsSuccess());
	TestEqual(TEXT("It is still in the bag"), Golem.Kit->GetBooks().Num(), 4);
	bEffectWorks = true;
	TestTrue(TEXT("Using the first book"), Golem.Kit->TryUseBook(0).IsSuccess());
	TestEqual(TEXT("The effect ran once"), Uses, 1);
	TestEqual(TEXT("It was the book in that slot"), LastUsed, FName(TEXT("GroundSlam")));
	TestEqual(TEXT("A used book is gone"), Golem.Kit->GetBooks().Num(), 3);
	TestEqual(TEXT("An empty slot"), Golem.Kit->TryUseBook(3).Error, EGolemError::OutOfRange);
	UGolemAbilitySystemComponent::ApplyDamage(Golem.Actor, Golem.Actor, 500.0f);
	TestTrue(TEXT("The Golem is down"), Golem.Life->IsDowned());
	TestEqual(TEXT("A downed Golem cannot use a book"), Golem.Kit->TryUseBook(0).Error, EGolemError::InvalidState);
	TestEqual(TEXT("And keeps it"), Golem.Kit->GetBooks().Num(), 3);

	// Waking: unused books are lost, with no refund.
	Golem.Kit->ClearForWake();
	TestEqual(TEXT("No books after waking"), Golem.Kit->GetBooks().Num(), 0);
	TestEqual(TEXT("No shelf after waking"), Golem.Kit->GetShopOffer().Num(), 0);
	TestEqual(TEXT("No refund"), Profile->GetDreamCoin(), 95);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemTarotTest, "Golem.Items.TarotDropHoldThreeActiveThirtySeconds", GolemItemsTests::Flags)

bool FGolemTarotTest::RunTest(const FString& Parameters)
{
	using namespace GolemItemsTests;
	const FGolemTarotRules Rules;

	// Drop: 35% for an ordinary Xenon, always for an elite.
	FGolemSeedStream Stream(424242);
	int32 Normal = 0;
	int32 Elite = 0;
	for (int32 Index = 0; Index < 4000; ++Index)
	{
		Normal += GolemTarotRules::RollDrop(Stream, false, Rules) ? 1 : 0;
		Elite += GolemTarotRules::RollDrop(Stream, true, Rules) ? 1 : 0;
	}
	TestTrue(TEXT("About 35% of ordinary Xenons drop a card"), Normal > 1280 && Normal < 1520);
	TestEqual(TEXT("Every elite drops a card"), Elite, 4000);

	// Little Princess brings it to the Golem with the fewest cards that still has room.
	TestEqual(TEXT("Nobody holds a card: slot 0"), GolemTarotRules::ChooseReceiver(TArray<int32>{ 0, 0, 0 }, 3), 0);
	TestEqual(TEXT("The fewest cards win"), GolemTarotRules::ChooseReceiver(TArray<int32>{ 2, 1, 2 }, 3), 1);
	TestEqual(TEXT("A full Golem is skipped"), GolemTarotRules::ChooseReceiver(TArray<int32>{ 3, 3, 2 }, 3), 2);
	TestEqual(TEXT("Everybody full: nothing drops"), GolemTarotRules::ChooseReceiver(TArray<int32>{ 3, 3, 3 }, 3), INDEX_NONE);

	FWorld Fixture;
	TStrongObjectPtr<UGolemEconomyDefinition> Economy(MakeEconomy());
	const TArray<FGolemTarotCardRow> Cards = Economy->GetTarotCards();
	TestEqual(TEXT("Six cards in the first set"), Cards.Num(), 6);
	TSet<FName> Picked;
	for (int32 Index = 0; Index < 300; ++Index)
	{
		Picked.Add(GolemTarotRules::PickCard(Stream, Cards, {}));
	}
	TestEqual(TEXT("Every card of the set can drop"), Picked.Num(), 6);
	TArray<FGolemTarotCardRow> WithLocked = Cards;
	FGolemTarotCardRow Locked = Card(TEXT("TheTower"));
	Locked.UnlockCondition = TEXT("FirstWin_Plaza");
	WithLocked.Add(Locked);
	bool bLockedDropped = false;
	for (int32 Index = 0; Index < 300; ++Index)
	{
		bLockedDropped |= GolemTarotRules::PickCard(Stream, WithLocked, {}) == FName(TEXT("TheTower"));
	}
	TestFalse(TEXT("A card that is not unlocked never drops"), bLockedDropped);

	// Holding three, one active at a time, thirty seconds.
	FGolem Golem = SpawnGolem(Fixture.World.Get(), Economy.Get());
	TestTrue(TEXT("First card"), Golem.Kit->TryAddCard(TEXT("Strength")).IsSuccess());
	TestTrue(TEXT("Second card"), Golem.Kit->TryAddCard(TEXT("TheStar")).IsSuccess());
	TestTrue(TEXT("Third card"), Golem.Kit->TryAddCard(TEXT("TheHermit")).IsSuccess());
	TestEqual(TEXT("A fourth card is refused"), Golem.Kit->TryAddCard(TEXT("TheSun")).Error, EGolemError::CapacityExceeded);
	TestEqual(TEXT("An unknown card is refused"), Golem.Kit->TryAddCard(TEXT("NoSuchCard")).Error, EGolemError::NotFound);

	TestEqual(TEXT("Power before the card"), Golem.Attributes->GetPower(), 10.0f);
	TestTrue(TEXT("Turning Strength"), Golem.Kit->TryActivateCardAt(0, 100.0).IsSuccess());
	TestEqual(TEXT("Strength raises Power by 50%"), Golem.Attributes->GetPower(), 15.0f);
	TestEqual(TEXT("Strength leaves ColorHold alone"), Golem.Attributes->GetColorHold(), 0.5f);
	TestEqual(TEXT("The active card"), Golem.Kit->GetActiveCard(), FName(TEXT("Strength")));
	TestEqual(TEXT("It lasts 30 seconds"), Golem.Kit->GetActiveCardEndServerTime(), 130.0);
	TestEqual(TEXT("The turned card left the hand"), Golem.Kit->GetCards().Num(), 2);
	TestEqual(TEXT("Only one card at a time"), Golem.Kit->TryActivateCardAt(0, 101.0).Error, EGolemError::Conflict);
	Golem.Kit->AdvanceTo(129.9);
	TestEqual(TEXT("Still active just before the end"), Golem.Kit->GetActiveCard(), FName(TEXT("Strength")));
	Golem.Kit->AdvanceTo(130.0);
	TestTrue(TEXT("Gone after 30 seconds"), Golem.Kit->GetActiveCard().IsNone());
	TestEqual(TEXT("Power is back"), Golem.Attributes->GetPower(), 10.0f);

	TestTrue(TEXT("Turning The Star"), Golem.Kit->TryActivateCardAt(0, 200.0).IsSuccess());
	TestEqual(TEXT("The Star adds 2 s of ColorHold"), Golem.Attributes->GetColorHold(), 2.5f);
	TestEqual(TEXT("The Star leaves Power alone"), Golem.Attributes->GetPower(), 10.0f);
	Golem.Kit->AdvanceTo(231.0);
	TestEqual(TEXT("ColorHold is back"), Golem.Attributes->GetColorHold(), 0.5f);

	TestTrue(TEXT("Turning The Hermit"), Golem.Kit->TryActivateCardAt(0, 300.0).IsSuccess());
	TestTrue(TEXT("The Hermit cannot be targeted"), Golem.Status->HasStatus(EGolemStatus::Untargetable));
	Golem.Status->AdvanceTo(329.0, 0.0f);
	TestTrue(TEXT("Still untargetable at 29 s"), Golem.Status->HasStatus(EGolemStatus::Untargetable));
	Golem.Kit->AdvanceTo(330.0);
	TestFalse(TEXT("Targetable again after 30 s"), Golem.Status->HasStatus(EGolemStatus::Untargetable));

	// The other three cards act through statuses with the numbers of their rows.
	Golem.Kit->TryAddCard(TEXT("TheChariot"));
	Golem.Kit->TryAddCard(TEXT("TheEmpress"));
	Golem.Kit->TryAddCard(TEXT("TheSun"));
	Golem.Kit->TryActivateCardAt(0, 400.0);
	TestEqual(TEXT("The Chariot: 30% faster"), Golem.Status->GetStatusScale(EGolemStatus::MoveSpeed), 1.3f);
	Golem.Kit->AdvanceTo(431.0);
	TestEqual(TEXT("Speed is back"), Golem.Status->GetStatusScale(EGolemStatus::MoveSpeed), 1.0f);
	UGolemAbilitySystemComponent::ApplyDamage(Golem.Actor, Golem.Actor, 60.0f);
	TestEqual(TEXT("Hurt to 40"), Golem.Attributes->GetHealth(), 40.0f);
	Golem.Kit->TryActivateCardAt(0, 500.0);
	Golem.Status->AdvanceTo(505.0, 5.0f);
	TestTrue(TEXT("The Empress: 2% of maximum health per second"), FMath::IsNearlyEqual(Golem.Attributes->GetHealth(), 50.0f, 0.01f));
	Golem.Kit->AdvanceTo(531.0);
	Golem.Status->AdvanceTo(540.0, 9.0f);
	TestTrue(TEXT("No more healing after the card ends"), FMath::IsNearlyEqual(Golem.Attributes->GetHealth(), 50.0f, 0.01f));
	Golem.Kit->TryActivateCardAt(0, 600.0);
	TestTrue(TEXT("The Sun: wrong colours do not dull"), Golem.Status->HasStatus(EGolemStatus::NoDull));

	// Waking takes everything, the active card included.
	Golem.Kit->TryAddCard(TEXT("Strength"));
	Golem.Kit->ClearForWake();
	TestEqual(TEXT("No cards after waking"), Golem.Kit->GetCards().Num(), 0);
	TestTrue(TEXT("No active card after waking"), Golem.Kit->GetActiveCard().IsNone());
	TestFalse(TEXT("Its effect is gone too"), Golem.Status->HasStatus(EGolemStatus::NoDull));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemWeaponForgeTest, "Golem.Items.WeaponTiersAtTheForge", GolemItemsTests::Flags)

bool FGolemWeaponForgeTest::RunTest(const FString& Parameters)
{
	using namespace GolemItemsTests;
	const TArray<FGolemWeaponTierRow> Tiers = WeaponTiers();
	int32 Price = 0;
	TestTrue(TEXT("Tier 2 has a price"), GolemWeaponRules::GetUpgradePrice(Tiers, 1, 3, 1.0f, Price).IsSuccess());
	TestEqual(TEXT("Tier 2 costs 80"), Price, 80);
	GolemWeaponRules::GetUpgradePrice(Tiers, 2, 3, 1.0f, Price);
	TestEqual(TEXT("Tier 3 costs 160"), Price, 160);
	TestEqual(TEXT("The market forge stops at tier 3"), GolemWeaponRules::GetUpgradePrice(Tiers, 3, 3, 1.0f, Price).Error,
		EGolemError::CapacityExceeded);
	TestTrue(TEXT("A full forge goes on to tier 4"), GolemWeaponRules::GetUpgradePrice(Tiers, 3, 5, 1.0f, Price).IsSuccess());
	TestEqual(TEXT("Tier 4 costs 280"), Price, 280);
	TestEqual(TEXT("Tier 5 is the last"), GolemWeaponRules::GetUpgradePrice(Tiers, 5, 5, 1.0f, Price).Error, EGolemError::CapacityExceeded);
	GolemWeaponRules::GetUpgradePrice(Tiers, 1, 3, 1.25f, Price);
	TestEqual(TEXT("A weakened forge district can charge 25% more"), Price, 100);
	int32 Total = 0;
	for (int32 Tier = 1; Tier < 5; ++Tier)
	{
		GolemWeaponRules::GetUpgradePrice(Tiers, Tier, 5, 1.0f, Price);
		Total += Price;
	}
	TestEqual(TEXT("Tier 1 to tier 5 costs 970 in all"), Total, 970);

	FGolemWallet Wallet;
	Wallet.Earn(100);
	int32 Tier = 1;
	TestTrue(TEXT("Paying for tier 2"), GolemWeaponRules::TryUpgrade(Wallet, Tier, Tiers, 3, 1.0f).IsSuccess());
	TestEqual(TEXT("The weapon is tier 2"), Tier, 2);
	TestEqual(TEXT("80 DreamCoin were paid"), Wallet.DreamCoin, 20);
	TestEqual(TEXT("Tier 3 cannot be paid with 20"), GolemWeaponRules::TryUpgrade(Wallet, Tier, Tiers, 3, 1.0f).Error,
		EGolemError::InsufficientResources);
	TestEqual(TEXT("A refused upgrade keeps the tier"), Tier, 2);
	TestEqual(TEXT("And the coins"), Wallet.DreamCoin, 20);

	FGolemAttributeDefaults Mars;
	Mars.MaxHealth = 140.0f;
	Mars.Power = 12.0f;
	Mars.Agility = 90.0f;
	const FGolemAttributeDefaults AtThree = GolemWeaponRules::ApplyTier(Mars, *GolemWeaponRules::FindTier(Tiers, 3));
	TestTrue(TEXT("Tier 3: 120% Power"), FMath::IsNearlyEqual(AtThree.Power, 14.4f, 0.001f));
	TestTrue(TEXT("Tier 3: 116% health"), FMath::IsNearlyEqual(AtThree.MaxHealth, 162.4f, 0.001f));
	TestEqual(TEXT("Agility is untouched"), AtThree.Agility, 90.0f);
	TestEqual(TEXT("Tier 3 has two sockets"), GolemWeaponRules::FindTier(Tiers, 3)->StoneSlots, 2);
	TestNull(TEXT("There is no tier 6"), GolemWeaponRules::FindTier(Tiers, 6));

	// The player's profile runs the same transaction on the host and keeps one tier per Golem.
	FWorld Fixture;
	AActor* Player = Fixture.World->SpawnActor<AActor>();
	UGolemProfileComponent* Profile = AddComponent<UGolemProfileComponent>(Player);
	int32 Notices = 0;
	Profile->OnWalletChanged.AddLambda([&Notices](int32, int32, FName) { ++Notices; });
	Profile->Earn(250, TEXT("NightReward"));
	TestTrue(TEXT("Neptune's staff to tier 2"), Profile->TryUpgradeWeapon(2, Tiers, 3, 1.0f).IsSuccess());
	TestTrue(TEXT("Neptune's staff to tier 3"), Profile->TryUpgradeWeapon(2, Tiers, 3, 1.0f).IsSuccess());
	TestEqual(TEXT("Neptune is tier 3"), Profile->GetProfile().GetWeaponTier(2), 3);
	TestEqual(TEXT("Mars is still tier 1"), Profile->GetProfile().GetWeaponTier(0), 1);
	TestEqual(TEXT("240 of 250 were spent"), Profile->GetDreamCoin(), 10);
	TestEqual(TEXT("The market forge refuses tier 4"), Profile->TryUpgradeWeapon(2, Tiers, 3, 1.0f).Error, EGolemError::CapacityExceeded);
	TestEqual(TEXT("There is no fourth Golem"), Profile->TryUpgradeWeapon(3, Tiers, 3, 1.0f).Error, EGolemError::OutOfRange);
	TestEqual(TEXT("Listeners heard the reward and two payments"), Notices, 3);
	FGolemPlayerProfile Bad = Profile->GetProfile();
	Bad.WeaponTiers.SetNum(2);
	TestFalse(TEXT("A profile without three weapons is refused"), Profile->SetProfile(Bad).IsSuccess());
	TestEqual(TEXT("A refused profile changes nothing"), Profile->GetDreamCoin(), 10);
	return true;
}

#endif
