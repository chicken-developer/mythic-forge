#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Attributes/GolemAttributeSet.h"
#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemDreamKitComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Components/GolemProfileComponent.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Definitions/GolemHeroDefinition.h"
#include "Dream/GolemDreamGameMode.h"
#include "Dream/GolemDreamUI.h"
#include "Dream/GolemDreamUIViews.h"
#include "Dream/GolemDreamPlayerController.h"
#include "Dream/GolemDreamState.h"
#include "Party/GolemPartyState.h"
#include "Princess/GolemLittlePrincess.h"
#include "Saves/GolemSaveSubsystem.h"
#include "Sites/GolemArenaVolume.h"
#include "Sites/GolemDistrictActor.h"
#include "Sites/GolemWorldPoint.h"
#include "Text/GolemText.h"
#include "Types/GolemElement.h"
#include "Voids/GolemColorVoidComponent.h"
#include "Voids/GolemVoidHostComponent.h"
#include "Xenon/GolemXenon.h"
#include "Xenon/GolemXenonBrainComponent.h"

#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"
#include "UnrealClient.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogGolemDreamPlaythrough, Log, All);

/**
 * What the scenario tests of the day and night loop share: a real play-in-editor session on the M1 map
 * with save files of its own, as a list of steps. GolemDreamPlaythroughTests.cpp and
 * GolemDreamSessionTests.cpp build their scenarios on it.
 */
namespace GolemDreamPlaythrough
{
	static const TCHAR* const MapPath = TEXT("/Game/Golem/Maps/Playables/L_M1_Market");
	static const FName Market(TEXT("Market"));

	/**
	 * One or more real PIE sessions on the M1 map, on the host, with save files of their own. A
	 * scenario is a list of steps; each step is called every frame until it reports that it is done,
	 * and fails the test when it takes longer than its bound.
	 */
	class FSession : public IAutomationLatentCommand
	{
	public:
		explicit FSession(FAutomationTestBase& InTest, const bool bInListenServer = false, const int32 InPlayers = 2, const bool bInOnboarding = false)
			: Test(InTest)
			, bListenServer(bInListenServer)
			, Players(bInListenServer ? FMath::Clamp(InPlayers, 2, 3) : 1)
			, SaveSlot(TEXT("GolemAutomation_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))
			, PhaseStarted(FPlatformTime::Seconds())
		{
			SetCVars(SaveSlot, 20261129);
			// Scenarios of the loop itself start after the opening dream, the guided day and the first night.
			SetOnboardingSkipped(!bInOnboarding);
			DeleteSaves();
			// The scenarios read notices and screens in the English column of the text table.
			LanguageBefore = GolemText::GetLanguage();
			GolemText::SetLanguage(TEXT("en"));
			// Captures are evidence for people: only a rendered run that names a directory takes them.
			if (FParse::Value(FCommandLine::Get(), TEXT("GolemDreamShots="), ShotDirectory) && !FApp::CanEverRender())
			{
				ShotDirectory.Reset();
			}
			if (!ShotDirectory.IsEmpty())
			{
				FPaths::NormalizeDirectoryName(ShotDirectory);
				IFileManager::Get().MakeDirectory(*ShotDirectory, true);
				ShotHandle = UGameViewportClient::OnScreenshotCaptured().AddLambda(
					[Pending = ShotPending](const int32 Width, const int32 Height, const TArray<FColor>& Colors)
					{
						if (Pending->IsEmpty() || Width <= 0 || Height <= 0 || Colors.Num() != Width * Height)
						{
							return;
						}
						TArray<FColor> Opaque = Colors;
						for (FColor& Color : Opaque)
						{
							Color.A = 255;
						}
						TArray64<uint8> Png;
						FImageUtils::PNGCompressImageArray(Width, Height, TArrayView64<const FColor>(Opaque.GetData(), Opaque.Num()), Png);
						FFileHelper::SaveArrayToFile(Png, **Pending);
						Pending->Reset();
					});
			}
		}

		virtual ~FSession() override
		{
			if (bOwnsSession && GEditor != nullptr)
			{
				if (GEditor->IsPlayingSessionInEditor())
				{
					GEditor->EndPlayMap();
				}
				else if (GEditor->IsPlaySessionRequestQueued())
				{
					GEditor->CancelRequestPlaySession();
				}
				RestoreSettings();
			}
			DeleteSaves();
			SetCVars(TEXT("Golem"), 0);
			SetOnboardingSkipped(false);
			GolemText::SetLanguage(LanguageBefore);
			if (ShotHandle.IsValid())
			{
				UGameViewportClient::OnScreenshotCaptured().Remove(ShotHandle);
			}
		}

		virtual bool Update() override
		{
			const double Elapsed = FPlatformTime::Seconds() - PhaseStarted;
			switch (Stage)
			{
			case EStage::Navigation:
				if (NavigationWait.Update())
				{
					Enter(EStage::Start);
				}
				break;
			case EStage::Start:
				StartSession();
				break;
			case EStage::Ready:
				if (Elapsed > 40.0)
				{
					Fail(FString::Printf(TEXT("The M1 map did not become ready (%s)."), *ReadyNote));
				}
				else if (IsReady())
				{
					Enter(EStage::Steps);
				}
				break;
			case EStage::Steps:
				RunStep();
				break;
			case EStage::Stopping:
				if (GEditor == nullptr || !GEditor->IsPlaySessionInProgress())
				{
					World.Reset();
					Mode.Reset();
					Controller.Reset();
					bOwnsSession = false;
					Enter(bRestart ? EStage::Start : EStage::Complete);
					bRestart = false;
				}
				else if (Elapsed > 20.0)
				{
					Test.AddError(TEXT("The PIE session did not end in time."));
					GEditor->EndPlayMap();
				}
				break;
			default:
				break;
			}
			if (Stage == EStage::Complete)
			{
				RestoreSettings();
				Settings.Reset();
				return true;
			}
			return false;
		}

	protected:
		void Add(const TCHAR* Name, const double Timeout, TFunction<bool()> Run)
		{
			Steps.Add({ Name, Timeout, MoveTemp(Run) });
		}

		/** Ends this PIE session as if the game had been closed; the next step runs in a fresh session on the same saves. */
		void RestartSession()
		{
			bRestart = true;
		}

		AGolemDreamGameState* State() const
		{
			return Mode.IsValid() ? Mode->GetDreamState() : nullptr;
		}

		EGolemGamePhase Phase() const
		{
			return State()->GetPhase().Phase;
		}

		AGolemDreamCharacter* Golem(const int32 Slot) const
		{
			const FGolemRosterEntry* Entry = Mode->GetPartyState()->FindSlot(Slot);
			return Entry != nullptr ? Cast<AGolemDreamCharacter>(Entry->Golem) : nullptr;
		}

		UGolemProfileComponent* Wallet() const
		{
			return Mode->GetHostProfile();
		}

		const AGolemDreamPlayerState* PlayerState() const
		{
			return Controller->GetPlayerState<AGolemDreamPlayerState>();
		}

		AGolemWorldPoint* Point(const EGolemWorldPointKind Kind, const int32 Occurrence = 0) const
		{
			return AGolemWorldPoint::FindByKind(World.Get(), Kind, NAME_None, Occurrence);
		}

		/** What the host answers a second player who tries to enter the room right now; empty when they may. */
		FString JoinAnswer() const
		{
			FString Error;
			Mode->PreLogin(FString(), TEXT("127.0.0.1"), FUniqueNetIdRepl(), Error);
			return Error;
		}

		/** Puts the player's Golem on a post, as if it had walked there. */
		void StandAt(const AGolemWorldPoint* Where)
		{
			if (Where == nullptr)
			{
				Test.AddError(TEXT("A post of the district is missing from the map."));
				return;
			}
			MoveMarsTo(Where->GetActorLocation());
		}

		bool WantsShots() const
		{
			return !ShotDirectory.IsEmpty();
		}

		/** Turns the player's camera towards a place, a little from above. */
		void Face(const FVector& Target)
		{
			FRotator Look = (Target - Golem(0)->GetActorLocation()).Rotation();
			Look.Pitch = -14.0;
			Look.Roll = 0.0;
			Controller->SetControlRotation(Look);
		}

		/**
		 * The body of a capture step. Without -GolemDreamShots it is done at once. With it: arrange the
		 * view once, let the picture settle, take one capture of the game viewport (HUD included), wait
		 * for the file, then put back what the arrangement moved.
		 */
		bool Shot(const TCHAR* Name, const TFunction<void()>& Arrange = nullptr, const TFunction<void()>& After = nullptr)
		{
			if (!WantsShots())
			{
				return true;
			}
			const double Now = FPlatformTime::Seconds();
			const FString File = ShotDirectory / (FString(Name) + TEXT(".png"));
			if (ShotName != Name)
			{
				ShotName = Name;
				ShotStarted = Now;
				bShotRequested = false;
				IFileManager::Get().Delete(*File, false, true, true);
				if (Arrange)
				{
					Arrange();
				}
				return false;
			}
			if (!bShotRequested)
			{
				if (Now - ShotStarted >= 1.5)
				{
					*ShotPending = File;
					// With the interface: the HUD and the screens are widgets, not part of the scene's picture.
					FScreenshotRequest::RequestScreenshot(ShotDirectory / TEXT("_request.png"), true, false);
					bShotRequested = true;
				}
				return false;
			}
			if (!IFileManager::Get().FileExists(*File))
			{
				return false;
			}
			UE_LOG(LogGolemDreamPlaythrough, Display, TEXT("Capture written: %s"), *File);
			if (After)
			{
				After();
			}
			ShotName.Reset();
			return true;
		}

		void MoveMarsTo(const FVector& Location)
		{
			AGolemDreamCharacter* Mars = Golem(0);
			Mars->GetCharacterMovement()->StopMovementImmediately();
			Mars->SetActorLocation(FVector(Location.X, Location.Y, 100.0), false, nullptr, ETeleportType::TeleportPhysics);
		}

		/** The Golem that carries an element. */
		AActor* GolemOf(const EGolemElement Element) const
		{
			for (const FGolemRosterEntry& Entry : Mode->GetPartyState()->GetRoster())
			{
				EGolemElement Own = EGolemElement::Earth;
				if (Entry.Golem->GetHeroDefinition() != nullptr
					&& GolemElements::FromTag(Entry.Golem->GetHeroDefinition()->GetElementTag(), Own) && Own == Element)
				{
					return Entry.Golem;
				}
			}
			return nullptr;
		}

		/** The team places every colour a void still needs: each element from the Golem that carries it. */
		void Fill(UGolemColorVoidComponent* Void)
		{
			for (const EGolemElement Element : { EGolemElement::Earth, EGolemElement::Sky, EGolemElement::Sea })
			{
				if (Void->AcceptsHits() && (Void->GetMissingMask() & GolemElements::Mask(Element)) != 0)
				{
					Void->ApplyElement(Element, 0.0f, GolemOf(Element));
				}
			}
		}

		/** Fills whatever is open on every Xenon of the encounter. True when all of them are restored. */
		bool FillEncounter()
		{
			bool bAllRestored = !Mode->GetEncounterXenons().IsEmpty();
			for (AGolemXenon* Xenon : Mode->GetEncounterXenons())
			{
				if (!IsValid(Xenon))
				{
					return false;
				}
				if (!Xenon->IsRestored())
				{
					bAllRestored = false;
					for (UGolemColorVoidComponent* Void : Xenon->GetVoidHost()->GetOpenVoids())
					{
						Fill(Void);
					}
				}
			}
			return bAllRestored;
		}

		void QuietXenons()
		{
			for (AGolemXenon* Xenon : Mode->GetEncounterXenons())
			{
				if (IsValid(Xenon))
				{
					Xenon->GetBrain()->SetBrainEnabled(false);
				}
			}
		}

		void DownEveryGolem()
		{
			AGolemXenon* Source = Mode->GetEncounterXenons().IsEmpty() ? nullptr : Mode->GetEncounterXenons()[0].Get();
			for (const FGolemRosterEntry& Entry : Mode->GetPartyState()->GetRoster())
			{
				UGolemAbilitySystemComponent::ApplyDamage(Source, Entry.Golem, 5000.0f);
			}
		}

		int32 StandingGolems() const
		{
			int32 Standing = 0;
			for (const FGolemRosterEntry& Entry : Mode->GetPartyState()->GetRoster())
			{
				Standing += Entry.Golem->GetLifeComponent()->IsAlive() ? 1 : 0;
			}
			return Standing;
		}

		UGolemSaveSubsystem* Saves() const
		{
			return World.IsValid() && World->GetGameInstance() != nullptr ? World->GetGameInstance()->GetSubsystem<UGolemSaveSubsystem>() : nullptr;
		}

		void Fail(const FString& Message)
		{
			if (Stage == EStage::Stopping || Stage == EStage::Complete)
			{
				return;
			}
			if (Mode.IsValid() && State() != nullptr)
			{
				Test.AddInfo(FString::Printf(TEXT("Phase %d, day %d, arena %d, hours %d, Xenons %d, standing %d."),
					static_cast<int32>(Phase()), State()->GetPhase().DayNumber, State()->GetPhase().ArenaIndex,
					Mode->GetWorldProgress().HoursLeft, Mode->GetEncounterXenons().Num(), StandingGolems()));
				for (const AGolemXenon* Xenon : Mode->GetEncounterXenons())
				{
					if (IsValid(Xenon))
					{
						const AActor* Target = Xenon->GetBrain()->GetTarget();
						Test.AddInfo(FString::Printf(TEXT("Xenon %s at %s action %d strikes %d speed %.0f velocity %s target %s at %s filled %d."),
							*Xenon->GetDefinitionId().ToString(), *Xenon->GetActorLocation().ToCompactString(),
							static_cast<int32>(Xenon->GetBrain()->GetAction()), Xenon->GetBrain()->GetStrikeCount(),
							Xenon->GetCharacterMovement()->MaxWalkSpeed, *Xenon->GetVelocity().ToCompactString(),
							Target != nullptr ? *Target->GetName() : TEXT("none"),
							Target != nullptr ? *Target->GetActorLocation().ToCompactString() : TEXT("-"), Xenon->GetVoidHost()->GetFilledCount()));
					}
				}
				for (const FGolemRosterEntry& Entry : Mode->GetPartyState()->GetRoster())
				{
					Test.AddInfo(FString::Printf(TEXT("Golem %d at %s life %d."), Entry.Slot, *Entry.Golem->GetActorLocation().ToCompactString(),
						static_cast<int32>(Entry.Golem->GetLifeComponent()->GetLifeState())));
				}
			}
			Test.AddError(Message);
			Steps.Reset();
			StepIndex = 0;
			Stop();
		}

		FAutomationTestBase& Test;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<AGolemDreamGameMode> Mode;
		TWeakObjectPtr<AGolemDreamPlayerController> Controller;

		/** The second player's own world and controller in a listen-server session. */
		TWeakObjectPtr<UWorld> ClientWorld;
		TWeakObjectPtr<AGolemDreamPlayerController> ClientController;

		/** Every guest's world and controller, in the order the editor made them; the first is the pair above. */
		TArray<TWeakObjectPtr<UWorld>> ClientWorlds;
		TArray<TWeakObjectPtr<AGolemDreamPlayerController>> ClientControllers;

		/** A scenario changes the editor's play settings here, before the session starts (added latency, for one). */
		virtual void ConfigurePlaySettings(ULevelEditorPlaySettings& InSettings)
		{
		}

		/** The save files a guest of this session writes; removed with the host's. */
		FString GuestSlot(const int32 GuestNumber) const
		{
			return FString::Printf(TEXT("%s_Guest%d"), *SaveSlot, GuestNumber);
		}

		const FString& HostSlot() const
		{
			return SaveSlot;
		}

	private:
		FString ShotDirectory;
		FString ShotName;
		double ShotStarted = 0.0;
		bool bShotRequested = false;
		TSharedRef<FString> ShotPending = MakeShared<FString>();
		FDelegateHandle ShotHandle;

		enum class EStage : uint8
		{
			Navigation,
			Start,
			Ready,
			Steps,
			Stopping,
			Complete
		};

		struct FStep
		{
			FString Name;
			double Timeout = 15.0;
			TFunction<bool()> Run;
		};

		void Enter(const EStage Next)
		{
			Stage = Next;
			PhaseStarted = FPlatformTime::Seconds();
		}

		void SetCVars(const FString& Slot, const int32 Seed) const
		{
			if (IConsoleVariable* SlotVariable = IConsoleManager::Get().FindConsoleVariable(TEXT("golem.SaveSlot")))
			{
				SlotVariable->Set(*Slot, ECVF_SetByCode);
			}
			if (IConsoleVariable* SeedVariable = IConsoleManager::Get().FindConsoleVariable(TEXT("golem.WorldSeed")))
			{
				SeedVariable->Set(Seed, ECVF_SetByCode);
			}
		}

		void SetOnboardingSkipped(const bool bSkipped) const
		{
			if (IConsoleVariable* Skip = IConsoleManager::Get().FindConsoleVariable(TEXT("golem.SkipOnboarding")))
			{
				Skip->Set(bSkipped ? 1 : 0, ECVF_SetByCode);
			}
		}

		void DeleteSaves() const
		{
			UGameplayStatics::DeleteGameInSlot(SaveSlot + TEXT("_PlayerSave"), 0);
			UGameplayStatics::DeleteGameInSlot(SaveSlot + TEXT("_WorldSave"), 0);
			for (int32 Guest = 1; Guest <= 3; ++Guest)
			{
				UGameplayStatics::DeleteGameInSlot(GuestSlot(Guest) + TEXT("_PlayerSave"), 0);
			}
		}

		void StartSession()
		{
			if (GEditor == nullptr || GEditor->IsPlaySessionInProgress())
			{
				Test.AddError(TEXT("The day and night playthrough needs an idle Editor."));
				Enter(EStage::Complete);
				return;
			}
			if (!Settings.IsValid())
			{
				const ULevelEditorPlaySettings* Defaults = GetDefault<ULevelEditorPlaySettings>();
				OriginalPositions = Defaults->MultipleInstancePositions;
				OriginalLastSize = Defaults->LastSize;
				OriginalPosition = Defaults->NewWindowPosition;
				OriginalWidth = Defaults->NewWindowWidth;
				OriginalHeight = Defaults->NewWindowHeight;
				Settings.Reset(DuplicateObject<ULevelEditorPlaySettings>(Defaults, GetTransientPackage()));
				Settings->SetPlayNetMode(bListenServer ? PIE_ListenServer : PIE_Standalone);
				Settings->SetPlayNumberOfClients(Players);
				Settings->SetRunUnderOneProcess(true);
				Settings->bLaunchSeparateServer = false;
				Settings->EnableGameSound = false;
				Settings->SetClientWindowSize(WantsShots() ? FIntPoint(1600, 900) : FIntPoint(1280, 960));
				ConfigurePlaySettings(*Settings);
			}
			FRequestPlaySessionParams Request;
			Request.EditorPlaySettings = Settings.Get();
			Request.bAllowOnlineSubsystem = false;
			GEditor->RequestPlaySession(Request);
			bOwnsSession = true;
			Enter(EStage::Ready);
		}

		bool IsReady()
		{
			// The host's world is the PIE world that is not a client; with one player it is the only one.
			UWorld* PIEWorld = nullptr;
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.WorldType == EWorldType::PIE && Context.World() != nullptr && Context.World()->GetNetMode() != NM_Client)
				{
					PIEWorld = Context.World();
					break;
				}
			}
			ReadyNote = TEXT("no host world");
			if (PIEWorld == nullptr || !PIEWorld->HasBegunPlay())
			{
				return false;
			}
			ReadyNote = TEXT("host world without mode, controller, party or phase");
			World = PIEWorld;
			Mode = PIEWorld->GetAuthGameMode<AGolemDreamGameMode>();
			Controller = Cast<AGolemDreamPlayerController>(PIEWorld->GetFirstPlayerController());
			if (!Mode.IsValid() || !Controller.IsValid() || Mode->GetPartyState() == nullptr || !Mode->GetPartyState()->IsCanonicalRosterReady()
				|| Controller->GetControlledGolem() == nullptr || State() == nullptr || State()->GetPhase().Revision == 0)
			{
				return false;
			}
			if (!Mode->GetDreamInitializationResult().IsSuccess())
			{
				Fail(FString::Printf(TEXT("The day and night loop did not initialize [%s]."),
					*Mode->GetDreamInitializationResult().Context.ToString()));
				return false;
			}
			if (!bListenServer)
			{
				return true;
			}
			// Every guest runs in a world of its own inside the same editor process.
			ReadyNote = FString::Printf(TEXT("no guest world; humans on the host %d"), Mode->GetPartyState()->GetHumanCount());
			ClientWorlds.Reset();
			ClientControllers.Reset();
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* Candidate = Context.World();
				if (Context.WorldType == EWorldType::PIE && Candidate != nullptr && Candidate->GetNetMode() == NM_Client)
				{
					ReadyNote = FString::Printf(TEXT("guest world not ready: controller %d pawn %d state %d; humans on the host %d"),
						Candidate->GetFirstPlayerController() != nullptr,
						Candidate->GetFirstPlayerController() != nullptr && Candidate->GetFirstPlayerController()->GetPawn() != nullptr,
						Candidate->GetGameState<AGolemDreamGameState>() != nullptr, Mode->GetPartyState()->GetHumanCount());
					AGolemDreamPlayerController* Remote = Cast<AGolemDreamPlayerController>(Candidate->GetFirstPlayerController());
					const AGolemDreamGameState* RemoteState = Candidate->GetGameState<AGolemDreamGameState>();
							if (Remote != nullptr && Remote->GetPawn() != nullptr && Remote->GetPlayerState<AGolemDreamPlayerState>() != nullptr
								&& RemoteState != nullptr && RemoteState->GetPhase().Revision > 0 && Mode->GetPartyState()->GetHumanCount() == Players)
							{
								ClientWorlds.Add(Candidate);
								ClientControllers.Add(Remote);
							}
						}
					}
					if (ClientWorlds.Num() != Players - 1)
					{
						return false;
					}
					ClientWorld = ClientWorlds[0];
					ClientController = ClientControllers[0];
					return true;
		}

		void RunStep()
		{
			if (Test.HasAnyErrors() && !bStopOnErrorDone)
			{
				bStopOnErrorDone = true;
				Steps.Reset();
				StepIndex = 0;
				Stop();
				return;
			}
			if (!Steps.IsValidIndex(StepIndex))
			{
				Stop();
				return;
			}
			if (!World.IsValid() || !Mode.IsValid() || !Controller.IsValid())
			{
				Fail(TEXT("The PIE world went away in the middle of a step."));
				return;
			}
			if (!bStepAnnounced)
			{
				bStepAnnounced = true;
				PhaseStarted = FPlatformTime::Seconds();
				UE_LOG(LogGolemDreamPlaythrough, Display, TEXT("Step %d: %s"), StepIndex, *Steps[StepIndex].Name);
			}
			if (FPlatformTime::Seconds() - PhaseStarted > Steps[StepIndex].Timeout)
			{
				Fail(FString::Printf(TEXT("Step '%s' did not finish within %.0f s."), *Steps[StepIndex].Name, Steps[StepIndex].Timeout));
				return;
			}
			if (Steps[StepIndex].Run())
			{
				++StepIndex;
				bStepAnnounced = false;
				if (bRestart)
				{
					Stop();
				}
			}
		}

		void Stop()
		{
			Enter(EStage::Stopping);
			if (bOwnsSession && GEditor != nullptr)
			{
				if (GEditor->IsPlayingSessionInEditor())
				{
					GEditor->RequestEndPlayMap();
				}
				else if (GEditor->IsPlaySessionRequestQueued())
				{
					GEditor->CancelRequestPlaySession();
				}
			}
		}

		void RestoreSettings()
		{
			if (Settings.IsValid())
			{
				ULevelEditorPlaySettings* Defaults = GetMutableDefault<ULevelEditorPlaySettings>();
				Defaults->MultipleInstancePositions = OriginalPositions;
				Defaults->LastSize = OriginalLastSize;
				Defaults->NewWindowPosition = OriginalPosition;
				Defaults->NewWindowWidth = OriginalWidth;
				Defaults->NewWindowHeight = OriginalHeight;
				Defaults->SaveConfig();
			}
		}

		bool bListenServer = false;
		int32 Players = 1;
		FString LanguageBefore;
		FString ReadyNote;
		FString SaveSlot;
		TArray<FStep> Steps;
		int32 StepIndex = 0;
		EStage Stage = EStage::Navigation;
		double PhaseStarted = 0.0;
		bool bOwnsSession = false;
		bool bRestart = false;
		bool bStepAnnounced = false;
		bool bStopOnErrorDone = false;
		TStrongObjectPtr<ULevelEditorPlaySettings> Settings;
		TArray<FIntPoint> OriginalPositions;
		FIntPoint OriginalLastSize = FIntPoint::ZeroValue;
		FIntPoint OriginalPosition = FIntPoint::ZeroValue;
		int32 OriginalWidth = 0;
		int32 OriginalHeight = 0;
		FWaitForEditorNavMeshBuildCommand NavigationWait;
	};

	/** The witch Princess's shelf as the shop screen of this player shows it. */
	inline FGolemScreenModel ShopModelOf(const APlayerController* Player)
	{
		FGolemDreamUIContext Context;
		return GolemDreamUI::MakeContext(Player, Context) ? GolemScreens::Shop(GolemDreamUI::BuildShop(Context, FText::GetEmpty())) : FGolemScreenModel();
	}

	/** How many books that screen offers. */
	inline int32 ShelfRows(const FGolemScreenModel& Model)
	{
		int32 Rows = 0;
		for (const FGolemScreenElement& Element : Model.Elements)
		{
			Rows += Element.Kind == EGolemScreenElement::Button && Element.ActionId == GolemScreens::BuyBook ? 1 : 0;
		}
		return Rows;
	}

	inline bool Prepare(FAutomationTestBase& Test)
	{
		if (GEditor == nullptr || GEditor->IsPlaySessionInProgress() || !FPackageName::DoesPackageExist(MapPath)
			|| !FEditorFileUtils::LoadMap(MapPath, false, false))
		{
			Test.AddError(TEXT("Run GolemBootstrap -Milestone=11 on the integrated build and use an idle Editor."));
			return false;
		}
		return true;
	}
}

#endif
