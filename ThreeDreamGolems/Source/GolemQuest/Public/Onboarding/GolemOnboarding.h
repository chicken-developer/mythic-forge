#pragma once

#include "CoreMinimal.h"
#include "Assets/GolemDefinition.h"
#include "Districts/GolemDistrictTypes.h"
#include "Types/GolemResult.h"
#include "GolemOnboarding.generated.h"

/** One thing the opening dream asks the players to do, and how often (DEV_SPEC section 16). */
USTRUCT(BlueprintType)
struct GOLEMQUEST_API FGolemIntroStep
{
	GENERATED_BODY()

	/** LightAttack, HeavyAttack, Dodge or RestoreXenon; also the row "Intro.Step.<id>" of the text table. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|Onboarding")
	FName StepId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|Onboarding", meta = (ClampMin = "1"))
	int32 Required = 1;
};

/** Where the team is in the opening dream. Every machine receives it. */
USTRUCT(BlueprintType)
struct GOLEMQUEST_API FGolemIntroState
{
	GENERATED_BODY()

	/** False once the opening dream is over, and in every later session. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Quest|Onboarding")
	bool bActive = false;

	/** Index into the steps; equal to their number while Xeros is there. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Quest|Onboarding")
	int32 StepIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Quest|Onboarding")
	FName StepId;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Quest|Onboarding")
	int32 Done = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Quest|Onboarding")
	int32 Required = 0;

	/** Xeros has come: the fight that cannot be won. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Quest|Onboarding")
	bool bXeros = false;

	/** Host time Xeros appeared. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Quest|Onboarding")
	double XerosStartServerTime = 0.0;
};

/** What the guided first day asks for next (DEV_SPEC section 16: one clue, one talk, then the dream gate). */
UENUM(BlueprintType)
enum class EGolemGuideStep : uint8
{
	/** Not a guided day. */
	None,
	Investigate,
	Talk,
	Gate
};

/**
 * The numbers and names of the three story marks a new player is led through (DEV_SPEC section 16,
 * first three rows): the opening dream, the guided first day, the first night in the market.
 */
UCLASS(BlueprintType)
class GOLEMQUEST_API UGolemOnboardingDefinition : public UGolemDefinition
{
	GENERATED_BODY()

public:
	UGolemOnboardingDefinition();

	/** Authoring API; rejected values leave the definition unchanged. */
	FGolemResult TrySetIntro(const TArray<FGolemIntroStep>& InSteps, const FPrimaryAssetId& InPracticeXenon, const FPrimaryAssetId& InXeros,
		float InXerosMinSeconds, float InXerosMaxSeconds, float InProtectHealthFraction);
	FGolemResult TrySetFirstNight(float InMixedVoidChance, bool bInCardAtFirstArena);
	FGolemResult TrySetConversations(const FPrimaryAssetId& InWakeConversation);
	FGolemResult ValidateOnboarding() const;

	const TArray<FGolemIntroStep>& GetIntroSteps() const { return IntroSteps; }
	const FPrimaryAssetId& GetPracticeXenonId() const { return PracticeXenonId; }
	const FPrimaryAssetId& GetXerosId() const { return XerosId; }
	float GetXerosMinSeconds() const { return XerosMinSeconds; }
	float GetXerosMaxSeconds() const { return XerosMaxSeconds; }
	float GetProtectHealthFraction() const { return ProtectHealthFraction; }
	float GetFirstNightMixedVoidChance() const { return FirstNightMixedVoidChance; }
	bool IsCardAtFirstArena() const { return bCardAtFirstArena; }
	const FPrimaryAssetId& GetWakeConversationId() const { return WakeConversationId; }

	/** Story flags of the three marks (DEV_SPEC section 16: every mark is a flag in StoryFlags). */
	static const FName IntroFlag;
	static const FName FirstDayFlag;
	static const FName FirstNightFlag;

private:
	/** The opening dream: light attack, heavy attack, dodge, then one Xenon with a one-colour void. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|Intro", meta = (AllowPrivateAccess = "true"))
	TArray<FGolemIntroStep> IntroSteps;

	/** The Xenon the first steps are practised on and the last step restores. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|Intro", meta = (AllowPrivateAccess = "true"))
	FPrimaryAssetId PracticeXenonId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|Intro", meta = (AllowPrivateAccess = "true"))
	FPrimaryAssetId XerosId;

	/** The team is certain to fall between these two times after Xeros appeared. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|Intro", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", Units = "s"))
	float XerosMinSeconds = 60.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|Intro", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", Units = "s"))
	float XerosMaxSeconds = 90.0f;

	/** Before the first of those times nobody is allowed to fall below this share of health. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|Intro", meta = (AllowPrivateAccess = "true", ClampMin = "0.01", ClampMax = "1.0"))
	float ProtectHealthFraction = 0.2f;

	/** First night: the first arena's Xenon asks for a mixed colour. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|FirstNight", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float FirstNightMixedVoidChance = 1.0f;

	/** First night: the first tarot card drops in the first arena, whatever the dice say. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|FirstNight", meta = (AllowPrivateAccess = "true"))
	bool bCardAtFirstArena = true;

	/** What Little Princess says on the first morning. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Quest|FirstDay", meta = (AllowPrivateAccess = "true"))
	FPrimaryAssetId WakeConversationId;
};

/** The rules of the three marks with no world of their own, so each can be tested with exact values. */
namespace GolemOnboarding
{
	/** The opening dream is played by a world that has not seen it and is not in the middle of a night. */
	GOLEMQUEST_API bool ShouldPlayIntro(const FGolemWorldProgress& Progress);

	/** The state at the start of the opening dream. */
	GOLEMQUEST_API FGolemIntroState StartIntro(const TArray<FGolemIntroStep>& Steps);

	/**
	 * A player did something the opening dream counts. True when that changed the state; the state
	 * moves on to the next step when the count is reached, and past the last step when Xeros is due.
	 */
	GOLEMQUEST_API bool CountIntroAction(FGolemIntroState& State, const TArray<FGolemIntroStep>& Steps, FName ActionId);

	/** True when every step is done and Xeros has not come yet. */
	GOLEMQUEST_API bool IsXerosDue(const FGolemIntroState& State, const TArray<FGolemIntroStep>& Steps);

	/**
	 * How many Golems Xeros must have struck down for good, Seconds after he appeared: none before
	 * the minimum, then one after another so that the whole team is down at the maximum.
	 */
	GOLEMQUEST_API int32 GolemsXerosTakes(double Seconds, float MinSeconds, float MaxSeconds, int32 PartySize);

	/** Whether the first day is the guided one: the opening dream is over and the first night has not begun. */
	GOLEMQUEST_API bool IsFirstDayGuided(const FGolemWorldProgress& Progress);

	/**
	 * The next thing the guided first day asks for: a clue in the suggested district while none is
	 * known, then a talk while no Golem of StoryFlags has been heard, then the dream gate. A day that
	 * has no free hour left goes to the gate.
	 */
	GOLEMQUEST_API EGolemGuideStep FirstDayStep(const FGolemWorldProgress& Progress, FName SuggestedDistrict, TConstArrayView<FName> StoryFlags);

	/** Whether the night that starts now is the first one after the opening dream. */
	GOLEMQUEST_API bool IsFirstNight(const FGolemWorldProgress& Progress);
}
