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

	/** Arenas fought before the rest point. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Phase", meta = (ClampMin = "1", ClampMax = "8"))
	int32 ArenaCount = 3;

	FGolemResult Validate() const;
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

	/** The exit condition of the current phase was met: moves to the next one. */
	GOLEMFRAMEWORK_API FGolemResult TryAdvance(FGolemPhaseSnapshot& InOutPhase, const FGolemPhaseTuning& Tuning, double Now);

	/** The team lost: only valid in steps 5 to 7. */
	GOLEMFRAMEWORK_API FGolemResult TryLose(FGolemPhaseSnapshot& InOutPhase, const FGolemPhaseTuning& Tuning, double Now);

	/** The game was closed during a night: the next launch opens on Wake with a lost night. */
	GOLEMFRAMEWORK_API FGolemPhaseSnapshot ResumeInterruptedNight(int32 DayNumber, int32 ArenasCleared,
		const FGolemPhaseTuning& Tuning, double Now);
}
