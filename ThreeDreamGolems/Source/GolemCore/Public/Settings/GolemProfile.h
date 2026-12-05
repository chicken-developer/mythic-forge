#pragma once

#include "CoreMinimal.h"

/**
 * The local profile: whose save files and whose identity this process uses. One machine has one
 * profile unless the command line names another ("-GolemProfile=<name>"), which is how two game
 * processes on one machine are two different players.
 */
namespace GolemProfile
{
	/** Letters, digits, '_' and '-' only; "Golem" when the command line names none. */
	GOLEMCORE_API FString GetName();

	/**
	 * An id of this profile that stays the same between launches. It is made on first use and kept in
	 * Saved/SaveGames/<profile>_Identity.txt. It says nothing about the person or the machine.
	 */
	GOLEMCORE_API FString GetLocalId();

	/** What other players read: "-GolemName=<name>" on the command line, else "Player-" and four characters of the id. */
	GOLEMCORE_API FString GetDisplayName();

	/** Keeps a name to letters, digits, '_' and '-'; empty input gives Fallback. */
	GOLEMCORE_API FString Sanitize(const FString& Name, const FString& Fallback);
}
