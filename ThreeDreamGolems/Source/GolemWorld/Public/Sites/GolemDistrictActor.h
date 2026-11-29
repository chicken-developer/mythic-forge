#pragma once

#include "CoreMinimal.h"
#include "Districts/GolemDistrictTypes.h"
#include "GameFramework/Actor.h"
#include "GolemDistrictActor.generated.h"

class UBoxComponent;
class UPostProcessComponent;

/**
 * The colour of one district (DEV_SPEC section 11): one shared saturation value for everything
 * inside its box, changed by the host and blended smoothly on every machine. Grey-box stand-in for
 * the per-district material parameter the art build will use.
 */
UCLASS()
class GOLEMWORLD_API AGolemDistrictActor : public AActor
{
	GENERATED_BODY()

public:
	AGolemDistrictActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Authoring API of the Bootstrap commandlet. */
	void ConfigureDistrict(FName InDistrictId, const FVector& InHalfExtent);

	FName GetDistrictId() const { return DistrictId; }
	EGolemDistrictState GetDistrictState() const { return State; }

	/** Authority only. BlendSeconds 0 changes the colour at once. */
	void SetDistrictState(EGolemDistrictState InState, float InSaturation, float InBlendSeconds);

	float GetTargetSaturation() const { return TargetSaturation; }
	float GetShownSaturation() const { return ShownSaturation; }

	/** One step of the blend; the tick calls it. */
	void AdvanceBlend(float DeltaSeconds);

	static AGolemDistrictActor* Find(const UWorld* World, FName InDistrictId);

protected:
	virtual void BeginPlay() override;

private:
	void ApplyShownSaturation();

	UFUNCTION()
	void OnRep_Target();

	UPROPERTY(VisibleAnywhere, Category = "Golem|World|District")
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(VisibleAnywhere, Category = "Golem|World|District")
	TObjectPtr<UPostProcessComponent> Grade;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|District")
	FName DistrictId;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|District", meta = (Units = "cm"))
	FVector HalfExtent = FVector(4000.0, 4000.0, 1500.0);

	UPROPERTY(ReplicatedUsing = OnRep_Target)
	EGolemDistrictState State = EGolemDistrictState::Normal;

	UPROPERTY(ReplicatedUsing = OnRep_Target)
	float TargetSaturation = 1.0f;

	UPROPERTY(Replicated)
	float BlendSeconds = 3.0f;

	float ShownSaturation = 1.0f;
	float BlendFrom = 1.0f;
	float BlendElapsed = 0.0f;
};
