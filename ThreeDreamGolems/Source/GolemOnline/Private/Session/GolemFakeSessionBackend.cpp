#include "Session/GolemFakeSessionBackend.h"

namespace
{
	FGolemResult GolemSessionFailure(const EGolemError Error, const TCHAR* Context)
	{
		return FGolemResult::Failure(Error, Context, FText::GetEmpty());
	}
}

void FGolemFakeSessionDirectory::MakeFriends(const FGolemPlayerId& A, const FGolemPlayerId& B)
{
	if (A.IsValid() && B.IsValid() && A != B)
	{
		Friends.FindOrAdd(A).Add(B);
		Friends.FindOrAdd(B).Add(A);
	}
}

bool FGolemFakeSessionDirectory::AreFriends(const FGolemPlayerId& A, const FGolemPlayerId& B) const
{
	const TSet<FGolemPlayerId>* Of = Friends.Find(A);
	return Of != nullptr && Of->Contains(B);
}

FGolemFakeSessionDirectory::FRoom* FGolemFakeSessionDirectory::FindRoom(const FString& SessionId)
{
	return Rooms.FindByPredicate([&SessionId](const FRoom& Room) { return Room.Info.SessionId == SessionId; });
}

TSharedRef<FGolemFakeSessionDirectory> FGolemFakeSessionDirectory::Shared()
{
	static TSharedRef<FGolemFakeSessionDirectory> Directory = MakeShared<FGolemFakeSessionDirectory>();
	return Directory;
}

FGolemFakeSessionBackend::FGolemFakeSessionBackend(const TSharedRef<FGolemFakeSessionDirectory>& InDirectory,
	const FGolemPlayerId& InPlayerId, const FString& InPlayerName, const FString& InAddress)
	: Directory(InDirectory)
	, PlayerId(InPlayerId)
	, PlayerName(InPlayerName)
	, Address(InAddress)
{
}

FGolemFakeSessionBackend::~FGolemFakeSessionBackend()
{
	// A machine that goes away takes its room with it, as a host that lost its connection does.
	if (bHosting)
	{
		Directory->Rooms.RemoveAll([this](const FGolemFakeSessionDirectory::FRoom& Room) { return Room.Info.SessionId == CurrentSessionId; });
	}
	else if (FGolemFakeSessionDirectory::FRoom* Room = Directory->FindRoom(CurrentSessionId))
	{
		Room->Members.Remove(PlayerId);
	}
	Directory->Machines.Remove(PlayerId);
}

void FGolemFakeSessionBackend::Connect()
{
	Directory->Machines.Add(PlayerId, AsWeak());
}

bool FGolemFakeSessionBackend::Begin(const ERequest Request)
{
	bool& bBusy = bPending[static_cast<int32>(Request)];
	if (bBusy)
	{
		return false;
	}
	bBusy = true;
	return true;
}

void FGolemFakeSessionBackend::Defer(const ERequest Request, TFunction<void()> Answer)
{
	FPending& Entry = Queue.AddDefaulted_GetRef();
	Entry.SecondsLeft = FMath::Max(Directory->LatencySeconds, 0.0f);
	Entry.Request = Request;
	Entry.Answer = MoveTemp(Answer);
}

bool FGolemFakeSessionBackend::TakeInjectedFailure(FGolemResult& OutFailure, const TCHAR* Context)
{
	if (Directory->FailNext == EGolemError::None)
	{
		return false;
	}
	OutFailure = GolemSessionFailure(Directory->FailNext, Context);
	Directory->FailNext = EGolemError::None;
	return true;
}

void FGolemFakeSessionBackend::Tick(const float DeltaSeconds)
{
	// Answers queued by an answer wait for the next tick, so a delegate never runs inside a request.
	TArray<FPending> Due;
	for (int32 Index = 0; Index < Queue.Num();)
	{
		Queue[Index].SecondsLeft -= DeltaSeconds;
		if (Queue[Index].SecondsLeft <= 0.0f)
		{
			Due.Add(MoveTemp(Queue[Index]));
			Queue.RemoveAt(Index);
		}
		else
		{
			++Index;
		}
	}
	const TSharedRef<FGolemFakeSessionBackend> KeepAlive = AsShared();
	for (FPending& Entry : Due)
	{
		if (Entry.Request != ERequest::Count)
		{
			bPending[static_cast<int32>(Entry.Request)] = false;
		}
		Entry.Answer();
	}
}

void FGolemFakeSessionBackend::HostSession(const FGolemSessionSettings& Settings, FGolemSessionDone Done)
{
	if (!Begin(ERequest::Host))
	{
		Defer(ERequest::Count, [Done]() { Done.ExecuteIfBound(GolemSessionFailure(EGolemError::Conflict, TEXT("SessionBusy"))); });
		return;
	}
	Defer(ERequest::Host, [this, Settings, Done]()
	{
		FGolemResult Result = Settings.Validate();
		if (Result.IsSuccess() && IsInSession())
		{
			Result = GolemSessionFailure(EGolemError::InvalidState, TEXT("SessionAlreadyIn"));
		}
		FGolemResult Injected;
		if (Result.IsSuccess() && TakeInjectedFailure(Injected, TEXT("SessionService")))
		{
			Result = Injected;
		}
		if (Result.IsSuccess())
		{
			FGolemFakeSessionDirectory::FRoom& Room = Directory->Rooms.AddDefaulted_GetRef();
			Room.Info.SessionId = FString::Printf(TEXT("FakeRoom%d"), Directory->NextRoomNumber++);
			Room.Info.HostId = PlayerId;
			Room.Info.HostName = PlayerName;
			Room.Info.MaxPlayers = Settings.MaxPlayers;
			Room.Info.OpenSlots = Settings.MaxPlayers - 1;
			Room.Info.Attributes = Settings.Attributes;
			Room.Privacy = Settings.Privacy;
			Room.Address = Address;
			Room.Members.Add(PlayerId);
			CurrentSessionId = Room.Info.SessionId;
			bHosting = true;
		}
		Done.ExecuteIfBound(Result);
	});
}

void FGolemFakeSessionBackend::UpdateSession(const TMap<FName, FString>& Attributes, const int32 OpenSlots)
{
	FGolemFakeSessionDirectory::FRoom* Room = bHosting ? Directory->FindRoom(CurrentSessionId) : nullptr;
	if (Room != nullptr)
	{
		Room->Info.Attributes = Attributes;
		Room->Info.OpenSlots = FMath::Clamp(OpenSlots, 0, Room->Info.MaxPlayers);
	}
}

void FGolemFakeSessionBackend::FindSessions(FGolemSessionsFound Done)
{
	if (!Begin(ERequest::Find))
	{
		Defer(ERequest::Count, [Done]() { Done.ExecuteIfBound(GolemSessionFailure(EGolemError::Conflict, TEXT("SessionBusy")), TArray<FGolemSessionInfo>()); });
		return;
	}
	Defer(ERequest::Find, [this, Done]()
	{
		TArray<FGolemSessionInfo> Found;
		FGolemResult Result = FGolemResult::Success();
		if (!TakeInjectedFailure(Result, TEXT("SessionService")))
		{
			for (const FGolemFakeSessionDirectory::FRoom& Room : Directory->Rooms)
			{
				const bool bVisible = Room.Privacy == EGolemSessionPrivacy::Public
					|| (Room.Privacy == EGolemSessionPrivacy::FriendsOnly && Directory->AreFriends(PlayerId, Room.Info.HostId));
				if (bVisible && Room.Info.HostId != PlayerId)
				{
					Found.Add(Room.Info);
				}
			}
		}
		Done.ExecuteIfBound(Result, Found);
	});
}

void FGolemFakeSessionBackend::JoinSession(const FGolemSessionInfo& Session, FGolemSessionJoined Done)
{
	if (!Begin(ERequest::Join))
	{
		Defer(ERequest::Count, [Done]() { Done.ExecuteIfBound(GolemSessionFailure(EGolemError::Conflict, TEXT("SessionBusy")), FString()); });
		return;
	}
	const FString SessionId = Session.SessionId;
	Defer(ERequest::Join, [this, SessionId, Done]()
	{
		FGolemResult Result = FGolemResult::Success();
		FString ConnectAddress;
		FGolemFakeSessionDirectory::FRoom* Room = Directory->FindRoom(SessionId);
		if (TakeInjectedFailure(Result, TEXT("SessionService")))
		{
		}
		else if (IsInSession())
		{
			Result = GolemSessionFailure(EGolemError::InvalidState, TEXT("SessionAlreadyIn"));
		}
		else if (Room == nullptr)
		{
			Result = GolemSessionFailure(EGolemError::NotFound, TEXT("SessionGone"));
		}
		else if (Room->Info.OpenSlots <= 0)
		{
			Result = GolemSessionFailure(EGolemError::CapacityExceeded, TEXT("SessionFull"));
		}
		else
		{
			Room->Members.AddUnique(PlayerId);
			--Room->Info.OpenSlots;
			CurrentSessionId = SessionId;
			ConnectAddress = Room->Address;
		}
		Done.ExecuteIfBound(Result, ConnectAddress);
	});
}

void FGolemFakeSessionBackend::LeaveSession(FGolemSessionDone Done)
{
	if (!Begin(ERequest::Leave))
	{
		Defer(ERequest::Count, [Done]() { Done.ExecuteIfBound(GolemSessionFailure(EGolemError::Conflict, TEXT("SessionBusy"))); });
		return;
	}
	Defer(ERequest::Leave, [this, Done]()
	{
		if (bHosting)
		{
			const FString SessionId = CurrentSessionId;
			Directory->Rooms.RemoveAll([&SessionId](const FGolemFakeSessionDirectory::FRoom& Room) { return Room.Info.SessionId == SessionId; });
		}
		else if (FGolemFakeSessionDirectory::FRoom* Room = Directory->FindRoom(CurrentSessionId))
		{
			if (Room->Members.Remove(PlayerId) > 0)
			{
				Room->Info.OpenSlots = FMath::Min(Room->Info.OpenSlots + 1, Room->Info.MaxPlayers - 1);
			}
		}
		CurrentSessionId.Reset();
		bHosting = false;
		Done.ExecuteIfBound(FGolemResult::Success());
	});
}

void FGolemFakeSessionBackend::ReadFriends(FGolemFriendsRead Done)
{
	if (!Begin(ERequest::Friends))
	{
		Defer(ERequest::Count, [Done]() { Done.ExecuteIfBound(GolemSessionFailure(EGolemError::Conflict, TEXT("SessionBusy")), TArray<FGolemFriend>()); });
		return;
	}
	Defer(ERequest::Friends, [this, Done]()
	{
		TArray<FGolemFriend> List;
		FGolemResult Result = FGolemResult::Success();
		if (!TakeInjectedFailure(Result, TEXT("SessionService")))
		{
			if (const TSet<FGolemPlayerId>* Of = Directory->Friends.Find(PlayerId))
			{
				for (const FGolemPlayerId& Id : *Of)
				{
					FGolemFriend& Friend = List.AddDefaulted_GetRef();
					Friend.Id = Id;
					const TSharedPtr<FGolemFakeSessionBackend> Machine = Directory->Machines.FindRef(Id).Pin();
					Friend.bOnline = Machine.IsValid();
					Friend.DisplayName = Machine.IsValid() ? Machine->GetLocalPlayerName() : Id.Value;
					Friend.bInJoinableSession = Machine.IsValid() && Machine->IsHosting();
				}
				List.Sort([](const FGolemFriend& Left, const FGolemFriend& Right) { return Left.Id.Value < Right.Id.Value; });
			}
		}
		Done.ExecuteIfBound(Result, List);
	});
}

void FGolemFakeSessionBackend::InviteFriend(const FGolemPlayerId& Friend, FGolemSessionDone Done)
{
	if (!Begin(ERequest::Invite))
	{
		Defer(ERequest::Count, [Done]() { Done.ExecuteIfBound(GolemSessionFailure(EGolemError::Conflict, TEXT("SessionBusy"))); });
		return;
	}
	Defer(ERequest::Invite, [this, Friend, Done]()
	{
		FGolemResult Result = FGolemResult::Success();
		const FGolemFakeSessionDirectory::FRoom* Room = Directory->FindRoom(CurrentSessionId);
		const TSharedPtr<FGolemFakeSessionBackend> Machine = Directory->Machines.FindRef(Friend).Pin();
		if (TakeInjectedFailure(Result, TEXT("SessionService")))
		{
		}
		else if (Room == nullptr)
		{
			Result = GolemSessionFailure(EGolemError::InvalidState, TEXT("InviteNoSession"));
		}
		else if (!Directory->AreFriends(PlayerId, Friend))
		{
			Result = GolemSessionFailure(EGolemError::NotFound, TEXT("InviteNotFriend"));
		}
		else if (!Machine.IsValid())
		{
			Result = GolemSessionFailure(EGolemError::NotFound, TEXT("InviteOffline"));
		}
		else
		{
			Machine->PendingInvites.Add(Room->Info);
		}
		Done.ExecuteIfBound(Result);
	});
}

bool FGolemFakeSessionBackend::AcceptNewestInvite()
{
	if (PendingInvites.IsEmpty())
	{
		return false;
	}
	const FGolemSessionInfo Session = PendingInvites.Pop();
	Defer(ERequest::Count, [this, Session]() { InviteAccepted.Broadcast(Session); });
	return true;
}
