#pragma once

#include "CoreMinimal.h"
#include "Types/GolemResult.h"
#include "GolemGamePhase.generated.h"

/** DEV_SPEC section 2: the eight states of one day and night, always in this order. */
UENUM(BlueprintType)
enum class EGolemGamePhase : uint8
{
	/** The city shows last night's result; today's guardians are generated. */
	Morning,
	/** The team spends its free hours. */
	Day,
	/** Little Princess opens the gate; from here on the night counts as in progress. */
	DreamGate,
	/** First shop of the witch Princess; every Golem gets a free book. */
	DreamHall,
	/** One of the three arenas of the night. */
	Arena,
	/** Second shop, right before the guardian. */
	RestPoint,
	/** The fight with the guardian of the district. */
	Guardian,
	/** Result screen, DreamCoin, district state, notebook, save. */
	Wake
};

UENUM(BlueprintType)
enum class EGolemNightOutcome : uint8
{
	/** No night has ended yet today. */
	Pending,
	Won,
	Lost
};

/** Starting values of DEV_SPEC section 2; designers change them in the phase rules asset. */
USTRUCT(BlueprintType)
struct GOLEMFRAMEWORK_API FGolemPhaseTuning
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Phase", meta = (ClampMin = "0.0", Units = "s"))
	float MorningSeconds = 30.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Phase", meta = (ClampMin = "0.0", Units = "s"))
	float DreamGateSeconds = 20.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Phase", meta = (ClampMin = "0.0", Units = "s"))
	float WakeSeconds = 30.0f;

	/** Seconds the team stays in a cleared arena before the next sector starts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Phase", meta = (ClampMin = "0.0", Units = "s"))
	float ArenaExitSeconds = 3.0f;

	/** Arenas fought before the rest point. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Phase", meta = (ClampMin = "1", ClampMax = "8"))
	int32 ArenaCount = 3;

	FGolemResult Validate() const;
};

/** DEV_SPEC section 10: going down, being raised, and the team's one rescue. Starting values. */
USTRUCT(BlueprintType)
struct GOLEMFRAMEWORK_API FGolemNightTuning
{
	GENERATED_BODY()

	/** Seconds a downed Golem waits for a rescue before it rests until the next arena. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0.1", Units = "s"))
	float BleedoutSeconds = 20.0f;

	/** Seconds a team-mate holds the button; a hit on the rescuer starts the hold over. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0.1", Units = "s"))
	float ReviveHoldSeconds = 3.0f;

	/** A hit on the rescuer starts the hold over (it never cancels the rescue). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night")
	bool bHitOnRescuerRestartsHold = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "1.0", Units = "cm"))
	float ReviveRange = 300.0f;

	/** Health of a Golem raised by a team-mate. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float ReviveHealthFraction = 0.3f;

	/** Health of a Golem that rested and returns at the next arena. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float RestReturnHealthFraction = 0.3f;

	/** How often per night Little Princess pulls a fallen team up. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0"))
	int32 PrincessRescuesPerNight = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float PrincessRescueHealthFraction = 0.5f;

	/** Seconds enemies are stunned by the rescue. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0.0", Units = "s"))
	float PrincessRescueStunSeconds = 2.0f;

	/** Speed enemies are thrown back with by the rescue. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0.0", Units = "cm/s"))
	float PrincessRescueKnockback = 900.0f;

	/** At the rest point every Golem is brought up to at least this share of its health. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float RestPointMinHealthFraction = 0.5f;

	FGolemResult Validate() const;
};

/** DEV_SPEC section 12: how much Little Princess and the AI companions help by themselves. */
USTRUCT(BlueprintType)
struct GOLEMFRAMEWORK_API FGolemAssistTuning
{
	GENERATED_BODY()

	/** Little Princess adds the last missing colour when a mixing window has less than this left. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (ClampMin = "0.0", Units = "s"))
	float PrincessBlendBelowSeconds = 1.0f;

	/** How often she does that in one arena, and again in the guardian fight. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (ClampMin = "0"))
	int32 PrincessBlendsPerEncounter = 1;

	/** Wrong colours in a row on one void before she says something. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (ClampMin = "1"))
	int32 PrincessReminderWrongHits = 2;

	/** She does not repeat her reminder more often than this. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (ClampMin = "0.0", Units = "s"))
	float PrincessReminderCooldownSeconds = 20.0f;

	/** An AI Golem drinks a healing book, or heals a team-mate, below this share of health. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CompanionHealBelowFraction = 0.5f;

	/** Seconds between two looks of an AI Golem into its book bag. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (ClampMin = "0.1", Units = "s"))
	float CompanionBookInterval = 1.0f;

	/** By day: seconds between two times Little Princess points at a clue point or at a Golem with a story. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (ClampMin = "1.0", Units = "s"))
	float PrincessDayPointInterval = 12.0f;

	/** How long she stays at the place she points at before she flies back to the host. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (ClampMin = "0.5", Units = "s"))
	float PrincessDayPointSeconds = 4.0f;

	FGolemResult Validate() const;
};

/** What happens when all three Golems are down at once. */
UENUM(BlueprintType)
enum class EGolemWipeOutcome : uint8
{
	/** Little Princess pulls the team up; enemies are thrown back and stunned. */
	PrincessRescue,
	/** The night is lost. */
	NightLost
};

/** Counts the team's falls in one night: the first is answered by Little Princess, the second ends it. */
struct GOLEMFRAMEWORK_API FGolemWipeTracker
{
	int32 RescuesUsed = 0;

	/** Call when no Golem is standing. A rescue is used up by this call. */
	EGolemWipeOutcome OnPartyDown(const FGolemNightTuning& Tuning);

	void ResetForNight()
	{
		RescuesUsed = 0;
	}
};

/** What the host holds and every client receives. */
USTRUCT(BlueprintType)
struct GOLEMFRAMEWORK_API FGolemPhaseSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	EGolemGamePhase Phase = EGolemGamePhase::Morning;

	/** First day is 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	int32 DayNumber = 1;

	/** Which arena of the night is being fought, from 0; INDEX_NONE outside the Arena phase. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	int32 ArenaIndex = INDEX_NONE;

	/** Arenas the team has passed tonight. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	int32 ArenasCleared = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	EGolemNightOutcome Outcome = EGolemNightOutcome::Pending;

	/** Host time the phase started. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	double PhaseStartServerTime = 0.0;

	/** Host time a timed phase ends by itself; 0 for a phase that waits for a condition. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	double PhaseEndServerTime = 0.0;

	/** Sent once at the dream gate: clients build the guardian and the shop lists from it. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	int32 NightSeed = 0;

	/**
	 * The opening dream (DEV_SPEC section 16): a scripted fight before the first day. It runs as the
	 * phase Arena and ends at Wake like a lost night, but it is no night of the loop: nothing is paid,
	 * no district changes, and the morning after it is the morning of the same day.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	bool bIntro = false;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Framework|Phase")
	int32 Revision = 0;
};

/** The order of the phases with no world or clock of its own, so each rule can be tested directly. */
namespace GolemPhaseFlow
{
	/** Players may enter the room only in Day, DreamHall and RestPoint. */
	GOLEMFRAMEWORK_API bool AllowsJoin(EGolemGamePhase Phase);

	/** From the dream gate to the guardian: quitting now counts as a lost night. */
	GOLEMFRAMEWORK_API bool IsNightInProgress(EGolemGamePhase Phase);

	/** Steps 5 to 7: a defeat here jumps straight to Wake. */
	GOLEMFRAMEWORK_API bool CanLose(EGolemGamePhase Phase);

	/** Seconds after which the phase ends by itself; 0 when it waits for a condition. */
	GOLEMFRAMEWORK_API float TimerSeconds(EGolemGamePhase Phase, const FGolemPhaseTuning& Tuning);

	/** Morning of DayNumber. */
	GOLEMFRAMEWORK_API FGolemPhaseSnapshot StartDay(int32 DayNumber, const FGolemPhaseTuning& Tuning, double Now, int32 Revision = 1);

	/** The opening dream before day 1: starts in the phase Arena, marked as the intro. */
	GOLEMFRAMEWORK_API FGolemPhaseSnapshot StartIntro(const FGolemPhaseTuning& Tuning, double Now, int32 Revision = 1);

	/** The exit condition of the current phase was met: moves to the next one. */
	GOLEMFRAMEWORK_API FGolemResult TryAdvance(FGolemPhaseSnapshot& InOutPhase, const FGolemPhaseTuning& Tuning, double Now);

	/** The team lost: only valid in steps 5 to 7. */
	GOLEMFRAMEWORK_API FGolemResult TryLose(FGolemPhaseSnapshot& InOutPhase, const FGolemPhaseTuning& Tuning, double Now);

	/** The game was closed during a night: the next launch opens on Wake with a lost night. */
	GOLEMFRAMEWORK_API FGolemPhaseSnapshot ResumeInterruptedNight(int32 DayNumber, int32 ArenasCleared,
		const FGolemPhaseTuning& Tuning, double Now);
}
