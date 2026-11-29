#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GolemStatusComponent.generated.h"

class UGolemAbilitySystemComponent;

/** Timed conditions that skill books and tarot cards put on a Golem or a Xenon. */
UENUM(BlueprintType)
enum class EGolemStatus : uint8
{
	/** Enemies pick this actor as their target. */
	Taunting,
	/** Enemies never pick this actor as their target. */
	Untargetable,
	/** Magnitude multiplies damage this actor takes. */
	DamageTaken,
	/** Magnitude multiplies this actor's walking speed. */
	MoveSpeed,
	/** Magnitude multiplies the seconds of an enemy's warning and recovery: above 1 it attacks more slowly. */
	ActionTime,
	/** A wrong colour placed by this actor is ignored instead of locking the void. */
	NoDull,
	/** Magnitude is the share of maximum health restored every second. */
	Regeneration
};

USTRUCT(BlueprintType)
struct GOLEMABILITYSYSTEM_API FGolemStatusEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Golem|GAS|Status")
	EGolemStatus Kind = EGolemStatus::Taunting;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|GAS|Status")
	float Magnitude = 1.0f;

	/** Host time the status ends. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|GAS|Status")
	double EndServerTime = 0.0;

	/** The book or card that gave it; a second use of the same one replaces the first. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|GAS|Status")
	FName Source;
};

DECLARE_MULTICAST_DELEGATE(FOnGolemStatusChanged);

/**
 * The host applies and ends every status; clients receive the list, enough to show it and to keep
 * their own movement prediction in step. Numbers come from the book or card data, never from here.
 */
UCLASS(ClassGroup = Golem, meta = (BlueprintSpawnableComponent))
class GOLEMABILITYSYSTEM_API UGolemStatusComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGolemStatusComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Authority only. Seconds must be positive. */
	void ApplyStatus(EGolemStatus Kind, float Magnitude, float Seconds, FName Source);

	/** Same with an explicit host time; tests use it. */
	void ApplyStatusAt(EGolemStatus Kind, float Magnitude, float Seconds, FName Source, double Now);

	/** Authority only. */
	void RemoveStatusesFrom(FName Source);
	void ClearStatuses();

	/** Ends statuses whose time is up and applies regeneration for DeltaSeconds. The tick calls it. */
	void AdvanceTo(double Now, float DeltaSeconds);

	bool HasStatus(EGolemStatus Kind) const;

	/** Product of the magnitudes of a kind; 1 when the actor has none. */
	float GetStatusScale(EGolemStatus Kind) const;

	/** Sum of the magnitudes of a kind; 0 when the actor has none. */
	float GetStatusSum(EGolemStatus Kind) const;

	const TArray<FGolemStatusEntry>& GetStatuses() const { return Statuses; }

	static UGolemStatusComponent* Find(const AActor* Actor);
	static bool ActorHas(const AActor* Actor, EGolemStatus Kind);
	static float ActorScale(const AActor* Actor, EGolemStatus Kind);

	FOnGolemStatusChanged OnStatusChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Publish();

	UFUNCTION()
	void OnRep_Statuses();

	UPROPERTY(ReplicatedUsing = OnRep_Statuses)
	TArray<FGolemStatusEntry> Statuses;
};
