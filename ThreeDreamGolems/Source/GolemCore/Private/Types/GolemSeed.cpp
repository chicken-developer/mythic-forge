#include "Types/GolemSeed.h"

#include "Misc/Crc.h"

namespace
{
	uint32 GolemSeedFinalize(uint32 Value)
	{
		Value ^= Value >> 16;
		Value *= 0x85EBCA6Bu;
		Value ^= Value >> 13;
		Value *= 0xC2B2AE35u;
		Value ^= Value >> 16;
		return Value;
	}
}

uint32 GolemSeed::Mix(const uint32 A, const uint32 B)
{
	return GolemSeedFinalize(A ^ (B + 0x9E3779B9u + (A << 6) + (A >> 2)));
}

uint32 GolemSeed::HashName(const FName Id)
{
	// The name's own hash depends on the order names were registered in this process; its letters do not.
	const FString Text = Id.ToString().ToLower();
	return FCrc::StrCrc32(*Text);
}

uint32 GolemSeed::Hash(const int32 WorldSeed, const int32 DayNumber, const FName Id)
{
	return Mix(Mix(static_cast<uint32>(WorldSeed), static_cast<uint32>(DayNumber)), HashName(Id));
}

FGolemSeedStream::FGolemSeedStream(const uint32 InSeed)
	: State(InSeed)
{
}

uint32 FGolemSeedStream::Next()
{
	State += 0x9E3779B9u;
	return GolemSeedFinalize(State);
}

int32 FGolemSeedStream::RandRange(const int32 Min, const int32 Max)
{
	if (Max <= Min)
	{
		return Min;
	}
	const uint32 Span = static_cast<uint32>(Max - Min) + 1u;
	return Min + static_cast<int32>(Next() % Span);
}

float FGolemSeedStream::Fraction()
{
	// 24 bits fit a float exactly, so the result never rounds up to 1.
	return static_cast<float>(Next() >> 8) / 16777216.0f;
}
