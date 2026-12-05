#include "Rooms/GolemRoomModel.h"

void UGolemRoomModel::Initialize(UGolemSessionSubsystem* InSessions)
{
	Sessions = InSessions;
	Changed();
}

void UGolemRoomModel::Changed()
{
	OnChanged.Broadcast();
}

void UGolemRoomModel::Refuse(const FGolemResult& Result)
{
	LastRefusal = Result;
	Status = EGolemRoomStatus::Idle;
	Changed();
}

FGolemLine UGolemRoomModel::GetNotice() const
{
	return Sessions != nullptr ? Sessions->GetNotice() : FGolemLine();
}

FGolemLine UGolemRoomModel::GetStatusLine() const
{
	switch (Status)
	{
	case EGolemRoomStatus::Searching:
		return FGolemLine(TEXT("Room.Status.Searching"));
	case EGolemRoomStatus::Opening:
		return FGolemLine(TEXT("Room.Status.Opening"));
	case EGolemRoomStatus::Entering:
		return FGolemLine(TEXT("Room.Status.Entering"));
	default:
		break;
	}
	if (!LastRefusal.IsSuccess())
	{
		// The row "Result.<Context>" of the text table says it in the player's language.
		return FGolemLine(FName(*(FString(TEXT("Result.")) + LastRefusal.Context.ToString())));
	}
	if (bSearchedOnce && Rooms.IsEmpty())
	{
		return FGolemLine(TEXT("Room.Status.NoRooms"));
	}
	return FGolemLine();
}

TArray<int32> UGolemRoomModel::FreeGolems(const FGolemSessionInfo& Room)
{
	TArray<int32> Slots;
	const int32 Mask = FCString::Atoi(*Room.GetAttribute(GolemSessionKeys::FreeGolems));
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		if ((Mask & (1 << Slot)) != 0)
		{
			Slots.Add(Slot);
		}
	}
	return Slots;
}

bool UGolemRoomModel::CanEnter(const FGolemSessionInfo& Room, FGolemLine* OutWhy)
{
	FName Why;
	if (!Room.IsValid())
	{
		Why = TEXT("Result.SessionGone");
	}
	else if (Room.OpenSlots <= 0 || FreeGolems(Room).IsEmpty())
	{
		Why = TEXT("Result.SessionFull");
	}
	else if (Room.GetAttribute(GolemSessionKeys::Joinable) != TEXT("1"))
	{
		// DEV_SPEC section 13: a room is entered by day, in the dream hall and at the rest point.
		Why = TEXT("Result.SessionPhaseClosed");
	}
	if (OutWhy != nullptr)
	{
		*OutWhy = FGolemLine(Why);
	}
	return Why.IsNone();
}

FGolemLine UGolemRoomModel::DescribeRoom(const FGolemSessionInfo& Room)
{
	const FString Phase = Room.GetAttribute(GolemSessionKeys::Phase);
	return FGolemLine(TEXT("Room.Line"), { Room.HostName, Room.GetAttribute(GolemSessionKeys::Day),
		FGolemLine::Ref(FName(*(FString(TEXT("Phase.")) + (Phase.IsEmpty() ? FString(TEXT("Unknown")) : Phase)))),
		FGolemLine::Number(Room.OpenSlots), FGolemLine::Number(Room.MaxPlayers) });
}

void UGolemRoomModel::SelectRoom(const int32 Index)
{
	const int32 Next = Rooms.IsValidIndex(Index) ? Index : INDEX_NONE;
	if (SelectedRoom != Next)
	{
		SelectedRoom = Next;
		// The Golem picked for one room may be taken in another.
		SelectGolem(SelectedGolem);
		Changed();
	}
}

void UGolemRoomModel::SelectGolem(const int32 Slot)
{
	const int32 Next = Rooms.IsValidIndex(SelectedRoom) && FreeGolems(Rooms[SelectedRoom]).Contains(Slot) ? Slot : INDEX_NONE;
	if (SelectedGolem != Next)
	{
		SelectedGolem = Next;
		Changed();
	}
}

void UGolemRoomModel::Host(const EGolemSessionPrivacy Privacy)
{
	if (Sessions == nullptr || Status != EGolemRoomStatus::Idle)
	{
		return;
	}
	Status = EGolemRoomStatus::Opening;
	LastRefusal = FGolemResult::Success();
	Sessions->ClearNotice();
	Changed();
	FGolemSessionSettings Settings;
	Settings.Privacy = Privacy;
	Sessions->HostGame(Settings, FGolemSessionDone::CreateWeakLambda(this, [this](const FGolemResult& Result)
	{
		if (Result.IsSuccess())
		{
			Status = EGolemRoomStatus::Idle;
			Changed();
		}
		else
		{
			Refuse(Result);
		}
	}));
}

void UGolemRoomModel::Refresh()
{
	if (Sessions == nullptr || Status != EGolemRoomStatus::Idle)
	{
		return;
	}
	Status = EGolemRoomStatus::Searching;
	LastRefusal = FGolemResult::Success();
	Changed();
	Sessions->FindGames(FGolemSessionsFound::CreateWeakLambda(this, [this](const FGolemResult& Result, const TArray<FGolemSessionInfo>& Found)
	{
		// Keep the player's choice when the room is still there.
		const FString Previous = Rooms.IsValidIndex(SelectedRoom) ? Rooms[SelectedRoom].SessionId : FString();
		Rooms = Found;
		bSearchedOnce = true;
		SelectedRoom = Rooms.IndexOfByPredicate([&Previous](const FGolemSessionInfo& Room) { return Room.SessionId == Previous; });
		if (SelectedRoom == INDEX_NONE && !Rooms.IsEmpty())
		{
			SelectedRoom = 0;
		}
		const int32 Wanted = SelectedGolem;
		SelectedGolem = INDEX_NONE;
		SelectGolem(Wanted);
		if (Result.IsSuccess())
		{
			Status = EGolemRoomStatus::Idle;
			Changed();
		}
		else
		{
			Refuse(Result);
		}
	}));
}

void UGolemRoomModel::Enter()
{
	if (Sessions == nullptr || Status != EGolemRoomStatus::Idle)
	{
		return;
	}
	if (!Rooms.IsValidIndex(SelectedRoom))
	{
		Refuse(FGolemResult::Failure(EGolemError::NotFound, TEXT("RoomNotChosen"), FText::GetEmpty()));
		return;
	}
	FGolemLine Why;
	if (!CanEnter(Rooms[SelectedRoom], &Why))
	{
		// Refused here already: the host would refuse the same, after a wait.
		Refuse(FGolemResult::Failure(EGolemError::InvalidState, FName(*Why.Key.ToString().Replace(TEXT("Result."), TEXT(""))), FText::GetEmpty()));
		return;
	}
	Status = EGolemRoomStatus::Entering;
	LastRefusal = FGolemResult::Success();
	Sessions->ClearNotice();
	Changed();
	Sessions->JoinGame(Rooms[SelectedRoom], SelectedGolem, FGolemSessionDone::CreateWeakLambda(this, [this](const FGolemResult& Result)
	{
		if (Result.IsSuccess())
		{
			Status = EGolemRoomStatus::Idle;
			Changed();
		}
		else
		{
			Refuse(Result);
		}
	}));
}
