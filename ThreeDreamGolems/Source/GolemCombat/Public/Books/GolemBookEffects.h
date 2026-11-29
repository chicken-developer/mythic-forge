#pragma once

#include "CoreMinimal.h"
#include "Economy/GolemEconomyTypes.h"
#include "GameFramework/Actor.h"
#include "Status/GolemStatusComponent.h"
#include "GolemBookEffects.generated.h"

class UGolemDreamKitComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * What a book leaves on the ground: a snare trap that slows the first enemy to step on it, or a mist
 * that slows the attacks of every enemy standing in it. The host runs it; clients see the disc.
 */
UCLASS()
class GOLEMCOMBAT_API AGolemBookZone : public AActor
{
	GENERATED_BODY()

public:
	AGolemBookZone();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Authority only. Enemies of InSource within InRadius get InStatus with InMagnitude. A one-shot
	 * zone gives it once for InStatusSeconds and disappears; a field keeps it up while they stay inside.
	 */
	void InitializeZone(AActor* InSource, FName InSourceId, EGolemStatus InStatus, float InMagnitude, float InRadius,
		float InLifeSeconds, float InStatusSeconds, bool bInOneShot);

	/** One step at host time Now. The tick calls it. */
	void StepZone(double Now);

	float GetZoneRadius() const { return ZoneRadius; }
	bool IsOneShot() const { return bOneShot; }

protected:
	virtual void BeginPlay() override;

private:
	void RefreshVisual();

	UFUNCTION()
	void OnRep_Zone();

	UPROPERTY(VisibleAnywhere, Category = "Golem|Combat|Books")
	TObjectPtr<UStaticMeshComponent> Disc;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DiscMaterial;

	UPROPERTY(ReplicatedUsing = OnRep_Zone)
	float ZoneRadius = 100.0f;

	UPROPERTY(ReplicatedUsing = OnRep_Zone)
	bool bOneShot = false;

	TWeakObjectPtr<AActor> Source;
	FName SourceId;
	EGolemStatus Status = EGolemStatus::MoveSpeed;
	float Magnitude = 1.0f;
	float StatusSeconds = 0.0f;
	double EndTime = 0.0;
	bool bZoneReady = false;
};

/**
 * The eleven tier-1 skill books (DEV_SPEC section 8) as host-side effects. A book that finds nothing
 * to act on fails and is kept; colour-placing books place the user's own colour and are punished for
 * a wrong one exactly like a heavy attack.
 */
namespace GolemBookEffects
{
	/** Authority only. Runs the effect of Row for User. */
	GOLEMCOMBAT_API FGolemResult Execute(AActor* User, const FGolemSkillBookRow& Row);

	/** Makes a Golem's kit run its books through Execute. */
	GOLEMCOMBAT_API void BindKit(UGolemDreamKitComponent& Kit);
}
