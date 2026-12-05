#pragma once

#include "CoreMinimal.h"
#include "Session/GolemSessionBackend.h"

class FGolemFakeSessionBackend;

/**
 * A session service that lives inside one process, for automated tests and for trying the room
 * flow without a network. Several "machines" (one FGolemFakeSessionBackend each) share one
 * directory, as several computers share one platform. It can answer late and it can fail, so the
 * game's handling of both is tested without a real service.
 */
class GOLEMONLINE_API FGolemFakeSessionDirectory : public TSharedFromThis<FGolemFakeSessionDirectory>
{
public:
	struct FRoom
	{
		FGolemSessionInfo Info;
		EGolemSessionPrivacy Privacy = EGolemSessionPrivacy::Public;
		FString Address;
		TArray<FGolemPlayerId> Members;
	};

	/** Seconds between a request and its answer. 0 answers on the next tick. */
	float LatencySeconds = 0.0f;

	/** The next request of any machine is answered with this refusal, once. None leaves requests alone. */
	EGolemError FailNext = EGolemError::None;

	void MakeFriends(const FGolemPlayerId& A, const FGolemPlayerId& B);
	bool AreFriends(const FGolemPlayerId& A, const FGolemPlayerId& B) const;

	const TArray<FRoom>& GetRooms() const { return Rooms; }
	FRoom* FindRoom(const FString& SessionId);

	/** The directory the backend named "Fake" uses in this process. */
	static TSharedRef<FGolemFakeSessionDirectory> Shared();

private:
	friend class FGolemFakeSessionBackend;

	TArray<FRoom> Rooms;
	TMap<FGolemPlayerId, TSet<FGolemPlayerId>> Friends;
	TMap<FGolemPlayerId, TWeakPtr<FGolemFakeSessionBackend>> Machines;
	int32 NextRoomNumber = 1;
};

/** One player's connection to the fake service. */
class GOLEMONLINE_API FGolemFakeSessionBackend : public IGolemSessionBackend, public TSharedFromThis<FGolemFakeSessionBackend>
{
public:
	FGolemFakeSessionBackend(const TSharedRef<FGolemFakeSessionDirectory>& InDirectory, const FGolemPlayerId& InPlayerId,
		const FString& InPlayerName, const FString& InAddress = TEXT("127.0.0.1:7777"));
	virtual ~FGolemFakeSessionBackend() override;

	/** Makes the machine known to the directory; call once after MakeShared. */
	void Connect();

	virtual FName GetBackendName() const override { return TEXT("Fake"); }
	virtual FGolemPlayerId GetLocalPlayerId() const override { return PlayerId; }
	virtual FString GetLocalPlayerName() const override { return PlayerName; }
	virtual void HostSession(const FGolemSessionSettings& Settings, FGolemSessionDone Done) override;
	virtual void UpdateSession(const TMap<FName, FString>& Attributes, int32 OpenSlots) override;
	virtual void FindSessions(FGolemSessionsFound Done) override;
	virtual void JoinSession(const FGolemSessionInfo& Session, FGolemSessionJoined Done) override;
	virtual void LeaveSession(FGolemSessionDone Done) override;
	virtual bool IsHosting() const override { return bHosting; }
	virtual bool IsInSession() const override { return !CurrentSessionId.IsEmpty(); }
	virtual bool SupportsFriends() const override { return true; }
	virtual void ReadFriends(FGolemFriendsRead Done) override;
	virtual void InviteFriend(const FGolemPlayerId& Friend, FGolemSessionDone Done) override;
	virtual bool ShowPlatformInviteUI() override { return false; }
	virtual FOnGolemInviteAccepted& OnInviteAccepted() override { return InviteAccepted; }
	virtual void Tick(float DeltaSeconds) override;

	/** Invitations this player received and has not answered. */
	int32 GetPendingInviteCount() const { return PendingInvites.Num(); }

	/** As if the player pressed "accept" on the newest invitation. False when there is none. */
	bool AcceptNewestInvite();

	const FString& GetCurrentSessionId() const { return CurrentSessionId; }

private:
	enum class ERequest : uint8
	{
		Host,
		Find,
		Join,
		Leave,
		Friends,
		Invite,
		Count
	};

	/** False when a request of this kind is pending; otherwise marks it pending. */
	bool Begin(ERequest Request);
	void Defer(ERequest Request, TFunction<void()> Answer);
	bool TakeInjectedFailure(FGolemResult& OutFailure, const TCHAR* Context);

	struct FPending
	{
		float SecondsLeft = 0.0f;
		ERequest Request = ERequest::Count;
		TFunction<void()> Answer;
	};

	TSharedRef<FGolemFakeSessionDirectory> Directory;
	FGolemPlayerId PlayerId;
	FString PlayerName;
	FString Address;
	FString CurrentSessionId;
	TArray<FPending> Queue;
	TArray<FGolemSessionInfo> PendingInvites;
	FOnGolemInviteAccepted InviteAccepted;
	bool bPending[static_cast<int32>(ERequest::Count)] = {};
	bool bHosting = false;
};
