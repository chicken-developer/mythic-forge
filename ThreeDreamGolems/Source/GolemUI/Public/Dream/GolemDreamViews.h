#pragma once

#include "CoreMinimal.h"
#include "Day/GolemDayActions.h"
#include "Districts/GolemDistrictTypes.h"
#include "GolemDreamViews.generated.h"

/** Everything the night result screen shows (DEV_SPEC section 10). The host fills it at Wake. */
USTRUCT(BlueprintType)
struct GOLEMUI_API FGolemNightResult
{
	GENERATED_BODY()

	/** False until a night has ended in this session. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	bool bValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	int32 DayNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	bool bWon = false;

	/** The game was closed during the night; this is what the next launch shows. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	bool bInterrupted = false;

	/** The team woke from the opening dream: no night of the loop, nothing won or lost. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	bool bIntro = false;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	int32 ArenasCleared = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	int32 ArenaCount = 3;

	/** DreamCoin each Golem earned. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	int32 CoinsPerGolem = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	FName DistrictId;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	EGolemDistrictState StateBefore = EGolemDistrictState::Locked;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	EGolemDistrictState StateAfter = EGolemDistrictState::Locked;

	/** Opened by a first win; None otherwise. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	FName UnlockedDistrict;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	bool bFirstWin = false;

	/** True when the team reached the guardian: its page is new in the notebook. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	bool bGuardianMet = false;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|UI|NightResult")
	FGolemGuardianPlan Guardian;
};

/** The words for the parts of one guardian; the screen that knows the frame's data supplies them. */
struct GOLEMUI_API FGolemGuardianWords
{
	FString Colors;
	FString WeakLayout;
	FString Moves;
};

DECLARE_DELEGATE_RetVal_OneParam(FGolemGuardianWords, FGolemDescribeGuardian, const FGolemGuardianPlan&);

/**
 * The text of the grey-box screens of M1, built from game state with no canvas or widget, so the
 * same lines can be drawn by the HUD now and bound to CommonUI widgets in M2, and tested either way.
 */
namespace GolemDreamViews
{
	GOLEMUI_API FText StateName(EGolemDistrictState State);

	/** What the notebook says about a piece of story that was heard: the row "Story.<flag>" of the text table. */
	GOLEMUI_API FText StoryLine(FName StoryFlag);

	/** The free-hour slots in the corner: one mark per hour of the day, the spent ones empty. */
	GOLEMUI_API FString HourSlots(int32 HoursLeft, int32 HoursPerDay);

	/** Night result screen: outcome, arenas, DreamCoin, district change, what opened, the new notebook page. */
	GOLEMUI_API TArray<FText> NightResultLines(const FGolemNightResult& Result);

	/**
	 * Notebook: today's clues per open district (unknown parts show as "?"), the guardians met so far,
	 * and the pieces of story opened.
	 */
	GOLEMUI_API TArray<FText> NotebookLines(const FGolemWorldProgress& World, const FGolemNotebook& Notebook,
		const FGolemDescribeGuardian& Describe);
}
