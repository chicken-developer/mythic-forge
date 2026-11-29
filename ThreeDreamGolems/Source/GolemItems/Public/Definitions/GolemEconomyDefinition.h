#pragma once

#include "CoreMinimal.h"
#include "Assets/GolemDefinition.h"
#include "Economy/GolemEconomyTypes.h"
#include "GameplayEffect.h"
#include "GolemEconomyDefinition.generated.h"

class UDataTable;

/**
 * The one timed effect behind every tarot card of the first set: a duration, a Power multiplier and
 * a ColorHold bonus, all read from the card's row through set-by-caller magnitudes. A card that needs
 * more names its own effect class in its row.
 */
UCLASS()
class GOLEMITEMS_API UGolemTarotEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGolemTarotEffect();
};

/** DreamCoin, books, tarot and weapons as data (DEV_SPEC sections 8, 9 and 11). */
UCLASS(BlueprintType)
class GOLEMITEMS_API UGolemEconomyDefinition : public UGolemDefinition
{
	GENERATED_BODY()

public:
	UGolemEconomyDefinition();

	const FGolemCoinSources& GetCoinSources() const { return CoinSources; }
	const FGolemBookRules& GetBookRules() const { return BookRules; }
	const FGolemTarotRules& GetTarotRules() const { return TarotRules; }
	const TArray<FGolemWeaponTierRow>& GetWeaponTiers() const { return WeaponTiers; }
	const UDataTable* GetSkillBookTable() const { return SkillBooks; }
	const UDataTable* GetTarotTable() const { return TarotCards; }

	/** Copies of the table rows, in row-name order so every machine lists them alike. */
	TArray<FGolemSkillBookRow> GetSkillBooks() const;
	TArray<FGolemTarotCardRow> GetTarotCards() const;

	FGolemResult ValidateEconomy() const;

	/** Authoring API; rejected values leave the definition unchanged. */
	FGolemResult TrySetEconomy(const FGolemCoinSources& InCoinSources, const FGolemBookRules& InBookRules,
		const FGolemTarotRules& InTarotRules, const TArray<FGolemWeaponTierRow>& InWeaponTiers);
	FGolemResult TrySetTables(UDataTable* InSkillBooks, UDataTable* InTarotCards);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	static FGolemResult ValidateNumbers(const FGolemCoinSources& InCoinSources, const FGolemBookRules& InBookRules,
		const FGolemTarotRules& InTarotRules, const TArray<FGolemWeaponTierRow>& InWeaponTiers);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Economy", meta = (AllowPrivateAccess = "true"))
	FGolemCoinSources CoinSources;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Economy", meta = (AllowPrivateAccess = "true"))
	FGolemBookRules BookRules;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Economy", meta = (AllowPrivateAccess = "true"))
	FGolemTarotRules TarotRules;

	/** Index 0 is tier 1. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Economy", meta = (AllowPrivateAccess = "true"))
	TArray<FGolemWeaponTierRow> WeaponTiers;

	/** Rows of FGolemSkillBookRow. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Economy", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDataTable> SkillBooks;

	/** Rows of FGolemTarotCardRow. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Economy", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDataTable> TarotCards;
};
