#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Xenon/GolemXenonDefinition.h"
#include "GolemXenonBrainComponent.generated.h"

class UGolemAbilitySystemComponent;
class UGolemVoidHostComponent;

UENUM(BlueprintType)
enum class EGolemXenonAction : uint8
{
	/** No Golem in range, or the brain is switched off. */
	Idle,
	/** Turning towards and walking at the nearest Golem. */
	Chase,
	/** Standing still, showing where the hit will land. */
	Telegraph,
	/** Standing still after the hit. */
	Recover,
	/** Stunned by a filled void. */
	Staggered,
	/** Restored: it has its colour back and no longer fights. */
	Restored
};

DECLARE_MULTICAST_DELEGATE(FOnGolemXenonActionChanged);

/**
 * The whole behaviour of a Xenon: walk at a Golem, show an attack for its warning time, hit
 * everything inside the shown zone, stand still, repeat. A fill stuns it and cancels a shown attack;
 * a restored Xenon stops for good. A guardian takes its two moves in turn, gets faster with every
 * filled void and adds its wide attack once the white core is out. The host decides; clients get the
 * action, its end time and the zone, enough to draw the warning.
 */
UCLASS(ClassGroup = Golem, meta = (BlueprintSpawnableComponent))
class GOLEMCOMBAT_API UGolemXenonBrainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGolemXenonBrainComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Authority only. Damage of one hit is the ability system's Power times the move's scale. */
	FGolemResult InitializeBrain(UGolemAbilitySystemComponent* InAbilitySystem, UGolemVoidHostComponent* InHost,
		const FGolemXenonBehavior& InBehavior);

	/** Authority only, after InitializeBrain. The wide attack a guardian adds while its white core is shown. */
	FGolemResult SetPhaseTwoMove(const FGolemXenonMove& InMove, int32 InEvery);

	/** A disabled brain stands idle. An arena switches its Xenons on when the fight starts. */
	void SetBrainEnabled(bool bEnabled);
	bool IsBrainEnabled() const { return bBrainEnabled; }

	/** One step of the behaviour at host time Now. The tick calls it. */
	void Step(float DeltaSeconds, double Now);

	EGolemXenonAction GetAction() const { return Action; }
	double GetActionEndServerTime() const { return ActionEnd; }
	float GetZoneRange() const { return ZoneRange; }
	float GetZoneHalfAngleDegrees() const { return ZoneHalfAngle; }
	float GetZoneYaw() const { return ZoneYaw; }
	int32 GetStrikeCount() const { return StrikeCount; }
	AActor* GetTarget() const { return Target.Get(); }

	/** Id of the move being shown or just used; None before the first attack. */
	FName GetCurrentMoveId() const { return CurrentMove.MoveId; }
	const FGolemXenonBehavior& GetBehavior() const { return Behavior; }

	/** 1 plus the gain of every filled void. */
	float GetSpeedFactor() const;

	/** True while Location is inside the zone of an attack this Xenon is telegraphing. */
	bool IsThreatening(const FVector& Location) const;

	/** The telegraphing Xenon whose zone contains Location, if any. */
	static AActor* FindThreat(const UWorld* World, const FVector& Location);

	FOnGolemXenonActionChanged OnActionChanged;

private:
	void SetAction(EGolemXenonAction NewAction, double NewEnd);
	AActor* FindTarget() const;
	void Strike();
	bool IsInsideZone(const FVector& Location) const;
	bool IsPhaseTwo() const;

	/** The move to start now, or nullptr when none is in reach. OutIndex is -1 for the phase-two move. */
	const FGolemXenonMove* ChooseMove(float Distance, int32& OutIndex) const;

	UFUNCTION()
	void OnRep_Action();

	UPROPERTY(ReplicatedUsing = OnRep_Action)
	EGolemXenonAction Action = EGolemXenonAction::Idle;

	UPROPERTY(ReplicatedUsing = OnRep_Action)
	double ActionEnd = 0.0;

	/** The shown zone: a wedge of ZoneRange and ZoneHalfAngle around ZoneYaw, fixed when the telegraph starts. */
	UPROPERTY(ReplicatedUsing = OnRep_Action)
	float ZoneRange = 0.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Action)
	float ZoneHalfAngle = 0.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Action)
	float ZoneYaw = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Xenon")
	FGolemXenonBehavior Behavior;

	UPROPERTY(Transient)
	FGolemXenonMove PhaseTwoMove;

	UPROPERTY(Transient)
	FGolemXenonMove CurrentMove;

	TWeakObjectPtr<UGolemAbilitySystemComponent> AbilitySystem;
	TWeakObjectPtr<UGolemVoidHostComponent> Host;
	TWeakObjectPtr<AActor> Target;
	int32 LastMoveIndex = INDEX_NONE;
	int32 PhaseTwoEvery = 0;
	int32 PhaseTwoAttacks = 0;
	int32 StrikeCount = 0;
	bool bMoveActive = false;
	bool bInitialized = false;
	bool bBrainEnabled = true;
};
