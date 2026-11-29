#pragma once

#include "CoreMinimal.h"
#include "ColorArena/GolemColorArenaHUD.h"
#include "Phase/GolemGamePhase.h"
#include "GolemDreamHUD.generated.h"

class AGolemDreamCharacter;
class AGolemDreamGameState;
class UGolemEconomyDefinition;

/**
 * Grey-box presentation of the day and night loop on top of the colour HUD: the phase and what ends
 * it, the free-hour slots by day, DreamCoin, the four book slots and three card slots, the witch
 * Princess's shelf when standing at it, Little Princess's lines, the notebook (G) and the night
 * result at Wake. The text of the three M1 screens comes from GolemDreamViews; the CommonUI screens
 * of DEV_SPEC section 15 replace the drawing in M2.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemDreamHUD : public AGolemColorArenaHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Name of a phase as the banner shows it. */
	static FText PhaseName(EGolemGamePhase Phase);

	/** The shelf lines a Golem standing at the witch Princess's shelf sees; tests read them too. */
	static TArray<FString> DescribeShelf(const AGolemDreamCharacter* Golem, const UGolemEconomyDefinition* Economy);

	/** The bag line: four book slots with their keys. */
	static FString DescribeBooks(const AGolemDreamCharacter* Golem, const UGolemEconomyDefinition* Economy);

	/** The card line: three slots with their keys and the active card with its seconds left. */
	static FString DescribeCards(const AGolemDreamCharacter* Golem, double HostNow);

protected:
	virtual FText GetArenaTitle() const override;
	virtual FText GetObjectiveText() const override;
	virtual FText GetPartyHelp() const override;
	virtual FText GetRecoveryHelp() const override;

private:
	const AGolemDreamGameState* GetDreamState() const;
	const UGolemEconomyDefinition* GetEconomy() const;
	double HostNow() const;

	UPROPERTY(Transient)
	mutable TObjectPtr<const UGolemEconomyDefinition> CachedEconomy;
};
