#include "Saves/GolemSaveSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "UObject/StrongObjectPtr.h"

namespace GolemSaveTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A game instance of its own with save files nobody else uses; the files are removed afterwards. */
	class FSession final : public FNoncopyable
	{
	public:
		FSession()
			: GameInstance(NewObject<UGameInstance>(GEngine))
		{
			GameInstance->InitializeStandalone();
			Saves = GameInstance->GetSubsystem<UGolemSaveSubsystem>();
			if (Saves != nullptr)
			{
				Saves->SetSlotPrefix(TEXT("GolemAutomation_") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
			}
		}

		~FSession()
		{
			if (Saves != nullptr)
			{
				Saves->DeleteSaves();
			}
			UWorld* OwnedWorld = GameInstance->GetWorld();
			GameInstance->Shutdown();
			if (OwnedWorld != nullptr)
			{
				OwnedWorld->DestroyWorld(false);
				GEngine->DestroyWorldContext(OwnedWorld);
			}
		}

		UGolemSaveSubsystem* Saves = nullptr;

	private:
		TStrongObjectPtr<UGameInstance> GameInstance;
	};

	FGolemWorldProgress MakeWorld()
	{
		FGolemWorldProgress Progress = GolemWorldRules::NewWorld(20261129, { TEXT("Market"), TEXT("Plaza") });
		Progress.DayNumber = 4;
		FGolemDistrictSetup Market;
		Market.DistrictId = TEXT("Market");
		Market.FrameId = TEXT("Sentinel");
		GolemWorldRules::BeginDay(Progress, 3, { Market });
		EGolemCluePart Part;
		GolemDayActions::TryInvestigate(Progress, TEXT("Market"), Part);
		GolemDayActions::TryTalk(Progress, TEXT("Story_Market_Elder"));
		return Progress;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemSaveRoundTripTest, "Golem.Save.PlayerAndWorldRoundTrip", GolemSaveTests::Flags)

bool FGolemSaveRoundTripTest::RunTest(const FString& Parameters)
{
	GolemSaveTests::FSession Session;
	UGolemSaveSubsystem* Saves = Session.Saves;
	TestNotNull(TEXT("The save subsystem exists"), Saves);
	if (Saves == nullptr)
	{
		return false;
	}
	FGolemPlayerSaveData Loaded;
	FGolemWorldProgress LoadedWorld;
	TestFalse(TEXT("A fresh profile has no player file"), Saves->HasPlayerSave());
	TestEqual(TEXT("Loading without a file reports NotFound"), Saves->LoadPlayer(Loaded).Error, EGolemError::NotFound);
	TestEqual(TEXT("Same for the world"), Saves->LoadWorld(LoadedWorld).Error, EGolemError::NotFound);

	// PlayerSave: DreamCoin, weapon tier per Golem, unlocks, notebook, claimed stone rewards.
	FGolemPlayerSaveData Player;
	Player.Profile.Wallet.DreamCoin = 142;
	Player.Profile.WeaponTiers = { 3, 1, 2 };
	Player.Profile.UnlockedTarot = { TEXT("FirstWin_Market") };
	Player.Profile.UnlockedBooks = { TEXT("Story_Market_Elder") };
	FGolemGuardianPlan Met;
	Met.DistrictId = TEXT("Market");
	Met.FrameId = TEXT("Sentinel");
	Met.DayNumber = 3;
	Met.ColorSet = 2;
	Met.MoveSet = 5;
	Met.WeakLayout = 1;
	Player.Notebook.RecordGuardian(Met, 2, true);
	FGolemStoneReward& Reward = Player.StoneRewardsClaimed.AddDefaulted_GetRef();
	Reward.DistrictId = TEXT("Market");
	Reward.Difficulty = 1;
	TestTrue(TEXT("The player file is written"), Saves->SavePlayer(Player).IsSuccess());
	TestTrue(TEXT("The player file exists"), Saves->HasPlayerSave());
	TestTrue(TEXT("The player file is read back"), Saves->LoadPlayer(Loaded).IsSuccess());
	TestEqual(TEXT("DreamCoin"), Loaded.Profile.Wallet.DreamCoin, 142);
	TestTrue(TEXT("Weapon tier of each Golem"), Loaded.Profile.WeaponTiers == TArray<int32>({ 3, 1, 2 }));
	TestTrue(TEXT("Unlocked tarot"), Loaded.Profile.UnlockedTarot == Player.Profile.UnlockedTarot);
	TestTrue(TEXT("Unlocked books"), Loaded.Profile.UnlockedBooks == Player.Profile.UnlockedBooks);
	TestEqual(TEXT("Notebook pages"), Loaded.Notebook.Pages.Num(), 1);
	TestTrue(TEXT("The page holds the guardian that was met"), Loaded.Notebook.Pages.Num() == 1
		&& Loaded.Notebook.Pages[0].Guardian.SameCombination(Met) && Loaded.Notebook.Pages[0].Guardian.DayNumber == 3
		&& Loaded.Notebook.Pages[0].bDefeated && Loaded.Notebook.Pages[0].PartsKnown == 2);
	TestTrue(TEXT("Claimed stone rewards"), Loaded.StoneRewardsClaimed.Num() == 1
		&& Loaded.StoneRewardsClaimed[0].DistrictId == FName(TEXT("Market")) && Loaded.StoneRewardsClaimed[0].Difficulty == 1);
	TestEqual(TEXT("One stone list per Golem"), Loaded.OwnedStones.Num(), 3);
	TestEqual(TEXT("One socket list per Golem"), Loaded.SocketedStones.Num(), 3);

	// WorldSave: seed, day, districts, story flags, hours, today's guardians, clues.
	const FGolemWorldProgress World = GolemSaveTests::MakeWorld();
	TestTrue(TEXT("The world file is written"), Saves->SaveWorld(World).IsSuccess());
	TestTrue(TEXT("The world file is read back"), Saves->LoadWorld(LoadedWorld).IsSuccess());
	TestEqual(TEXT("World seed"), LoadedWorld.WorldSeed, 20261129);
	TestEqual(TEXT("Day number"), LoadedWorld.DayNumber, 4);
	TestEqual(TEXT("Districts"), LoadedWorld.Districts.Num(), 2);
	TestTrue(TEXT("District states"), LoadedWorld.FindDistrict(TEXT("Market")) != nullptr
		&& LoadedWorld.FindDistrict(TEXT("Market"))->State == EGolemDistrictState::Weakened
		&& LoadedWorld.FindDistrict(TEXT("Plaza"))->State == EGolemDistrictState::Locked);
	TestEqual(TEXT("Hours left: three minus a clue and a talk"), LoadedWorld.HoursLeft, 1);
	TestTrue(TEXT("Story flags"), LoadedWorld.StoryFlags.Contains(TEXT("Story_Market_Elder")));
	TestEqual(TEXT("Clues found"), LoadedWorld.GetCluesKnown(TEXT("Market")), 1);
	TestTrue(TEXT("Today's guardian"), LoadedWorld.FindGuardian(TEXT("Market")) != nullptr && World.FindGuardian(TEXT("Market")) != nullptr
		&& LoadedWorld.FindGuardian(TEXT("Market"))->SameCombination(*World.FindGuardian(TEXT("Market"))));
	TestFalse(TEXT("No night was running"), LoadedWorld.bNightInProgress);

	// A broken world is not written over a good one.
	FGolemWorldProgress Broken = World;
	Broken.Districts.Reset();
	TestFalse(TEXT("An invalid world is refused"), Saves->SaveWorld(Broken).IsSuccess());
	Saves->LoadWorld(LoadedWorld);
	TestEqual(TEXT("The good file is still there"), LoadedWorld.Districts.Num(), 2);
	FGolemPlayerSaveData BrokenPlayer = Player;
	BrokenPlayer.Profile.WeaponTiers.Reset();
	TestFalse(TEXT("An invalid player profile is refused"), Saves->SavePlayer(BrokenPlayer).IsSuccess());

	Saves->DeleteSaves();
	TestFalse(TEXT("Deleting removes the player file"), Saves->HasPlayerSave());
	TestFalse(TEXT("Deleting removes the world file"), Saves->HasWorldSave());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemSaveNightFlagTest, "Golem.Save.NightInProgressFlagAndVersions", GolemSaveTests::Flags)

bool FGolemSaveNightFlagTest::RunTest(const FString& Parameters)
{
	GolemSaveTests::FSession Session;
	UGolemSaveSubsystem* Saves = Session.Saves;
	if (Saves == nullptr)
	{
		AddError(TEXT("The save subsystem is missing."));
		return false;
	}
	// At the dream gate the flag is set; after each arena the earnings so far are written with it.
	FGolemWorldProgress World = GolemSaveTests::MakeWorld();
	World.bNightInProgress = true;
	World.NightEarnings.DistrictId = TEXT("Market");
	World.NightEarnings.Difficulty = 1;
	World.NightEarnings.bGatePassed = true;
	World.NightEarnings.ArenasCleared = 2;
	TestTrue(TEXT("A night in progress is saved"), Saves->SaveWorld(World).IsSuccess());

	// The game is closed here. The next launch reads the flag and what the team had earned.
	FGolemWorldProgress AfterRestart;
	TestTrue(TEXT("The world loads after a restart"), Saves->LoadWorld(AfterRestart).IsSuccess());
	TestTrue(TEXT("The flag says a night was running"), AfterRestart.bNightInProgress);
	TestEqual(TEXT("Earnings name the district"), AfterRestart.NightEarnings.DistrictId, FName(TEXT("Market")));
	TestTrue(TEXT("Earnings include the gate"), AfterRestart.NightEarnings.bGatePassed);
	TestEqual(TEXT("Earnings count the arenas passed"), AfterRestart.NightEarnings.ArenasCleared, 2);
	TestFalse(TEXT("The guardian was not beaten"), AfterRestart.NightEarnings.bGuardianDefeated);

	// Wake clears the flag and the earnings, and that is what the next save holds.
	AfterRestart.bNightInProgress = false;
	AfterRestart.NightEarnings = FGolemNightEarnings();
	Saves->SaveWorld(AfterRestart);
	FGolemWorldProgress AfterWake;
	Saves->LoadWorld(AfterWake);
	TestFalse(TEXT("After Wake no night is running"), AfterWake.bNightInProgress);
	TestEqual(TEXT("After Wake nothing is owed"), AfterWake.NightEarnings.ArenasCleared, 0);

	// Versions: an older file is brought up to date, a newer one is refused.
	UGolemPlayerSave* Old = NewObject<UGolemPlayerSave>();
	Old->Version = 0;
	Old->Data.Profile.WeaponTiers = { 2 };
	Old->Data.OwnedStones.Reset();
	Old->Data.Profile.Wallet.DreamCoin = 55;
	TestTrue(TEXT("A version-0 player file converts"), GolemSaveRules::MigratePlayer(*Old).IsSuccess());
	TestEqual(TEXT("It becomes the current version"), Old->Version, UGolemPlayerSave::CurrentVersion);
	TestTrue(TEXT("Missing weapon tiers start at 1; existing ones are kept"),
		Old->Data.Profile.WeaponTiers == TArray<int32>({ 2, 1, 1 }));
	TestEqual(TEXT("Stone lists get their three entries"), Old->Data.OwnedStones.Num(), 3);
	TestEqual(TEXT("DreamCoin is kept"), Old->Data.Profile.Wallet.DreamCoin, 55);
	UGolemPlayerSave* Newer = NewObject<UGolemPlayerSave>();
	Newer->Version = UGolemPlayerSave::CurrentVersion + 1;
	TestEqual(TEXT("A newer player file is refused"), GolemSaveRules::MigratePlayer(*Newer).Error, EGolemError::InvalidRevision);
	UGolemWorldSave* NewerWorld = NewObject<UGolemWorldSave>();
	NewerWorld->Version = UGolemWorldSave::CurrentVersion + 1;
	NewerWorld->Progress = World;
	TestEqual(TEXT("A newer world file is refused"), GolemSaveRules::MigrateWorld(*NewerWorld).Error, EGolemError::InvalidRevision);
	UGolemWorldSave* OldWorld = NewObject<UGolemWorldSave>();
	OldWorld->Version = 0;
	OldWorld->Progress = World;
	OldWorld->Progress.DayNumber = 0;
	TestTrue(TEXT("A version-0 world converts"), GolemSaveRules::MigrateWorld(*OldWorld).IsSuccess());
	TestEqual(TEXT("Its day counter is repaired"), OldWorld->Progress.DayNumber, 1);

	// Two profiles never share files.
	const FString First = Saves->GetWorldSlotName();
	Saves->DeleteSaves();
	Saves->SetSlotPrefix(TEXT("Golem Automation/..\\Other"));
	TestNotEqual(TEXT("Another prefix is another file"), Saves->GetWorldSlotName(), First);
	TestFalse(TEXT("A prefix is reduced to a safe file name"), Saves->GetWorldSlotName().Contains(TEXT("/"))
		|| Saves->GetWorldSlotName().Contains(TEXT("\\")) || Saves->GetWorldSlotName().Contains(TEXT("..")));
	return true;
}

#endif
