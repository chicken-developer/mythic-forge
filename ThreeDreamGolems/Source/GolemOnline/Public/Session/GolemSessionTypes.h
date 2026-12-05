#pragma once

#include "CoreMinimal.h"
#include "Types/GolemResult.h"
#include "GolemSessionTypes.generated.h"

/**
 * Who a player is to the session service, as text nobody but the service reads: a generated id on
 * the local network, the platform's id once a platform is connected. Game code never looks inside,
 * and never uses an address or a display name in its place.
 */
USTRUCT(BlueprintType)
struct GOLEMONLINE_API FGolemPlayerId
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	FString Value;

	FGolemPlayerId() = default;
	explicit FGolemPlayerId(const FString& InValue) : Value(InValue) {}

	bool IsValid() const { return !Value.IsEmpty(); }
	bool operator==(const FGolemPlayerId& Other) const { return Value == Other.Value; }
	bool operator!=(const FGolemPlayerId& Other) const { return Value != Other.Value; }
	friend uint32 GetTypeHash(const FGolemPlayerId& Id) { return GetTypeHash(Id.Value); }
};

/** Who may find and enter a room. */
UENUM(BlueprintType)
enum class EGolemSessionPrivacy : uint8
{
	/** Anybody who can reach the service sees the room. */
	Public,
	/** Only friends of the host see it. */
	FriendsOnly,
	/** Nobody sees it; players enter through an invitation. */
	InviteOnly
};

/** What the host asks for when it opens a room. */
USTRUCT(BlueprintType)
struct GOLEMONLINE_API FGolemSessionSettings
{
	GENERATED_BODY()

	/** Humans in the room, the host included. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	int32 MaxPlayers = 3;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	EGolemSessionPrivacy Privacy = EGolemSessionPrivacy::Public;

	/** What a player who looks for rooms reads about this one: day, district, phase, free Golems. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	TMap<FName, FString> Attributes;

	FGolemResult Validate() const;
};

/** A room as somebody who looks for one sees it. */
USTRUCT(BlueprintType)
struct GOLEMONLINE_API FGolemSessionInfo
{
	GENERATED_BODY()

	/** The service's own name for the room; stays the same for as long as the room exists. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	FString SessionId;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	FGolemPlayerId HostId;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	FString HostName;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	int32 MaxPlayers = 3;

	/** Places still free for a human. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	int32 OpenSlots = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	int32 PingMs = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	TMap<FName, FString> Attributes;

	bool IsValid() const { return !SessionId.IsEmpty(); }
	FString GetAttribute(FName Key) const;
};

/** A friend as the session service lists them. */
USTRUCT(BlueprintType)
struct GOLEMONLINE_API FGolemFriend
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	FGolemPlayerId Id;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	bool bOnline = false;

	/** In a room of this game that can be asked for. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Online")
	bool bInJoinableSession = false;
};

/** Names of the attributes the game publishes about a room. */
namespace GolemSessionKeys
{
	GOLEMONLINE_API extern const FName Day;
	GOLEMONLINE_API extern const FName Phase;
	GOLEMONLINE_API extern const FName District;
	GOLEMONLINE_API extern const FName Difficulty;
	/** Bit mask of the Golem slots no human controls. */
	GOLEMONLINE_API extern const FName FreeGolems;
	/** "1" while the phase lets a player enter (DEV_SPEC section 13). */
	GOLEMONLINE_API extern const FName Joinable;
}

DECLARE_DELEGATE_OneParam(FGolemSessionDone, const FGolemResult& /*Result*/);
DECLARE_DELEGATE_TwoParams(FGolemSessionsFound, const FGolemResult& /*Result*/, const TArray<FGolemSessionInfo>& /*Sessions*/);
DECLARE_DELEGATE_TwoParams(FGolemSessionJoined, const FGolemResult& /*Result*/, const FString& /*ConnectAddress*/);
DECLARE_DELEGATE_TwoParams(FGolemFriendsRead, const FGolemResult& /*Result*/, const TArray<FGolemFriend>& /*Friends*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnGolemInviteAccepted, const FGolemSessionInfo& /*Session*/);
