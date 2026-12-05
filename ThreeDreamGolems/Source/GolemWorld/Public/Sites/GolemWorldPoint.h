#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GolemWorldPoint.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/** What a marked place of a district is for. */
UENUM(BlueprintType)
enum class EGolemWorldPointKind : uint8
{
	/** Where the team wakes up every morning. */
	WakePoint,
	/** Investigating here reveals the next part of the district's guardian. */
	CluePoint,
	/** Master Boro's forge: one weapon tier for DreamCoin. */
	Forge,
	/** A Golem with something to tell. */
	StoryNpc,
	/** Where Little Princess opens the gate to the dream of this district. */
	DreamGate,
	/** Where the team arrives in the dream. */
	DreamHall,
	/** Where the team rests before the guardian. */
	RestPoint,
	/** The witch Princess's shelf. */
	WitchShop,
	/** The host confirms here that the team is ready to go on. */
	ReadyGate
};

/** A grey-box marker in the district: a coloured post, a label and a reach. The rules live in the game mode. */
UCLASS()
class GOLEMWORLD_API AGolemWorldPoint : public AActor
{
	GENERATED_BODY()

public:
	AGolemWorldPoint();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Authoring API of the Bootstrap commandlet. */
	void ConfigurePoint(EGolemWorldPointKind InKind, FName InDistrictId, FName InPointId, const FText& InLabel, float InRange);

	EGolemWorldPointKind GetKind() const { return Kind; }
	FName GetDistrictId() const { return DistrictId; }

	/** Story flag of an NPC, or any other id the rules attach to this place. */
	FName GetPointId() const { return PointId; }
	const FText& GetLabel() const { return LabelText; }
	float GetRange() const { return Range; }

	bool IsInRange(const FVector& Location) const;

	/** The point of Kind nearest to Location that has Location within its reach, or nullptr. */
	static AGolemWorldPoint* FindInRange(const UWorld* World, const FVector& Location);

	/** The first point of a kind in a district; DistrictId None matches any. */
	static AGolemWorldPoint* FindByKind(const UWorld* World, EGolemWorldPointKind InKind, FName InDistrictId = NAME_None,
		int32 Occurrence = 0);

	static FLinearColor ColorOf(EGolemWorldPointKind InKind);

protected:
	virtual void BeginPlay() override;

private:
	void RefreshPresentation();

	/** The language the label was last written in; it is written again when the player changes language. */
	FString LabelLanguage;

	UPROPERTY(VisibleAnywhere, Category = "Golem|World|Point")
	TObjectPtr<UStaticMeshComponent> Post;

	UPROPERTY(VisibleAnywhere, Category = "Golem|World|Point")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Point")
	EGolemWorldPointKind Kind = EGolemWorldPointKind::WakePoint;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Point")
	FName DistrictId;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Point")
	FName PointId;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Point")
	FText LabelText;

	UPROPERTY(EditInstanceOnly, Category = "Golem|World|Point", meta = (ClampMin = "50.0", Units = "cm"))
	float Range = 300.0f;
};
