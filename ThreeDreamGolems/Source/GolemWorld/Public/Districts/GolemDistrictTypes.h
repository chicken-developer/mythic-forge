#pragma once

#include "CoreMinimal.h"
#include "Types/GolemResult.h"
#include "GolemDistrictTypes.generated.h"

/** DEV_SPEC section 11: how much colour a district has left. */
UENUM(BlueprintType)
enum class EGolemDistrictState : uint8
{
	/** Fully grey; cannot be entered or dreamed. */
	Locked,
	/** Works fully. */
	Normal,
	/** Its day function is reduced. */
	Weakened,
	/** Its day function is suspended. */
	Critical
};

/** The three parts of a guardian a clue reveals, always in this order (DEV_SPEC section 7). */
UENUM(BlueprintType)
enum class EGolemCluePart : uint8
{
	ColorSet,
	WeakLayout,
	MoveSet
};

constexpr int32 GolemCluePartCount = 3;

USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemDistrictProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|District")
	FName DistrictId;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|District")
	EGolemDistrictState State = EGolemDistrictState::Locked;

	/** Highest difficulty won here; 0 when the district was never won. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|District")
	int32 ClearedDifficulty = 0;

	/** Day the district opened; breaks ties when Little Princess suggests a district. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|District")
	int32 UnlockedOnDay = 0;
};

/** How many choices one guardian frame offers for each generated part. */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemGuardianShape
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Guardian", meta = (ClampMin = "1"))
	int32 ColorSets = 4;

	/** Moves of the frame; the generator picks two of them. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Guardian", meta = (ClampMin = "2"))
	int32 Moves = 4;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Guardian", meta = (ClampMin = "1"))
	int32 WeakLayouts = 3;

	/** Unordered pairs of moves: 6 for 4 moves. */
	int32 MoveSetCount() const
	{
		return Moves * (Moves - 1) / 2;
	}

	/** 4 x 6 x 3 = 72 for the starting values. */
	int32 Combinations() const
	{
		return ColorSets * MoveSetCount() * WeakLayouts;
	}

	FGolemResult Validate() const;
};

/** The guardian of one district for one day: three indices into the frame's data. */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemGuardianPlan
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Guardian")
	FName DistrictId;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Guardian")
	FName FrameId;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Guardian")
	int32 ColorSet = 0;

	/** Index of the pair of moves, see GolemGuardianGenerator::MovesOfSet. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Guardian")
	int32 MoveSet = 0;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Guardian")
	int32 WeakLayout = 0;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Guardian")
	int32 DayNumber = 0;

	bool IsValid() const
	{
		return !DistrictId.IsNone() && !FrameId.IsNone() && DayNumber > 0;
	}

	bool SameCombination(const FGolemGuardianPlan& Other) const
	{
		return ColorSet == Other.ColorSet && MoveSet == Other.MoveSet && WeakLayout == Other.WeakLayout;
	}
};

USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemClueProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Clues")
	FName DistrictId;

	/** 0 to 3: colours, then weak layout, then moves. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Clues")
	int32 PartsKnown = 0;
};

/** What the team has earned so far tonight; paid out at Wake, also after a quit (DEV_SPEC section 2). */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemNightEarnings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Night")
	FName DistrictId;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Night")
	int32 Difficulty = 1;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Night")
	bool bGatePassed = false;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Night")
	int32 ArenasCleared = 0;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World|Night")
	bool bGuardianDefeated = false;
};

/** Everything the host's world remembers (DEV_SPEC section 14, WorldSave). Guests play in this world. */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemWorldProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	int32 WorldSeed = 0;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	int32 DayNumber = 1;

	/**
	 * The night of DayNumber is over and the next morning has not begun: the team is on the result
	 * screen. A game closed there opens on the morning of the next day, not on the same day again.
	 */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	bool bDayOver = false;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	TArray<FGolemDistrictProgress> Districts;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	TArray<FName> StoryFlags;

	/** Free hours left today; one pool for the whole team. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	int32 HoursLeft = 0;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	TArray<FGolemGuardianPlan> TodayGuardians;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	TArray<FGolemClueProgress> CluesFound;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	bool bNightInProgress = false;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|World")
	FGolemNightEarnings NightEarnings;

	FGolemDistrictProgress* FindDistrict(FName DistrictId);
	const FGolemDistrictProgress* FindDistrict(FName DistrictId) const;
	const FGolemGuardianPlan* FindGuardian(FName DistrictId) const;

	/** How many parts of today's guardian of this district the team knows. */
	int32 GetCluesKnown(FName DistrictId) const;
	bool KnowsPart(FName DistrictId, EGolemCluePart Part) const;
};

/** What the generator needs to know about a district. */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemDistrictSetup
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District")
	FName DistrictId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District")
	FName FrameId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District")
	FGolemGuardianShape Shape;
};

/** What one night did to its district. */
struct GOLEMWORLD_API FGolemNightChange
{
	EGolemDistrictState Before = EGolemDistrictState::Locked;
	EGolemDistrictState After = EGolemDistrictState::Locked;
	bool bFirstWin = false;

	/** The next district, opened by a first win; None otherwise. */
	FName UnlockedDistrict;
};

namespace GolemDistrictRules
{
	/** A won night makes the district one step better, up to Normal. */
	GOLEMWORLD_API EGolemDistrictState AfterWin(EGolemDistrictState State);

	/** A lost night makes it one step worse, down to Critical. A district is never lost for good. */
	GOLEMWORLD_API EGolemDistrictState AfterLoss(EGolemDistrictState State);

	GOLEMWORLD_API bool IsOpen(EGolemDistrictState State);
}

namespace GolemGuardianGenerator
{
	/**
	 * The guardian of DistrictId on DayNumber. It follows from the arguments alone, so every machine
	 * builds the same one, and two days in a row never give the same combination for one district
	 * (as long as the frame offers more than one).
	 */
	GOLEMWORLD_API FGolemGuardianPlan Generate(int32 WorldSeed, int32 DayNumber, const FGolemDistrictSetup& District);

	/** The two move indices of a move set, lower first. False when the index is out of range. */
	GOLEMWORLD_API bool MovesOfSet(int32 MoveSet, int32 MoveCount, int32& OutFirst, int32& OutSecond);
}

namespace GolemNightPlan
{
	/** Seed of one night; sent to clients once at the dream gate. */
	GOLEMWORLD_API int32 NightSeed(int32 WorldSeed, int32 DayNumber, FName DistrictId);

	/** Which of the district's arena volumes are fought tonight, in path order. */
	GOLEMWORLD_API TArray<int32> ChooseArenas(int32 NightSeed, int32 TotalVolumes, int32 Pick);
}

namespace GolemWorldRules
{
	/** A fresh world: the first district of Order is Weakened, the others Locked (DEV_SPEC section 11). */
	GOLEMWORLD_API FGolemWorldProgress NewWorld(int32 WorldSeed, const TArray<FName>& DistrictOrder);

	/** Morning: full hours, yesterday's clues are void, every open district gets today's guardian. */
	GOLEMWORLD_API void BeginDay(FGolemWorldProgress& Progress, int32 HoursPerDay, const TArray<FGolemDistrictSetup>& Districts);

	/** Applies a won or lost night to its district; a first win opens the next one in DistrictOrder. */
	GOLEMWORLD_API FGolemResult ApplyNightResult(FGolemWorldProgress& Progress, FName DistrictId, bool bWon, int32 Difficulty,
		const TArray<FName>& DistrictOrder, FGolemNightChange& OutChange);

	/** Little Princess's morning hint: the district in the worst state, the newest one on a tie. */
	GOLEMWORLD_API FName SuggestDistrict(const FGolemWorldProgress& Progress);

	/** Rejects a save that could not have come from the rules above. */
	GOLEMWORLD_API FGolemResult Validate(const FGolemWorldProgress& Progress);
}
