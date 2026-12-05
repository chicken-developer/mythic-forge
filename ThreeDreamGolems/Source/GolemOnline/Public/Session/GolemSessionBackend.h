#pragma once

#include "CoreMinimal.h"
#include "Session/GolemSessionTypes.h"

class UGameInstance;

/**
 * The one door between the game and whatever service keeps rooms: the local network today, a
 * platform later. Everything is asked for and answered later through a delegate, also by services
 * that could answer at once, and every answer can be a refusal the local network never produces
 * (timeout, room full, service away), so that game code written against one service runs on all.
 *
 * Rules every implementation keeps, checked by the contract tests in GolemSessionTests.cpp:
 * - a request while another one of the same kind is pending is refused with Conflict;
 * - a delegate is called exactly once, never from inside the call that made the request;
 * - a hosted room is found by others until LeaveSession, and not after;
 * - JoinSession answers with an address for the engine's travel; the game never builds one itself.
 */
class GOLEMONLINE_API IGolemSessionBackend
{
public:
	virtual ~IGolemSessionBackend() = default;

	/** Name the configuration selects the service by. */
	virtual FName GetBackendName() const = 0;

	virtual FGolemPlayerId GetLocalPlayerId() const = 0;
	virtual FString GetLocalPlayerName() const = 0;

	/** Opens a room with this machine as host. */
	virtual void HostSession(const FGolemSessionSettings& Settings, FGolemSessionDone Done) = 0;

	/** Host only. What others read about the room changed. */
	virtual void UpdateSession(const TMap<FName, FString>& Attributes, int32 OpenSlots) = 0;

	virtual void FindSessions(FGolemSessionsFound Done) = 0;

	/** Reserves a place in a room found before and answers with the address to travel to. */
	virtual void JoinSession(const FGolemSessionInfo& Session, FGolemSessionJoined Done) = 0;

	/** Leaves the room this machine hosts or is a guest of. Succeeds when there is none. */
	virtual void LeaveSession(FGolemSessionDone Done) = 0;

	virtual bool IsHosting() const = 0;
	virtual bool IsInSession() const = 0;

	/** Friends: a service without them answers ReadFriends with an empty list and refuses InviteFriend. */
	virtual bool SupportsFriends() const = 0;
	virtual void ReadFriends(FGolemFriendsRead Done) = 0;
	virtual void InviteFriend(const FGolemPlayerId& Friend, FGolemSessionDone Done) = 0;

	/** A platform with its own invitation window opens it; others return false and the game shows its own list. */
	virtual bool ShowPlatformInviteUI() = 0;

	/**
	 * The local player accepted an invitation, in the game or outside it. It can come at any moment:
	 * in the menu, in another room, right after the game started.
	 */
	virtual FOnGolemInviteAccepted& OnInviteAccepted() = 0;

	/** Called every frame by the session subsystem. */
	virtual void Tick(float DeltaSeconds) {}
};

/** Services register a factory under their name; the configuration picks one. A platform module adds its own. */
namespace GolemSessionBackends
{
	using FFactory = TFunction<TSharedPtr<IGolemSessionBackend>(UGameInstance* /*GameInstance*/)>;

	GOLEMONLINE_API void Register(FName Name, FFactory Factory);
	GOLEMONLINE_API void Unregister(FName Name);
	GOLEMONLINE_API TSharedPtr<IGolemSessionBackend> Create(FName Name, UGameInstance* GameInstance);
	GOLEMONLINE_API TArray<FName> GetNames();
}
