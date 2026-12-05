#include "Session/GolemLanSessionBackend.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Settings/GolemProfile.h"

DEFINE_LOG_CATEGORY_STATIC(LogGolemLanSession, Log, All);

namespace
{
	/** Settings of the room that are not attributes of the game. */
	const FName GolemLanHostName(TEXT("GolemHostName"));
	const FName GolemLanHostId(TEXT("GolemHostId"));
	const FName GolemLanSessionId(TEXT("GolemSessionId"));
	const FName GolemLanOpenSlots(TEXT("GolemOpenSlots"));
	const FName GolemLanAttributeKeys(TEXT("GolemKeys"));

	/** Attributes travel as settings named "A_<key>", so they cannot collide with the room's own settings. */
	FName GolemLanAttributeName(const FName Key)
	{
		return FName(*(FString(TEXT("A_")) + Key.ToString()));
	}

	FGolemResult GolemLanFailure(const EGolemError Error, const TCHAR* Context)
	{
		return FGolemResult::Failure(Error, Context, FText::GetEmpty());
	}
}

FGolemLanSessionBackend::FGolemLanSessionBackend(UGameInstance* InGameInstance)
	: GameInstance(InGameInstance)
	, PlayerId(GolemProfile::GetLocalId())
	, PlayerName(GolemProfile::GetDisplayName())
{
}

FGolemLanSessionBackend::~FGolemLanSessionBackend()
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (Sessions.IsValid())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
		if (IsInSession())
		{
			Sessions->DestroySession(NAME_GameSession);
		}
	}
}

IOnlineSessionPtr FGolemLanSessionBackend::GetSessions() const
{
	const UWorld* World = GameInstance.IsValid() ? GameInstance->GetWorld() : nullptr;
	IOnlineSubsystem* Subsystem = World != nullptr ? Online::GetSubsystem(World) : IOnlineSubsystem::Get();
	return Subsystem != nullptr ? Subsystem->GetSessionInterface() : nullptr;
}

void FGolemLanSessionBackend::Later(TFunction<void()> Answer)
{
	Deferred.Add(MoveTemp(Answer));
}

void FGolemLanSessionBackend::Tick(float DeltaSeconds)
{
	if (Deferred.IsEmpty())
	{
		return;
	}
	const TSharedRef<FGolemLanSessionBackend> KeepAlive = AsShared();
	TArray<TFunction<void()>> Due = MoveTemp(Deferred);
	Deferred.Reset();
	for (TFunction<void()>& Answer : Due)
	{
		Answer();
	}
}

void FGolemLanSessionBackend::WriteAttributes(FOnlineSessionSettings& Settings, const TMap<FName, FString>& Attributes, const int32 OpenSlots)
{
	TArray<FString> Keys;
	for (const TPair<FName, FString>& Attribute : Attributes)
	{
		Keys.Add(Attribute.Key.ToString());
		Settings.Set(GolemLanAttributeName(Attribute.Key), Attribute.Value, EOnlineDataAdvertisementType::ViaOnlineService);
	}
	Keys.Sort();
	Settings.Set(GolemLanAttributeKeys, FString::Join(Keys, TEXT(",")), EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(GolemLanOpenSlots, OpenSlots, EOnlineDataAdvertisementType::ViaOnlineService);
}

void FGolemLanSessionBackend::HostSession(const FGolemSessionSettings& Settings, FGolemSessionDone Done)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	FGolemResult Refusal = Settings.Validate();
	if (HostDone.IsBound() || LeaveDone.IsBound())
	{
		Refusal = GolemLanFailure(EGolemError::Conflict, TEXT("SessionBusy"));
	}
	else if (Refusal.IsSuccess() && IsInSession())
	{
		Refusal = GolemLanFailure(EGolemError::InvalidState, TEXT("SessionAlreadyIn"));
	}
	else if (Refusal.IsSuccess() && !Sessions.IsValid())
	{
		Refusal = GolemLanFailure(EGolemError::InvalidState, TEXT("SessionService"));
	}
	if (!Refusal.IsSuccess())
	{
		Later([Done, Refusal]() { Done.ExecuteIfBound(Refusal); });
		return;
	}
	HostedSessionId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	FOnlineSessionSettings Online;
	Online.NumPublicConnections = Settings.MaxPlayers;
	Online.bIsLANMatch = true;
	// A room that is not public cannot be found on the LAN at all: this service has no friends to show it to.
	Online.bShouldAdvertise = Settings.Privacy == EGolemSessionPrivacy::Public;
	Online.bAllowJoinInProgress = true;
	Online.bUsesPresence = false;
	Online.Set(GolemLanHostName, PlayerName, EOnlineDataAdvertisementType::ViaOnlineService);
	Online.Set(GolemLanHostId, PlayerId.Value, EOnlineDataAdvertisementType::ViaOnlineService);
	Online.Set(GolemLanSessionId, HostedSessionId, EOnlineDataAdvertisementType::ViaOnlineService);
	WriteAttributes(Online, Settings.Attributes, Settings.MaxPlayers - 1);
	HostDone = Done;
	CreateHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateSP(this, &FGolemLanSessionBackend::HandleCreated));
	if (!Sessions->CreateSession(0, NAME_GameSession, Online))
	{
		// The service did not take the request; its delegate may or may not fire, so answer here once.
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		FGolemSessionDone Pending = MoveTemp(HostDone);
		HostDone.Unbind();
		Later([Pending]() { Pending.ExecuteIfBound(GolemLanFailure(EGolemError::InvalidState, TEXT("SessionCreate"))); });
	}
}

void FGolemLanSessionBackend::HandleCreated(const FName SessionName, const bool bSuccess)
{
	if (SessionName != NAME_GameSession || !HostDone.IsBound())
	{
		return;
	}
	if (const IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		if (bSuccess)
		{
			Sessions->StartSession(NAME_GameSession);
		}
	}
	bHosting = bSuccess;
	UE_LOG(LogGolemLanSession, Display, TEXT("LAN room %s: %s."), *HostedSessionId, bSuccess ? TEXT("open") : TEXT("could not be opened"));
	FGolemSessionDone Pending = MoveTemp(HostDone);
	HostDone.Unbind();
	Pending.ExecuteIfBound(bSuccess ? FGolemResult::Success() : GolemLanFailure(EGolemError::InvalidState, TEXT("SessionCreate")));
}

void FGolemLanSessionBackend::UpdateSession(const TMap<FName, FString>& Attributes, const int32 OpenSlots)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	FOnlineSessionSettings* Current = bHosting && Sessions.IsValid() ? Sessions->GetSessionSettings(NAME_GameSession) : nullptr;
	if (Current == nullptr)
	{
		return;
	}
	FOnlineSessionSettings Updated = *Current;
	WriteAttributes(Updated, Attributes, OpenSlots);
	Sessions->UpdateSession(NAME_GameSession, Updated, true);
}

void FGolemLanSessionBackend::FindSessions(FGolemSessionsFound Done)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (FindDone.IsBound() || !Sessions.IsValid() || bHosting)
	{
		// The LAN beacon either announces a room or looks for rooms: a host cannot search.
		const FGolemResult Refusal = GolemLanFailure(FindDone.IsBound() ? EGolemError::Conflict : EGolemError::InvalidState,
			FindDone.IsBound() ? TEXT("SessionBusy") : bHosting ? TEXT("SessionAlreadyIn") : TEXT("SessionService"));
		Later([Done, Refusal]() { Done.ExecuteIfBound(Refusal, TArray<FGolemSessionInfo>()); });
		return;
	}
	Search = MakeShared<FOnlineSessionSearch>();
	Search->bIsLanQuery = true;
	Search->MaxSearchResults = 20;
	FindDone = Done;
	FindHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateSP(this, &FGolemLanSessionBackend::HandleFound));
	if (!Sessions->FindSessions(0, Search.ToSharedRef()))
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		FGolemSessionsFound Pending = MoveTemp(FindDone);
		FindDone.Unbind();
		Later([Pending]() { Pending.ExecuteIfBound(GolemLanFailure(EGolemError::InvalidState, TEXT("SessionFind")), TArray<FGolemSessionInfo>()); });
	}
}

void FGolemLanSessionBackend::HandleFound(const bool bSuccess)
{
	if (!FindDone.IsBound())
	{
		return;
	}
	if (const IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
	}
	TArray<FGolemSessionInfo> Rooms;
	Found.Reset();
	if (bSuccess && Search.IsValid())
	{
		for (const FOnlineSessionSearchResult& Result : Search->SearchResults)
		{
			FGolemSessionInfo Room;
			const FOnlineSessionSettings& Settings = Result.Session.SessionSettings;
			FString HostIdText;
			FString Keys;
			if (!Settings.Get(GolemLanSessionId, Room.SessionId) || Room.SessionId.IsEmpty())
			{
				// Not a room of this game: another program answered on the same LAN port.
				continue;
			}
			Settings.Get(GolemLanHostName, Room.HostName);
			Settings.Get(GolemLanHostId, HostIdText);
			Settings.Get(GolemLanOpenSlots, Room.OpenSlots);
			Settings.Get(GolemLanAttributeKeys, Keys);
			Room.HostId = FGolemPlayerId(HostIdText);
			Room.MaxPlayers = Settings.NumPublicConnections;
			Room.PingMs = Result.PingInMs;
			TArray<FString> KeyList;
			Keys.ParseIntoArray(KeyList, TEXT(","), true);
			for (const FString& Key : KeyList)
			{
				FString Value;
				if (Settings.Get(GolemLanAttributeName(FName(*Key)), Value))
				{
					Room.Attributes.Add(FName(*Key), Value);
				}
			}
			Found.Add(Room.SessionId, Result);
			Rooms.Add(MoveTemp(Room));
		}
	}
	Search.Reset();
	FGolemSessionsFound Pending = MoveTemp(FindDone);
	FindDone.Unbind();
	Pending.ExecuteIfBound(bSuccess ? FGolemResult::Success() : GolemLanFailure(EGolemError::InvalidState, TEXT("SessionFind")), Rooms);
}

void FGolemLanSessionBackend::JoinSession(const FGolemSessionInfo& Session, FGolemSessionJoined Done)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	const FOnlineSessionSearchResult* Result = Found.Find(Session.SessionId);
	FGolemResult Refusal = FGolemResult::Success();
	if (JoinDone.IsBound() || LeaveDone.IsBound())
	{
		Refusal = GolemLanFailure(EGolemError::Conflict, TEXT("SessionBusy"));
	}
	else if (IsInSession())
	{
		Refusal = GolemLanFailure(EGolemError::InvalidState, TEXT("SessionAlreadyIn"));
	}
	else if (!Sessions.IsValid())
	{
		Refusal = GolemLanFailure(EGolemError::InvalidState, TEXT("SessionService"));
	}
	else if (Result == nullptr)
	{
		// Only a room of the last search can be entered: look for rooms again.
		Refusal = GolemLanFailure(EGolemError::NotFound, TEXT("SessionGone"));
	}
	if (!Refusal.IsSuccess())
	{
		Later([Done, Refusal]() { Done.ExecuteIfBound(Refusal, FString()); });
		return;
	}
	JoinDone = Done;
	JoinHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateSP(this, &FGolemLanSessionBackend::HandleJoined));
	if (!Sessions->JoinSession(0, NAME_GameSession, *Result))
	{
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
		FGolemSessionJoined Pending = MoveTemp(JoinDone);
		JoinDone.Unbind();
		Later([Pending]() { Pending.ExecuteIfBound(GolemLanFailure(EGolemError::InvalidState, TEXT("SessionJoin")), FString()); });
	}
}

void FGolemLanSessionBackend::HandleJoined(const FName SessionName, const EOnJoinSessionCompleteResult::Type Result)
{
	if (SessionName != NAME_GameSession || !JoinDone.IsBound())
	{
		return;
	}
	const IOnlineSessionPtr Sessions = GetSessions();
	FString ConnectAddress;
	FGolemResult Outcome = FGolemResult::Success();
	if (Sessions.IsValid())
	{
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
	}
	if (Result == EOnJoinSessionCompleteResult::SessionIsFull)
	{
		Outcome = GolemLanFailure(EGolemError::CapacityExceeded, TEXT("SessionFull"));
	}
	else if (Result == EOnJoinSessionCompleteResult::SessionDoesNotExist)
	{
		Outcome = GolemLanFailure(EGolemError::NotFound, TEXT("SessionGone"));
	}
	else if (Result != EOnJoinSessionCompleteResult::Success || !Sessions.IsValid()
		|| !Sessions->GetResolvedConnectString(NAME_GameSession, ConnectAddress) || ConnectAddress.IsEmpty())
	{
		Outcome = GolemLanFailure(EGolemError::InvalidState, TEXT("SessionJoin"));
	}
	bGuest = Outcome.IsSuccess();
	if (!bGuest && Sessions.IsValid() && Result == EOnJoinSessionCompleteResult::Success)
	{
		Sessions->DestroySession(NAME_GameSession);
	}
	UE_LOG(LogGolemLanSession, Display, TEXT("LAN join: %s."), bGuest ? *ConnectAddress : *Outcome.Context.ToString());
	FGolemSessionJoined Pending = MoveTemp(JoinDone);
	JoinDone.Unbind();
	Pending.ExecuteIfBound(Outcome, ConnectAddress);
}

void FGolemLanSessionBackend::LeaveSession(FGolemSessionDone Done)
{
	const IOnlineSessionPtr Sessions = GetSessions();
	if (LeaveDone.IsBound())
	{
		Later([Done]() { Done.ExecuteIfBound(GolemLanFailure(EGolemError::Conflict, TEXT("SessionBusy"))); });
		return;
	}
	if (!IsInSession() || !Sessions.IsValid())
	{
		bHosting = false;
		bGuest = false;
		Later([Done]() { Done.ExecuteIfBound(FGolemResult::Success()); });
		return;
	}
	LeaveDone = Done;
	DestroyHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(
		FOnDestroySessionCompleteDelegate::CreateSP(this, &FGolemLanSessionBackend::HandleDestroyed));
	if (!Sessions->DestroySession(NAME_GameSession))
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
		bHosting = false;
		bGuest = false;
		FGolemSessionDone Pending = MoveTemp(LeaveDone);
		LeaveDone.Unbind();
		Later([Pending]() { Pending.ExecuteIfBound(FGolemResult::Success()); });
	}
}

void FGolemLanSessionBackend::HandleDestroyed(const FName SessionName, bool bSuccess)
{
	if (SessionName != NAME_GameSession || !LeaveDone.IsBound())
	{
		return;
	}
	if (const IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
	}
	// Whatever the service says, this machine is out of the room.
	bHosting = false;
	bGuest = false;
	HostedSessionId.Reset();
	FGolemSessionDone Pending = MoveTemp(LeaveDone);
	LeaveDone.Unbind();
	Pending.ExecuteIfBound(FGolemResult::Success());
}

void FGolemLanSessionBackend::ReadFriends(FGolemFriendsRead Done)
{
	Later([Done]() { Done.ExecuteIfBound(FGolemResult::Success(), TArray<FGolemFriend>()); });
}

void FGolemLanSessionBackend::InviteFriend(const FGolemPlayerId& Friend, FGolemSessionDone Done)
{
	// Decided by the owner on 2026-12-06: invitations wait for the platform milestone.
	Later([Done]() { Done.ExecuteIfBound(GolemLanFailure(EGolemError::InvalidState, TEXT("InviteUnsupported"))); });
}
