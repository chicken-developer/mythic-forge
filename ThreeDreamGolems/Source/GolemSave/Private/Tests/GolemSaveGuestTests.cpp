#include "Saves/GolemSaveSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemSaveGuestRulesTest, "Golem.Save.GuestPendingNightAndRewardOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemSaveGuestRulesTest::RunTest(const FString& Parameters)
{
	// DEV_SPEC section 13: a guest who leaves during a night gets the DreamCoin up to the last arena passed.
	FGolemPlayerSaveData Data;
	Data.Profile.Wallet.DreamCoin = 40;
	TestEqual(TEXT("A file with nothing pending pays nothing"), GolemSaveRules::SettlePendingNight(Data, TEXT("tonight")), 0);
	Data.PendingNight.NightKey = TEXT("night-a");
	Data.PendingNight.Coins = 22;
	TestEqual(TEXT("Back in the same night nothing is paid yet: its own end pays"), GolemSaveRules::SettlePendingNight(Data, TEXT("night-a")), 0);
	TestTrue(TEXT("And the file still names the night"), Data.PendingNight.IsSet() && Data.Profile.Wallet.DreamCoin == 40);
	TestEqual(TEXT("Used in another night the 22 are paid"), GolemSaveRules::SettlePendingNight(Data, TEXT("night-b")), 22);
	TestTrue(TEXT("Into the wallet, once"), Data.Profile.Wallet.DreamCoin == 62 && !Data.PendingNight.IsSet());
	TestEqual(TEXT("A second use pays nothing more"), GolemSaveRules::SettlePendingNight(Data, TEXT("night-b")), 0);
	Data.PendingNight.NightKey = TEXT("night-c");
	Data.PendingNight.Coins = 15;
	TestEqual(TEXT("By day, with no night running, it is paid too"), GolemSaveRules::SettlePendingNight(Data, FString()), 15);
	TestEqual(TEXT("The wallet has all of it"), Data.Profile.Wallet.DreamCoin, 77);

	// Leaving and coming back in the same night.
	TestEqual(TEXT("A file that still names the night gets the whole night"), GolemSaveRules::NightPayout(106, 22, true), 106);
	TestEqual(TEXT("A file that was paid the 22 elsewhere gets the rest"), GolemSaveRules::NightPayout(106, 22, false), 84);
	TestEqual(TEXT("Never less than nothing"), GolemSaveRules::NightPayout(15, 22, false), 0);

	// DEV_SPEC section 14: the first-win reward is claimed once for a district and difficulty, per player.
	TestTrue(TEXT("The first win of Market at difficulty 1 is new"), GolemSaveRules::TryClaimStoneReward(Data, TEXT("Market"), 1));
	TestFalse(TEXT("A second win of it is not"), GolemSaveRules::TryClaimStoneReward(Data, TEXT("Market"), 1));
	TestTrue(TEXT("Difficulty 2 of the same district is new"), GolemSaveRules::TryClaimStoneReward(Data, TEXT("Market"), 2));
	TestTrue(TEXT("Another district is new"), GolemSaveRules::TryClaimStoneReward(Data, TEXT("Plaza"), 1));
	TestFalse(TEXT("No district, no reward"), GolemSaveRules::TryClaimStoneReward(Data, NAME_None, 1));
	TestEqual(TEXT("Three claims are on file"), Data.StoneRewardsClaimed.Num(), 3);

	// What a host accepts from a guest.
	TestTrue(TEXT("A fresh file is accepted"), GolemSaveRules::ValidatePlayer(FGolemPlayerSaveData()).IsSuccess());
	TestTrue(TEXT("So is this one"), GolemSaveRules::ValidatePlayer(Data).IsSuccess());
	FGolemPlayerSaveData Bad = Data;
	Bad.PendingNight.Coins = -5;
	TestFalse(TEXT("Negative pending DreamCoin is refused"), GolemSaveRules::ValidatePlayer(Bad).IsSuccess());
	Bad = Data;
	Bad.OwnedStones.SetNum(1);
	TestFalse(TEXT("A file without a stone list for each Golem is refused"), GolemSaveRules::ValidatePlayer(Bad).IsSuccess());
	Bad = Data;
	Bad.Profile.Wallet.DreamCoin = -1;
	TestFalse(TEXT("A negative wallet is refused"), GolemSaveRules::ValidatePlayer(Bad).IsSuccess());

	// The pending night survives the trip through a file.
	UGolemPlayerSave* Save = NewObject<UGolemPlayerSave>();
	Save->Version = 1;
	Save->Data = Data;
	TestTrue(TEXT("A version 1 file is brought up to date"), GolemSaveRules::MigratePlayer(*Save).IsSuccess()
		&& Save->Version == UGolemPlayerSave::CurrentVersion);
	return true;
}

#endif
