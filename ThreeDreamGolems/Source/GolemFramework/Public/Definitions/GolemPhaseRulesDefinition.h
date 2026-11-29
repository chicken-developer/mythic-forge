#pragma once

#include "CoreMinimal.h"
#include "Assets/GolemDefinition.h"
#include "Phase/GolemGamePhase.h"
#include "GolemPhaseRulesDefinition.generated.h"

/** The timings of the day and night flow (DEV_SPEC section 2), as data. */
UCLASS(BlueprintType)
class GOLEMFRAMEWORK_API UGolemPhaseRulesDefinition : public UGolemDefinition
{
	GENERATED_BODY()

public:
	UGolemPhaseRulesDefinition();

	const FGolemPhaseTuning& GetTuning() const { return Tuning; }
	const FGolemNightTuning& GetNightTuning() const { return Night; }
	FGolemResult TrySetNightTuning(const FGolemNightTuning& InNight);
	const FGolemAssistTuning& GetAssistTuning() const { return Assist; }
	FGolemResult TrySetAssistTuning(const FGolemAssistTuning& InAssist);
	FGolemResult ValidateRules() const;

	/** Authoring API; rejected values leave the definition unchanged. */
	FGolemResult TrySetTuning(const FGolemPhaseTuning& InTuning);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Phase", meta = (AllowPrivateAccess = "true"))
	FGolemPhaseTuning Tuning;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Night", meta = (AllowPrivateAccess = "true"))
	FGolemNightTuning Night;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Framework|Assist", meta = (AllowPrivateAccess = "true"))
	FGolemAssistTuning Assist;
};
