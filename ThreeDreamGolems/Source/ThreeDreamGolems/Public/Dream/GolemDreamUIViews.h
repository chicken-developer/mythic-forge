#pragma once

#include "CoreMinimal.h"
#include "Phase/GolemGamePhase.h"
#include "Screens/GolemScreenModel.h"
#include "Types/GolemResult.h"
#include "Widgets/GolemHudTypes.h"

class AGolemDreamCharacter;
class AGolemDreamGameState;
class AGolemDreamPlayerState;
class AGolemWorldPoint;
class APlayerController;
class UGolemColorVoidComponent;
class UGolemEconomyDefinition;

/** What every view of one player's screen is built from; resolved once per frame. */
struct THREEDREAMGOLEMS_API FGolemDreamUIContext
{
	const APlayerController* Player = nullptr;
	const AGolemDreamGameState* State = nullptr;
	const AGolemDreamPlayerState* PlayerState = nullptr;
	const AGolemDreamCharacter* Golem = nullptr;
	const UGolemEconomyDefinition* Economy = nullptr;

	/** The post the player's Golem stands at, if any. */
	const AGolemWorldPoint* Point = nullptr;

	/** The host's clock as this machine knows it. */
	double HostNow = 0.0;

	/** The Golem slot the player controls. */
	int32 Slot = INDEX_NONE;
	bool bHost = false;
	bool bSolo = false;

	/**
	 * The player can buy at the witch Princess's shelf: their Golem stands at it, or, for a player
	 * who plays alone and goes from Golem to Golem to buy, any Golem of the team does.
	 */
	bool bAtShelf = false;
};

/**
 * Turns the state of the day and night loop into what the screens of DEV_SPEC section 15 show. It
 * runs on every machine from replicated state only, so a guest's screen is built exactly like the
 * host's. Nothing here draws: the widgets of GolemUI do.
 */
namespace GolemDreamUI
{
	/** Book slots come first, then the tarot slots: the order the gamepad steps through. */
	constexpr int32 BookSlots = 4;
	constexpr int32 CardSlots = 3;
	constexpr int32 ItemSlots = BookSlots + CardSlots;

	/** False while the player has no Golem or the game state has not arrived. */
	THREEDREAMGOLEMS_API bool MakeContext(const APlayerController* Player, FGolemDreamUIContext& OutContext);

	THREEDREAMGOLEMS_API FText Banner(const FGolemPhaseSnapshot& Phase, double HostNow);
	THREEDREAMGOLEMS_API FText Objective(const FGolemDreamUIContext& Context);

	/** What the post offers right now, with the keys that take it; empty when there is nothing to do there. */
	THREEDREAMGOLEMS_API FText PointPrompt(const FGolemDreamUIContext& Context);

	/**
	 * The HUD. SelectedItem is the slot the gamepad's "use" button acts on; Refusal is the host's
	 * last "no" to this player and is shown while it is fresh.
	 */
	THREEDREAMGOLEMS_API FGolemHudView BuildHud(const FGolemDreamUIContext& Context, int32 SelectedItem, const FGolemResult& Refusal,
		double RefusalAge);

	THREEDREAMGOLEMS_API FGolemShopView BuildShop(const FGolemDreamUIContext& Context, const FText& LastRefusal);

	/** False when the Golem does not stand at a forge. */
	THREEDREAMGOLEMS_API bool BuildForge(const FGolemDreamUIContext& Context, const FText& LastRefusal, FGolemForgeView& OutView);

	THREEDREAMGOLEMS_API TArray<FGolemCityMapDistrict> BuildCityMap(const FGolemDreamUIContext& Context);

	/** The line of the shared conversation as this player sees it. False when no conversation runs. */
	THREEDREAMGOLEMS_API bool BuildDialogue(const FGolemDreamUIContext& Context, FGolemDialogueView& OutView);

	THREEDREAMGOLEMS_API FGolemVoidIndicatorView BuildVoidIndicator(const UGolemColorVoidComponent* Void, double HostNow);
}
