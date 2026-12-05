#pragma once

#include "CoreMinimal.h"

/** One Golem in the party list of the HUD. */
struct GOLEMUI_API FGolemHudGolem
{
	FText Name;
	FLinearColor Color = FLinearColor::White;
	float HealthFraction = 1.0f;

	/** Empty while standing; "down, 12 s" and the like otherwise. */
	FText State;

	/** The Golem this player controls. */
	bool bOwn = false;
};

/** One book or tarot slot. */
struct GOLEMUI_API FGolemHudSlot
{
	/** Name of what is in the slot; empty for an empty slot. */
	FText Label;

	/** The key that uses it directly. */
	FText Key;

	/** The slot the gamepad's "use" button acts on. */
	bool bSelected = false;

	/** A tarot card that is turned up right now, with the seconds it still lasts. */
	bool bActive = false;
	float SecondsLeft = 0.0f;
};

/**
 * Everything the HUD of the day and night loop shows (DEV_SPEC section 15: "HUD trong mơ", "Giờ tự
 * do", "Dấu ra hiệu"), as data. The game fills it every frame; the widget only draws it. There is
 * no health bar of a Xenon in it on purpose: progress is read from the voids.
 */
struct GOLEMUI_API FGolemHudView
{
	/** "DAY 2 - ARENA 1" with the seconds left when the phase has a clock. */
	FText Banner;
	FText Objective;

	/** The host's last notice and Little Princess's last line, while they are fresh. */
	FText Notice;
	FText PrincessLine;

	/** Why the host refused this player's last command. */
	FText Feedback;

	/** What the post the Golem stands at offers. */
	FText Prompt;

	TArray<FGolemHudGolem> Party;

	/** Night only: the four book slots and the three tarot slots of the player's own Golem. */
	bool bNight = false;
	TArray<FGolemHudSlot> Books;
	TArray<FGolemHudSlot> Cards;

	/** Seconds until the dodge and the class move are ready again; 0 when ready. */
	float DodgeSecondsLeft = 0.0f;
	float ClassMoveSecondsLeft = 0.0f;
	FText ClassMoveName;

	/** Day only: the free-hour slots. */
	bool bShowHours = false;
	int32 HoursLeft = 0;
	int32 HoursPerDay = 3;
	int32 DreamCoin = 0;

	/** The team's signal: where it is on the screen (0 to 1 in both axes), or which way off the screen. */
	bool bSignal = false;
	bool bSignalOnScreen = false;
	FVector2D SignalScreen = FVector2D(0.5, 0.5);
	FText SignalSymbols;
	FLinearColor SignalColor = FLinearColor::White;
};

/** What a void shows above itself. */
enum class EGolemVoidIndicator : uint8
{
	/** Nothing to show: the void is not exposed. */
	Hidden,
	/** Exposed and waiting for its first colour. */
	Open,
	/** A mixing window is running. */
	Primed,
	/** A wrong colour locked it for a moment. */
	Dulled,
	Filled
};

/** The indicator on one void (DEV_SPEC section 15, "Chỉ báo khoảng trống"): colour, missing symbols, countdown. */
struct GOLEMUI_API FGolemVoidIndicatorView
{
	EGolemVoidIndicator State = EGolemVoidIndicator::Hidden;

	/** Element masks: what the void needs, and what of it is still missing. */
	uint8 RequiredMask = 0;
	uint8 MissingMask = 0;

	/** Share of the running clock that is left (mixing window or lock), 0 to 1. */
	float TimeFraction = 0.0f;

	/** The team's signal sits on this void. */
	bool bSignalled = false;
};

namespace GolemHud
{
	/**
	 * The symbols of the elements in a mask, so that colour is never the only cue (DEV_SPEC section
	 * 15): Earth a triangle, Sky a circle, Sea a wave. They are always shown, not behind an option.
	 */
	GOLEMUI_API FString ElementSymbols(uint8 ElementMask);

	/** The free-hour slots as marks: one per hour of the day, the spent ones empty. */
	GOLEMUI_API FString HourMarks(int32 HoursLeft, int32 HoursPerDay);
}
