#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GolemArenaVolume.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class EGolemArenaVolumeKind : uint8
{
	/** One of the marked arena places of a district; three of them are fought each night. */
	Arena,
	/** The fixed place of the fight with the guardian. */
	Guardian
};

/**
 * A marked fighting place of a district (DEV_SPEC section 10). The dream uses the same geometry as
 * the day, so the volume is only a box, the places Xenons appear at and a barrier of night that
 * closes while the fight runs. The host seals and opens it; clients receive the flag.
 */
UCLASS()
class GOLEMWORLD_API AGolemArenaVolume : public AActor
{
	GENERATED_BODY()

public:
	AGolemArenaVolume();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Authoring API of the Bootstrap commandlet. */
	void ConfigureVolume(FName InDistrictId, int32 InVolumeIndex, EGolemArenaVolumeKind InKind, const FVector& InHalfExtent);

	FName GetDistrictId() const { return DistrictId; }
	int32 GetVolumeIndex() const { return VolumeIndex; }
	EGolemArenaVolumeKind GetKind() const { return Kind; }
	FVector GetHalfExtent() const { return HalfExtent; }

	/** True when Location is inside the box on the ground plan; height is not checked. */
	bool ContainsLocation(const FVector& Location) const;

	/** Where the Index-th of Count Xenons stands: spread along the far side of the box. */
	FVector GetXenonSpawnLocation(int32 Index, int32 Count) const;

	/** Where the Golem of a party slot stands when the team is brought in. */
	FVector GetPartyEntryLocation(int32 Slot) const;

	/** Authority only. A sealed volume is walled in by the barrier. */
	void SetSealed(bool bInSealed);
	bool IsSealed() const { return bSealed; }

	/** The volume of a district with this kind and index, or nullptr. */
	static AGolemArenaVolume* Find(const UWorld* World, FName InDistrictId, EGolemArenaVolumeKind InKind, int32 InVolumeIndex);

protected:
	virtual void BeginPlay() override;

private:
	void RefreshShape();

	/** The language the label was last written in. */
	FString LabelLanguage;
	void RefreshBarrier();

	UFUNCTION()
	void OnRep_Sealed();

	UPROPERTY(VisibleAnywhere, Category = "Golem|World|Arena")
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(VisibleAnywhere, Category = "Golem|World|Arena")
	TArray<TObjectPtr<UStaticMeshComponent>> BarrierWalls;

	UPROPERTY(VisibleAnywhere, Category = "Golem|World|Arena")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BarrierMaterials;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Arena")
	FName DistrictId;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Arena")
	int32 VolumeIndex = 0;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Arena")
	EGolemArenaVolumeKind Kind = EGolemArenaVolumeKind::Arena;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Arena", meta = (Units = "cm"))
	FVector HalfExtent = FVector(900.0, 900.0, 300.0);

	UPROPERTY(ReplicatedUsing = OnRep_Sealed)
	bool bSealed = false;
};
