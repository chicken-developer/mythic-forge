#include "GolemDreamTestSession.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Assets/GolemAssetManager.h"
#include "Components/GolemCombatComponent.h"
#include "Day/GolemDayActions.h"
#include "Definitions/GolemConversationDefinition.h"
#include "Onboarding/GolemOnboarding.h"
#include "Runtime/GolemDialogueComponent.h"
#include "Screens/GolemScreenModel.h"
#include "Tags/GolemGameplayTags.h"
#include "Widgets/GolemScreenWidget.h"
#include "Xenon/GolemXenonDefinition.h"

namespace GolemDreamPlaythrough
{
	template <typename DefinitionType>
	DefinitionType* ResolveForTest(const TCHAR* Type, const TCHAR* Name)
	{
		UGolemAssetManager* Manager = UGolemAssetManager::GetGolemAssetManager();
		UGolemDefinition* Definition = nullptr;
		return Manager != nullptr && Manager->ResolveDefinition(FPrimaryAssetId(Type, Name), DefinitionType::StaticClass(), Definition).IsSuccess()
			? Cast<DefinitionType>(Definition) : nullptr;
	}

	/**
	 * The first three story marks of DEV_SPEC section 16 in one real session on a new world: the
	 * opening dream (practice, one Xenon, Xeros, the fall), the guided first day (Little Princess's
	 * words, one clue, one talk, the gate) and the first night (mixed void, first tarot card), then a
	 * second launch that must not play the opening again.
	 *
	 * The time Xeros takes is shortened in memory for the run (the authored 60 and 90 seconds are
	 * checked by Golem.Dream.OnboardingAuthoredContent); the rule that spreads the falls between the
	 * two times is the same code with other numbers.
	 */
	class FOpeningDream final : public FSession
	{
	public:
		explicit FOpeningDream(FAutomationTestBase& InTest)
			: FSession(InTest, false, 2, true)
		{
			Onboarding.Reset(ResolveForTest<UGolemOnboardingDefinition>(TEXT("GolemOnboarding"), TEXT("Default")));
			if (Onboarding.IsValid())
			{
				MinBefore = Onboarding->GetXerosMinSeconds();
				MaxBefore = Onboarding->GetXerosMaxSeconds();
				// A capture needs the scene to stand still for a moment.
				XerosMin = WantsShots() ? 8.0f : 2.0f;
				XerosMax = WantsShots() ? 12.0f : 5.0f;
				Onboarding->TrySetIntro(Onboarding->GetIntroSteps(), Onboarding->GetPracticeXenonId(), Onboarding->GetXerosId(), XerosMin, XerosMax,
					Onboarding->GetProtectHealthFraction());
			}
			Add(TEXT("a new world opens inside the dream"), 20.0, [this]() { return IntroStarts(); });
			Add(TEXT("capture: the opening dream asks for a light attack"), 20.0, [this]() { return Shot(TEXT("19_intro_practice")); });
			Add(TEXT("three light attacks"), 40.0, [this]() { return Practise(GolemGameplayTags::Input_Combat_Primary, TEXT("LightAttack"), TEXT("HeavyAttack")); });
			Add(TEXT("two heavy attacks"), 40.0, [this]() { return Practise(GolemGameplayTags::Input_Combat_Heavy, TEXT("HeavyAttack"), TEXT("Dodge")); });
			Add(TEXT("two dodges"), 40.0, [this]() { return Practise(GolemGameplayTags::Input_Combat_Dodge, TEXT("Dodge"), TEXT("RestoreXenon")); });
			Add(TEXT("one Xenon with a one-colour void gets its colour back"), 40.0, [this]() { return PracticeXenon(); });
			Add(TEXT("Xeros comes and nothing reaches him"), 20.0, [this]() { return XerosComes(); });
			Add(TEXT("capture: Xeros"), 20.0, [this]()
				{
					return Shot(TEXT("20_intro_xeros"), [this]()
						{
							if (!Mode->GetEncounterXenons().IsEmpty() && IsValid(Mode->GetEncounterXenons()[0]))
							{
								// Away from the wall, so the camera is not pushed into the Golem, and looking at him.
								const FVector Xeros = Mode->GetEncounterXenons()[0]->GetActorLocation();
								const AGolemArenaVolume* Arena = AGolemArenaVolume::Find(World.Get(), Market, EGolemArenaVolumeKind::Arena, 0);
								FVector Away = Arena != nullptr ? (Arena->GetActorLocation() - Xeros).GetSafeNormal2D() : FVector::ZeroVector;
								Away = Away.IsNearlyZero() ? FVector(1.0, 0.0, 0.0) : Away;
								MoveMarsTo(Xeros + Away * 900.0);
								Face(Xeros + FVector(0.0, 0.0, 200.0));
							}
						});
				});
			Add(TEXT("the team falls between the two times, the player last"), 40.0, [this]() { return TheFall(); });
			Add(TEXT("capture: waking from the opening dream"), 20.0, [this]() { return Shot(TEXT("21_intro_result")); });
			Add(TEXT("the first morning: Little Princess tells what the dream was"), 60.0, [this]() { return FirstMorning(); });
			Add(TEXT("capture: the conversation screen"), 20.0, [this]() { return Shot(TEXT("22_dialogue_screen")); });
			Add(TEXT("capture: the same screen in Vietnamese"), 20.0, [this]()
				{
					return Shot(TEXT("22b_dialogue_screen_vi"), []() { GolemText::SetLanguage(TEXT("vi")); }, []() { GolemText::SetLanguage(TEXT("en")); });
				});
			Add(TEXT("the conversation is gone through, with an answer"), 30.0, [this]() { return WakeConversation(); });
			Add(TEXT("the guided day: first the clue, nothing else"), 60.0, [this]() { return GuidedClue(); });
			Add(TEXT("capture: the guided day points at the next step"), 20.0, [this]() { return Shot(TEXT("23_guided_day")); });
			Add(TEXT("the guided day: then the talk, a conversation everybody reads"), 60.0, [this]() { return GuidedTalk(); });
			Add(TEXT("the guided day: then the gate"), 60.0, [this]() { return GuidedGate(); });
			Add(TEXT("the first night: a mixed void in the first arena"), 60.0, [this]() { return FirstArena(); });
			Add(TEXT("capture: the mixed void of the first night"), 20.0, [this]() { return Shot(TEXT("24_first_night_mixed")); });
			Add(TEXT("the first night: the first tarot card is certain"), 60.0, [this]() { return FirstCard(); });
			Add(TEXT("the night ends and the mark is kept"), 60.0, [this]() { return NightEnds(); });
			Add(TEXT("the next launch does not play the opening again"), 40.0, [this]() { return NextLaunch(); });
		}

		virtual ~FOpeningDream() override
		{
			if (Onboarding.IsValid())
			{
				Onboarding->TrySetIntro(Onboarding->GetIntroSteps(), Onboarding->GetPracticeXenonId(), Onboarding->GetXerosId(), MinBefore, MaxBefore,
					Onboarding->GetProtectHealthFraction());
			}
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

		bool HasFlag(const FName Flag) const
		{
			return GolemDayActions::HasStoryFlag(Mode->GetWorldProgress(), Flag);
		}

		const FGolemDialogueSnapshot& Talk() const
		{
			return State()->GetDialogue()->GetSnapshot();
		}

		FName PrincessLine() const
		{
			return Mode->GetPrincess() != nullptr ? Mode->GetPrincess()->GetLineData().Key : FName();
		}

		bool IntroStarts()
		{
			if (!Onboarding.IsValid())
			{
				Fail(TEXT("GolemOnboarding:Default is missing: run GolemBootstrap -Milestone=11."));
				return false;
			}
			if (UI() == nullptr || UI()->GetHudView().Party.Num() != 3 || !State()->GetIntro().bActive)
			{
				return false;
			}
			const FGolemIntroState& Intro = State()->GetIntro();
			Test.TestTrue(TEXT("A new world opens in the opening dream: the phase Arena, marked as the intro"), Phase() == EGolemGamePhase::Arena
				&& State()->GetPhase().bIntro && State()->GetPhase().DayNumber == 1);
			Test.TestTrue(TEXT("The first step is the light attack, three times"), Intro.StepIndex == 0 && Intro.StepId == FName(TEXT("LightAttack"))
				&& Intro.Required == 3 && Intro.Done == 0 && !Intro.bXeros);
			Test.TestEqual(TEXT("No Xenon is there for the first steps"), Mode->GetEncounterXenons().Num(), 0);
			Test.TestTrue(TEXT("Nothing of the story is marked yet"), !HasFlag(UGolemOnboardingDefinition::IntroFlag)
				&& !HasFlag(UGolemOnboardingDefinition::FirstDayFlag) && !HasFlag(UGolemOnboardingDefinition::FirstNightFlag));
			Test.TestEqual(TEXT("The host says where the team is"), State()->GetNoticeLine().Key, FName(TEXT("Notice.IntroStart")));
			Test.TestEqual(TEXT("Little Princess is on the wall with them"), PrincessLine(), FName(TEXT("Princess.IntroStart")));
			Test.TestTrue(TEXT("The HUD says what to try, with the count"), UI()->GetHudView().Objective.ToString().Contains(TEXT("Light attack"))
				&& UI()->GetHudView().Objective.ToString().Contains(TEXT("0 of 3")));
			Test.TestEqual(TEXT("The banner names the dream, not a day and an arena"), UI()->GetHudView().Banner.ToString(), FString(TEXT("A DREAM")));
			Test.TestEqual(TEXT("The team is in the arena, standing"), StandingGolems(), 3);
			return true;
		}

		/** Presses one of the player's buttons, as input sends it, until the opening dream moves on to the next step. */
		bool Practise(const FGameplayTag& Input, const TCHAR* StepId, const TCHAR* NextStepId)
		{
			const FGolemIntroState& Intro = State()->GetIntro();
			if (Intro.StepId != FName(StepId))
			{
				Test.TestEqual(*FString::Printf(TEXT("After %s the next step is %s"), StepId, NextStepId), Intro.StepId, FName(NextStepId));
				Test.TestTrue(*FString::Printf(TEXT("The HUD names the step %s"), NextStepId), !UI()->GetHudView().Objective.IsEmpty());
				LastPress = 0.0;
				return true;
			}
			if (Intro.Done > DoneSeen)
			{
				UE_LOG(LogGolemDreamPlaythrough, Display, TEXT("Opening dream: %s %d of %d."), StepId, Intro.Done, Intro.Required);
			}
			DoneSeen = Intro.Done;
			const FGolemCombatSnapshot& Combat = Golem(0)->GetCombatComponent()->GetSnapshot();
			const double Now = FPlatformTime::Seconds();
			if (!Combat.bAttacking && !Combat.bDodging && Now - LastPress > 0.35)
			{
				LastPress = Now;
				// A key goes down and comes up again.
				Controller->PressAbilityInput(Input);
				Controller->RequestAbilityInput(Input, false);
				const FGolemResult& Answer = Controller->GetLastCommandResult();
				if (!Answer.IsSuccess())
				{
					UE_LOG(LogGolemDreamPlaythrough, Display, TEXT("Opening dream: the host refused %s [%s]."), StepId, *Answer.Context.ToString());
				}
			}
			else if (Now - LastNote > 3.0)
			{
				LastNote = Now;
				UE_LOG(LogGolemDreamPlaythrough, Display, TEXT("Opening dream: %s waits; attacking %d phase %d combo %d dodging %d."), StepId,
					Combat.bAttacking, Combat.AttackPhase, Combat.ComboIndex, Combat.bDodging);
			}
			return false;
		}

		bool PracticeXenon()
		{
			if (Mode->GetEncounterXenons().IsEmpty() || !IsValid(Mode->GetEncounterXenons()[0]))
			{
				return false;
			}
			AGolemXenon* Xenon = Mode->GetEncounterXenons()[0];
			if (SubStep == 0)
			{
				const TArray<UGolemColorVoidComponent*> Open = Xenon->GetVoidHost()->GetOpenVoids();
				if (Open.IsEmpty())
				{
					return false;
				}
				QuietXenons();
				Test.TestEqual(TEXT("The Xenon of the last step is the plain one"), Xenon->GetDefinitionId(), Onboarding->GetPracticeXenonId());
				Test.TestEqual(TEXT("The host announces it"), State()->GetNoticeLine().Key, FName(TEXT("Notice.IntroXenon")));
				Test.TestEqual(TEXT("Its void asks for one colour only: the mixed void is taught a night later"),
					FMath::CountBits(static_cast<uint64>(Open[0]->GetRequiredMask())), 1);
				Test.TestTrue(TEXT("The HUD explains the void"), UI()->GetHudView().Objective.ToString().Contains(TEXT("dark Xenon")));
				SubStep = 1;
				return false;
			}
			if (State()->GetIntro().StepId == FName(TEXT("RestoreXenon")))
			{
				FillEncounter();
				return false;
			}
			SubStep = 0;
			return true;
		}

		bool XerosComes()
		{
			const FGolemIntroState& Intro = State()->GetIntro();
			if (!Intro.bXeros || Mode->GetEncounterXenons().Num() != 1 || !IsValid(Mode->GetEncounterXenons()[0]))
			{
				return false;
			}
			AGolemXenon* Xeros = Mode->GetEncounterXenons()[0];
			QuietXenons();
			Test.TestEqual(TEXT("It is Xeros"), Xeros->GetDefinitionId(), Onboarding->GetXerosId());
			Test.TestTrue(TEXT("The host and Little Princess say so"), State()->GetNoticeLine().Key == FName(TEXT("Notice.IntroXeros"))
				&& PrincessLine() == FName(TEXT("Princess.IntroXeros")));
			Test.TestTrue(TEXT("The HUD says there is no way to win"), UI()->GetHudView().Objective.ToString().Contains(TEXT("XEROS")));
			Test.TestTrue(TEXT("He shows no void"), Xeros->GetVoidHost()->GetTuning().bSealed && Xeros->GetVoidHost()->GetOpenVoids().IsEmpty());
			const float HealthBefore = Xeros->GetGolemAttributeSet()->GetHealth();
			// A weapon blow, as a hit of a Golem arrives.
			UGolemAbilitySystemComponent::ApplyCombatDamage(Golem(0), Xeros, 5000.0f);
			Test.TestEqual(TEXT("A blow on his grey body takes nothing"), Xeros->GetGolemAttributeSet()->GetHealth(), HealthBefore);
			Test.TestFalse(TEXT("He cannot be restored"), Xeros->IsRestored());
			// Before the first of the two times nobody stays down, whatever hits them.
			DownEveryGolem();
			XerosSeenAt = World->GetTimeSeconds();
			bCheckedProtection = false;
			return true;
		}

		bool TheFall()
		{
			const double Seconds = World->GetTimeSeconds() - XerosSeenAt;
			if (Phase() == EGolemGamePhase::Arena)
			{
				const int32 Standing = StandingGolems();
				if (!bCheckedProtection && Seconds > 0.3 && Seconds < XerosMin - 0.5)
				{
					bCheckedProtection = true;
					Test.TestEqual(TEXT("Struck down before the first time, the Golems are on their feet again"), Standing, 3);
				}
				if (Standing < 3 && Seconds < XerosMin - 0.25)
				{
					bFellEarly = bCheckedProtection;
				}
				if (Standing > 0 && Standing < 3)
				{
					bSawOneByOne = true;
					bPlayerOutlived &= Golem(0)->GetLifeComponent()->IsAlive();
				}
				return false;
			}
			if (Phase() != EGolemGamePhase::Wake || UI()->GetOpenScreen() != EGolemDreamScreen::NightResult)
			{
				return false;
			}
			Test.TestTrue(TEXT("The protection was looked at"), bCheckedProtection);
			Test.TestFalse(TEXT("Nobody stayed down before the first time"), bFellEarly);
			Test.TestTrue(TEXT("The Golems fell one after another, the player's last"), bSawOneByOne && bPlayerOutlived);
			Test.TestTrue(*FString::Printf(TEXT("The team was down %.1f s after Xeros came: between %.0f and %.0f s"), Seconds, XerosMin, XerosMax),
				Seconds >= XerosMin - 0.3 && Seconds <= XerosMax + 1.0);
			const FGolemNightResult& Result = State()->GetLastResult();
			Test.TestTrue(TEXT("The team wakes: the result is the opening dream's, not a night's"), Result.bValid && Result.bIntro && !Result.bWon);
			Test.TestTrue(TEXT("The mark of the opening dream is recorded"), HasFlag(UGolemOnboardingDefinition::IntroFlag));
			Test.TestTrue(TEXT("It was no night of the loop: day 1, nothing paid, the market as it was"), Mode->GetWorldProgress().DayNumber == 1
				&& !Mode->GetWorldProgress().bNightInProgress && Wallet()->GetDreamCoin() == 0 && Mode->GetWorldProgress().FindDistrict(Market) != nullptr
				&& Mode->GetWorldProgress().FindDistrict(Market)->State == EGolemDistrictState::Weakened);
			Test.TestTrue(TEXT("Xeros is gone and the opening dream is over"), Mode->GetEncounterXenons().IsEmpty() && !State()->GetIntro().bActive);
			Test.TestEqual(TEXT("It was a dream: everybody wakes on their feet"), StandingGolems(), 3);
			const FGolemScreenModel Model = UI()->GetScreenWidget()->GetModel();
			Test.TestTrue(TEXT("The screen says it was a dream"), HasLine(Model, TEXT("IT WAS A DREAM")) && HasLine(Model, TEXT("first day")));
			FGolemWorldProgress SavedWorld;
			Test.TestTrue(TEXT("The mark is in the world's file"), Saves() != nullptr && Saves()->LoadWorld(SavedWorld).IsSuccess()
				&& GolemDayActions::HasStoryFlag(SavedWorld, UGolemOnboardingDefinition::IntroFlag));
			return true;
		}

		bool FirstMorning()
		{
			if (Phase() == EGolemGamePhase::Wake)
			{
				if (UI()->GetOpenScreen() == EGolemDreamScreen::NightResult)
				{
					UI()->ChooseAction(GolemScreens::Close);
				}
				return false;
			}
			if (!Talk().bActive || UI()->GetOpenScreen() != EGolemDreamScreen::Dialogue
				|| UI()->GetScreenWidget()->GetModel().ScreenId != FName(TEXT("Dialogue")))
			{
				return false;
			}
			Test.TestTrue(TEXT("It is the morning of day 1, not of day 2"), Phase() == EGolemGamePhase::Morning && State()->GetPhase().DayNumber == 1
				&& !State()->GetPhase().bIntro && Mode->GetWorldProgress().DayNumber == 1);
			Test.TestEqual(TEXT("Three free hours"), Mode->GetWorldProgress().HoursLeft, 3);
			Test.TestEqual(TEXT("The team is on its feet"), StandingGolems(), 3);
			Test.TestTrue(TEXT("Little Princess's conversation starts by itself"), Talk().ConversationId == Onboarding->GetWakeConversationId()
				&& Talk().NodeId == FName(TEXT("Wake1")));
			const FGolemScreenModel Model = UI()->GetScreenWidget()->GetModel();
			Test.TestEqual(TEXT("The screen names who speaks"), Model.Title.ToString(), FString(TEXT("Little Princess")));
			Test.TestTrue(TEXT("It shows the line from the text table"), HasLine(Model, TEXT("You are awake.")));
			Test.TestTrue(TEXT("The host has the button that goes on"), Model.FindButton(GolemScreens::DialogueNext) != nullptr && !Model.bCanClose);
			Test.TestEqual(TEXT("The day is the guided one: its first step is the clue"), State()->GetGuideStep(), EGolemGuideStep::Investigate);
			return true;
		}

		/** Chooses "go on" or an answer once per line and waits until the conversation stands at the wanted line. */
		bool GoTo(const TCHAR* NodeId, const int32 Choice = INDEX_NONE)
		{
			if (Talk().NodeId == FName(NodeId) && Talk().bActive)
			{
				AskedRevision = 0;
				return true;
			}
			if (AskedRevision != Talk().Revision && UI()->GetScreenWidget()->GetModel().ScreenId == FName(TEXT("Dialogue")))
			{
				AskedRevision = Talk().Revision;
				const bool bChosen = Choice == INDEX_NONE ? UI()->ChooseAction(GolemScreens::DialogueNext) : UI()->ChooseAction(GolemScreens::DialogueChoice, Choice);
				if (!bChosen)
				{
					AskedRevision = 0;
				}
			}
			return false;
		}

		bool WakeConversation()
		{
			switch (SubStep)
			{
			case 0:
				// While a conversation is open the posts do nothing.
				Test.TestEqual(TEXT("With the conversation open the host refuses a post"), Mode->TryInteract(Controller.Get()).Context, FName(TEXT("DialogueOpen")));
				SubStep = 1;
				return false;
			case 1:
				SubStep += GoTo(TEXT("Wake2")) ? 1 : 0;
				return false;
			case 2:
				SubStep += GoTo(TEXT("Wake3")) ? 1 : 0;
				return false;
			case 3:
			{
				const FGolemScreenModel Model = UI()->GetScreenWidget()->GetModel();
				if (Model.FindButton(GolemScreens::DialogueChoice, 0) == nullptr)
				{
					return false;
				}
				Test.TestTrue(TEXT("A line with answers shows them and no plain 'go on'"), Model.FindButton(GolemScreens::DialogueChoice, 1) != nullptr
					&& Model.FindButton(GolemScreens::DialogueNext) == nullptr && HasLine(Model, TEXT("Why us?")) && HasLine(Model, TEXT("How do we win?")));
				Test.TestFalse(TEXT("Going on without an answer is refused"), Mode->RequestAdvanceDialogue(Controller.Get(), Talk().Revision, NAME_None).IsSuccess());
				SubStep = 4;
				return false;
			}
			case 4:
				// The answers are in the order of their ids: How, Why.
				SubStep += GoTo(TEXT("WakeWhy"), 1) ? 1 : 0;
				return false;
			case 5:
				SubStep += GoTo(TEXT("Wake4")) ? 1 : 0;
				return false;
			case 6:
				if (Talk().bActive)
				{
					GoTo(TEXT("-"));
					return false;
				}
				SubStep = 7;
				return false;
			default:
				if (UI()->GetOpenScreen() != EGolemDreamScreen::None)
				{
					return false;
				}
				SubStep = 0;
				AskedRevision = 0;
				Test.TestEqual(TEXT("Listening to Little Princess costs no hour"), Mode->GetWorldProgress().HoursLeft, 3);
				return true;
			}
		}

		FName Refusal(const EGolemWorldPointKind Kind)
		{
			StandAt(Point(Kind));
			return Mode->TryInteract(Controller.Get()).Context;
		}

		bool GuidedClue()
		{
			if (Phase() == EGolemGamePhase::Morning)
			{
				// Walking away from the wake point starts the day.
				if (const AGolemWorldPoint* WakePoint = Point(EGolemWorldPointKind::WakePoint))
				{
					MoveMarsTo(WakePoint->GetActorLocation() + FVector(900.0, 0.0, 0.0));
				}
				return false;
			}
			if (Phase() != EGolemGamePhase::Day)
			{
				return false;
			}
			if (SubStep == 0)
			{
				Test.TestTrue(TEXT("The HUD names the one next step"), UI()->GetHudView().Objective.ToString().Contains(TEXT("CLUE")));
				Test.TestEqual(TEXT("The forge waits"), Refusal(EGolemWorldPointKind::Forge), FName(TEXT("GuideInvestigate")));
				Test.TestEqual(TEXT("The old Golem waits"), Refusal(EGolemWorldPointKind::StoryNpc), FName(TEXT("GuideInvestigate")));
				Test.TestEqual(TEXT("The dream gate waits"), Refusal(EGolemWorldPointKind::DreamGate), FName(TEXT("GuideInvestigate")));
				Test.TestTrue(TEXT("Nothing was spent or started by the refusals"), Mode->GetWorldProgress().HoursLeft == 3 && Phase() == EGolemGamePhase::Day);
				Test.TestTrue(TEXT("The refusal has its sentence in the text table"), GolemText::Has(TEXT("Result.GuideInvestigate")));
				StandAt(Point(EGolemWorldPointKind::CluePoint));
				SubStep = 1;
				return false;
			}
			if (SubStep == 1)
			{
				// Little Princess leads to the post and says so; she looks every few seconds.
				if (Mode->GetPrincess()->GetPointTarget() != Point(EGolemWorldPointKind::CluePoint) || PrincessLine() != FName(TEXT("Princess.Guide.Investigate")))
				{
					return false;
				}
				Controller->RequestInteract();
				SubStep = 2;
				return false;
			}
			if (Mode->GetWorldProgress().GetCluesKnown(Market) != 1)
			{
				return false;
			}
			SubStep = 0;
			Test.TestEqual(TEXT("The clue cost one hour"), Mode->GetWorldProgress().HoursLeft, 2);
			Test.TestEqual(TEXT("The next step is the talk"), State()->GetGuideStep(), EGolemGuideStep::Talk);
			return true;
		}

		bool GuidedTalk()
		{
			switch (SubStep)
			{
			case 0:
				Test.TestEqual(TEXT("The forge still waits"), Refusal(EGolemWorldPointKind::Forge), FName(TEXT("GuideTalk")));
				Test.TestEqual(TEXT("So does the gate"), Refusal(EGolemWorldPointKind::DreamGate), FName(TEXT("GuideTalk")));
				{
					// Mars stands at the gate now: its prompt says what comes first instead of offering the gate.
					FGolemDreamUIContext Context;
					Test.TestTrue(TEXT("A post that is not the next step says so in its prompt"), GolemDreamUI::MakeContext(Controller.Get(), Context)
						&& GolemDreamUI::PointPrompt(Context).ToString().Contains(TEXT("old Golem")));
				}
				Test.TestTrue(TEXT("The HUD names the talk"), UI()->GetHudView().Objective.ToString().Contains(TEXT("old Golem")));
				StandAt(Point(EGolemWorldPointKind::StoryNpc));
				SubStep = 1;
				return false;
			case 1:
				if (UI()->GetHudView().Prompt.IsEmpty())
				{
					return false;
				}
				Controller->RequestInteract();
				SubStep = 2;
				return false;
			case 2:
			{
				if (!Talk().bActive || UI()->GetScreenWidget()->GetModel().ScreenId != FName(TEXT("Dialogue")))
				{
					return false;
				}
				const FGolemScreenModel Model = UI()->GetScreenWidget()->GetModel();
				Test.TestTrue(TEXT("The talk is a conversation of its own"), Talk().ConversationId == FPrimaryAssetId(TEXT("GolemConversation"), TEXT("Story_Market_Elder"))
					&& Talk().NodeId == FName(TEXT("Elder1")));
				Test.TestEqual(TEXT("The screen names the old Golem"), Model.Title.ToString(), FString(TEXT("An old Golem of the market")));
				Test.TestTrue(TEXT("And shows his first line"), HasLine(Model, TEXT("Boro's apprentices")));
				Test.TestTrue(TEXT("The hour is not spent before the talk is heard"), Mode->GetWorldProgress().HoursLeft == 2 && !HasFlag(TEXT("Story_Market_Elder")));
				SubStep = 3;
				return false;
			}
			case 3:
				SubStep += GoTo(TEXT("Elder2")) ? 1 : 0;
				return false;
			case 4:
				SubStep += GoTo(TEXT("Elder3")) ? 1 : 0;
				return false;
			case 5:
				// Answers in the order of their ids: Dream, Help.
				SubStep += GoTo(TEXT("ElderDream"), 0) ? 1 : 0;
				return false;
			case 6:
				SubStep += GoTo(TEXT("Elder4")) ? 1 : 0;
				return false;
			case 7:
				if (Talk().bActive)
				{
					GoTo(TEXT("-"));
					return false;
				}
				SubStep = 8;
				return false;
			default:
				if (UI()->GetOpenScreen() != EGolemDreamScreen::None)
				{
					return false;
				}
				SubStep = 0;
				AskedRevision = 0;
				Test.TestTrue(TEXT("Heard to the end: the hour is spent and the piece of story is the team's"), Mode->GetWorldProgress().HoursLeft == 1
					&& HasFlag(TEXT("Story_Market_Elder")));
				Test.TestEqual(TEXT("The host says what was heard"), State()->GetNoticeLine().Key, FName(TEXT("Notice.Talk")));
				Test.TestEqual(TEXT("The next step is the gate"), State()->GetGuideStep(), EGolemGuideStep::Gate);
				return true;
			}
		}

		bool GuidedGate()
		{
			if (Phase() == EGolemGamePhase::Day)
			{
				if (SubStep == 0)
				{
					SubStep = 1;
					Test.TestEqual(TEXT("The first day is done: the forge sends the team to the gate"), Refusal(EGolemWorldPointKind::Forge), FName(TEXT("GuideGate")));
					Test.TestTrue(TEXT("The HUD names the gate"), UI()->GetHudView().Objective.ToString().Contains(TEXT("DREAM GATE")));
				}
				StandAt(Point(EGolemWorldPointKind::DreamGate));
				Controller->RequestInteract();
				return false;
			}
			if (Phase() != EGolemGamePhase::DreamHall)
			{
				return false;
			}
			SubStep = 0;
			Test.TestTrue(TEXT("At the gate the guided day is marked as done"), HasFlag(UGolemOnboardingDefinition::FirstDayFlag)
				&& !HasFlag(UGolemOnboardingDefinition::FirstNightFlag));
			Test.TestEqual(TEXT("No guide by night"), State()->GetGuideStep(), EGolemGuideStep::None);
			Test.TestEqual(TEXT("In the hall Little Princess explains books to a first-time team"), PrincessLine(), FName(TEXT("Princess.FirstHall")));
			return true;
		}

		bool FirstArena()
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
			for (AGolemXenon* Xenon : Mode->GetEncounterXenons())
			{
				if (!IsValid(Xenon) || Xenon->GetVoidHost()->GetOpenVoids().IsEmpty())
				{
					return false;
				}
			}
			Test.TestTrue(TEXT("It is a night of the loop, not the intro"), !State()->GetPhase().bIntro && State()->GetPhase().ArenaIndex == 0
				&& Mode->GetWorldProgress().bNightInProgress);
			Test.TestEqual(TEXT("The host names the mixed void"), State()->GetNoticeLine().Key, FName(TEXT("Notice.FirstMixed")));
			Test.TestEqual(TEXT("Little Princess explains it"), PrincessLine(), FName(TEXT("Princess.FirstMixed")));
			for (AGolemXenon* Xenon : Mode->GetEncounterXenons())
			{
				for (const UGolemColorVoidComponent* Void : Xenon->GetVoidHost()->GetOpenVoids())
				{
					Test.TestTrue(TEXT("Every void of the first arena asks for a mixed colour"), FMath::CountBits(static_cast<uint64>(Void->GetRequiredMask())) >= 2);
				}
			}
			return true;
		}

		int32 CardsHeld() const
		{
			int32 Cards = 0;
			for (int32 Slot = 0; Slot < 3; ++Slot)
			{
				Cards += Golem(Slot)->GetKit()->GetCards().Num();
			}
			return Cards;
		}

		bool FirstCard()
		{
			if (Phase() == EGolemGamePhase::Arena && State()->GetPhase().ArenaIndex == 0 && CardsHeld() == 0)
			{
				QuietXenons();
				FillEncounter();
				return false;
			}
			if (CardsHeld() == 0)
			{
				Fail(TEXT("The first arena of the first night ended without a tarot card."));
				return false;
			}
			Test.TestEqual(TEXT("The first arena gave exactly one card"), CardsHeld(), 1);
			Test.TestEqual(TEXT("Little Princess hands it over with her first-card line"), PrincessLine(), FName(TEXT("Princess.FirstCard")));
			return true;
		}

		bool NightEnds()
		{
			if (Phase() != EGolemGamePhase::Wake)
			{
				if ((Phase() == EGolemGamePhase::Arena || Phase() == EGolemGamePhase::Guardian) && !Mode->GetEncounterXenons().IsEmpty() && StandingGolems() == 3)
				{
					// Two falls end the night: the first is Little Princess's rescue.
					DownEveryGolem();
				}
				else if (Phase() == EGolemGamePhase::RestPoint)
				{
					StandAt(Point(EGolemWorldPointKind::ReadyGate, 1));
					Controller->RequestInteract();
				}
				return false;
			}
			const FGolemNightResult& Result = State()->GetLastResult();
			Test.TestTrue(TEXT("This result is a night's"), Result.bValid && !Result.bIntro);
			Test.TestTrue(TEXT("The first night is marked, however it ended"), HasFlag(UGolemOnboardingDefinition::FirstNightFlag));
			RestartSession();
			return true;
		}

		bool NextLaunch()
		{
			if (UI() == nullptr || UI()->GetHudView().Party.Num() != 3)
			{
				return false;
			}
			Test.TestTrue(TEXT("The second launch opens by day, not in the opening dream"), !State()->GetPhase().bIntro && !State()->GetIntro().bActive
				&& Phase() == EGolemGamePhase::Morning && Mode->GetWorldProgress().DayNumber == 2);
			Test.TestTrue(TEXT("No guide and no conversation on the second day"), State()->GetGuideStep() == EGolemGuideStep::None && !Talk().bActive);
			Test.TestTrue(TEXT("The three marks are in the world's file"), HasFlag(UGolemOnboardingDefinition::IntroFlag)
				&& HasFlag(UGolemOnboardingDefinition::FirstDayFlag) && HasFlag(UGolemOnboardingDefinition::FirstNightFlag) && HasFlag(TEXT("Story_Market_Elder")));
			return true;
		}

		TStrongObjectPtr<UGolemOnboardingDefinition> Onboarding;
		float MinBefore = 60.0f;
		float MaxBefore = 90.0f;
		float XerosMin = 2.0f;
		float XerosMax = 5.0f;
		int32 SubStep = 0;
		int32 DoneSeen = 0;
		int64 AskedRevision = 0;
		double LastPress = 0.0;
		double LastNote = 0.0;
		double XerosSeenAt = 0.0;
		bool bCheckedProtection = false;
		bool bFellEarly = false;
		bool bSawOneByOne = false;
		bool bPlayerOutlived = true;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamOpeningTest, "Golem.Dream.OpeningDreamFirstDayFirstNight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamOpeningTest::RunTest(const FString& Parameters)
{
	if (!GolemDreamPlaythrough::Prepare(*this))
	{
		return false;
	}
	AddInfo(TEXT("A real session on a new world. The player's attacks and dodges go in through the controller's input entry; the void of the practice "
		"Xenon and of the first night is filled by the test, not by aimed blows. Xeros takes the team between 2 and 5 s here instead of the authored "
		"60 and 90 s. Not checked: how the opening reads and feels to a new player, and the same marks with guests in the room."));
	AddCommand(new GolemDreamPlaythrough::FOpeningDream(*this));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamOnboardingContentTest, "Golem.Dream.OnboardingAuthoredContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamOnboardingContentTest::RunTest(const FString& Parameters)
{
	using namespace GolemDreamPlaythrough;
	const UGolemOnboardingDefinition* Onboarding = ResolveForTest<UGolemOnboardingDefinition>(TEXT("GolemOnboarding"), TEXT("Default"));
	const UGolemXenonDefinition* Xeros = ResolveForTest<UGolemXenonDefinition>(TEXT("GolemXenon"), TEXT("Xeros"));
	if (Onboarding == nullptr || Xeros == nullptr)
	{
		AddError(TEXT("GolemOnboarding:Default or GolemXenon:Xeros does not resolve: run GolemBootstrap -Milestone=11."));
		return false;
	}
	// DEV_SPEC section 16, the first three rows.
	TestTrue(TEXT("The onboarding data is valid"), Onboarding->ValidateOnboarding().IsSuccess());
	TestEqual(TEXT("The team falls no sooner than 60 s after Xeros appears"), Onboarding->GetXerosMinSeconds(), 60.0f);
	TestEqual(TEXT("And no later than 90 s"), Onboarding->GetXerosMaxSeconds(), 90.0f);
	const TArray<FGolemIntroStep>& Steps = Onboarding->GetIntroSteps();
	TestTrue(TEXT("The opening dream teaches light attack, heavy attack, dodge, then one Xenon"), Steps.Num() == 4
		&& Steps[0].StepId == FName(TEXT("LightAttack")) && Steps[1].StepId == FName(TEXT("HeavyAttack")) && Steps[2].StepId == FName(TEXT("Dodge"))
		&& Steps[3].StepId == FName(TEXT("RestoreXenon")) && Steps[3].Required == 1);
	for (const FGolemIntroStep& Step : Steps)
	{
		TestTrue(*FString::Printf(TEXT("Step %s has its sentence in the text table"), *Step.StepId.ToString()),
			GolemText::Has(FName(*(FString(TEXT("Intro.Step.")) + Step.StepId.ToString()))));
	}
	TestEqual(TEXT("The first arena of the first night always shows a mixed void"), Onboarding->GetFirstNightMixedVoidChance(), 1.0f);
	TestTrue(TEXT("And always gives the first tarot card"), Onboarding->IsCardAtFirstArena());
	TestTrue(TEXT("The practice Xenon resolves"), ResolveForTest<UGolemXenonDefinition>(TEXT("GolemXenon"), *Onboarding->GetPracticeXenonId().PrimaryAssetName.ToString()) != nullptr);
	TestEqual(TEXT("Xeros is the Xenon of the opening dream"), Onboarding->GetXerosId(), FPrimaryAssetId(TEXT("GolemXenon"), TEXT("Xeros")));
	TestTrue(TEXT("Xeros is valid and sealed: no void opens, nothing reaches his body"), Xeros->ValidateXenon().IsSuccess() && Xeros->GetVoidTuning().bSealed);

	// The two conversations of the first day: every line and every answer has its row in the text table.
	for (const TCHAR* ConversationName : { TEXT("PrincessWake"), TEXT("Story_Market_Elder") })
	{
		const UGolemConversationDefinition* Conversation = ResolveForTest<UGolemConversationDefinition>(TEXT("GolemConversation"), ConversationName);
		if (Conversation == nullptr)
		{
			AddError(FString::Printf(TEXT("GolemConversation:%s does not resolve."), ConversationName));
			continue;
		}
		TestTrue(*FString::Printf(TEXT("%s is a valid conversation"), ConversationName), Conversation->ValidateConversation().IsSuccess());
		TestTrue(*FString::Printf(TEXT("%s names its speaker in the text table"), ConversationName),
			GolemText::Has(FName(*(FString(TEXT("Speaker.")) + Conversation->NpcId.ToString()))));
		bool bHasAnswers = false;
		for (const FGolemDialogueNode& Node : Conversation->Nodes)
		{
			TestTrue(*FString::Printf(TEXT("%s.%s has its row"), ConversationName, *Node.NodeId.ToString()),
				GolemText::Has(GolemScreens::DialogueLineKey(ConversationName, Node.NodeId)));
			for (const TPair<FName, FName>& Choice : Node.Choices)
			{
				bHasAnswers = true;
				TestTrue(*FString::Printf(TEXT("%s.%s.%s has its row"), ConversationName, *Node.NodeId.ToString(), *Choice.Key.ToString()),
					GolemText::Has(GolemScreens::DialogueChoiceKey(ConversationName, Node.NodeId, Choice.Key)));
			}
		}
		TestTrue(*FString::Printf(TEXT("%s offers an answer somewhere"), ConversationName), bHasAnswers);
	}
	TestEqual(TEXT("The first morning's conversation is Little Princess's"), Onboarding->GetWakeConversationId(),
		FPrimaryAssetId(TEXT("GolemConversation"), TEXT("PrincessWake")));
	return true;
}

#endif
