#pragma once

#include "CoreMinimal.h"

/**
 * Numbers that host and clients must agree on without sending them: the guardian of the day, the
 * arenas of the night, the books on the shelf. Everything here depends only on its inputs, never on
 * the platform, the name table or the engine's random state.
 */
namespace GolemSeed
{
	/** Combines two values into one well-spread value. */
	GOLEMCORE_API uint32 Mix(uint32 A, uint32 B);

	/** Hash of the letters of a name, ignoring case; the same on every machine and in every session. */
	GOLEMCORE_API uint32 HashName(FName Id);

	/** DEV_SPEC section 7: Hash(WorldSeed, DayNumber, DistrictId). */
	GOLEMCORE_API uint32 Hash(int32 WorldSeed, int32 DayNumber, FName Id);
}

/** A sequence of numbers that follows from its seed alone. */
struct GOLEMCORE_API FGolemSeedStream
{
	explicit FGolemSeedStream(uint32 InSeed);

	uint32 Next();

	/** Whole number from Min to Max, both included. Returns Min when Max is not larger. */
	int32 RandRange(int32 Min, int32 Max);

	/** From 0 up to, but not including, 1. */
	float Fraction();

	/** Puts the items in an order that follows from the seed. */
	template <typename ItemType>
	void Shuffle(TArray<ItemType>& Items)
	{
		for (int32 Index = Items.Num() - 1; Index > 0; --Index)
		{
			Items.Swap(Index, RandRange(0, Index));
		}
	}

private:
	uint32 State = 0;
};
