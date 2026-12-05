#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Session/GolemSessionBackend.h"

class UGameInstance;

/**
 * Rooms on the local network, through the engine's platform-neutral online subsystem (the "Null"
 * service: a broadcast on the LAN finds hosts). No friends and no invitations: a room is found by
 * looking for rooms. No Steam header or module is used here; a platform gets a backend of its own.
 */
class FGolemLanSessionBackend final : public IGolemSessionBackend, public TSharedFromThis<FGolemLanSessionBackend>
{
public:
	explicit FGolemLanSessionBackend(UGameInstance* InGameInstance);
	virtual ~FGolemLanSessionBackend() override;

	virtual FName GetBackendName() const override { return TEXT("Lan"); }
	virtual FGolemPlayerId GetLocalPlayerId() const override { return PlayerId; }
	virtual FString GetLocalPlayerName() const override { return PlayerName; }
	virtual void HostSession(const FGolemSessionSettings& Settings, FGolemSessionDone Done) override;
	virtual void UpdateSession(const TMap<FName, FString>& Attributes, int32 OpenSlots) override;
	virtual void FindSessions(FGolemSessionsFound Done) override;
	virtual void JoinSession(const FGolemSessionInfo& Session, FGolemSessionJoined Done) override;
	virtual void LeaveSession(FGolemSessionDone Done) override;
	virtual bool IsHosting() const override { return bHosting; }
	virtual bool IsInSession() const override { return bHosting || bGuest; }
	virtual bool SupportsFriends() const override { return false; }
	virtual void ReadFriends(FGolemFriendsRead Done) override;
	virtual void InviteFriend(const FGolemPlayerId& Friend, FGolemSessionDone Done) override;
	virtual bool ShowPlatformInviteUI() override { return false; }
	virtual FOnGolemInviteAccepted& OnInviteAccepted() override { return InviteAccepted; }
	virtual void Tick(float DeltaSeconds) override;

private:
	IOnlineSessionPtr GetSessions() const;
	void Later(TFunction<void()> Answer);
	static void WriteAttributes(FOnlineSessionSettings& Settings, const TMap<FName, FString>& Attributes, int32 OpenSlots);

	void HandleCreated(FName SessionName, bool bSuccess);
	void HandleFound(bool bSuccess);
	void HandleJoined(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void HandleDestroyed(FName SessionName, bool bSuccess);

	TWeakObjectPtr<UGameInstance> GameInstance;
	FGolemPlayerId PlayerId;
	FString PlayerName;
	FString HostedSessionId;

	FGolemSessionDone HostDone;
	FGolemSessionsFound FindDone;
	FGolemSessionJoined JoinDone;
	FGolemSessionDone LeaveDone;
	FDelegateHandle CreateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
	FDelegateHandle DestroyHandle;
	TSharedPtr<FOnlineSessionSearch> Search;

	/** The rooms of the last search by their id: joining needs the service's own record of the room. */
	TMap<FString, FOnlineSessionSearchResult> Found;
	TArray<TFunction<void()>> Deferred;
	FOnGolemInviteAccepted InviteAccepted;
	bool bHosting = false;
	bool bGuest = false;
};
