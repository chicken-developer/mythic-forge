#include "Saves/GolemSaveSubsystem.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/GolemProfile.h"

DEFINE_LOG_CATEGORY_STATIC(LogGolemSave, Log, All);

namespace
{
	constexpr int32 GolemSaveUserIndex = 0;
	constexpr int32 GolemSaveGolemCount = 3;

	/** Separate profiles and automated tests name their own save files. */
	TAutoConsoleVariable<FString> CVarGolemSaveSlot(TEXT("golem.SaveSlot"), TEXT("Golem"),
		TEXT("Prefix of the two save files of the day and night loop. \"Golem\" means: the name of the local profile."));
}

FString UGolemSaveSubsystem::ResolveSlotPrefix(const UWorld* World)
{
	FString Slot = CVarGolemSaveSlot.GetValueOnGameThread();
	if (Slot.IsEmpty() || Slot == TEXT("Golem"))
	{
		Slot = GolemProfile::GetName();
	}
#if WITH_EDITOR
	// The host of a play-in-editor session is instance 0; every other instance is a guest, also while it is in no room.
	if (World != nullptr && World->WorldType == EWorldType::PIE && World->GetPackage()->GetPIEInstanceID() > 0)
	{
		Slot += FString::Printf(TEXT("_Guest%d"), World->GetPackage()->GetPIEInstanceID());
	}
#endif
	return Slot;
}

FGolemResult GolemSaveRules::ValidatePlayer(const FGolemPlayerSaveData& Data)
{
	const FGolemResult Profile = Data.Profile.Validate();
	if (!Profile.IsSuccess())
	{
		return Profile;
	}
	if (Data.OwnedStones.Num() != GolemSaveGolemCount || Data.SocketedStones.Num() != GolemSaveGolemCount || Data.PendingNight.Coins < 0
		|| Data.PendingNight.NightKey.Len() > 64)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("PlayerSaveShape"), FText::GetEmpty());
	}
	return FGolemResult::Success();
}

int32 GolemSaveRules::SettlePendingNight(FGolemPlayerSaveData& Data, const FString& CurrentNightKey)
{
	if (!Data.PendingNight.IsSet() || (!CurrentNightKey.IsEmpty() && Data.PendingNight.NightKey == CurrentNightKey))
	{
		return 0;
	}
	const int32 Coins = FMath::Max(Data.PendingNight.Coins, 0);
	Data.Profile.Wallet.DreamCoin += Coins;
	Data.PendingNight = FGolemPendingNight();
	return Coins;
}

int32 GolemSaveRules::NightPayout(const int32 FullCoins, const int32 OwedAtLeaving, const bool bFileStillPending)
{
	return bFileStillPending ? FMath::Max(FullCoins, 0) : FMath::Max(FullCoins - FMath::Max(OwedAtLeaving, 0), 0);
}

bool GolemSaveRules::TryClaimStoneReward(FGolemPlayerSaveData& Data, const FName DistrictId, const int32 Difficulty)
{
	if (DistrictId.IsNone() || Difficulty < 1)
	{
		return false;
	}
	const bool bClaimed = Data.StoneRewardsClaimed.ContainsByPredicate([DistrictId, Difficulty](const FGolemStoneReward& Reward)
	{
		return Reward.DistrictId == DistrictId && Reward.Difficulty == Difficulty;
	});
	if (bClaimed)
	{
		return false;
	}
	FGolemStoneReward& Reward = Data.StoneRewardsClaimed.AddDefaulted_GetRef();
	Reward.DistrictId = DistrictId;
	Reward.Difficulty = Difficulty;
	return true;
}

FGolemPlayerSaveData::FGolemPlayerSaveData()
{
	OwnedStones.SetNum(GolemSaveGolemCount);
	SocketedStones.SetNum(GolemSaveGolemCount);
}

FGolemResult GolemSaveRules::MigratePlayer(UGolemPlayerSave& Save)
{
	if (Save.Version > UGolemPlayerSave::CurrentVersion)
	{
		return FGolemResult::Failure(EGolemError::InvalidRevision, TEXT("PlayerSaveNewer"),
			NSLOCTEXT("GolemSave", "PlayerNewer", "This save was written by a newer version of the game."));
	}
	if (Save.Version < 1)
	{
		// Files from before version 1 could miss the per-Golem arrays.
		Save.Data.Profile.WeaponTiers.SetNum(GolemSaveGolemCount);
		for (int32& Tier : Save.Data.Profile.WeaponTiers)
		{
			Tier = FMath::Max(Tier, 1);
		}
		Save.Data.OwnedStones.SetNum(GolemSaveGolemCount);
		Save.Data.SocketedStones.SetNum(GolemSaveGolemCount);
		Save.Data.Profile.Wallet.DreamCoin = FMath::Max(Save.Data.Profile.Wallet.DreamCoin, 0);
	}
	Save.Version = UGolemPlayerSave::CurrentVersion;
	return Save.Data.Profile.Validate();
}

FGolemResult GolemSaveRules::MigrateWorld(UGolemWorldSave& Save)
{
	if (Save.Version > UGolemWorldSave::CurrentVersion)
	{
		return FGolemResult::Failure(EGolemError::InvalidRevision, TEXT("WorldSaveNewer"),
			NSLOCTEXT("GolemSave", "WorldNewer", "This world was saved by a newer version of the game."));
	}
	if (Save.Version < 1)
	{
		Save.Progress.DayNumber = FMath::Max(Save.Progress.DayNumber, 1);
		Save.Progress.HoursLeft = FMath::Max(Save.Progress.HoursLeft, 0);
	}
	Save.Version = UGolemWorldSave::CurrentVersion;
	return GolemWorldRules::Validate(Save.Progress);
}

void UGolemSaveSubsystem::SetSlotPrefix(const FString& InPrefix)
{
	// Slot names become file names: keep them to letters, digits, '_' and '-'.
	FString Clean;
	for (const TCHAR Character : InPrefix)
	{
		if (FChar::IsAlnum(Character) || Character == TEXT('_') || Character == TEXT('-'))
		{
			Clean.AppendChar(Character);
		}
	}
	SlotPrefix = Clean.IsEmpty() ? FString(TEXT("Golem")) : Clean;
}

FString UGolemSaveSubsystem::GetPlayerSlotName() const
{
	return SlotPrefix + TEXT("_PlayerSave");
}

FString UGolemSaveSubsystem::GetWorldSlotName() const
{
	return SlotPrefix + TEXT("_WorldSave");
}

bool UGolemSaveSubsystem::HasPlayerSave() const
{
	return UGameplayStatics::DoesSaveGameExist(GetPlayerSlotName(), GolemSaveUserIndex);
}

bool UGolemSaveSubsystem::HasWorldSave() const
{
	return UGameplayStatics::DoesSaveGameExist(GetWorldSlotName(), GolemSaveUserIndex);
}

FGolemResult UGolemSaveSubsystem::LoadPlayer(FGolemPlayerSaveData& OutData) const
{
	if (!HasPlayerSave())
	{
		return FGolemResult::Failure(EGolemError::NotFound, TEXT("PlayerSave"), FText::GetEmpty());
	}
	UGolemPlayerSave* Save = Cast<UGolemPlayerSave>(UGameplayStatics::LoadGameFromSlot(GetPlayerSlotName(), GolemSaveUserIndex));
	if (Save == nullptr)
	{
		UE_LOG(LogGolemSave, Warning, TEXT("Player save %s exists but could not be read."), *GetPlayerSlotName());
		return FGolemResult::Failure(EGolemError::LoadFailed, TEXT("PlayerSave"), FText::GetEmpty());
	}
	const FGolemResult Migration = GolemSaveRules::MigratePlayer(*Save);
	if (!Migration.IsSuccess())
	{
		return Migration;
	}
	OutData = Save->Data;
	return FGolemResult::Success();
}

FGolemResult UGolemSaveSubsystem::SavePlayer(const FGolemPlayerSaveData& Data) const
{
	const FGolemResult Validation = Data.Profile.Validate();
	if (!Validation.IsSuccess() || Data.PendingNight.Coins < 0)
	{
		return Validation.IsSuccess() ? FGolemResult::Failure(EGolemError::InvalidData, TEXT("PlayerSaveShape"), FText::GetEmpty()) : Validation;
	}
	UGolemPlayerSave* Save = NewObject<UGolemPlayerSave>();
	Save->Data = Data;
	Save->Data.OwnedStones.SetNum(GolemSaveGolemCount);
	Save->Data.SocketedStones.SetNum(GolemSaveGolemCount);
	return UGameplayStatics::SaveGameToSlot(Save, GetPlayerSlotName(), GolemSaveUserIndex)
		? FGolemResult::Success() : FGolemResult::Failure(EGolemError::InvalidState, TEXT("PlayerSaveWrite"), FText::GetEmpty());
}

FGolemResult UGolemSaveSubsystem::LoadWorld(FGolemWorldProgress& OutProgress) const
{
	if (!HasWorldSave())
	{
		return FGolemResult::Failure(EGolemError::NotFound, TEXT("WorldSave"), FText::GetEmpty());
	}
	UGolemWorldSave* Save = Cast<UGolemWorldSave>(UGameplayStatics::LoadGameFromSlot(GetWorldSlotName(), GolemSaveUserIndex));
	if (Save == nullptr)
	{
		UE_LOG(LogGolemSave, Warning, TEXT("World save %s exists but could not be read."), *GetWorldSlotName());
		return FGolemResult::Failure(EGolemError::LoadFailed, TEXT("WorldSave"), FText::GetEmpty());
	}
	const FGolemResult Migration = GolemSaveRules::MigrateWorld(*Save);
	if (!Migration.IsSuccess())
	{
		return Migration;
	}
	OutProgress = Save->Progress;
	return FGolemResult::Success();
}

FGolemResult UGolemSaveSubsystem::SaveWorld(const FGolemWorldProgress& Progress) const
{
	const FGolemResult Validation = GolemWorldRules::Validate(Progress);
	if (!Validation.IsSuccess())
	{
		return Validation;
	}
	UGolemWorldSave* Save = NewObject<UGolemWorldSave>();
	Save->Progress = Progress;
	return UGameplayStatics::SaveGameToSlot(Save, GetWorldSlotName(), GolemSaveUserIndex)
		? FGolemResult::Success() : FGolemResult::Failure(EGolemError::InvalidState, TEXT("WorldSaveWrite"), FText::GetEmpty());
}

void UGolemSaveSubsystem::DeleteSaves() const
{
	UGameplayStatics::DeleteGameInSlot(GetPlayerSlotName(), GolemSaveUserIndex);
	UGameplayStatics::DeleteGameInSlot(GetWorldSlotName(), GolemSaveUserIndex);
}
