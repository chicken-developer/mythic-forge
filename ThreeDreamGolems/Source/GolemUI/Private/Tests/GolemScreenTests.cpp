#include "Screens/GolemScreenModel.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Text/GolemText.h"
#include "Types/GolemElement.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/GolemHudTypes.h"
#include "Widgets/GolemScreenWidget.h"

namespace GolemScreenTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Reads the English column for the length of a test and puts the language back afterwards. */
	struct FEnglish
	{
		FEnglish()
			: Before(GolemText::GetLanguage())
		{
			GolemText::SetLanguage(TEXT("en"));
		}

		~FEnglish()
		{
			GolemText::SetLanguage(Before);
		}

		FString Before;
	};

	bool HasLine(const FGolemScreenModel& Model, const TCHAR* Part)
	{
		return Model.ToLines().ContainsByPredicate([Part](const FString& Line) { return Line.Contains(Part); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemScreenModelsTest, "Golem.UI.Screens.ShopForgeMapResultPause", GolemScreenTests::Flags)

bool FGolemScreenModelsTest::RunTest(const FString& Parameters)
{
	using namespace GolemScreenTests;
	const FEnglish English;

	// Witch Princess's shop (DEV_SPEC section 15): the shelf, the wallet, the bag.
	FGolemShopView Shop;
	Shop.HeroId = TEXT("Mars");
	Shop.DreamCoin = 12;
	Shop.Bag = { TEXT("GroundSlam") };
	Shop.Offers = { { TEXT("Provoke"), 10, false }, { TEXT("StoneSkin"), 25, false }, { TEXT("Tonic"), 10, true } };
	FGolemScreenModel Model = GolemScreens::Shop(Shop);
	TestEqual(TEXT("The shop is the shop"), Model.ScreenId, FName(TEXT("Shop")));
	TestTrue(TEXT("It says who buys and with how much"), HasLine(Model, TEXT("Mars is buying - DreamCoin 12")));
	const FGolemScreenElement* Cheap = Model.FindButton(GolemScreens::BuyBook, 0);
	const FGolemScreenElement* Dear = Model.FindButton(GolemScreens::BuyBook, 1);
	const FGolemScreenElement* Sold = Model.FindButton(GolemScreens::BuyBook, 2);
	TestTrue(TEXT("A book the wallet covers can be chosen"), Cheap != nullptr && Cheap->bEnabled && Cheap->Text.ToString() == TEXT("Provoke - 10 DreamCoin"));
	TestTrue(TEXT("A book that costs too much stays on the shelf with the reason"), Dear != nullptr && !Dear->bEnabled
		&& Dear->Text.ToString().Contains(TEXT("not enough")));
	TestTrue(TEXT("A sold book stays in its place, marked"), Sold != nullptr && !Sold->bEnabled && Sold->Text.ToString() == TEXT("Tonic - sold"));
	TestTrue(TEXT("The bag is listed with its size"), HasLine(Model, TEXT("In the bag: 1 of 4")) && HasLine(Model, TEXT("Ground Slam")));
	TestNull(TEXT("With team-mates there is no going from Golem to Golem"), Model.FindButton(GolemScreens::NextGolem));
	TestNotNull(TEXT("The screen can be closed"), Model.FindButton(GolemScreens::Close));
	Shop.bCanSwitchGolem = true;
	Shop.Bag = { TEXT("GroundSlam"), TEXT("Tonic"), TEXT("Tonic"), TEXT("GetUp") };
	Shop.LastRefusal = FText::FromString(TEXT("refused"));
	Model = GolemScreens::Shop(Shop);
	TestNotNull(TEXT("A single player goes from Golem to Golem to buy"), Model.FindButton(GolemScreens::NextGolem));
	TestTrue(TEXT("With a full bag nothing can be bought, and the row says why"), Model.FindButton(GolemScreens::BuyBook, 0) != nullptr
		&& !Model.FindButton(GolemScreens::BuyBook, 0)->bEnabled && Model.FindButton(GolemScreens::BuyBook, 0)->Text.ToString().Contains(TEXT("bag is full")));
	TestTrue(TEXT("The host's last refusal is on the screen"), HasLine(Model, TEXT("refused")));

	// Forge: tier, price, the hour it takes.
	FGolemForgeView Forge;
	Forge.HeroId = TEXT("Jupiter");
	Forge.DreamCoin = 100;
	Forge.WeaponTier = 1;
	Forge.MaxTier = 3;
	Forge.NextPrice = 60;
	Forge.HoursLeft = 2;
	Model = GolemScreens::Forge(Forge);
	const FGolemScreenElement* Upgrade = Model.FindButton(GolemScreens::UpgradeWeapon);
	TestTrue(TEXT("The upgrade names the next tier and its price"), Upgrade != nullptr && Upgrade->bEnabled
		&& Upgrade->Text.ToString() == TEXT("Raise it to tier 2 - 60 DreamCoin"));
	TestTrue(TEXT("The tier and the forge's limit are shown"), HasLine(Model, TEXT("Weapon tier 1. This forge goes up to tier 3.")));
	Forge.DreamCoin = 10;
	TestTrue(TEXT("Too little DreamCoin switches the button off"), !GolemScreens::Forge(Forge).FindButton(GolemScreens::UpgradeWeapon)->bEnabled
		&& HasLine(GolemScreens::Forge(Forge), TEXT("not enough")));
	Forge.DreamCoin = 100;
	Forge.HoursLeft = 0;
	TestTrue(TEXT("So does a day without a free hour"), !GolemScreens::Forge(Forge).FindButton(GolemScreens::UpgradeWeapon)->bEnabled
		&& HasLine(GolemScreens::Forge(Forge), TEXT("no free hour")));
	Forge.HoursLeft = 2;
	Forge.WeaponTier = 3;
	TestTrue(TEXT("At the forge's top tier there is nothing to raise"), !GolemScreens::Forge(Forge).FindButton(GolemScreens::UpgradeWeapon)->bEnabled
		&& HasLine(GolemScreens::Forge(Forge), TEXT("cannot raise")));
	Forge.WeaponTier = 1;
	Forge.bOpen = false;
	TestTrue(TEXT("A forge in a district without colour is closed"), !GolemScreens::Forge(Forge).FindButton(GolemScreens::UpgradeWeapon)->bEnabled
		&& HasLine(GolemScreens::Forge(Forge), TEXT("closed")));

	// City map: every district with its state, what was won, what Little Princess suggests.
	TArray<FGolemCityMapDistrict> Districts;
	Districts.Add({ TEXT("Market"), EGolemDistrictState::Weakened, 0, true });
	Districts.Add({ TEXT("Plaza"), EGolemDistrictState::Normal, 1, false });
	Districts.Add({ TEXT("Harbour"), EGolemDistrictState::Locked, 0, false });
	Model = GolemScreens::CityMap(Districts, 4);
	TestTrue(TEXT("The map names the day"), Model.Title.ToString().Contains(TEXT("day 4")));
	TestTrue(TEXT("The suggested district is marked"), HasLine(Model, TEXT("Market: Weakened")) && HasLine(Model, TEXT("Little Princess suggests")));
	TestTrue(TEXT("A won district shows the difficulty"), HasLine(Model, TEXT("Plaza: Normal - won at difficulty 1")));
	TestTrue(TEXT("A locked district is named as not open"), HasLine(Model, TEXT("Harbour: not open yet")));

	// Night result.
	FGolemNightResult Result;
	Result.bValid = true;
	Result.bWon = true;
	Result.DayNumber = 2;
	Result.ArenasCleared = 3;
	Result.CoinsPerGolem = 106;
	Result.DistrictId = TEXT("Market");
	Result.StateBefore = EGolemDistrictState::Weakened;
	Result.StateAfter = EGolemDistrictState::Normal;
	Model = GolemScreens::NightResult(Result, true);
	TestTrue(TEXT("The outcome is the title"), Model.Title.ToString().Contains(TEXT("WON")));
	TestTrue(TEXT("DreamCoin and the district's change follow"), HasLine(Model, TEXT("106")) && HasLine(Model, TEXT("Market: Weakened -> Normal")));
	TestTrue(TEXT("A first-win reward that is new for this player is named"), HasLine(Model, TEXT("First win here")));
	TestFalse(TEXT("And not when the player had it already"), HasLine(GolemScreens::NightResult(Result, false), TEXT("First win here")));

	// Pause.
	Model = GolemScreens::Pause(EGolemSessionRole::Host);
	TestTrue(TEXT("The host is told that leaving closes the room"), Model.FindButton(GolemScreens::LeaveRoom) != nullptr
		&& Model.FindButton(GolemScreens::LeaveRoom)->Text.ToString().Contains(TEXT("for everybody")));
	TestTrue(TEXT("A guest simply leaves"), GolemScreens::Pause(EGolemSessionRole::Guest).FindButton(GolemScreens::LeaveRoom)->Text.ToString() == TEXT("Leave the room"));
	TestTrue(TEXT("Notebook, map and language are one step away"), Model.FindButton(GolemScreens::OpenNotebook) != nullptr
		&& Model.FindButton(GolemScreens::OpenCityMap) != nullptr && Model.FindButton(GolemScreens::ToggleLanguage) != nullptr);

	// The same screens in Vietnamese: other words, the same buttons.
	GolemText::SetLanguage(TEXT("vi"));
	const FGolemScreenModel Vietnamese = GolemScreens::Forge(Forge);
	TestTrue(TEXT("The forge screen reads in Vietnamese"), Vietnamese.Title.ToString().Contains(TEXT("LÒ RÈN")));
	TestEqual(TEXT("With the same buttons"), Vietnamese.CountButtons(), GolemScreens::Forge(Forge).CountButtons());
	GolemText::SetLanguage(TEXT("en"));

	// Symbols next to colour, always (DEV_SPEC section 15).
	TestEqual(TEXT("Earth is a triangle"), GolemHud::ElementSymbols(GolemElements::Mask(EGolemElement::Earth)), FString(TEXT("▲")));
	TestEqual(TEXT("A mixed void shows both symbols"), GolemHud::ElementSymbols(GolemElements::Mask(EGolemElement::Sky, EGolemElement::Sea)).Len(), 2);
	TestEqual(TEXT("The white core shows all three"), GolemHud::ElementSymbols(GolemElements::AllMask).Len(), 3);
	TestEqual(TEXT("Three hours, one spent"), GolemHud::HourMarks(2, 3), FString(TEXT("◆ ◆ ◇")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemScreenWidgetTest, "Golem.UI.Screens.WidgetBuildsItsModelAndAnswers", GolemScreenTests::Flags)

bool FGolemScreenWidgetTest::RunTest(const FString& Parameters)
{
	using namespace GolemScreenTests;
	const FEnglish English;
	const TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>(GEngine));
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	UGolemScreenWidget* Screen = CreateWidget<UGolemScreenWidget>(World, UGolemScreenWidget::StaticClass());
	if (!TestNotNull(TEXT("The screen widget can be made"), Screen))
	{
		return false;
	}
	FGolemForgeView Forge;
	Forge.HeroId = TEXT("Mars");
	Forge.DreamCoin = 100;
	Forge.MaxTier = 3;
	Forge.NextPrice = 60;
	Forge.HoursLeft = 1;
	const FGolemScreenModel Model = GolemScreens::Forge(Forge);
	Screen->SetModel(Model);
	// Builds the real widget tree, as putting the screen on a player's screen does.
	const TSharedRef<SWidget> Built = Screen->TakeWidget();
	TestEqual(TEXT("One button is built for each button of the model"), Screen->GetBuiltButtonCount(), Model.CountButtons());

	TArray<TPair<FName, int32>> Asked;
	Screen->OnAction.AddLambda([&Asked](const FName ActionId, const int32 Argument) { Asked.Emplace(ActionId, Argument); });
	TestTrue(TEXT("Choosing an enabled button asks for its action"), Screen->ChooseAction(GolemScreens::UpgradeWeapon)
		&& Asked.Num() == 1 && Asked[0].Key == GolemScreens::UpgradeWeapon);
	TestFalse(TEXT("A button the model does not have cannot be chosen"), Screen->ChooseAction(GolemScreens::BuyBook, 0));
	Forge.DreamCoin = 0;
	Screen->SetModel(GolemScreens::Forge(Forge));
	TestFalse(TEXT("A disabled button asks for nothing"), Screen->ChooseAction(GolemScreens::UpgradeWeapon));
	TestEqual(TEXT("Nothing was asked in between"), Asked.Num(), 1);
	TestTrue(TEXT("Back closes a screen that can be closed"), Screen->RequestClose() && Asked.Num() == 2 && Asked[1].Key == GolemScreens::Close);
	FGolemScreenModel Fixed = Model;
	Fixed.bCanClose = false;
	Screen->SetModel(Fixed);
	TestFalse(TEXT("And not one that stays (the room screen)"), Screen->RequestClose());
	TestEqual(TEXT("The rebuilt screen has its buttons again"), Screen->GetBuiltButtonCount(), Fixed.CountButtons());

	GameInstance->Shutdown();
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return true;
}

#endif
