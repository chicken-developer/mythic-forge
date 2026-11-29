#pragma once

#include "CoreMinimal.h"
#include "Attributes/GolemAttributeSet.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "Types/GolemResult.h"
#include "Types/GolemSeed.h"
#include "GolemEconomyTypes.generated.h"

class UGameplayAbility;
class UGameplayEffect;

/** DreamCoin of one player (DEV_SPEC section 11). Every change bumps the revision. */
USTRUCT(BlueprintType)
struct GOLEMITEMS_API FGolemWallet
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Items|DreamCoin")
	int32 DreamCoin = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Items|DreamCoin")
	int32 Revision = 0;

	FGolemResult Earn(int32 Amount);

	/** All or nothing: a wallet that cannot pay is left exactly as it was. */
	FGolemResult TrySpend(int32 Amount);
};

/** Where DreamCoin comes from, per Golem, at difficulty 1. */
USTRUCT(BlueprintType)
struct GOLEMITEMS_API FGolemCoinSources
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|DreamCoin", meta = (ClampMin = "0"))
	int32 DreamGate = 15;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|DreamCoin", meta = (ClampMin = "0"))
	int32 PerArena = 7;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|DreamCoin", meta = (ClampMin = "0"))
	int32 Guardian = 70;

	/** Index 0 is difficulty 1: x 1.0, x 1.25, x 1.5. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|DreamCoin")
	TArray<float> DifficultyScale = { 1.0f, 1.25f, 1.5f };
};

/** One weapon tier; index 0 of the table is tier 1, which every Golem starts with. */
USTRUCT(BlueprintType)
struct GOLEMITEMS_API FGolemWeaponTierRow
{
	GENERATED_BODY()

	/** DreamCoin to reach this tier from the one below. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Weapon", meta = (ClampMin = "0"))
	int32 UpgradeCost = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Weapon", meta = (ClampMin = "0.1"))
	float PowerScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Weapon", meta = (ClampMin = "0.1"))
	float HealthScale = 1.0f;

	/** Dream stone sockets; dream stones themselves come with milestone M3. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Weapon", meta = (ClampMin = "0"))
	int32 StoneSlots = 1;
};

USTRUCT(BlueprintType)
struct GOLEMITEMS_API FGolemBookRules
{
	GENERATED_BODY()

	/** Books one Golem can carry; two of a kind take two slots. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "1", ClampMax = "8"))
	int32 BagSize = 4;

	/** Index 0 is tier 1: 10, 25, 60. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books")
	TArray<int32> TierPrices = { 10, 25, 60 };

	/** The shelf shows this many books of the Golem's class, common books and books of any kind. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "0"))
	int32 ClassOffers = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "0"))
	int32 CommonOffers = 2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "0"))
	int32 AnyOffers = 1;

	int32 OfferCount() const
	{
		return ClassOffers + CommonOffers + AnyOffers;
	}
};

USTRUCT(BlueprintType)
struct GOLEMITEMS_API FGolemTarotRules
{
	GENERATED_BODY()

	/** Cards one Golem can hold. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot", meta = (ClampMin = "1", ClampMax = "8"))
	int32 HoldSize = 3;

	/** Seconds an activated card lasts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot", meta = (ClampMin = "0.1", Units = "s"))
	float ActiveSeconds = 30.0f;

	/** Chance a restored ordinary Xenon drops a card. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NormalDropChance = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EliteDropChance = 1.0f;
};

/** What a tier-1 skill book does when it is used. Books with staged animation get an Ability class instead. */
UENUM(BlueprintType)
enum class EGolemBookEffect : uint8
{
	/** Places the user's colour on every open void within Radius. */
	ColorShockwave,
	/** Every enemy targets the user for Duration. */
	Taunt,
	/** The user takes Magnitude times the damage for Duration. */
	DamageReduction,
	/** A shot along the aim up to Range that passes through bodies and colours the first void it meets. */
	PiercingColorShot,
	/** A trap at the user's feet: the first enemy within Radius walks at Magnitude speed for Duration. */
	SlowTrap,
	/** Every hidden void of the nearest enemy within Range is revealed for Duration, the white core excepted. */
	RevealVoids,
	/** A shot that finds the nearest void within Range still missing the user's element. */
	HomingColorShot,
	/** A field of Radius at the user's feet for Duration: enemies inside need Magnitude times as long for every attack. */
	SlowField,
	/** Restores Magnitude of maximum health to the most hurt ally within Range. */
	HealAlly,
	/** Restores Magnitude of maximum health to the user. */
	HealSelf,
	/** Raises the nearest downed ally within Range at once, with Magnitude of maximum health. */
	ReviveAlly
};

/** DEV_SPEC section 8, FSkillBookRow. */
USTRUCT(BlueprintType)
struct GOLEMITEMS_API FGolemSkillBookRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books")
	FName BookId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books")
	FText DisplayName;

	/** Class.Warrior, Class.Hunter, Class.Mage or Class.Any. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (Categories = "Class"))
	FGameplayTag ClassTag;

	/** 1 to 3; the price comes from the tier price table. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "1", ClampMax = "3"))
	int32 Tier = 1;

	/** Granted on purchase and removed after use, for books that need more than Effect. Empty for tier 1. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books")
	TSubclassOf<UGameplayAbility> Ability;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books")
	bool bAppliesColor = false;

	/** Empty: on the shelf from the start. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books")
	FName UnlockCondition;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books")
	EGolemBookEffect Effect = EGolemBookEffect::HealSelf;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "0.0", Units = "cm"))
	float Radius = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "0.0", Units = "cm"))
	float Range = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "0.0", Units = "s"))
	float Duration = 0.0f;

	/** Seconds a trap waits on the ground before it fades unused. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books", meta = (ClampMin = "0.0", Units = "s"))
	float Lifetime = 0.0f;

	/** Meaning depends on Effect: a share of health, a damage or speed multiplier. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Books")
	float Magnitude = 0.0f;

	FGolemResult Validate() const;
};

/** DEV_SPEC section 9, FTarotCardRow: a card, a timed gameplay effect and an unlock condition. */
USTRUCT(BlueprintType)
struct GOLEMITEMS_API FGolemTarotCardRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot")
	FName CardId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot")
	FText DisplayName;

	/** The timed effect applied to the Golem; it reads the numbers below through set-by-caller magnitudes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot")
	TSubclassOf<UGameplayEffect> Effect;

	/** Empty: in the drop list from the start. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot")
	FName UnlockCondition;

	/** Multiplies Power; 1 leaves it alone. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot", meta = (ClampMin = "0.1"))
	float PowerScale = 1.0f;

	/** Seconds added to ColorHold. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot", meta = (Units = "s"))
	float ColorHoldBonus = 0.0f;

	/** Multiplies walking speed; 1 leaves it alone. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot", meta = (ClampMin = "0.1"))
	float MoveSpeedScale = 1.0f;

	/** Share of maximum health restored every second. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot", meta = (ClampMin = "0.0"))
	float RegenPerSecond = 0.0f;

	/** Enemies do not pick this Golem as their target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot")
	bool bUntargetable = false;

	/** A wrong colour does not lock the void. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Golem|Items|Tarot")
	bool bNoDull = false;

	FGolemResult Validate() const;
};

/** What a player keeps between nights besides the notebook (DEV_SPEC section 14, PlayerSave). */
USTRUCT(BlueprintType)
struct GOLEMITEMS_API FGolemPlayerProfile
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Items|Profile")
	FGolemWallet Wallet;

	/** One weapon tier per Golem slot (Mars, Jupiter, Neptune), from 1. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Items|Profile")
	TArray<int32> WeaponTiers = { 1, 1, 1 };

	/** Unlock conditions this player has met for tarot cards and for books. */
	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Items|Profile")
	TArray<FName> UnlockedTarot;

	UPROPERTY(BlueprintReadOnly, SaveGame, Category = "Golem|Items|Profile")
	TArray<FName> UnlockedBooks;

	int32 GetWeaponTier(int32 Slot) const
	{
		return WeaponTiers.IsValidIndex(Slot) ? FMath::Max(WeaponTiers[Slot], 1) : 1;
	}

	FGolemResult Validate() const;
};

namespace GolemEconomyRules
{
	/** DreamCoin one Golem has earned in a night that got this far. */
	GOLEMITEMS_API int32 NightCoinsPerGolem(const FGolemCoinSources& Sources, bool bGatePassed, int32 ArenasCleared,
		bool bGuardianDefeated, int32 Difficulty);
}

namespace GolemBookShop
{
	GOLEMITEMS_API bool IsOnShelf(const FGolemSkillBookRow& Row, const TArray<FName>& UnlockedBooks);

	/** Price by tier; INDEX_NONE when the tier has no price. */
	GOLEMITEMS_API int32 PriceOf(const FGolemSkillBookRow& Row, const FGolemBookRules& Rules);

	/**
	 * The shelf one Golem sees at one opening of the shop: books of its class, then common books,
	 * then books of any kind. It follows from the night's seed, so clients can build the same list.
	 */
	GOLEMITEMS_API TArray<FName> BuildOffer(int32 NightSeed, int32 Visit, int32 GolemSlot, const FGameplayTag& ClassTag,
		const TArray<FGolemSkillBookRow>& Rows, const FGolemBookRules& Rules, const TArray<FName>& UnlockedBooks);

	/** The free tier-1 book of its own class a Golem gets in the dream hall; None when there is none. */
	GOLEMITEMS_API FName FreeBook(int32 NightSeed, int32 GolemSlot, const FGameplayTag& ClassTag,
		const TArray<FGolemSkillBookRow>& Rows, const TArray<FName>& UnlockedBooks);

	GOLEMITEMS_API const FGolemSkillBookRow* FindRow(const TArray<FGolemSkillBookRow>& Rows, FName BookId);
}

namespace GolemTarotRules
{
	GOLEMITEMS_API bool RollDrop(FGolemSeedStream& Stream, bool bElite, const FGolemTarotRules& Rules);

	/** One card of the drop list: rows with no unlock condition, and rows whose condition the player has met. */
	GOLEMITEMS_API FName PickCard(FGolemSeedStream& Stream, const TArray<FGolemTarotCardRow>& Rows, const TArray<FName>& UnlockedTarot);

	/**
	 * Who Little Princess brings a dropped card to: the Golem holding the fewest cards that still has
	 * a free slot, the lower slot on a tie. INDEX_NONE when everybody is full: then nothing drops.
	 */
	GOLEMITEMS_API int32 ChooseReceiver(TConstArrayView<int32> HeldCounts, int32 HoldSize);

	GOLEMITEMS_API const FGolemTarotCardRow* FindRow(const TArray<FGolemTarotCardRow>& Rows, FName CardId);
}

namespace GolemWeaponRules
{
	/** Row of a tier from 1, or nullptr. */
	GOLEMITEMS_API const FGolemWeaponTierRow* FindTier(const TArray<FGolemWeaponTierRow>& Tiers, int32 Tier);

	/** DreamCoin for one tier up at a forge that goes up to ForgeMaxTier; PriceScale follows the district's state. */
	GOLEMITEMS_API FGolemResult GetUpgradePrice(const TArray<FGolemWeaponTierRow>& Tiers, int32 CurrentTier, int32 ForgeMaxTier,
		float PriceScale, int32& OutPrice);

	/** Pays and raises the tier by one, or changes nothing. */
	GOLEMITEMS_API FGolemResult TryUpgrade(FGolemWallet& Wallet, int32& InOutTier, const TArray<FGolemWeaponTierRow>& Tiers,
		int32 ForgeMaxTier, float PriceScale);

	/** A Golem's stats with its weapon tier applied: Power and MaxHealth scale, the rest stays. */
	GOLEMITEMS_API FGolemAttributeDefaults ApplyTier(const FGolemAttributeDefaults& Base, const FGolemWeaponTierRow& Tier);
}
