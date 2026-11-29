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

	FGolemPlayerSaveData();
};

UCLASS()
class GOLEMSAVE_API UGolemPlayerSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Raised whenever the layout below changes; older files are converted on load. */
	static constexpr int32 CurrentVersion = 1;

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
