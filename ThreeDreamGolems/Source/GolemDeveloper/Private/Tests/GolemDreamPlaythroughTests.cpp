#include "GolemDreamTestSession.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Definitions/GolemConversationDefinition.h"
#include "Runtime/GolemDialogueComponent.h"

namespace GolemDreamPlaythrough
{
	/** A won night from waking to waking, then the forge and the shelf on the second day. */
	class FWonNight final : public FSession
	{
	public:
		explicit FWonNight(FAutomationTestBase& InTest)
			: FSession(InTest)
		{
			// The capture steps do nothing unless the run asks for captures (-GolemDreamShots=<directory>).
			Add(TEXT("capture: morning at the wake point"), 20.0, [this]()
				{ return Shot(TEXT("01_morning"), [this]() { FaceKind(EGolemWorldPointKind::StoryNpc); }); });
			Add(TEXT("morning of day 1"), 20.0, [this]() { return Morning(); });
			Add(TEXT("day starts when the player leaves the wake point"), 10.0, [this]() { return Phase() == EGolemGamePhase::Day; });
			Add(TEXT("capture: the day and its free hours"), 20.0, [this]()
				{ return Shot(TEXT("02_day_free_hours"), [this]() { FaceKind(EGolemWorldPointKind::Forge); }); });
			Add(TEXT("a clue through the interact request"), 10.0, [this]() { return Clue(); });
			Add(TEXT("capture: a clue was found"), 20.0, [this]()
				{ return Shot(TEXT("03_clue_found"), [this]() { FaceKind(EGolemWorldPointKind::StoryNpc); }); });
			Add(TEXT("talk, and a forge visit without DreamCoin"), 10.0, [this]() { return TalkAndForge(); });
			Add(TEXT("capture: standing at the forge"), 20.0, [this]()
				{ return Shot(TEXT("04_at_the_forge"), [this]() { StandNear(EGolemWorldPointKind::Forge); }); });
			Add(TEXT("the host opens the dream gate"), 15.0, [this]() { return Gate(); });
			Add(TEXT("capture: the dream hall"), 20.0, [this]()
				{ return Shot(TEXT("05_dream_hall"), [this]() { FaceKind(EGolemWorldPointKind::WitchShop); }); });
			Add(TEXT("dream hall: free books, the shelf, ready"), 15.0, [this]() { return Hall(); });
			Add(TEXT("arena 1 starts sealed and its Xenon wakes"), 15.0, [this]() { return ArenaStarts(0, 1); });
			Add(TEXT("capture: the first arena"), 20.0, [this]()
				{ return Shot(TEXT("06_arena_1"), [this]() { FaceXenon(); }); });
			Add(TEXT("arena 1 is cleared"), 40.0, [this]() { return ArenaCleared(0); });
			Add(TEXT("arena 2 starts"), 15.0, [this]() { return ArenaStarts(1, 2); });
			Add(TEXT("arena 2 is cleared"), 50.0, [this]() { return ArenaCleared(1); });
			Add(TEXT("arena 3 starts"), 15.0, [this]() { return ArenaStarts(2, 1); });
			Add(TEXT("capture: the third arena and its mixed void"), 20.0, [this]()
				{ return Shot(TEXT("07_arena_3_mixed_void"), [this]() { FaceXenon(); }); });
			Add(TEXT("arena 3 is cleared and a card drops"), 50.0, [this]() { return ArenaCleared(2); });
			Add(TEXT("capture: the rest point"), 20.0, [this]()
				{ return Shot(TEXT("08_rest_point"), [this]() { FaceKind(EGolemWorldPointKind::WitchShop, 1); }); });
			Add(TEXT("rest point: health, second shelf, ready"), 15.0, [this]() { return Rest(); });
			Add(TEXT("the guardian opens its voids with its own first attack"), 45.0, [this]() { return GuardianFirstMove(); });
			Add(TEXT("capture: the guardian with open voids"), 20.0, [this]()
				{ return Shot(TEXT("09_guardian_open_voids"), [this]() { FaceXenon(); }); });
			Add(TEXT("four voids, then the white core"), 60.0, [this]() { return GuardianRestored(); });
			Add(TEXT("capture: the result of the night"), 20.0, [this]() { return Shot(TEXT("10_night_result")); });
			Add(TEXT("wake: result, DreamCoin, district, notebook, saves"), 10.0, [this]() { return Wake(); });
			Add(TEXT("morning of day 2 with a new guardian"), 50.0, [this]() { return SecondMorning(); });
			Add(TEXT("the forge raises a weapon tier"), 10.0, [this]() { return Forge(); });
			Add(TEXT("capture: the notebook"), 20.0, [this]()
				{
					return Shot(TEXT("11_notebook"), [this]() { Controller->ToggleScreen(TEXT("Notebook")); }, [this]() { Controller->ToggleScreen(TEXT("Notebook")); });
				});
			Add(TEXT("a book bought at the shelf on the second night"), 30.0, [this]() { return SecondNightShelf(); });
			Add(TEXT("capture: the shelf with a sold book"), 20.0, [this]() { return Shot(TEXT("12_shelf_with_a_sold_book")); });
		}

	private:
		void FaceKind(const EGolemWorldPointKind Kind, const int32 Occurrence = 0)
		{
			if (const AGolemWorldPoint* Where = Point(Kind, Occurrence))
			{
				Face(Where->GetActorLocation());
			}
		}

		/** A few steps in front of a post, looking at it. */
		void StandNear(const EGolemWorldPointKind Kind)
		{
			if (const AGolemWorldPoint* Where = Point(Kind))
			{
				MoveMarsTo(Where->GetActorLocation() - FVector(0.0, 150.0, 0.0));
				Face(Where->GetActorLocation());
			}
		}

		void FaceXenon()
		{
			if (!Mode->GetEncounterXenons().IsEmpty() && IsValid(Mode->GetEncounterXenons()[0]))
			{
				Face(Mode->GetEncounterXenons()[0]->GetActorLocation());
			}
		}

		bool Morning()
		{
			const FGolemWorldProgress& Progress = Mode->GetWorldProgress();
			Test.TestEqual(TEXT("A new world opens on Morning"), Phase(), EGolemGamePhase::Morning);
			Test.TestEqual(TEXT("Day 1"), State()->GetPhase().DayNumber, 1);
			Test.TestEqual(TEXT("Three free hours"), Progress.HoursLeft, 3);
			Test.TestTrue(TEXT("The market starts Weakened"), Progress.FindDistrict(Market) != nullptr
				&& Progress.FindDistrict(Market)->State == EGolemDistrictState::Weakened);
			const AGolemDistrictActor* District = AGolemDistrictActor::Find(World.Get(), Market);
			Test.TestTrue(TEXT("The district's colour goes to 60%"), District != nullptr
				&& FMath::IsNearlyEqual(District->GetTargetSaturation(), 0.6f, 0.001f));
			const FGolemGuardianPlan* Plan = Progress.FindGuardian(Market);
			Test.TestNotNull(TEXT("Today's guardian is generated in the morning"), Plan);
			if (Plan != nullptr)
			{
				FirstGuardian = *Plan;
			}
			Test.TestEqual(TEXT("Little Princess suggests the market"), State()->GetNight().SuggestedDistrict, Market);
			Test.TestTrue(TEXT("Little Princess is there and says so"), Mode->GetPrincess() != nullptr && !Mode->GetPrincess()->GetLine().IsEmpty());
			Test.TestTrue(TEXT("The host's state replicates the world"), State()->GetWorldProgress().HoursLeft == 3);
			Test.TestEqual(TEXT("Mars has his tier-1 health"), Golem(0)->GetGolemAttributeSet()->GetMaxHealth(), 140.0f);
			Test.TestEqual(TEXT("A new profile has no DreamCoin"), Wallet()->GetDreamCoin(), 0);
			Test.TestTrue(TEXT("The loop's interface is the widget one"), Cast<AGolemDreamUI>(Controller->GetHUD()) != nullptr);
			Test.TestEqual(TEXT("No Xenon exists by day"), Mode->GetEncounterXenons().Num(), 0);
			Test.TestTrue(TEXT("While the room forms after the host opened it, a player may enter"), JoinAnswer().IsEmpty());
			const AGolemWorldPoint* WakePoint = Point(EGolemWorldPointKind::WakePoint);
			if (WakePoint != nullptr)
			{
				MoveMarsTo(WakePoint->GetActorLocation() + FVector(900.0, 0.0, 0.0));
			}
			return true;
		}

		bool Clue()
		{
			if (!bRequested)
			{
				bRequested = true;
				StandAt(Point(EGolemWorldPointKind::CluePoint));
				// The same request the F key sends.
				Controller->RequestInteract();
			}
			if (Mode->GetWorldProgress().GetCluesKnown(Market) != 1)
			{
				return false;
			}
			bRequested = false;
			Test.TestEqual(TEXT("A clue costs one hour"), Mode->GetWorldProgress().HoursLeft, 2);
			Test.TestTrue(TEXT("By day a player may enter the room"), JoinAnswer().IsEmpty());
			Test.TestTrue(TEXT("The first clue is the colour set"), Mode->GetWorldProgress().KnowsPart(Market, EGolemCluePart::ColorSet)
				&& !Mode->GetWorldProgress().KnowsPart(Market, EGolemCluePart::WeakLayout));
			Test.TestTrue(TEXT("Everybody is told what was found"), State()->GetNotice().ToString().Contains(TEXT("CLUE")));
			Test.TestEqual(TEXT("The replicated state has the hour too"), State()->GetWorldProgress().HoursLeft, 2);
			return true;
		}

		bool TalkAndForge()
		{
			StandAt(Point(EGolemWorldPointKind::StoryNpc));
			Test.TestTrue(TEXT("Talking works"), Mode->TryInteract(Controller.Get()).IsSuccess());
			// A talk is a conversation: its hour is spent and its story recorded when the host has gone through it.
			const UGolemDialogueComponent* Dialogue = State()->GetDialogue();
			Test.TestTrue(TEXT("The talk opens the old Golem's conversation and spends nothing yet"), Dialogue->GetSnapshot().bActive
				&& Mode->GetWorldProgress().HoursLeft == 2 && !Mode->GetWorldProgress().StoryFlags.Contains(TEXT("Story_Market_Elder")));
			for (int32 Line = 0; Line < 16 && Dialogue->GetSnapshot().bActive; ++Line)
			{
				const UGolemConversationDefinition* Conversation = Cast<UGolemConversationDefinition>(
					FSoftObjectPath(TEXT("/Game/Golem/Definitions/Dream/Conversations/DA_Golem_Conversation_Story_Market_Elder.DA_Golem_Conversation_Story_Market_Elder")).TryLoad());
				const FGolemDialogueNode* Node = Conversation != nullptr ? Conversation->FindNode(Dialogue->GetSnapshot().NodeId) : nullptr;
				FName Answer;
				if (Node != nullptr && !Node->Choices.IsEmpty())
				{
					TArray<FName> Answers;
					Node->Choices.GetKeys(Answers);
					Answers.Sort(FNameLexicalLess());
					Answer = Answers[0];
				}
				if (!Mode->RequestAdvanceDialogue(Controller.Get(), Dialogue->GetSnapshot().Revision, Answer).IsSuccess())
				{
					break;
				}
			}
			Test.TestFalse(TEXT("The conversation was heard to its end"), Dialogue->GetSnapshot().bActive);
			Test.TestTrue(TEXT("The story flag is set"), Mode->GetWorldProgress().StoryFlags.Contains(TEXT("Story_Market_Elder")));
			Test.TestEqual(TEXT("Talking costs one hour"), Mode->GetWorldProgress().HoursLeft, 1);
			Test.TestEqual(TEXT("The same story is not told twice"), Mode->TryInteract(Controller.Get()).Error, EGolemError::DuplicateId);
			StandAt(Point(EGolemWorldPointKind::Forge));
			Test.TestEqual(TEXT("Without DreamCoin the forge refuses"), Mode->TryInteract(Controller.Get()).Error, EGolemError::InsufficientResources);
			Test.TestEqual(TEXT("A refused upgrade costs no hour"), Mode->GetWorldProgress().HoursLeft, 1);
			Test.TestEqual(TEXT("And leaves the weapon at tier 1"), Wallet()->GetProfile().GetWeaponTier(0), 1);
			MoveMarsTo(FVector(2500.0, -2500.0, 0.0));
			Test.TestEqual(TEXT("Away from every post there is nothing to use"), Mode->TryInteract(Controller.Get()).Error, EGolemError::OutOfRange);
			return true;
		}

		bool Gate()
		{
			if (Phase() == EGolemGamePhase::Day)
			{
				StandAt(Point(EGolemWorldPointKind::DreamGate));
				Test.TestTrue(TEXT("The host calls the team to the gate"), Mode->TryInteract(Controller.Get()).IsSuccess());
				Test.TestEqual(TEXT("The phase is DreamGate"), Phase(), EGolemGamePhase::DreamGate);
				Test.TestTrue(TEXT("The night counts as in progress from here"), Mode->GetWorldProgress().bNightInProgress);
				Test.TestTrue(TEXT("The night seed is sent"), State()->GetPhase().NightSeed != 0);
				Test.TestTrue(TEXT("At the dream gate the room is closed"), JoinAnswer().Contains(TEXT("GolemPhaseClosed")));
				const TArray<int32>& Volumes = State()->GetNight().ArenaVolumes;
				Test.TestTrue(TEXT("Three different arena volumes of five are chosen"), Volumes.Num() == 3 && Volumes[0] != Volumes[1]
					&& Volumes[0] != Volumes[2] && Volumes[1] != Volumes[2] && Volumes[0] >= 0 && Volumes[0] < 5);
				FGolemWorldProgress Saved;
				Test.TestTrue(TEXT("The flag is on disk at once"), Saves() != nullptr && Saves()->LoadWorld(Saved).IsSuccess() && Saved.bNightInProgress);
				return false;
			}
			// The player's Golem stands in the circle, so the gate opens without waiting for its 20 s.
			return Phase() == EGolemGamePhase::DreamHall;
		}

		bool Hall()
		{
			for (int32 Slot = 0; Slot < 3; ++Slot)
			{
				const UGolemDreamKitComponent* Kit = Golem(Slot)->GetKit();
				Test.TestEqual(TEXT("Every Golem got one free book"), Kit->GetBooks().Num(), 1);
				Test.TestEqual(TEXT("Every Golem has a shelf of six"), Kit->GetShopOffer().Num(), 6);
			}
			Test.TestTrue(TEXT("The gate was passed: 15 DreamCoin are earned"), Mode->GetWorldProgress().NightEarnings.bGatePassed);
			Test.TestTrue(TEXT("In the dream hall a player may enter the room"), JoinAnswer().IsEmpty());
			Test.TestTrue(TEXT("The team stands in the dream hall"), Point(EGolemWorldPointKind::DreamHall) != nullptr
				&& Point(EGolemWorldPointKind::DreamHall)->IsInRange(Golem(1)->GetActorLocation()));
			Test.TestEqual(TEXT("Away from the shelf nothing can be bought"), Mode->RequestBuyBook(Controller.Get(), 0).Error, EGolemError::OutOfRange);
			StandAt(Point(EGolemWorldPointKind::WitchShop, 0));
			Test.TestEqual(TEXT("With no DreamCoin the shelf refuses"), Mode->RequestBuyBook(Controller.Get(), 0).Error, EGolemError::InsufficientResources);
			Test.TestEqual(TEXT("The shelf screen lists six books"), ShelfRows(ShopModelOf(Controller.Get())), 6);
			Test.TestEqual(TEXT("The ready post is not the shelf"), Mode->TryInteract(Controller.Get()).Error, EGolemError::InvalidState);
			StandAt(Point(EGolemWorldPointKind::ReadyGate, 0));
			Test.TestTrue(TEXT("The host confirms ready"), Mode->TryInteract(Controller.Get()).IsSuccess());
			Test.TestEqual(TEXT("The first arena starts"), Phase(), EGolemGamePhase::Arena);
			return true;
		}

		bool ArenaStarts(const int32 Ordinal, const int32 ExpectedXenons)
		{
			if (Phase() != EGolemGamePhase::Arena || State()->GetPhase().ArenaIndex != Ordinal || Mode->GetEncounterXenons().Num() != ExpectedXenons)
			{
				return false;
			}
			const AGolemArenaVolume* Volume = Mode->GetEncounterVolume();
			if (!bRequested)
			{
				bRequested = true;
				Test.TestTrue(TEXT("The arena is the one the seed chose"), Volume != nullptr && State()->GetNight().ArenaVolumes.IsValidIndex(Ordinal)
					&& Volume->GetVolumeIndex() == State()->GetNight().ArenaVolumes[Ordinal]);
				Test.TestTrue(TEXT("The barrier of night is up"), Volume != nullptr && Volume->IsSealed());
				Test.TestTrue(TEXT("Nobody enters the room in the middle of an arena"), JoinAnswer().Contains(TEXT("GolemPhaseClosed")));
				Test.TestTrue(TEXT("The team is inside"), Volume != nullptr && Volume->ContainsLocation(Golem(0)->GetActorLocation())
					&& Volume->ContainsLocation(Golem(2)->GetActorLocation()));
				for (const AGolemXenon* Xenon : Mode->GetEncounterXenons())
				{
					Test.TestTrue(TEXT("The Xenons are inside"), Volume != nullptr && Volume->ContainsLocation(Xenon->GetActorLocation()));
				}
				if (Ordinal == 2)
				{
					// Until elites exist the third arena holds a Shield whose voids are all mixed.
					const TArray<UGolemColorVoidComponent*> Open = Mode->GetEncounterXenons()[0]->GetVoidHost()->GetOpenVoids();
					Test.TestTrue(TEXT("The elite stand-in asks for a mixed colour"), Open.Num() == 1
						&& GolemElements::Count(Open[0]->GetRequiredMask()) == 2);
				}
			}
			// Xenons fight from the moment the arena starts, and not before: by day none existed.
			for (const AGolemXenon* Xenon : Mode->GetEncounterXenons())
			{
				if (Xenon->GetBrain()->GetAction() == EGolemXenonAction::Idle)
				{
					return false;
				}
			}
			bRequested = false;
			QuietXenons();
			return true;
		}

		bool ArenaCleared(const int32 Ordinal)
		{
			if (Phase() == EGolemGamePhase::Arena && State()->GetPhase().ArenaIndex == Ordinal)
			{
				if (FillEncounter() && !bRequested && Mode->GetWorldProgress().NightEarnings.ArenasCleared == Ordinal + 1)
				{
					bRequested = true;
					Test.TestTrue(TEXT("The barrier opens when every Xenon is restored"),
						Mode->GetEncounterVolume() != nullptr && !Mode->GetEncounterVolume()->IsSealed());
					FGolemWorldProgress Saved;
					Test.TestTrue(TEXT("The arena is saved with what was earned"), Saves() != nullptr && Saves()->LoadWorld(Saved).IsSuccess()
						&& Saved.NightEarnings.ArenasCleared == Ordinal + 1 && Saved.bNightInProgress);
					if (Ordinal == 2)
					{
						int32 Cards = 0;
						for (int32 Slot = 0; Slot < 3; ++Slot)
						{
							Cards += Golem(Slot)->GetKit()->GetCards().Num();
						}
						Test.TestTrue(TEXT("The elite stand-in always drops a tarot card"), Cards >= 1);
					}
				}
				return false;
			}
			bRequested = false;
			return true;
		}

		bool Rest()
		{
			Test.TestEqual(TEXT("After the third arena comes the rest point"), Phase(), EGolemGamePhase::RestPoint);
			Test.TestTrue(TEXT("At the rest point a player may enter the room"), JoinAnswer().IsEmpty());
			Test.TestEqual(TEXT("Three arenas are counted"), State()->GetPhase().ArenasCleared, 3);
			Test.TestEqual(TEXT("The arena's Xenons are gone"), Mode->GetEncounterXenons().Num(), 0);
			for (int32 Slot = 0; Slot < 3; ++Slot)
			{
				const UGolemAttributeSet* Attributes = Golem(Slot)->GetGolemAttributeSet();
				Test.TestTrue(TEXT("Everybody stands with at least half health"), Golem(Slot)->GetLifeComponent()->IsAlive()
					&& Attributes->GetHealth() >= Attributes->GetMaxHealth() * 0.5f - 0.01f);
				Test.TestEqual(TEXT("A new shelf of six"), Golem(Slot)->GetKit()->GetShopOffer().Num(), 6);
			}
			StandAt(Point(EGolemWorldPointKind::ReadyGate, 1));
			Test.TestTrue(TEXT("The host confirms ready for the guardian"), Mode->TryInteract(Controller.Get()).IsSuccess());
			Test.TestEqual(TEXT("The guardian fight starts"), Phase(), EGolemGamePhase::Guardian);
			return true;
		}

		bool GuardianFirstMove()
		{
			AGolemXenon* Guardian = Mode->GetGuardian();
			if (Guardian == nullptr)
			{
				Fail(TEXT("No guardian was placed."));
				return false;
			}
			if (!bRequested)
			{
				bRequested = true;
				Test.TestTrue(TEXT("It is a guardian"), Guardian->IsGuardian());
				Test.TestTrue(TEXT("Nobody enters the room during the guardian fight"), JoinAnswer().Contains(TEXT("GolemPhaseClosed")));
				Test.TestTrue(TEXT("Its place is sealed"), Mode->GetEncounterVolume() != nullptr && Mode->GetEncounterVolume()->IsSealed()
					&& Mode->GetEncounterVolume()->GetKind() == EGolemArenaVolumeKind::Guardian);
				Test.TestEqual(TEXT("Before its first attack no void is open"), Guardian->GetVoidHost()->GetOpenVoids().Num(), 0);
				Test.TestFalse(TEXT("One clue was not enough to mark its voids"), Guardian->GetVoidHost()->AreHiddenVoidsMarked());
				Test.TestEqual(TEXT("It fights with two moves"), Guardian->GetBrain()->GetBehavior().Moves.Num(), 2);
			}
			// The guardian walks up and attacks by itself; its own attack opens the first voids.
			if (Guardian->GetBrain()->GetStrikeCount() < 1)
			{
				return false;
			}
			bRequested = false;
			Test.TestEqual(TEXT("Its attack opened two voids"), Guardian->GetVoidHost()->GetOpenVoids().Num(), 2);
			const FGolemGuardianPlan* Plan = Mode->GetWorldProgress().FindGuardian(Market);
			const FGolemGuardianWords Words = Plan != nullptr ? GolemDreamText::DescribeGuardian(*Plan) : FGolemGuardianWords();
			Test.TestTrue(TEXT("Their colours are the set of today's guardian"), Plan != nullptr && Words.Colors.StartsWith(
				GolemDreamText::ColorName(Guardian->GetVoidHost()->GetOpenVoids()[0]->GetRequiredMask())));
			QuietXenons();
			return true;
		}

		bool GuardianRestored()
		{
			AGolemXenon* Guardian = Mode->GetGuardian();
			if (Phase() == EGolemGamePhase::Guardian && Guardian != nullptr)
			{
				UGolemVoidHostComponent* Host = Guardian->GetVoidHost();
				if (!Host->IsRestored() && !Host->IsStaggered() && Host->GetOpenVoids().IsEmpty())
				{
					// The test stands in for the guardian's further attacks: each one opens its voids again.
					// That the attack itself does so was just seen; the timing rules have their own tests.
					Host->NotifyMoveFinished(World->GetTimeSeconds());
				}
				if (Host->IsWhiteCoreRevealed() && !bSawCore)
				{
					bSawCore = true;
					Test.TestEqual(TEXT("Four ordinary voids were filled before the white core"), Host->GetFilledCount(), 4);
				}
				FillEncounter();
				return false;
			}
			Test.TestTrue(TEXT("The white core came out"), bSawCore);
			return Phase() == EGolemGamePhase::Wake;
		}

		bool Wake()
		{
			const FGolemNightResult& Result = State()->GetLastResult();
			Test.TestTrue(TEXT("The night is won"), Result.bValid && Result.bWon && !Result.bInterrupted);
			Test.TestEqual(TEXT("Three arenas"), Result.ArenasCleared, 3);
			Test.TestEqual(TEXT("106 DreamCoin for each Golem"), Result.CoinsPerGolem, 106);
			Test.TestEqual(TEXT("The host gets all three shares: his own and the two AI Golems'"), Wallet()->GetDreamCoin(), 318);
			Test.TestTrue(TEXT("The market is one step better"), Result.StateBefore == EGolemDistrictState::Weakened
				&& Result.StateAfter == EGolemDistrictState::Normal && Result.bFirstWin);
			const AGolemDistrictActor* District = AGolemDistrictActor::Find(World.Get(), Market);
			Test.TestTrue(TEXT("Its colour goes to 100%"), District != nullptr && FMath::IsNearlyEqual(District->GetTargetSaturation(), 1.0f, 0.001f));
			Test.TestTrue(TEXT("The guardian has its notebook page"), Result.bGuardianMet && PlayerState()->GetNotebook().Pages.Num() == 1
				&& PlayerState()->GetNotebook().Pages[0].bDefeated && PlayerState()->GetNotebook().Pages[0].PartsKnown == 1);
			Test.TestEqual(TEXT("The result screen has its lines"), GolemDreamViews::NightResultLines(Result).Num(), 5);
			for (int32 Slot = 0; Slot < 3; ++Slot)
			{
				Test.TestTrue(TEXT("Books and cards are gone on waking"), Golem(Slot)->GetKit()->GetBooks().IsEmpty()
					&& Golem(Slot)->GetKit()->GetCards().IsEmpty());
			}
			Test.TestEqual(TEXT("The guardian is gone"), Mode->GetEncounterXenons().Num(), 0);
			FGolemWorldProgress SavedWorld;
			FGolemPlayerSaveData SavedPlayer;
			Test.TestTrue(TEXT("WorldSave: night over, district Normal"), Saves() != nullptr && Saves()->LoadWorld(SavedWorld).IsSuccess()
				&& !SavedWorld.bNightInProgress && SavedWorld.FindDistrict(Market) != nullptr
				&& SavedWorld.FindDistrict(Market)->State == EGolemDistrictState::Normal && SavedWorld.FindDistrict(Market)->ClearedDifficulty == 1);
			Test.TestTrue(TEXT("PlayerSave: DreamCoin and the notebook page"), Saves() != nullptr && Saves()->LoadPlayer(SavedPlayer).IsSuccess()
				&& SavedPlayer.Profile.Wallet.DreamCoin == 318 && SavedPlayer.Notebook.Pages.Num() == 1);
			return true;
		}

		bool SecondMorning()
		{
			if (Phase() != EGolemGamePhase::Morning)
			{
				return false;
			}
			const FGolemWorldProgress& Progress = Mode->GetWorldProgress();
			Test.TestEqual(TEXT("Day 2"), Progress.DayNumber, 2);
			Test.TestEqual(TEXT("Three hours again"), Progress.HoursLeft, 3);
			Test.TestEqual(TEXT("Yesterday's clues are void"), Progress.GetCluesKnown(Market), 0);
			const FGolemGuardianPlan* Plan = Progress.FindGuardian(Market);
			Test.TestTrue(TEXT("The guardian of day 2 is another one"), Plan != nullptr && Plan->DayNumber == 2 && !Plan->SameCombination(FirstGuardian));
			Test.TestEqual(TEXT("Mars is at full health"), Golem(0)->GetGolemAttributeSet()->GetHealth(), 140.0f);
			const AGolemWorldPoint* WakePoint = Point(EGolemWorldPointKind::WakePoint);
			Test.TestTrue(TEXT("The team woke at the wake point"), WakePoint != nullptr && WakePoint->IsInRange(Golem(0)->GetActorLocation()));
			if (WakePoint != nullptr)
			{
				MoveMarsTo(WakePoint->GetActorLocation() + FVector(900.0, 0.0, 0.0));
			}
			return true;
		}

		bool Forge()
		{
			if (Phase() != EGolemGamePhase::Day)
			{
				return false;
			}
			StandAt(Point(EGolemWorldPointKind::Forge));
			Test.TestTrue(TEXT("With DreamCoin the forge works"), Mode->TryInteract(Controller.Get()).IsSuccess());
			Test.TestEqual(TEXT("Tier 2 costs 80"), Wallet()->GetDreamCoin(), 238);
			Test.TestEqual(TEXT("Mars's hammer is tier 2"), Wallet()->GetProfile().GetWeaponTier(0), 2);
			Test.TestEqual(TEXT("Jupiter's bow is still tier 1"), Wallet()->GetProfile().GetWeaponTier(1), 1);
			Test.TestEqual(TEXT("The forge costs one hour"), Mode->GetWorldProgress().HoursLeft, 2);
			Test.TestTrue(TEXT("Tier 2: 110% Power"), FMath::IsNearlyEqual(Golem(0)->GetGolemAttributeSet()->GetPower(), 13.2f, 0.01f));
			Test.TestTrue(TEXT("Tier 2: 108% health"), FMath::IsNearlyEqual(Golem(0)->GetGolemAttributeSet()->GetMaxHealth(), 151.2f, 0.01f));
			FGolemPlayerSaveData SavedPlayer;
			Test.TestTrue(TEXT("The purchase is saved at once"), Saves() != nullptr && Saves()->LoadPlayer(SavedPlayer).IsSuccess()
				&& SavedPlayer.Profile.Wallet.DreamCoin == 238 && SavedPlayer.Profile.GetWeaponTier(0) == 2);
			return true;
		}

		bool SecondNightShelf()
		{
			if (Phase() == EGolemGamePhase::Day)
			{
				StandAt(Point(EGolemWorldPointKind::DreamGate));
				Mode->TryInteract(Controller.Get());
				return false;
			}
			if (Phase() != EGolemGamePhase::DreamHall)
			{
				return false;
			}
			StandAt(Point(EGolemWorldPointKind::WitchShop, 0));
			Test.TestTrue(TEXT("A tier-1 book is bought"), Mode->RequestBuyBook(Controller.Get(), 0).IsSuccess());
			Test.TestEqual(TEXT("For 10 DreamCoin"), Wallet()->GetDreamCoin(), 228);
			Test.TestEqual(TEXT("Mars carries the free book and the bought one"), Golem(0)->GetKit()->GetBooks().Num(), 2);
			Test.TestEqual(TEXT("The same place on the shelf is sold"), Mode->RequestBuyBook(Controller.Get(), 0).Error, EGolemError::Conflict);
			const FGolemScreenModel ShelfNow = ShopModelOf(Controller.Get());
			const FGolemScreenElement* SoldRow = ShelfNow.FindButton(GolemScreens::BuyBook, 0);
			Test.TestTrue(TEXT("The shelf screen shows it as sold, and it cannot be chosen again"), SoldRow != nullptr && !SoldRow->bEnabled
				&& SoldRow->Text.ToString().Contains(TEXT("sold")));
			return true;
		}

		FGolemGuardianPlan FirstGuardian;
		bool bRequested = false;
		bool bSawCore = false;
	};

	/** A night cut short by closing the game, then a night lost by falling twice. */
	class FLostNights final : public FSession
	{
	public:
		explicit FLostNights(FAutomationTestBase& InTest)
			: FSession(InTest)
		{
			Add(TEXT("straight to the first arena"), 30.0, [this]() { return ToArena(1); });
			Add(TEXT("arena 1 cleared, then the game is closed"), 40.0, [this]() { return ClearThenClose(); });
			Add(TEXT("next launch opens on Wake with a lost night"), 15.0, [this]() { return Resumed(); });
			Add(TEXT("day 2 to the first arena"), 70.0, [this]() { return ToArena(2); });
			Add(TEXT("first fall: Little Princess pulls the team up"), 15.0, [this]() { return FirstFall(); });
			Add(TEXT("second fall: the night is lost"), 15.0, [this]() { return SecondFall(); });
		}

	private:
		bool ToArena(const int32 Day)
		{
			if (State()->GetPhase().DayNumber != Day)
			{
				return false;
			}
			switch (Phase())
			{
			case EGolemGamePhase::Morning:
				if (const AGolemWorldPoint* WakePoint = Point(EGolemWorldPointKind::WakePoint))
				{
					MoveMarsTo(WakePoint->GetActorLocation() + FVector(900.0, 0.0, 0.0));
				}
				return false;
			case EGolemGamePhase::Day:
				StandAt(Point(EGolemWorldPointKind::DreamGate));
				Mode->TryInteract(Controller.Get());
				return false;
			case EGolemGamePhase::DreamHall:
				StandAt(Point(EGolemWorldPointKind::ReadyGate, 0));
				Mode->TryInteract(Controller.Get());
				return false;
			case EGolemGamePhase::Arena:
				if (Mode->GetEncounterXenons().IsEmpty())
				{
					return false;
				}
				QuietXenons();
				return true;
			default:
				return false;
			}
		}

		bool ClearThenClose()
		{
			if (!FillEncounter() || Mode->GetWorldProgress().NightEarnings.ArenasCleared != 1)
			{
				return false;
			}
			Test.TestTrue(TEXT("The night is still in progress"), Mode->GetWorldProgress().bNightInProgress);
			// Closing the game here: nothing but the two save files survives.
			RestartSession();
			return true;
		}

		bool Resumed()
		{
			const FGolemNightResult& Result = State()->GetLastResult();
			Test.TestEqual(TEXT("The next launch opens on Wake"), Phase(), EGolemGamePhase::Wake);
			Test.TestTrue(TEXT("The cut night counts as lost"), Result.bValid && !Result.bWon && Result.bInterrupted);
			Test.TestEqual(TEXT("Gate and one arena: 22 DreamCoin each"), Result.CoinsPerGolem, 22);
			Test.TestEqual(TEXT("Paid to the host for all three Golems"), Wallet()->GetDreamCoin(), 66);
			Test.TestTrue(TEXT("The market is one step worse"), Result.StateBefore == EGolemDistrictState::Weakened
				&& Result.StateAfter == EGolemDistrictState::Critical);
			Test.TestFalse(TEXT("The flag is cleared"), Mode->GetWorldProgress().bNightInProgress);
			Test.TestEqual(TEXT("It is still day 1"), State()->GetPhase().DayNumber, 1);
			Test.TestFalse(TEXT("No guardian was met"), Result.bGuardianMet);
			Test.TestTrue(TEXT("The result screen names the reason"), GolemDreamViews::NightResultLines(Result).Num() > 0
				&& GolemDreamViews::NightResultLines(Result)[0].ToString().Contains(TEXT("closed")));
			FGolemWorldProgress Saved;
			Test.TestTrue(TEXT("The save no longer says a night is running"), Saves() != nullptr && Saves()->LoadWorld(Saved).IsSuccess()
				&& !Saved.bNightInProgress && Saved.FindDistrict(Market) != nullptr && Saved.FindDistrict(Market)->State == EGolemDistrictState::Critical);
			return true;
		}

		bool FirstFall()
		{
			if (!bRequested)
			{
				bRequested = true;
				Test.TestEqual(TEXT("No rescue was used yet"), Mode->GetWipeTracker().RescuesUsed, 0);
				DownEveryGolem();
				Test.TestEqual(TEXT("All three Golems are down"), StandingGolems(), 0);
				return false;
			}
			if (StandingGolems() != 3)
			{
				return false;
			}
			bRequested = false;
			Test.TestEqual(TEXT("That was the night's one rescue"), Mode->GetWipeTracker().RescuesUsed, 1);
			Test.TestEqual(TEXT("The night goes on"), Phase(), EGolemGamePhase::Arena);
			for (int32 Slot = 0; Slot < 3; ++Slot)
			{
				const UGolemAttributeSet* Attributes = Golem(Slot)->GetGolemAttributeSet();
				Test.TestTrue(TEXT("Everybody is up with half health"),
					FMath::IsNearlyEqual(Attributes->GetHealth(), Attributes->GetMaxHealth() * 0.5f, 0.5f));
			}
			Test.TestTrue(TEXT("The Xenon is stunned by the rescue"), !Mode->GetEncounterXenons().IsEmpty()
				&& Mode->GetEncounterXenons()[0]->GetVoidHost()->IsStaggered());
			Test.TestTrue(TEXT("Little Princess says what she did"), Mode->GetPrincess() != nullptr && !Mode->GetPrincess()->GetLine().IsEmpty());
			return true;
		}

		bool SecondFall()
		{
			if (!bRequested)
			{
				bRequested = true;
				DownEveryGolem();
				return false;
			}
			if (Phase() != EGolemGamePhase::Wake)
			{
				return false;
			}
			const FGolemNightResult& Result = State()->GetLastResult();
			Test.TestTrue(TEXT("The second fall loses the night"), Result.bValid && !Result.bWon && !Result.bInterrupted);
			Test.TestEqual(TEXT("Lost in the first arena: 15 DreamCoin each"), Result.CoinsPerGolem, 15);
			Test.TestEqual(TEXT("66 from the cut night plus 45"), Wallet()->GetDreamCoin(), 111);
			Test.TestTrue(TEXT("A district is never lost for good: it stays Critical"), Result.StateBefore == EGolemDistrictState::Critical
				&& Result.StateAfter == EGolemDistrictState::Critical);
			Test.TestEqual(TEXT("The guardian was not met: no notebook page"), PlayerState()->GetNotebook().Pages.Num(), 0);
			Test.TestEqual(TEXT("The arena's Xenons are gone"), Mode->GetEncounterXenons().Num(), 0);
			const AGolemDistrictActor* District = AGolemDistrictActor::Find(World.Get(), Market);
			Test.TestTrue(TEXT("The market's colour is at 25%"), District != nullptr && FMath::IsNearlyEqual(District->GetTargetSaturation(), 0.25f, 0.001f));
			return true;
		}

		bool bRequested = false;
	};

	/** Host and one guest in the same process: what the host decides has to arrive in the guest's world. */
	class FTwoPlayers final : public FSession
	{
	public:
		explicit FTwoPlayers(FAutomationTestBase& InTest)
			: FSession(InTest, true)
		{
			Add(TEXT("the guest receives the phase"), 20.0, [this]() { return GuestSeesDay(); });
			Add(TEXT("the guest receives hours and clues"), 15.0, [this]() { return GuestSeesClue(); });
			Add(TEXT("the guest receives the night and its own kit"), 30.0, [this]() { return GuestSeesHall(); });
			Add(TEXT("a guest's request is answered by the host"), 15.0, [this]() { return GuestIsRefused(); });
			Add(TEXT("the guest receives its wallet"), 15.0, [this]() { return GuestSeesWallet(); });
			Add(TEXT("the guest sees the sealed arena and its Xenon"), 20.0, [this]() { return GuestSeesArena(); });
		}

	private:
		const AGolemDreamGameState* GuestState() const
		{
			return ClientWorld.IsValid() ? ClientWorld->GetGameState<AGolemDreamGameState>() : nullptr;
		}

		/** The guest's Golem as the host knows it. */
		AGolemDreamCharacter* GuestGolemOnHost() const
		{
			for (const FGolemRosterEntry& Entry : Mode->GetPartyState()->GetRoster())
			{
				if (Entry.OwnerKind == EGolemControllerOwner::Human && Entry.Golem->GetController() != Controller.Get())
				{
					return Cast<AGolemDreamCharacter>(Entry.Golem);
				}
			}
			return nullptr;
		}

		void MoveHumansTo(const FVector& Location)
		{
			MoveMarsTo(Location);
			if (AGolemDreamCharacter* Guest = GuestGolemOnHost())
			{
				Guest->GetCharacterMovement()->StopMovementImmediately();
				Guest->SetActorLocation(FVector(Location.X + 150.0, Location.Y, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}

		bool GuestSeesDay()
		{
			if (GuestState() == nullptr || GuestGolemOnHost() == nullptr)
			{
				return false;
			}
			if (Phase() == EGolemGamePhase::Morning)
			{
				if (const AGolemWorldPoint* WakePoint = Point(EGolemWorldPointKind::WakePoint))
				{
					MoveMarsTo(WakePoint->GetActorLocation() + FVector(900.0, 0.0, 0.0));
				}
				return false;
			}
			if (GuestState()->GetPhase().Phase != EGolemGamePhase::Day)
			{
				return false;
			}
			Test.TestEqual(TEXT("Host and guest are in the same revision of the phase"), GuestState()->GetPhase().Revision, State()->GetPhase().Revision);
			Test.TestEqual(TEXT("The guest knows the day"), GuestState()->GetPhase().DayNumber, 1);
			Test.TestEqual(TEXT("The guest sees the district's state"), GuestState()->GetWorldProgress().Districts.Num(), 1);
			Test.TestEqual(TEXT("The guest got the morning's hint"), GuestState()->GetNight().SuggestedDistrict, Market);
			Test.TestTrue(TEXT("Two humans are in the room"), Mode->GetPartyState()->GetHumanCount() == 2);
			return true;
		}

		bool GuestSeesClue()
		{
			if (!bRequested)
			{
				bRequested = true;
				StandAt(Point(EGolemWorldPointKind::CluePoint));
				Test.TestTrue(TEXT("The host investigates"), Mode->TryInteract(Controller.Get()).IsSuccess());
			}
			if (GuestState()->GetWorldProgress().HoursLeft != 2 || GuestState()->GetWorldProgress().GetCluesKnown(Market) != 1)
			{
				return false;
			}
			bRequested = false;
			Test.TestTrue(TEXT("The guest reads what was found"), GuestState()->GetNotice().ToString().Contains(TEXT("CLUE")));
			// The hour came out of the one pool the team shares, and only the host may call the team to the gate.
			AGolemDreamCharacter* Guest = GuestGolemOnHost();
			const AGolemWorldPoint* Gate = Point(EGolemWorldPointKind::DreamGate);
			APlayerController* GuestOnHost = Guest != nullptr ? Cast<APlayerController>(Guest->GetController()) : nullptr;
			if (Guest != nullptr && Gate != nullptr && GuestOnHost != nullptr)
			{
				Guest->SetActorLocation(Gate->GetActorLocation() + FVector(0.0, 0.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
				Test.TestEqual(TEXT("A guest cannot open the dream gate"), Mode->TryInteract(GuestOnHost).Error, EGolemError::NotOwned);
			}
			return true;
		}

		bool GuestSeesHall()
		{
			const AGolemWorldPoint* Gate = Point(EGolemWorldPointKind::DreamGate);
			if (Phase() == EGolemGamePhase::Day && Gate != nullptr)
			{
				MoveHumansTo(Gate->GetActorLocation());
				Mode->TryInteract(Controller.Get());
				return false;
			}
			const AGolemDreamCharacter* GuestGolem = ClientController.IsValid() ? Cast<AGolemDreamCharacter>(ClientController->GetPawn()) : nullptr;
			if (Phase() != EGolemGamePhase::DreamHall || GuestState()->GetPhase().Phase != EGolemGamePhase::DreamHall || GuestGolem == nullptr
				|| GuestGolem->GetKit()->GetBooks().Num() != 1 || GuestGolem->GetKit()->GetShopOffer().Num() != 6
				|| GuestState()->GetNight().ArenaVolumes.Num() != 3)
			{
				return false;
			}
			Test.TestEqual(TEXT("The night seed arrived"), GuestState()->GetPhase().NightSeed, State()->GetPhase().NightSeed);
			Test.TestTrue(TEXT("The guest knows tonight's arenas"), GuestState()->GetNight().ArenaVolumes == State()->GetNight().ArenaVolumes);
			Test.TestTrue(TEXT("The guest's own Golem shows its free book and its shelf"),
				GuestGolem->GetKit()->GetBooks() == GuestGolemOnHost()->GetKit()->GetBooks()
				&& GuestGolem->GetKit()->GetShopOffer() == GuestGolemOnHost()->GetKit()->GetShopOffer());
			Test.TestEqual(TEXT("The guest's screen lists the shelf"), ShelfRows(ShopModelOf(ClientController.Get())), 6);
			Test.TestTrue(TEXT("Little Princess exists in the guest's world and has spoken"), GuestState()->GetPrincess() != nullptr
				&& !GuestState()->GetPrincess()->GetLine().IsEmpty());
			return true;
		}

		bool GuestIsRefused()
		{
			if (!bRequested)
			{
				bRequested = true;
				// Sent from the guest's machine: the host checks place and wallet and answers.
				ClientController->RequestBuyBook(0);
				return false;
			}
			if (ClientController->GetLastDreamResult().Context.IsNone())
			{
				return false;
			}
			bRequested = false;
			Test.TestEqual(TEXT("The host refuses a purchase away from the shelf"), ClientController->GetLastDreamResult().Error, EGolemError::OutOfRange);
			Test.TestEqual(TEXT("And the guest's bag is unchanged on the host"), GuestGolemOnHost()->GetKit()->GetBooks().Num(), 1);
			return true;
		}

		bool GuestSeesWallet()
		{
			const AGolemDreamPlayerState* GuestProfile = ClientController->GetPlayerState<AGolemDreamPlayerState>();
			APlayerController* GuestOnHost = GuestGolemOnHost() != nullptr ? Cast<APlayerController>(GuestGolemOnHost()->GetController()) : nullptr;
			AGolemDreamPlayerState* GuestStateOnHost = GuestOnHost != nullptr ? GuestOnHost->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
			if (GuestProfile == nullptr || GuestStateOnHost == nullptr)
			{
				return false;
			}
			if (!bRequested)
			{
				bRequested = true;
				GuestStateOnHost->GetProfile()->Earn(22, TEXT("Test"));
			}
			if (GuestProfile->GetProfile()->GetDreamCoin() != 22)
			{
				return false;
			}
			bRequested = false;
			Test.TestEqual(TEXT("The host's own wallet is another one"), Wallet()->GetDreamCoin(), 0);
			return true;
		}

		bool GuestSeesArena()
		{
			if (Phase() == EGolemGamePhase::DreamHall)
			{
				StandAt(Point(EGolemWorldPointKind::ReadyGate, 0));
				Mode->TryInteract(Controller.Get());
				return false;
			}
			if (Phase() != EGolemGamePhase::Arena || Mode->GetEncounterVolume() == nullptr || GuestState()->GetPhase().Phase != EGolemGamePhase::Arena)
			{
				return false;
			}
			QuietXenons();
			const AGolemArenaVolume* GuestVolume = AGolemArenaVolume::Find(ClientWorld.Get(), Market, EGolemArenaVolumeKind::Arena,
				Mode->GetEncounterVolume()->GetVolumeIndex());
			int32 GuestXenons = 0;
			for (TActorIterator<AGolemXenon> It(ClientWorld.Get()); It; ++It)
			{
				++GuestXenons;
			}
			if (GuestVolume == nullptr || !GuestVolume->IsSealed() || GuestXenons != Mode->GetEncounterXenons().Num())
			{
				return false;
			}
			Test.TestEqual(TEXT("The guest knows which arena of the night it is"), GuestState()->GetPhase().ArenaIndex, 0);
			return true;
		}

		bool bRequested = false;
	};
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamWonNightTest, "Golem.Dream.DayNightPlaythrough",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamWonNightTest::RunTest(const FString& Parameters)
{
	if (!GolemDreamPlaythrough::Prepare(*this))
	{
		return false;
	}
	AddInfo(TEXT("A real PIE session on the host with its own save files. The test walks the player's Golem from post to post and "
		"places the colours the voids ask for; phases, timers, Xenons, the guardian's first attack, DreamCoin, district state and "
		"saving are the game's own. It does not judge whether the loop is fun or readable: that needs people."));
	AddCommand(new GolemDreamPlaythrough::FWonNight(*this));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamLostNightsTest, "Golem.Dream.InterruptedNightAndSecondFall",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamLostNightsTest::RunTest(const FString& Parameters)
{
	if (!GolemDreamPlaythrough::Prepare(*this))
	{
		return false;
	}
	AddInfo(TEXT("Two PIE sessions on the same save files: the first is ended in the middle of a night, the second must open on Wake."));
	AddCommand(new GolemDreamPlaythrough::FLostNights(*this));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamTwoPlayersTest, "Golem.Dream.ListenServerGuestReceivesTheLoop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamTwoPlayersTest::RunTest(const FString& Parameters)
{
	if (!GolemDreamPlaythrough::Prepare(*this))
	{
		return false;
	}
	AddInfo(TEXT("A host and one guest in one editor process, no added latency. Not checked: two machines, Steam, a guest's own save file."));
	AddCommand(new GolemDreamPlaythrough::FTwoPlayers(*this));
	return true;
}

#endif
