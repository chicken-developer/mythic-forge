#include "GolemDreamTestSession.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "GameFramework/PlayerState.h"
#include "IPAddress.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/GolemCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tags/GolemGameplayTags.h"
#include "Session/GolemSessionSubsystem.h"

namespace GolemDreamPlaythrough
{
	/**
	 * A host and one guest in one editor process. The guest brings a file of its own, plays into the
	 * night, leaves in the first arena, comes back at the rest point and stays to the end.
	 */
	class FGuestLeavesAndReturns final : public FSession
	{
	public:
		explicit FGuestLeavesAndReturns(FAutomationTestBase& InTest)
			: FSession(InTest, true)
		{
			// The guest's own file, as it would lie on the guest's machine: 40 DreamCoin, Jupiter's weapon at tier 2,
			// 22 DreamCoin still owed from a night left earlier, and the market's first-win reward already taken.
			UGolemPlayerSave* Save = NewObject<UGolemPlayerSave>();
			Save->Data.Profile.Wallet.DreamCoin = 40;
			Save->Data.Profile.WeaponTiers = { 1, 2, 1 };
			Save->Data.PendingNight.NightKey = TEXT("an-earlier-night");
			Save->Data.PendingNight.Coins = 22;
			GolemSaveRules::TryClaimStoneReward(Save->Data, Market, 1);
			Test.TestTrue(TEXT("The guest's file is on disk before the session"), UGameplayStatics::SaveGameToSlot(Save, GuestFile(), 0));

			Add(TEXT("the guest's own file reaches the host"), 25.0, [this]() { return FileArrives(); });
			Add(TEXT("the host's save moments write the guest's file on the guest's side"), 25.0, [this]() { return DaySaveReachesGuest(); });
			Add(TEXT("the night starts and the guest's file names it"), 40.0, [this]() { return NightIsPending(); });
			Add(TEXT("the guest leaves in the first arena"), 30.0, [this]() { return GuestLeaves(); });
			Add(TEXT("the host plays on to the rest point"), 120.0, [this]() { return ToRestPoint(); });
			Add(TEXT("the guest comes back at the rest point"), 40.0, [this]() { return GuestReturns(); });
			Add(TEXT("the night is won and everybody is paid once"), 90.0, [this]() { return NightWon(); });
		}

	private:
		FString GuestFile() const
		{
			return GuestSlot(1) + TEXT("_PlayerSave");
		}

		/** The guest's file as it is on disk right now. */
		bool LoadGuestFile(FGolemPlayerSaveData& OutData) const
		{
			const UGolemPlayerSave* Save = Cast<UGolemPlayerSave>(UGameplayStatics::LoadGameFromSlot(GuestFile(), 0));
			if (Save == nullptr)
			{
				return false;
			}
			OutData = Save->Data;
			return true;
		}

		/** The guest's controller as the host knows it. */
		APlayerController* GuestOnHost() const
		{
			for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->IsValid() && !(*It)->IsLocalController())
				{
					return It->Get();
				}
			}
			return nullptr;
		}

		AGolemDreamPlayerState* GuestStateOnHost() const
		{
			const APlayerController* Guest = GuestOnHost();
			return Guest != nullptr ? Guest->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
		}

		/** Finds the guest's world again: it is another one after the guest left and came back. */
		bool FindGuest()
		{
			ClientWorld.Reset();
			ClientController.Reset();
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* Candidate = Context.World();
				if (Context.WorldType == EWorldType::PIE && Candidate != nullptr && Candidate != World.Get() && Candidate->GetNetMode() == NM_Client)
				{
					ClientWorld = Candidate;
					ClientController = Cast<AGolemDreamPlayerController>(Candidate->GetFirstPlayerController());
				}
			}
			return ClientWorld.IsValid() && ClientController.IsValid();
		}

		/** The world the guest's process is in, whatever it is: a room, or the map of the room screen. */
		UWorld* GuestProcessWorld() const
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.WorldType == EWorldType::PIE && Context.World() != nullptr && Context.World() != World.Get())
				{
					return Context.World();
				}
			}
			return nullptr;
		}

		void MoveGuestTo(const FVector& Location) const
		{
			if (GuestSlotIndex != INDEX_NONE)
			{
				AGolemDreamCharacter* Guest = Golem(GuestSlotIndex);
				Guest->GetCharacterMovement()->StopMovementImmediately();
				Guest->SetActorLocation(FVector(Location.X + 150.0, Location.Y, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}

		bool FileArrives()
		{
			AGolemDreamPlayerState* GuestState = GuestStateOnHost();
			const AGolemDreamPlayerState* GuestOwnState = ClientController.IsValid() ? ClientController->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
			if (GuestState == nullptr || GuestOwnState == nullptr || !GuestState->IsProfileReady() || !GuestOwnState->IsProfileReady()
				|| GuestOwnState->GetProfile()->GetDreamCoin() != 62)
			{
				return false;
			}
			GuestSlotIndex = Mode->GetPartyState()->GetControlledSlot(GuestOnHost());
			Test.TestEqual(TEXT("The guest plays Jupiter, the first Golem no human had"), GuestSlotIndex, 1);
			Test.TestEqual(TEXT("On the host the guest has its own 40 DreamCoin plus the 22 of the night it left earlier"),
				GuestState->GetProfile()->GetDreamCoin(), 62);
			Test.TestFalse(TEXT("That earlier night is settled"), GuestState->GetSaveData().PendingNight.IsSet());
			Test.TestEqual(TEXT("The host's own wallet is another one"), Wallet()->GetDreamCoin(), 0);
			Test.TestEqual(TEXT("The guest's weapon tier came along"), GuestState->GetProfile()->GetProfile().GetWeaponTier(1), 2);
			const UGolemHeroDefinition* Hero = Golem(1)->GetHeroDefinition();
			const FGolemWeaponTierRow* Tier = GolemWeaponRules::FindTier(Mode->GetEconomy()->GetWeaponTiers(), 2);
			Test.TestTrue(TEXT("And counts for the Golem the guest controls"), Hero != nullptr && Tier != nullptr && FMath::IsNearlyEqual(
				Golem(1)->GetGolemAttributeSet()->GetPower(), GolemWeaponRules::ApplyTier(Hero->GetBaseStats(), *Tier).Power, 0.01f));
			Test.TestEqual(TEXT("A file is taken once per stay in the room"),
				Mode->AcceptPlayerSave(GuestOnHost(), FGolemPlayerSaveData()).Error, EGolemError::Conflict);
			// Automatic play-in-editor logins carry no session id; a real join sends one.
			GuestState->SetSessionPlayerId(TEXT("guest-of-the-test"));
			return true;
		}

		bool DaySaveReachesGuest()
		{
			if (Phase() == EGolemGamePhase::Morning)
			{
				if (const AGolemWorldPoint* WakePoint = Point(EGolemWorldPointKind::WakePoint))
				{
					MoveMarsTo(WakePoint->GetActorLocation() + FVector(900.0, 0.0, 0.0));
				}
				return false;
			}
			if (!bRequested)
			{
				bRequested = true;
				StoredBefore = ClientController->GetStoredSaveCount();
				StandAt(Point(EGolemWorldPointKind::CluePoint));
				Test.TestTrue(TEXT("The host investigates, which is a save moment"), Mode->TryInteract(Controller.Get()).IsSuccess());
				return false;
			}
			FGolemPlayerSaveData OnDisk;
			if (ClientController->GetStoredSaveCount() <= StoredBefore || !LoadGuestFile(OnDisk))
			{
				return false;
			}
			bRequested = false;
			Test.TestEqual(TEXT("The guest's file now holds the settled wallet"), OnDisk.Profile.Wallet.DreamCoin, 62);
			Test.TestFalse(TEXT("By day nothing is pending in it"), OnDisk.PendingNight.IsSet());
			Test.TestEqual(TEXT("What the game does not touch came back unchanged"), OnDisk.StoneRewardsClaimed.Num(), 1);
			Test.TestEqual(TEXT("The weapon tiers too"), OnDisk.Profile.GetWeaponTier(1), 2);
			FGolemPlayerSaveData HostOnDisk;
			Test.TestTrue(TEXT("The host's file is its own"), Saves() != nullptr && Saves()->LoadPlayer(HostOnDisk).IsSuccess()
				&& HostOnDisk.Profile.Wallet.DreamCoin == 0);
			return true;
		}

		bool NightIsPending()
		{
			const AGolemWorldPoint* Gate = Point(EGolemWorldPointKind::DreamGate);
			if (Phase() == EGolemGamePhase::Day && Gate != nullptr)
			{
				MoveMarsTo(Gate->GetActorLocation());
				MoveGuestTo(Gate->GetActorLocation());
				Mode->TryInteract(Controller.Get());
				return false;
			}
			if (Phase() == EGolemGamePhase::DreamGate && Gate != nullptr)
			{
				MoveGuestTo(Gate->GetActorLocation());
				return false;
			}
			FGolemPlayerSaveData OnDisk;
			if (Phase() != EGolemGamePhase::DreamHall || !LoadGuestFile(OnDisk) || !OnDisk.PendingNight.IsSet())
			{
				return false;
			}
			const FString NightKey = State()->GetNight().NightKey;
			Test.TestFalse(TEXT("Tonight has a name"), NightKey.IsEmpty());
			Test.TestEqual(TEXT("The guest's file names tonight"), OnDisk.PendingNight.NightKey, NightKey);
			Test.TestTrue(TEXT("With what a guest who leaves now would get: the DreamCoin of the gate"),
				OnDisk.PendingNight.Coins == Mode->GetNightCoinsSoFar() && OnDisk.PendingNight.Coins > 0);
			Test.TestEqual(TEXT("The wallet in the file does not have them yet"), OnDisk.Profile.Wallet.DreamCoin, 62);
			GateCoins = OnDisk.PendingNight.Coins;
			return true;
		}

		bool GuestLeaves()
		{
			if (Phase() == EGolemGamePhase::DreamHall)
			{
				StandAt(Point(EGolemWorldPointKind::ReadyGate, 0));
				Mode->TryInteract(Controller.Get());
				return false;
			}
			if (Phase() != EGolemGamePhase::Arena)
			{
				return false;
			}
			AGolemDreamCharacter* Guest = Golem(GuestSlotIndex);
			if (!bRequested)
			{
				bRequested = true;
				QuietXenons();
				// The guest's Golem is hurt and carries the free book of the dream hall.
				UGolemAbilitySystemComponent::ApplyDamage(Mode->GetEncounterXenons()[0], Guest, Guest->GetGolemAttributeSet()->GetMaxHealth() * 0.4f);
				HealthAtLeaving = Guest->GetGolemAttributeSet()->GetHealth();
				BooksAtLeaving = Guest->GetKit()->GetBooks();
				Test.TestEqual(TEXT("The guest's Golem holds its free book"), BooksAtLeaving.Num(), 1);
				Test.TestTrue(TEXT("In an arena nobody enters the room"), JoinAnswer().Contains(TEXT("GolemPhaseClosed")));
				// The guest closes its connection, as leaving the room does.
				GEngine->HandleDisconnect(ClientWorld.Get(), ClientWorld->GetNetDriver());
				return false;
			}
			if (Mode->GetPartyState()->GetHumanCount() != 1)
			{
				return false;
			}
			bRequested = false;
			const FGolemRosterEntry* Entry = Mode->GetPartyState()->FindSlot(GuestSlotIndex);
			Test.TestTrue(TEXT("An AI controls the guest's Golem at once"), Entry != nullptr && Entry->OwnerKind == EGolemControllerOwner::Companion
				&& Entry->Golem == Guest && Cast<APlayerController>(Guest->GetController()) == nullptr && Guest->GetController() != nullptr);
			Test.TestTrue(TEXT("With the health it had"), FMath::IsNearlyEqual(Guest->GetGolemAttributeSet()->GetHealth(), HealthAtLeaving, 0.5f));
			Test.TestTrue(TEXT("And the books it had"), Guest->GetKit()->GetBooks() == BooksAtLeaving);
			FGolemPlayerSaveData OnDisk;
			Test.TestTrue(TEXT("The guest's file keeps what it is owed up to the last arena passed"), LoadGuestFile(OnDisk)
				&& OnDisk.PendingNight.NightKey == State()->GetNight().NightKey && OnDisk.PendingNight.Coins == GateCoins);
			return true;
		}

		bool ToRestPoint()
		{
			if (Phase() == EGolemGamePhase::Arena)
			{
				QuietXenons();
				FillEncounter();
				return false;
			}
			if (Phase() != EGolemGamePhase::RestPoint)
			{
				return false;
			}
			Test.TestEqual(TEXT("Three arenas were passed without the guest"), State()->GetPhase().ArenasCleared, 3);
			Test.TestTrue(TEXT("At the rest point a player may enter"), JoinAnswer().IsEmpty());
			FGolemPlayerSaveData OnDisk;
			Test.TestTrue(TEXT("Nobody wrote to the file of a guest who is away"), LoadGuestFile(OnDisk) && OnDisk.PendingNight.Coins == GateCoins);
			return true;
		}

		bool GuestReturns()
		{
			if (!bRequested)
			{
				UWorld* Away = GuestProcessWorld();
				APlayerController* Player = Away != nullptr ? Away->GetFirstPlayerController() : nullptr;
				if (Player == nullptr || Away->GetNetMode() == NM_Client)
				{
					// The guest's process is still on its way out of the room.
					return false;
				}
				bRequested = true;
				// Entering a room is a travel to the address the session service gave, with the chosen Golem and the player's id.
				// Here the address is the port the host of this editor session really listens on.
				const TSharedPtr<const FInternetAddr> Listening = World->GetNetDriver() != nullptr ? World->GetNetDriver()->GetLocalAddr() : nullptr;
				if (!Listening.IsValid())
				{
					Fail(TEXT("The host is not listening."));
					return false;
				}
				Player->ClientTravel(FString::Printf(TEXT("127.0.0.1:%d?GolemSlot=%d?GolemPlayer=guest-of-the-test"), Listening->GetPort(), GuestSlotIndex),
					TRAVEL_Absolute);
				return false;
			}
			AGolemDreamPlayerState* GuestState = GuestStateOnHost();
			if (!FindGuest() || GuestState == nullptr || !GuestState->IsProfileReady() || Mode->GetPartyState()->GetHumanCount() != 2
				|| ClientController->GetPawn() == nullptr)
			{
				return false;
			}
			bRequested = false;
			AGolemDreamCharacter* Guest = Golem(GuestSlotIndex);
			Test.TestEqual(TEXT("The guest has the Golem it asked for: its own again"), Mode->GetPartyState()->GetControlledSlot(GuestOnHost()), GuestSlotIndex);
			Test.TestTrue(TEXT("The books are still on it"), Guest->GetKit()->GetBooks() == BooksAtLeaving);
			Test.TestEqual(TEXT("The host knows who came back"), GuestState->GetSessionPlayerId(), FString(TEXT("guest-of-the-test")));
			Test.TestEqual(TEXT("The night it left is not paid at the door: its end will pay"), GuestState->GetProfile()->GetDreamCoin(), 62);
			Test.TestEqual(TEXT("Nothing of tonight was paid elsewhere"), GuestState->GetNightCoinsPaidElsewhere(), 0);
			return true;
		}

		bool NightWon()
		{
			if (Phase() == EGolemGamePhase::RestPoint)
			{
				StandAt(Point(EGolemWorldPointKind::ReadyGate, 1));
				Mode->TryInteract(Controller.Get());
				return false;
			}
			AGolemXenon* Guardian = Mode->GetGuardian();
			if (Phase() == EGolemGamePhase::Guardian && Guardian != nullptr)
			{
				QuietXenons();
				UGolemVoidHostComponent* Host = Guardian->GetVoidHost();
				if (!Host->IsRestored() && !Host->IsStaggered() && Host->GetOpenVoids().IsEmpty())
				{
					// The test stands in for the guardian's attacks: each one opens its voids again.
					Host->NotifyMoveFinished(World->GetTimeSeconds());
				}
				FillEncounter();
				return false;
			}
			FGolemPlayerSaveData OnDisk;
			AGolemDreamPlayerState* GuestState = GuestStateOnHost();
			if (Phase() != EGolemGamePhase::Wake || GuestState == nullptr || !LoadGuestFile(OnDisk) || OnDisk.PendingNight.IsSet())
			{
				return false;
			}
			const FGolemNightResult& Result = State()->GetLastResult();
			Test.TestTrue(TEXT("The night is won"), Result.bValid && Result.bWon);
			Test.TestEqual(TEXT("The guest is paid the whole night, once"), GuestState->GetProfile()->GetDreamCoin(), 62 + Result.CoinsPerGolem);
			Test.TestEqual(TEXT("And its file says the same, with nothing pending"), OnDisk.Profile.Wallet.DreamCoin, 62 + Result.CoinsPerGolem);
			// Mars is the host's, Neptune is an AI Golem whose share goes to the host.
			Test.TestEqual(TEXT("The host is paid for its own Golem and for the AI Golem"), Wallet()->GetDreamCoin(), 2 * Result.CoinsPerGolem);
			Test.TestFalse(TEXT("The guest had the market's first-win reward already"), GuestState->GotStoneRewardLastNight());
			Test.TestTrue(TEXT("For the host it is new"), PlayerState()->GotStoneRewardLastNight());
			Test.TestEqual(TEXT("The guest's file still has its one claim"), OnDisk.StoneRewardsClaimed.Num(), 1);
			FGolemPlayerSaveData HostOnDisk;
			Test.TestTrue(TEXT("The host's file has the claim now"), Saves() != nullptr && Saves()->LoadPlayer(HostOnDisk).IsSuccess()
				&& HostOnDisk.StoneRewardsClaimed.Num() == 1);
			Test.TestEqual(TEXT("The guest got its page of the guardian"), GuestState->GetNotebook().Pages.Num(), 1);
			return true;
		}

		TArray<FName> BooksAtLeaving;
		float HealthAtLeaving = 0.0f;
		int32 GuestSlotIndex = INDEX_NONE;
		int32 StoredBefore = 0;
		int32 GateCoins = 0;
		bool bRequested = false;
	};
}

namespace GolemDreamPlaythrough
{
	/**
	 * A host and one guest with 75 ms added in each direction on the guest's connection, about 150 ms
	 * of round trip (DEV_SPEC section 13). What has to hold there: the guest joins and receives the
	 * loop, a mixing window ends at the same moment of the host's clock on both machines, and the
	 * guest sees its own attack start at once instead of after the round trip.
	 */
	class FGuestAtLatency final : public FSession
	{
	public:
		explicit FGuestAtLatency(FAutomationTestBase& InTest)
			: FSession(InTest, true)
		{
			Add(TEXT("the guest's connection measures about 150 ms"), 40.0, [this]() { return PingIsHigh(); });
			Add(TEXT("to the third arena, whose voids are mixed"), 150.0, [this]() { return ToThirdArena(); });
			Add(TEXT("a mixing window ends at the same host time on both machines"), 20.0, [this]() { return WindowOnHostClock(); });
			Add(TEXT("the guest's own attack starts at once and is not pulled back"), 20.0, [this]() { return AttackIsImmediate(); });
		}

	protected:
		virtual void ConfigurePlaySettings(ULevelEditorPlaySettings& InSettings) override
		{
			FLevelEditorPlayNetworkEmulationSettings& Emulation = InSettings.NetworkEmulationSettings;
			Emulation.bIsNetworkEmulationEnabled = true;
			Emulation.EmulationTarget = NetworkEmulationTarget::Client;
			Emulation.CurrentProfile = TEXT("Custom");
			Emulation.OutPackets.MinLatency = 75;
			Emulation.OutPackets.MaxLatency = 75;
			Emulation.InPackets.MinLatency = 75;
			Emulation.InPackets.MaxLatency = 75;
		}

	private:
		APlayerController* GuestOnHost() const
		{
			for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->IsValid() && !(*It)->IsLocalController())
				{
					return It->Get();
				}
			}
			return nullptr;
		}

		AGolemDreamCharacter* GuestGolemOnHost() const
		{
			const APlayerController* Guest = GuestOnHost();
			return Guest != nullptr ? Cast<AGolemDreamCharacter>(Guest->GetPawn()) : nullptr;
		}

		bool PingIsHigh()
		{
			const APlayerController* Guest = GuestOnHost();
			const APlayerState* GuestState = Guest != nullptr ? Guest->GetPlayerState<APlayerState>() : nullptr;
			// At this delay the guest's own wallet takes a moment longer to arrive than the host's measurement of the delay.
			const AGolemDreamPlayerState* GuestOwnState = ClientController.IsValid() ? ClientController->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
			if (GuestState == nullptr || GuestState->GetPingInMilliseconds() < 110.0f || GuestOwnState == nullptr || !GuestOwnState->IsProfileReady()
				|| ClientController->GetPawn() == nullptr)
			{
				return false;
			}
			Ping = GuestState->GetPingInMilliseconds();
			Test.AddInfo(FString::Printf(TEXT("Round trip measured by the host: %.0f ms."), Ping));
			Test.TestTrue(TEXT("The round trip is in the range the spec names"), Ping >= 110.0f && Ping < 400.0f);
			Test.TestTrue(TEXT("The guest is in the room with a Golem and its wallet"), ClientController.IsValid() && ClientController->GetPawn() != nullptr
				&& ClientController->GetPlayerState<AGolemDreamPlayerState>() != nullptr
				&& ClientController->GetPlayerState<AGolemDreamPlayerState>()->IsProfileReady());
			return true;
		}

		bool ToThirdArena()
		{
			const AGolemWorldPoint* Gate = Point(EGolemWorldPointKind::DreamGate);
			AGolemDreamCharacter* Guest = GuestGolemOnHost();
			switch (Phase())
			{
			case EGolemGamePhase::Morning:
				if (const AGolemWorldPoint* WakePoint = Point(EGolemWorldPointKind::WakePoint))
				{
					MoveMarsTo(WakePoint->GetActorLocation() + FVector(900.0, 0.0, 0.0));
				}
				return false;
			case EGolemGamePhase::Day:
			case EGolemGamePhase::DreamGate:
				if (Gate != nullptr && Guest != nullptr)
				{
					MoveMarsTo(Gate->GetActorLocation());
					Guest->GetCharacterMovement()->StopMovementImmediately();
					Guest->SetActorLocation(Gate->GetActorLocation() + FVector(150.0, 0.0, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
					if (Phase() == EGolemGamePhase::Day)
					{
						Mode->TryInteract(Controller.Get());
					}
				}
				return false;
			case EGolemGamePhase::DreamHall:
				StandAt(Point(EGolemWorldPointKind::ReadyGate, 0));
				Mode->TryInteract(Controller.Get());
				return false;
			case EGolemGamePhase::Arena:
				QuietXenons();
				if (State()->GetPhase().ArenaIndex < 2)
				{
					FillEncounter();
					return false;
				}
				return !Mode->GetEncounterXenons().IsEmpty() && ClientWorld->GetGameState<AGolemDreamGameState>() != nullptr
					&& ClientWorld->GetGameState<AGolemDreamGameState>()->GetPhase().ArenaIndex == 2;
			default:
				return false;
			}
		}

		bool WindowOnHostClock()
		{
			AGolemXenon* Xenon = Mode->GetEncounterXenons()[0];
			if (!bRequested)
			{
				// One colour of a two-colour void: the window is open and runs on the host's clock.
				for (UGolemColorVoidComponent* Void : Xenon->GetVoidHost()->GetOpenVoids())
				{
					if (GolemElements::Count(Void->GetRequiredMask()) == 2 && Void->AcceptsHits())
					{
						for (const EGolemElement Element : { EGolemElement::Earth, EGolemElement::Sky, EGolemElement::Sea })
						{
							if ((Void->GetMissingMask() & GolemElements::Mask(Element)) != 0)
							{
								Void->ApplyElement(Element, 0.0f, GolemOf(Element));
								break;
							}
						}
						HostVoid = Void;
						break;
					}
				}
				if (!HostVoid.IsValid() || HostVoid->GetVoidState() != EGolemVoidState::Primed)
				{
					Fail(TEXT("No mixed void could be primed in the third arena."));
					return false;
				}
				bRequested = true;
				return false;
			}
			// The same void on the guest's machine: the only Xenon there, the component of the same name.
			const UGolemColorVoidComponent* GuestVoid = nullptr;
			for (TActorIterator<AGolemXenon> It(ClientWorld.Get()); It; ++It)
			{
				TArray<UGolemColorVoidComponent*> Voids;
				It->GetComponents(Voids);
				for (const UGolemColorVoidComponent* Void : Voids)
				{
					if (Void->GetFName() == HostVoid->GetFName())
					{
						GuestVoid = Void;
					}
				}
			}
			if (GuestVoid == nullptr || GuestVoid->GetVoidState() != EGolemVoidState::Primed)
			{
				return false;
			}
			bRequested = false;
			const double End = HostVoid->GetTimerEndServerTime();
			Test.TestTrue(TEXT("The guest received the end of the window as the host's clock time, unchanged"),
				FMath::IsNearlyEqual(GuestVoid->GetTimerEndServerTime(), End, 0.001));
			const double HostNow = World->GetTimeSeconds();
			const double GuestNow = ClientWorld->GetGameState()->GetServerWorldTimeSeconds();
			Test.AddInfo(FString::Printf(TEXT("The guest's idea of the host's clock is off by %.0f ms."), (HostNow - GuestNow) * 1000.0));
			Test.TestTrue(TEXT("The guest's idea of the host's clock is off by less than 0.2 s, so its countdown is too"),
				FMath::Abs(HostNow - GuestNow) < 0.2);
			Test.TestTrue(TEXT("The window is still open on the host"), End > HostNow);
			return true;
		}

		bool AttackIsImmediate()
		{
			AGolemDreamCharacter* HostSide = GuestGolemOnHost();
			AGolemCharacter* GuestSide = ClientController->GetControlledGolem();
			UAnimInstance* Animation = GuestSide != nullptr && GuestSide->GetMesh() != nullptr ? GuestSide->GetMesh()->GetAnimInstance() : nullptr;
			if (HostSide == nullptr || GuestSide == nullptr || Animation == nullptr)
			{
				return false;
			}
			const double Now = FPlatformTime::Seconds();
			if (!bRequested)
			{
				if (HostSide->GetCombatComponent()->GetSnapshot().bAttacking || GuestSide->GetCombatComponent()->GetSnapshot().bAttacking
					|| Animation->IsAnyMontagePlaying())
				{
					return false;
				}
				bRequested = true;
				PressedAt = Now;
				ClientController->PressAbilityInput(GolemGameplayTags::Input_Combat_Primary);
				Test.TestTrue(TEXT("In the frame of the press the guest's own machine plays the attack"),
					GuestSide->GetGolemAbilitySystem()->HasPredictedMontage() && Animation->IsAnyMontagePlaying());
				Test.TestFalse(TEXT("While the host has not even heard of it"), HostSide->GetCombatComponent()->GetSnapshot().bAttacking);
				Montage = Animation->GetCurrentActiveMontage();
				LastPosition = Montage.IsValid() ? Animation->Montage_GetPosition(Montage.Get()) : 0.0f;
				return false;
			}
			if (Montage.IsValid() && Animation->Montage_IsPlaying(Montage.Get()))
			{
				const float Position = Animation->Montage_GetPosition(Montage.Get());
				LargestStepBack = FMath::Max(LargestStepBack, LastPosition - Position);
				LastPosition = Position;
			}
			if (HostStartedAt < 0.0 && HostSide->GetCombatComponent()->GetSnapshot().bAttacking)
			{
				HostStartedAt = Now;
			}
			// Watch for half a second after the host started: long enough for its state to come back to the guest.
			if (HostStartedAt < 0.0 || Now - HostStartedAt < 0.5)
			{
				if (Now - PressedAt > 5.0)
				{
					Fail(TEXT("The host never started the guest's attack."));
				}
				return false;
			}
			Test.AddInfo(FString::Printf(TEXT("The host started the attack %.0f ms after the press; the guest's montage stepped back by at most %.0f ms."),
				(HostStartedAt - PressedAt) * 1000.0, LargestStepBack * 1000.0f));
			Test.TestTrue(TEXT("The host started it only after the delay of the connection"), HostStartedAt - PressedAt > 0.04);
			Test.TestTrue(TEXT("The montage the guest started was never pulled back to the host's position"), LargestStepBack < 0.05f);
			Test.TestTrue(TEXT("The host decided the attack: its state reached the guest"),
				GuestSide->GetCombatComponent()->GetSnapshot().bAttacking || GuestSide->GetCombatComponent()->GetSnapshot().Revision > 0);
			return true;
		}

		TWeakObjectPtr<UGolemColorVoidComponent> HostVoid;
		TWeakObjectPtr<UAnimMontage> Montage;
		double PressedAt = 0.0;
		double HostStartedAt = -1.0;
		float Ping = 0.0f;
		float LastPosition = 0.0f;
		float LargestStepBack = 0.0f;
		bool bRequested = false;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamGuestAtLatencyTest, "Golem.Dream.GuestAt150MsRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamGuestAtLatencyTest::RunTest(const FString& Parameters)
{
	if (!GolemDreamPlaythrough::Prepare(*this))
	{
		return false;
	}
	AddInfo(TEXT("The editor adds 75 ms to each direction of the guest's connection. Checked: joining, the window of a mixed void on the "
		"host's clock, the guest's own attack starting at the press. Not checked: how a fight feels at that delay, and the dodge, "
		"which still starts only when the host answers."));
	AddCommand(new GolemDreamPlaythrough::FGuestAtLatency(*this));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamGuestLeavesAndReturnsTest, "Golem.Dream.GuestOwnFileLeaveAndReturn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamGuestLeavesAndReturnsTest::RunTest(const FString& Parameters)
{
	if (!GolemDreamPlaythrough::Prepare(*this))
	{
		return false;
	}
	AddInfo(TEXT("A host and one guest in one editor process. The guest's file is a file of its own on the same disk; leaving is a closed "
		"connection and coming back a travel to the host's address. Not checked here: two machines and a real local network."));
	AddCommand(new GolemDreamPlaythrough::FGuestLeavesAndReturns(*this));
	return true;
}

#endif
