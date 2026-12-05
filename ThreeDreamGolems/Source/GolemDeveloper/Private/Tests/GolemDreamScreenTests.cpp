#include "GolemDreamTestSession.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/GolemCombatComponent.h"
#include "Widgets/GolemScreenWidget.h"

namespace GolemDreamPlaythrough
{
	/**
	 * The screens of DEV_SPEC section 15 in a real session: the HUD's content, the forge and the
	 * witch Princess's shelf opened by the interact button, notebook, city map, pause, and the night
	 * result that opens by itself. The test chooses buttons the way a player does, through the screen.
	 */
	class FScreensOfTheLoop final : public FSession
	{
	public:
		explicit FScreensOfTheLoop(FAutomationTestBase& InTest)
			: FSession(InTest)
		{
			Add(TEXT("the HUD of the morning"), 20.0, [this]() { return MorningHud(); });
			Add(TEXT("the forge screen opens at the forge and raises a weapon"), 25.0, [this]() { return ForgeScreen(); });
			Add(TEXT("capture: the forge screen"), 20.0, [this]() { return Shot(TEXT("13_forge_screen")); });
			Add(TEXT("walking away closes the forge screen"), 10.0, [this]() { return ForgeCloses(); });
			Add(TEXT("notebook, city map and pause"), 15.0, [this]() { return ReadingScreens(); });
			Add(TEXT("capture: the city map"), 20.0, [this]()
				{ return Shot(TEXT("14_city_map"), [this]() { UI()->OpenScreen(EGolemDreamScreen::CityMap); }, [this]() { UI()->CloseScreen(); }); });
			Add(TEXT("capture: the pause menu"), 20.0, [this]()
				{ return Shot(TEXT("15_pause_menu"), [this]() { UI()->OpenScreen(EGolemDreamScreen::Pause); }, [this]() { UI()->CloseScreen(); }); });
			Add(TEXT("to the dream hall"), 30.0, [this]() { return ToHall(); });
			Add(TEXT("the shop screen sells a book and goes from Golem to Golem"), 30.0, [this]() { return ShopScreen(); });
			Add(TEXT("capture: the shop screen"), 20.0, [this]() { return Shot(TEXT("16_shop_screen")); });
			Add(TEXT("the HUD of the night: books, cards, the chosen slot"), 15.0, [this]() { return NightHud(); });
			Add(TEXT("in the arena: void indicator, progress, signal"), 25.0, [this]() { return ArenaHud(); });
			Add(TEXT("capture: the arena with the new HUD"), 20.0, [this]() { return Shot(TEXT("17_arena_hud")); });
			Add(TEXT("the night result opens by itself"), 40.0, [this]() { return ResultScreen(); });
			Add(TEXT("capture: the night result"), 20.0, [this]() { return Shot(TEXT("18_night_result_screen")); });
		}

	private:
		AGolemDreamUI* UI() const
		{
			return Cast<AGolemDreamUI>(Controller->GetHUD());
		}

		static bool HasLine(const FGolemScreenModel& Model, const TCHAR* Part)
		{
			return Model.ToLines().ContainsByPredicate([Part](const FString& Line) { return Line.Contains(Part); });
		}

		bool MorningHud()
		{
			if (UI() == nullptr || UI()->GetHudView().Party.Num() != 3)
			{
				return false;
			}
			const FGolemHudView& Hud = UI()->GetHudView();
			Test.TestNotNull(TEXT("The interface has its screen widget"), UI()->GetScreenWidget());
			Test.TestTrue(TEXT("The banner names the day and the phase"), Hud.Banner.ToString().Contains(TEXT("Day 1")) && Hud.Banner.ToString().Contains(TEXT("morning")));
			Test.TestFalse(TEXT("The objective says what to do"), Hud.Objective.IsEmpty());
			Test.TestTrue(TEXT("The three Golems are listed by name, the player's own marked"), Hud.Party[0].Name.ToString() == TEXT("Mars")
				&& Hud.Party[1].Name.ToString() == TEXT("Jupiter") && Hud.Party[2].Name.ToString() == TEXT("Neptune") && Hud.Party[0].bOwn && !Hud.Party[1].bOwn);
			Test.TestTrue(TEXT("Everybody is at full health and standing"), Hud.Party[0].HealthFraction > 0.99f && Hud.Party[0].State.IsEmpty());
			Test.TestTrue(TEXT("By day the free hours are shown: three"), Hud.bShowHours && Hud.HoursLeft == 3 && Hud.HoursPerDay == 3);
			Test.TestTrue(TEXT("And no books or cards"), !Hud.bNight && Hud.Books.IsEmpty() && Hud.Cards.IsEmpty());
			Test.TestEqual(TEXT("A new profile has no DreamCoin"), Hud.DreamCoin, 0);
			Test.TestFalse(TEXT("The class move is named"), Hud.ClassMoveName.IsEmpty());
			Test.TestEqual(TEXT("No screen is open"), UI()->GetOpenScreen(), EGolemDreamScreen::None);
			if (const AGolemWorldPoint* WakePoint = Point(EGolemWorldPointKind::WakePoint))
			{
				MoveMarsTo(WakePoint->GetActorLocation() + FVector(900.0, 0.0, 0.0));
			}
			return true;
		}

		bool ForgeScreen()
		{
			if (Phase() != EGolemGamePhase::Day)
			{
				return false;
			}
			switch (SubStep)
			{
			case 0:
				StandAt(Point(EGolemWorldPointKind::Forge));
				SubStep = 1;
				return false;
			case 1:
			{
				if (UI()->GetHudView().Prompt.IsEmpty())
				{
					return false;
				}
				Test.TestTrue(TEXT("At the forge the HUD says what the interact button does"), UI()->GetHudView().Prompt.ToString().Contains(TEXT("forge")));
				// The interact button, as input sends it.
				Controller->RequestInteract();
				Test.TestEqual(TEXT("It opens the forge screen instead of buying at once"), UI()->GetOpenScreen(), EGolemDreamScreen::Forge);
				Test.TestEqual(TEXT("No hour was spent by looking"), Mode->GetWorldProgress().HoursLeft, 3);
				const FGolemScreenModel Model = UI()->GetScreenWidget()->GetModel();
				const FGolemScreenElement* Upgrade = Model.FindButton(GolemScreens::UpgradeWeapon);
				Test.TestTrue(TEXT("Without DreamCoin the upgrade is shown but off"), Upgrade != nullptr && !Upgrade->bEnabled);
				Test.TestTrue(TEXT("The screen names the Golem and the tier"), HasLine(Model, TEXT("Mars's weapon")) && HasLine(Model, TEXT("Weapon tier 1")));
				Test.TestFalse(TEXT("A button that is off cannot be chosen"), UI()->ChooseAction(GolemScreens::UpgradeWeapon));
				Wallet()->Earn(300, TEXT("Test"));
				SubStep = 2;
				return false;
			}
			case 2:
			{
				// The screen follows the wallet without being opened again.
				const FGolemScreenElement* Upgrade = UI()->GetScreenWidget()->GetModel().FindButton(GolemScreens::UpgradeWeapon);
				if (Upgrade == nullptr || !Upgrade->bEnabled)
				{
					return false;
				}
				Test.TestTrue(TEXT("With DreamCoin the upgrade can be chosen"), UI()->ChooseAction(GolemScreens::UpgradeWeapon));
				SubStep = 3;
				return false;
			}
			default:
				if (PlayerState()->GetProfile()->GetProfile().GetWeaponTier(0) != 2)
				{
					return false;
				}
				SubStep = 0;
				Test.TestEqual(TEXT("The host spent one free hour"), Mode->GetWorldProgress().HoursLeft, 2);
				Test.TestTrue(TEXT("The wallet paid"), Wallet()->GetDreamCoin() < 300);
				Test.TestEqual(TEXT("The screen is still open"), UI()->GetOpenScreen(), EGolemDreamScreen::Forge);
				return true;
			}
		}

		bool ForgeCloses()
		{
			if (SubStep == 0)
			{
				if (!HasLine(UI()->GetScreenWidget()->GetModel(), TEXT("Weapon tier 2")))
				{
					return false;
				}
				const AGolemWorldPoint* Forge = Point(EGolemWorldPointKind::Forge);
				MoveMarsTo(Forge->GetActorLocation() + FVector(0.0, -900.0, 0.0));
				SubStep = 1;
				return false;
			}
			if (UI()->GetOpenScreen() != EGolemDreamScreen::None)
			{
				return false;
			}
			SubStep = 0;
			return true;
		}

		bool ReadingScreens()
		{
			Controller->ToggleScreen(TEXT("Notebook"));
			Test.TestEqual(TEXT("The notebook key opens the notebook"), UI()->GetOpenScreen(), EGolemDreamScreen::Notebook);
			Test.TestTrue(TEXT("It starts with today's clues"), UI()->GetScreenWidget()->GetModel().Title.ToString().Contains(TEXT("NOTEBOOK")));
			Controller->ToggleScreen(TEXT("Notebook"));
			Test.TestEqual(TEXT("The same key closes it"), UI()->GetOpenScreen(), EGolemDreamScreen::None);
			Controller->ToggleScreen(TEXT("CityMap"));
			const FGolemScreenModel Map = UI()->GetScreenWidget()->GetModel();
			Test.TestTrue(TEXT("The city map lists the market with its state and Little Princess's hint"), UI()->GetOpenScreen() == EGolemDreamScreen::CityMap
				&& HasLine(Map, TEXT("Market: Weakened")) && HasLine(Map, TEXT("Little Princess suggests")));
			Test.TestTrue(TEXT("Its close button closes it"), UI()->ChooseAction(GolemScreens::Close) && UI()->GetOpenScreen() == EGolemDreamScreen::None);
			Controller->ToggleScreen(TEXT("Pause"));
			const FGolemScreenModel Pause = UI()->GetScreenWidget()->GetModel();
			Test.TestTrue(TEXT("The menu has the way out of the room and the language"), UI()->GetOpenScreen() == EGolemDreamScreen::Pause
				&& Pause.FindButton(GolemScreens::LeaveRoom) != nullptr && Pause.FindButton(GolemScreens::ToggleLanguage) != nullptr);
			Test.TestTrue(TEXT("From the menu the notebook is one step"), UI()->ChooseAction(GolemScreens::OpenNotebook)
				&& UI()->GetOpenScreen() == EGolemDreamScreen::Notebook);
			UI()->CloseScreen();
			return true;
		}

		bool ToHall()
		{
			if (Phase() == EGolemGamePhase::Day)
			{
				StandAt(Point(EGolemWorldPointKind::DreamGate));
				Controller->RequestInteract();
				return false;
			}
			if (Phase() != EGolemGamePhase::DreamHall)
			{
				return false;
			}
			Test.TestEqual(TEXT("At the gate the interact button asked the host: no screen opened"), UI()->GetOpenScreen(), EGolemDreamScreen::None);
			return true;
		}

		bool ShopScreen()
		{
			switch (SubStep)
			{
			case 0:
				StandAt(Point(EGolemWorldPointKind::WitchShop, 0));
				SubStep = 1;
				return false;
			case 1:
			{
				if (UI()->GetHudView().Prompt.IsEmpty())
				{
					return false;
				}
				Controller->RequestInteract();
				Test.TestEqual(TEXT("At the shelf the interact button opens the shop screen"), UI()->GetOpenScreen(), EGolemDreamScreen::Shop);
				const FGolemScreenModel Model = UI()->GetScreenWidget()->GetModel();
				Test.TestEqual(TEXT("Six books are on the shelf"), ShelfRows(Model), 6);
				Test.TestTrue(TEXT("Mars is buying, with the free book in the bag"), HasLine(Model, TEXT("Mars is buying")) && HasLine(Model, TEXT("In the bag: 1 of 4")));
				Test.TestNotNull(TEXT("A single player can go on to the next Golem"), Model.FindButton(GolemScreens::NextGolem));
				CoinsBefore = Wallet()->GetDreamCoin();
				Test.TestTrue(TEXT("The first book can be chosen"), UI()->ChooseAction(GolemScreens::BuyBook, 0));
				SubStep = 2;
				return false;
			}
			case 2:
			{
				if (Golem(0)->GetKit()->GetBooks().Num() != 2)
				{
					return false;
				}
				const FGolemScreenElement* Row = UI()->GetScreenWidget()->GetModel().FindButton(GolemScreens::BuyBook, 0);
				if (Row == nullptr || Row->bEnabled)
				{
					return false;
				}
				Test.TestTrue(TEXT("The host sold it: the wallet paid and the row is marked sold"), Wallet()->GetDreamCoin() < CoinsBefore
					&& Row->Text.ToString().Contains(TEXT("sold")));
				Test.TestTrue(TEXT("The bag on the screen has two books"), HasLine(UI()->GetScreenWidget()->GetModel(), TEXT("In the bag: 2 of 4")));
				Test.TestTrue(TEXT("On to the next Golem"), UI()->ChooseAction(GolemScreens::NextGolem));
				SubStep = 3;
				return false;
			}
			case 3:
				if (Mode->GetPartyState()->GetControlledSlot(Controller.Get()) != 1 || !HasLine(UI()->GetScreenWidget()->GetModel(), TEXT("Jupiter is buying")))
				{
					return false;
				}
				Test.TestEqual(TEXT("The screen stays open and shows Jupiter's shelf"), ShelfRows(UI()->GetScreenWidget()->GetModel()), 6);
				Test.TestTrue(TEXT("Jupiter's own bag: only the free book"), HasLine(UI()->GetScreenWidget()->GetModel(), TEXT("In the bag: 1 of 4")));
				// Twice more goes round the team, back to Mars.
				UI()->ChooseAction(GolemScreens::NextGolem);
				SubStep = 4;
				return false;
			case 4:
				if (Mode->GetPartyState()->GetControlledSlot(Controller.Get()) != 2)
				{
					return false;
				}
				UI()->ChooseAction(GolemScreens::NextGolem);
				SubStep = 5;
				return false;
			default:
				if (Mode->GetPartyState()->GetControlledSlot(Controller.Get()) != 0 || !HasLine(UI()->GetScreenWidget()->GetModel(), TEXT("Mars is buying")))
				{
					return false;
				}
				SubStep = 0;
				return true;
			}
		}

		bool NightHud()
		{
			if (SubStep == 0)
			{
				UI()->CloseScreen();
				const FGolemHudView& Hud = UI()->GetHudView();
				if (!Hud.bNight || Hud.Books.Num() != 4)
				{
					return false;
				}
				Test.TestTrue(TEXT("Four book slots: two filled, each with its key"), !Hud.Books[0].Label.IsEmpty() && !Hud.Books[1].Label.IsEmpty()
					&& Hud.Books[2].Label.IsEmpty() && Hud.Books[0].Key.ToString() == TEXT("F1"));
				Test.TestTrue(TEXT("Three tarot slots, empty so far"), Hud.Cards.Num() == 3 && Hud.Cards[0].Label.IsEmpty());
				Test.TestTrue(TEXT("The first slot is the chosen one"), Hud.Books[0].bSelected && UI()->GetSelectedItem() == 0);
				Test.TestFalse(TEXT("By night there are no free hours on the HUD"), Hud.bShowHours);
				// The gamepad's way to an item: step to a slot, then use it. Slot 3 is empty, so the host refuses.
				UI()->StepSelectedItem(1);
				UI()->StepSelectedItem(1);
				Test.TestEqual(TEXT("Two steps on is the third slot"), UI()->GetSelectedItem(), 2);
				UI()->StepSelectedItem(-3);
				Test.TestEqual(TEXT("Stepping back goes round to the last tarot slot"), UI()->GetSelectedItem(), GolemDreamUI::ItemSlots - 1);
				UI()->UseSelectedItem();
				SubStep = 1;
				return false;
			}
			if (UI()->GetHudView().Feedback.IsEmpty())
			{
				return false;
			}
			SubStep = 0;
			Test.TestTrue(TEXT("The chosen slot is marked on the HUD"), UI()->GetHudView().Cards.Num() >= 3 && UI()->GetHudView().Cards[2].bSelected);
			return true;
		}

		bool ArenaHud()
		{
			if (Phase() == EGolemGamePhase::DreamHall)
			{
				StandAt(Point(EGolemWorldPointKind::ReadyGate, 0));
				Controller->RequestInteract();
				return false;
			}
			if (Phase() != EGolemGamePhase::Arena || Mode->GetEncounterXenons().IsEmpty())
			{
				return false;
			}
			QuietXenons();
			AGolemXenon* Xenon = Mode->GetEncounterXenons()[0];
			const TArray<UGolemColorVoidComponent*> Open = Xenon->GetVoidHost()->GetOpenVoids();
			if (Open.IsEmpty() || !UI()->GetHudView().Banner.ToString().Contains(TEXT("arena 1")))
			{
				return false;
			}
			UGolemColorVoidComponent* Void = Open[0];
			const double Now = Void->GetHostTimeSeconds();
			FGolemVoidIndicatorView Indicator = GolemDreamUI::BuildVoidIndicator(Void, Now);
			Test.TestTrue(TEXT("An open void shows the colour it needs and every symbol as missing"), Indicator.State == EGolemVoidIndicator::Open
				&& Indicator.RequiredMask == Void->GetRequiredMask() && Indicator.MissingMask == Void->GetRequiredMask() && !Indicator.bSignalled);
			Test.TestTrue(TEXT("The objective counts restored Xenons, not health"), UI()->GetHudView().Objective.ToString().Contains(TEXT("0 / 1")));
			Test.TestTrue(TEXT("The player signals this void"), Controller->ApplySignal(Void).IsSuccess());
			Indicator = GolemDreamUI::BuildVoidIndicator(Void, Void->GetHostTimeSeconds());
			Test.TestTrue(TEXT("The indicator carries the signal"), Indicator.bSignalled);
			FGolemDreamUIContext Context;
			GolemDreamUI::MakeContext(Controller.Get(), Context);
			const FGolemHudView Hud = GolemDreamUI::BuildHud(Context, 0, FGolemResult::Success(), 0.0);
			Test.TestTrue(TEXT("The HUD carries the signal with the symbols still needed"), Hud.bSignal && !Hud.SignalSymbols.IsEmpty());
			// A wrong colour locks the void: the indicator turns to its lock with a clock.
			for (const EGolemElement Element : { EGolemElement::Earth, EGolemElement::Sky, EGolemElement::Sea })
			{
				if ((Void->GetRequiredMask() & GolemElements::Mask(Element)) == 0)
				{
					Void->ApplyElement(Element, 0.0f, GolemOf(Element));
					break;
				}
			}
			Indicator = GolemDreamUI::BuildVoidIndicator(Void, Void->GetHostTimeSeconds());
			Test.TestTrue(TEXT("A wrong colour shows as a lock with time running"), Indicator.State == EGolemVoidIndicator::Dulled && Indicator.TimeFraction > 0.5f);
			return true;
		}

		bool ResultScreen()
		{
			if (Phase() == EGolemGamePhase::Arena)
			{
				if (StandingGolems() == 3)
				{
					// Two falls end the night: the first is Little Princess's rescue.
					DownEveryGolem();
				}
				return false;
			}
			if (Phase() != EGolemGamePhase::Wake || UI()->GetOpenScreen() != EGolemDreamScreen::NightResult)
			{
				return false;
			}
			const FGolemScreenModel Model = UI()->GetScreenWidget()->GetModel();
			Test.TestTrue(TEXT("At Wake the result of the night is on the screen by itself"), Model.Title.ToString().Contains(TEXT("LOST")));
			Test.TestTrue(TEXT("With DreamCoin and the district"), HasLine(Model, TEXT("DreamCoin for each Golem")) && HasLine(Model, TEXT("Market")));
			Test.TestTrue(TEXT("It can be closed"), UI()->ChooseAction(GolemScreens::Close) && UI()->GetOpenScreen() == EGolemDreamScreen::None);
			return !WantsShots() || (UI()->OpenScreen(EGolemDreamScreen::NightResult), true);
		}

		int32 SubStep = 0;
		int32 CoinsBefore = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamScreensTest, "Golem.Dream.ScreensOfTheLoop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamScreensTest::RunTest(const FString& Parameters)
{
	if (!GolemDreamPlaythrough::Prepare(*this))
	{
		return false;
	}
	AddInfo(TEXT("A real session; buttons are chosen through the screen widget's own entry, the interact button and the screen keys through "
		"the controller's. Not checked here: that mouse, keyboard and gamepad reach those entries on a real screen, and how the screens look."));
	AddCommand(new GolemDreamPlaythrough::FScreensOfTheLoop(*this));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamControlsTest, "Golem.Dream.EveryActionHasKeyboardAndGamepad",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamControlsTest::RunTest(const FString& Parameters)
{
	// DEV_SPEC section 15: gamepad and keyboard with mouse from the start, for every action.
	const TArray<FGolemDreamControl>& Controls = GolemDreamInput::Controls();
	TestTrue(TEXT("The loop has its controls listed"), Controls.Num() >= 20);
	TSet<FName> Ids;
	TMap<FKey, FName> GamepadUse;
	bool bItemUseOnPad = false;
	for (const FGolemDreamControl& Control : Controls)
	{
		const FString Id = Control.ActionId.ToString();
		TestFalse(*FString::Printf(TEXT("%s is listed once"), *Id), Ids.Contains(Control.ActionId));
		Ids.Add(Control.ActionId);
		TestTrue(*FString::Printf(TEXT("%s has a key or mouse button"), *Id), Control.Desktop.Num() > 0);
		for (const FKey& Key : Control.Desktop)
		{
			TestFalse(*FString::Printf(TEXT("%s: %s is not a gamepad key"), *Id, *Key.ToString()), Key.IsGamepadKey());
		}
		for (const FKey& Key : Control.Gamepad)
		{
			TestTrue(*FString::Printf(TEXT("%s: %s is a gamepad key"), *Id, *Key.ToString()), Key.IsGamepadKey());
			TestFalse(*FString::Printf(TEXT("%s: %s is used by one action only"), *Id, *Key.ToString()), GamepadUse.Contains(Key));
			GamepadUse.Add(Key, Control.ActionId);
		}
		// Books and cards have a key each; a gamepad reaches the same slots by stepping and using.
		const bool bDirectSlot = Id.StartsWith(TEXT("UseBook")) || Id.StartsWith(TEXT("UseCard"));
		TestTrue(*FString::Printf(TEXT("%s can be done on a gamepad"), *Id), bDirectSlot || Control.Gamepad.Num() > 0);
		bItemUseOnPad |= Control.ActionId == TEXT("ItemUse") && Control.Gamepad.Num() > 0;
		TestTrue(*FString::Printf(TEXT("%s has a name in the text table"), *Id), GolemText::Has(FName(*(FString(TEXT("Control.")) + Id))));
	}
	TestTrue(TEXT("The gamepad's way to a book or card slot exists"), bItemUseOnPad && Ids.Contains(TEXT("ItemPrevious")) && Ids.Contains(TEXT("ItemNext")));
	for (const TCHAR* Needed : { TEXT("LightAttack"), TEXT("HeavyAttack"), TEXT("Dodge"), TEXT("ClassMove"), TEXT("Signal"), TEXT("Revive"),
		TEXT("Interact"), TEXT("Notebook"), TEXT("CityMap"), TEXT("Pause") })
	{
		TestTrue(*FString::Printf(TEXT("%s is among the controls"), Needed), Ids.Contains(Needed));
	}
	return true;
}

#endif
