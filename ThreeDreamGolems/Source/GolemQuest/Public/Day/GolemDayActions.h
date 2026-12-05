#pragma once

#include "CoreMinimal.h"
#include "Districts/GolemDistrictTypes.h"
#include "Types/GolemResult.h"
#include "GolemDayActions.generated.h"

/** DEV_SPEC section 11: the three things a free hour can be spent on. */
UENUM(BlueprintType)
enum class EGolemDayAction : uint8
{
	/** Reveals one part of a district's guardian. */
	Investigate,
	/** One weapon tier at the forge, paid in DreamCoin. */
	UpgradeWeapon,
	/** Opens a piece of the story. */
	Talk
};

/** One guardian a player has met, kept in that player's notebook. */
USTRUCT(BlueprintType)
struct GOLEMQUEST_API FGolemNotebookPage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Quest|Notebook")
	FGolemGuardianPlan Guardian;

	/** Parts of it the team had found out by day, 0 to 3. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Quest|Notebook")
	int32 PartsKnown = 0;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Quest|Notebook")
	bool bDefeated = false;
};

/** A player's notebook: the guardians met so far (DEV_SPEC sections 14 and 15). Today's clues live in the world. */
USTRUCT(BlueprintType)
struct GOLEMQUEST_API FGolemNotebook
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Quest|Notebook")
	TArray<FGolemNotebookPage> Pages;

	/** Adds the page of a guardian fought tonight; one page per district and day. */
	void RecordGuardian(const FGolemGuardianPlan& Guardian, int32 PartsKnown, bool bDefeated);
};

/**
 * The free hours of a day. The team shares one pool (DEV_SPEC section 18, point 2): whoever acts,
 * the hour comes out of it. Every function leaves the progress untouched when it fails.
 */
namespace GolemDayActions
{
	GOLEMQUEST_API FGolemResult TrySpendHour(FGolemWorldProgress& Progress);

	/**
	 * One hour at a clue point of an open district: the next part of today's guardian there becomes
	 * known to the whole team, in the order colours, weak layout, moves.
	 */
	GOLEMQUEST_API FGolemResult TryInvestigate(FGolemWorldProgress& Progress, FName DistrictId, EGolemCluePart& OutPart);

	/** Whether a talk can start: the piece was not told yet and an hour is left. Changes nothing. */
	GOLEMQUEST_API FGolemResult CanTalk(const FGolemWorldProgress& Progress, FName StoryFlag);

	/** One hour with a story NPC: records the flag of that piece of story. Each piece is told once. */
	GOLEMQUEST_API FGolemResult TryTalk(FGolemWorldProgress& Progress, FName StoryFlag);

	/** Whether an hour at the forge of this district can be started; the hour is spent after the payment. */
	GOLEMQUEST_API FGolemResult CanUseForge(const FGolemWorldProgress& Progress, FName DistrictId, bool bOpenWhenCritical);

	GOLEMQUEST_API bool HasStoryFlag(const FGolemWorldProgress& Progress, FName StoryFlag);

	/** False when the flag was already set. */
	GOLEMQUEST_API bool AddStoryFlag(FGolemWorldProgress& Progress, FName StoryFlag);
}
