#pragma once

#include "CoreMinimal.h"
#include "Assets/GolemDefinition.h"
#include "Districts/GolemDistrictTypes.h"
#include "GolemDistrictDefinition.generated.h"

/** One Xenon of an arena: which kind, and how its voids are coloured. */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemArenaXenon
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Arena")
	FPrimaryAssetId XenonId;

	/** Counts as an elite for the tarot drop (100% instead of 35%). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Arena")
	bool bElite = false;

	/** Share of two-element voids on this Xenon; negative takes the difficulty's value. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Arena", meta = (ClampMax = "1.0"))
	float MixedVoidChance = -1.0f;
};

/** The Xenons of one arena of the night (DEV_SPEC section 6, "Thành phần mỗi sân"). */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemArenaEncounter
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Arena")
	TArray<FGolemArenaXenon> Xenons;
};

/** Multipliers of one difficulty (DEV_SPEC section 6). */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemDifficultyRow
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Difficulty", meta = (ClampMin = "0.1"))
	float XenonHealthScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Difficulty", meta = (ClampMin = "0.1"))
	float XenonDamageScale = 1.0f;

	/** Share of two-element voids on ordinary Xenons. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Difficulty", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MixedVoidChance = 0.3f;

	/** One entry per arena of the night, in order. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Difficulty")
	TArray<FGolemArenaEncounter> Arenas;
};

/**
 * What a district's day function loses when the district fades. The functions themselves are not
 * decided yet (DEV_SPEC section 18, point 1); the data shape is here so deciding them is a data edit.
 */
USTRUCT(BlueprintType)
struct GOLEMWORLD_API FGolemDayFunction
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District")
	FName DayFunction;

	/** Multiplies the function's price while the district is Weakened. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District", meta = (ClampMin = "0.0"))
	float WeakenedPriceScale = 1.0f;

	/** False closes the function while the district is Critical. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District")
	bool bOpenWhenCritical = true;
};

/** One district of the Golem City. */
UCLASS(BlueprintType)
class GOLEMWORLD_API UGolemDistrictDefinition : public UGolemDefinition
{
	GENERATED_BODY()

public:
	UGolemDistrictDefinition();

	/** The district id used in saves and seeds is the definition id. */
	FName GetDistrictId() const { return GetDefinitionId(); }
	const FPrimaryAssetId& GetGuardianFrameId() const { return GuardianFrameId; }
	const FGolemGuardianShape& GetGuardianShape() const { return GuardianShape; }
	int32 GetForgeMaxTier() const { return ForgeMaxTier; }
	int32 GetArenaVolumeCount() const { return ArenaVolumeCount; }
	const FGolemDayFunction& GetDayFunction() const { return DayFunction; }
	const TArray<FGolemDifficultyRow>& GetDifficulties() const { return Difficulties; }

	/** Row of a difficulty from 1; nullptr when the district has no such difficulty. */
	const FGolemDifficultyRow* FindDifficulty(int32 Difficulty) const;

	FGolemDistrictSetup MakeSetup() const;
	FGolemResult ValidateDistrict() const;

	/** Authoring API; rejected values leave the definition unchanged. */
	FGolemResult TrySetDistrict(const FPrimaryAssetId& InGuardianFrameId, const FGolemGuardianShape& InShape,
		int32 InArenaVolumeCount, int32 InForgeMaxTier, const FGolemDayFunction& InDayFunction,
		const TArray<FGolemDifficultyRow>& InDifficulties);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District", meta = (AllowPrivateAccess = "true"))
	FPrimaryAssetId GuardianFrameId;

	/** Must match the frame's data; the content test compares the two. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District", meta = (AllowPrivateAccess = "true"))
	FGolemGuardianShape GuardianShape;

	/** Arena volumes marked in the district; three of them are fought each night. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District", meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	int32 ArenaVolumeCount = 5;

	/** Highest weapon tier the forge standing in this district can make. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District", meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	int32 ForgeMaxTier = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District", meta = (AllowPrivateAccess = "true"))
	FGolemDayFunction DayFunction;

	/** Index 0 is difficulty 1. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|District", meta = (AllowPrivateAccess = "true"))
	TArray<FGolemDifficultyRow> Difficulties;
};

/** Numbers of the day and of the city that belong to no single district (DEV_SPEC section 11). */
UCLASS(BlueprintType)
class GOLEMWORLD_API UGolemWorldRulesDefinition : public UGolemDefinition
{
	GENERATED_BODY()

public:
	UGolemWorldRulesDefinition();

	int32 GetHoursPerDay() const { return HoursPerDay; }
	const TArray<FName>& GetDistrictOrder() const { return DistrictOrder; }
	float GetSaturationBlendSeconds() const { return SaturationBlendSeconds; }
	float GetWakeLeaveDistance() const { return WakeLeaveDistance; }

	/** Colour saturation of a district in the given state, 0 to 1. */
	float GetSaturation(EGolemDistrictState State) const;

	FGolemResult ValidateRules() const;

	/** Authoring API; rejected values leave the definition unchanged. */
	FGolemResult TrySetRules(int32 InHoursPerDay, const TArray<FName>& InDistrictOrder, float InNormalSaturation,
		float InWeakenedSaturation, float InCriticalSaturation, float InLockedSaturation, float InBlendSeconds,
		float InWakeLeaveDistance);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	/** One pool for the whole team (DEV_SPEC section 18, point 2). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Day", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 HoursPerDay = 3;

	/** Order the districts open in; the first one is open from the start. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Day", meta = (AllowPrivateAccess = "true"))
	TArray<FName> DistrictOrder;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Saturation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float NormalSaturation = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Saturation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float WeakenedSaturation = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Saturation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float CriticalSaturation = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Saturation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float LockedSaturation = 0.0f;

	/** Seconds the colour takes to change in the morning. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Saturation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float SaturationBlendSeconds = 3.0f;

	/** Morning ends when a player's Golem is this far from the wake point. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|World|Day", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "cm"))
	float WakeLeaveDistance = 400.0f;
};
