#pragma once

#include "CoreMinimal.h"
#include "Economy/GolemEconomyTypes.h"
#include "GameFramework/Actor.h"
#include "Phase/GolemGamePhase.h"
#include "Text/GolemText.h"
#include "Types/GolemElement.h"
#include "GolemLittlePrincess.generated.h"

class UGolemColorVoidComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * Little Princess's rules with no world of their own (DEV_SPEC section 12), so each one can be
 * tested with exact numbers.
 */
namespace GolemPrincessRules
{
	/**
	 * Blending: a Primed void that misses exactly one element, with less than the tuned time left,
	 * gets that element from her. Never the white core. OutElement is the one she places.
	 */
	GOLEMAI_API bool ShouldBlend(bool bPrimed, uint8 RequiredMask, uint8 MissingMask, double TimerEnd, double Now,
		const FGolemAssistTuning& Tuning, EGolemElement& OutElement);
}

/** A marked place of the day as Little Princess sees it. */
struct GOLEMAI_API FGolemDayPointerCandidate
{
	/** A clue point; false is a Golem with a story. */
	bool bClue = false;

	/** There is still something to find out or to hear here today. */
	bool bUseful = false;

	/** From the host's Golem. */
	double DistanceSquared = 0.0;
};

namespace GolemPrincessRules
{
	/**
	 * By day she points at clue points and at Golems with a story (DEV_SPEC section 12). The nearest
	 * clue point that still has something to find comes first, then the nearest story not heard yet.
	 * INDEX_NONE when no free hour is left or nothing useful remains.
	 */
	GOLEMAI_API int32 ChooseDayPointer(TConstArrayView<FGolemDayPointerCandidate> Candidates, int32 HoursLeft);
}

/** Counts wrong colours per void and decides when she speaks up: two in a row, at most once every 20 s. */
struct GOLEMAI_API FGolemPrincessReminder
{
	/** A wrong colour just dulled this void. True when she should remind the team now. */
	bool OnWrongColor(uint32 VoidKey, double Now, const FGolemAssistTuning& Tuning);

	/** A right colour landed on this void: its count starts over. */
	void OnRightColor(uint32 VoidKey);

	void Reset();

private:
	TMap<uint32, int32> WrongInARow;
	double LastReminderTime = -1.0e9;
};

/**
 * What an AI Golem does with its book bag by itself: only healing and rescue books (DEV_SPEC
 * section 12). Returns the bag slot to use, or INDEX_NONE.
 */
namespace GolemBookAssist
{
	GOLEMAI_API int32 ChooseBook(TConstArrayView<EGolemBookEffect> BagEffects, float SelfHealthFraction,
		bool bAllyDownedInReach, float LowestAllyHealthFraction, const FGolemAssistTuning& Tuning);
}

/**
 * Little Princess in the world: a small light that follows the host's Golem. She takes no part in
 * the fight: no health, no ability system, nothing an enemy can target, nothing that blocks a path.
 * What she does to a fight is run by the host: one blended colour per encounter, a reminder after
 * repeated wrong colours, and the lines she says, which every client receives.
 */
UCLASS()
class GOLEMAI_API AGolemLittlePrincess : public AActor
{
	GENERATED_BODY()

public:
	AGolemLittlePrincess();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Authority only. */
	void ConfigurePrincess(const FGolemAssistTuning& InTuning);

	/** Authority only. Who she flies beside; nullptr leaves her where she is. */
	void SetFollowTarget(AActor* InTarget);
	AActor* GetFollowTarget() const { return FollowTarget.Get(); }

	/** Authority only. A new arena or the guardian fight: she may blend again. */
	void BeginEncounter();

	/** Authority only. Outside a fight she neither blends nor reminds. */
	void SetEncounterActive(bool bActive);
	bool IsEncounterActive() const { return bEncounterActive; }
	int32 GetBlendsThisEncounter() const { return BlendsThisEncounter; }
	int32 GetReminderCount() const { return ReminderCount; }

	/** One look at every void at host time Now: blends and reminders. The tick calls it. */
	void StepAssist(double Now);

	/** Authority only. Something she says; every machine shows it for a few seconds in its own language. */
	void Say(const FGolemLine& InLine);
	FText GetLine() const { return Line.ToText(); }
	const FGolemLine& GetLineData() const { return Line; }
	double GetLineServerTime() const { return LineServerTime; }

	/** Authority only. She flies to this actor for a moment (bringing a tarot card), then back. */
	void VisitActor(AActor* InActor, float Seconds);

	/** Authority only. She flies to a place of the day and stays there for a moment; every machine knows which. */
	void PointAt(AActor* InActor, float Seconds);

	/** The place she is pointing at right now, or nullptr. */
	AActor* GetPointTarget() const { return PointTarget; }

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_Line();

	UPROPERTY(VisibleAnywhere, Category = "Golem|AI|Princess")
	TObjectPtr<UStaticMeshComponent> Light;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LightMaterial;

	UPROPERTY(ReplicatedUsing = OnRep_Line)
	FGolemLine Line;

	UPROPERTY(Replicated)
	double LineServerTime = 0.0;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> PointTarget;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|AI|Princess", meta = (Units = "cm"))
	FVector FollowOffset = FVector(-90.0, 110.0, 150.0);

	UPROPERTY(EditDefaultsOnly, Category = "Golem|AI|Princess", meta = (ClampMin = "0.1"))
	float FollowSharpness = 4.0f;

	FGolemAssistTuning Tuning;
	FGolemPrincessReminder Reminder;
	TWeakObjectPtr<AActor> FollowTarget;
	TWeakObjectPtr<AActor> VisitTarget;
	TMap<uint32, uint8> LastVoidStates;
	double VisitEndTime = 0.0;
	int32 BlendsThisEncounter = 0;
	int32 ReminderCount = 0;
	bool bEncounterActive = false;
};
