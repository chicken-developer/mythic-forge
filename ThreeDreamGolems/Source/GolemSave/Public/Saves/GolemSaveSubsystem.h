#pragma once

#include "CoreMinimal.h"
#include "Day/GolemDayActions.h"
#include "Districts/GolemDistrictTypes.h"
#include "Economy/GolemEconomyTypes.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Types/GolemResult.h"
#include "GolemSaveSubsystem.generated.h"

/** The dream stones of one Golem. Dream stones arrive with milestone M3; the save already has their place. */
USTRUCT(BlueprintType)
struct GOLEMSAVE_API FGolemStoneList
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	TArray<FName> Stones;
};

/** A district and difficulty whose first-win dream stone this player already received. */
USTRUCT(BlueprintType)
struct GOLEMSAVE_API FGolemStoneReward
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	FName DistrictId;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	int32 Difficulty = 1;
};

/**
 * What a guest still has to receive for a night they left before its end (DEV_SPEC section 13: a
 * guest who leaves gets the DreamCoin up to the last arena passed). The host writes it into the
 * guest's file at every save of a night; it is paid out the next time the file is used anywhere
 * but in that same night.
 */
USTRUCT(BlueprintType)
struct GOLEMSAVE_API FGolemPendingNight
{
	GENERATED_BODY()

	/** The host's name for the night; empty when nothing is pending. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	FString NightKey;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	int32 Coins = 0;

	bool IsSet() const { return !NightKey.IsEmpty(); }
};

/** DEV_SPEC section 14, PlayerSave: what a player carries into any room. */
USTRUCT(BlueprintType)
struct GOLEMSAVE_API FGolemPlayerSaveData
{
	GENERATED_BODY()

	/** DreamCoin, WeaponLevel[3], UnlockedTarot, UnlockedBooks. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	FGolemPlayerProfile Profile;

	/** One list per Golem slot. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	TArray<FGolemStoneList> OwnedStones;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	TArray<FGolemStoneList> SocketedStones;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	FGolemNotebook Notebook;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	TArray<FGolemStoneReward> StoneRewardsClaimed;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Save")
	FGolemPendingNight PendingNight;

	FGolemPlayerSaveData();
};

UCLASS()
class GOLEMSAVE_API UGolemPlayerSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Raised whenever the layout below changes; older files are converted on load. */
	static constexpr int32 CurrentVersion = 2;

	UPROPERTY(SaveGame)
	int32 Version = CurrentVersion;

	UPROPERTY(SaveGame)
	FGolemPlayerSaveData Data;
};

/** DEV_SPEC section 14, WorldSave: the host's world. */
UCLASS()
class GOLEMSAVE_API UGolemWorldSave : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY(SaveGame)
	int32 Version = CurrentVersion;

	/** WorldSeed, DayNumber, districts, StoryFlags, HoursLeft, TodayGuardians, CluesFound, bNightInProgress, NightEarnings. */
	UPROPERTY(SaveGame)
	FGolemWorldProgress Progress;
};

namespace GolemSaveRules
{
	/** Brings an older player file to the current layout. Fails for a file written by a newer game. */
	GOLEMSAVE_API FGolemResult MigratePlayer(UGolemPlayerSave& Save);
	GOLEMSAVE_API FGolemResult MigrateWorld(UGolemWorldSave& Save);

	/** A player file as a host accepts it from a guest: a valid profile, three Golems' worth of lists, nothing negative. */
	GOLEMSAVE_API FGolemResult ValidatePlayer(const FGolemPlayerSaveData& Data);

	/**
	 * Pays out what a left night still owes, unless the file is being used in that same night again
	 * (then the night's own end pays). Returns the DreamCoin added to the wallet.
	 */
	GOLEMSAVE_API int32 SettlePendingNight(FGolemPlayerSaveData& Data, const FString& CurrentNightKey);

	/**
	 * What the end of a night pays a player who left it for a while and came back. A file that still
	 * names this night as pending was never paid for it: the full amount. A file that does not was
	 * paid what the player was owed at leaving somewhere else in between: only the rest.
	 */
	GOLEMSAVE_API int32 NightPayout(int32 FullCoins, int32 OwedAtLeaving, bool bFileStillPending);

	/**
	 * The first-win reward of a district and difficulty belongs to the player, in whoever's world they
	 * win it (DEV_SPEC section 14). True the first time, when it is recorded; false ever after.
	 */
	GOLEMSAVE_API bool TryClaimStoneReward(FGolemPlayerSaveData& Data, FName DistrictId, int32 Difficulty);
}

/**
 * Reads and writes the two save files. No state between sectors of a night is saved: a night that
 * was running when the game closed is known only by bNightInProgress and NightEarnings.
 */
UCLASS()
class GOLEMSAVE_API UGolemSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * The prefix of this machine's two files: the console variable golem.SaveSlot when something set
	 * it, else the name of the local profile. A guest that runs inside the editor process of its host
	 * (play-in-editor with two players) gets a suffix, so that it has a file of its own as it would
	 * on a machine of its own.
	 */
	static FString ResolveSlotPrefix(const UWorld* World);

	/** Tests and separate profiles use their own file names. */
	void SetSlotPrefix(const FString& InPrefix);
	FString GetPlayerSlotName() const;
	FString GetWorldSlotName() const;

	bool HasPlayerSave() const;
	bool HasWorldSave() const;

	/** NotFound when there is no file; the caller then starts from defaults. */
	FGolemResult LoadPlayer(FGolemPlayerSaveData& OutData) const;
	FGolemResult SavePlayer(const FGolemPlayerSaveData& Data) const;

	FGolemResult LoadWorld(FGolemWorldProgress& OutProgress) const;
	FGolemResult SaveWorld(const FGolemWorldProgress& Progress) const;

	/** Removes both files of the current prefix. */
	void DeleteSaves() const;

private:
	FString SlotPrefix = TEXT("Golem");
};
