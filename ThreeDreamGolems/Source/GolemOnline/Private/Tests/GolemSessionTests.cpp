#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Session/GolemFakeSessionBackend.h"
#include "Session/GolemSessionSubsystem.h"
#include "UObject/StrongObjectPtr.h"

namespace GolemSessionTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Three players on one service of their own, so nothing leaks between tests. */
	struct FMachines
	{
		TSharedRef<FGolemFakeSessionDirectory> Directory = MakeShared<FGolemFakeSessionDirectory>();
		TSharedPtr<FGolemFakeSessionBackend> Ann;
		TSharedPtr<FGolemFakeSessionBackend> Bao;
		TSharedPtr<FGolemFakeSessionBackend> Chi;

		FMachines()
		{
			Ann = Make(TEXT("id-ann"), TEXT("Ann"), TEXT("10.0.0.1:7777"));
			Bao = Make(TEXT("id-bao"), TEXT("Bao"), TEXT("10.0.0.2:7777"));
			Chi = Make(TEXT("id-chi"), TEXT("Chi"), TEXT("10.0.0.3:7777"));
		}

		TSharedPtr<FGolemFakeSessionBackend> Make(const TCHAR* Id, const TCHAR* Name, const TCHAR* Address) const
		{
			const TSharedRef<FGolemFakeSessionBackend> Machine = MakeShared<FGolemFakeSessionBackend>(Directory, FGolemPlayerId(Id), Name, Address);
			Machine->Connect();
			return Machine;
		}

		void Pump(const float Seconds = 0.1f, const int32 Times = 3) const
		{
			for (int32 Index = 0; Index < Times; ++Index)
			{
				for (const TSharedPtr<FGolemFakeSessionBackend>& Machine : { Ann, Bao, Chi })
				{
					if (Machine.IsValid())
					{
						Machine->Tick(Seconds);
					}
				}
			}
		}
	};

	/** What a request answered, kept by value so the test can look after pumping. */
	struct FAnswer
	{
		int32 Calls = 0;
		FGolemResult Result;
		TArray<FGolemSessionInfo> Rooms;
		TArray<FGolemFriend> Friends;
		FString Address;
	};

	FGolemSessionDone Done(const TSharedRef<FAnswer>& Answer)
	{
		return FGolemSessionDone::CreateLambda([Answer](const FGolemResult& Result)
		{
			++Answer->Calls;
			Answer->Result = Result;
		});
	}

	FGolemSessionsFound FoundInto(const TSharedRef<FAnswer>& Answer)
	{
		return FGolemSessionsFound::CreateLambda([Answer](const FGolemResult& Result, const TArray<FGolemSessionInfo>& Rooms)
		{
			++Answer->Calls;
			Answer->Result = Result;
			Answer->Rooms = Rooms;
		});
	}

	FGolemSessionJoined JoinedInto(const TSharedRef<FAnswer>& Answer)
	{
		return FGolemSessionJoined::CreateLambda([Answer](const FGolemResult& Result, const FString& Address)
		{
			++Answer->Calls;
			Answer->Result = Result;
			Answer->Address = Address;
		});
	}

	FGolemFriendsRead FriendsInto(const TSharedRef<FAnswer>& Answer)
	{
		return FGolemFriendsRead::CreateLambda([Answer](const FGolemResult& Result, const TArray<FGolemFriend>& Friends)
		{
			++Answer->Calls;
			Answer->Result = Result;
			Answer->Friends = Friends;
		});
	}

	TArray<FGolemSessionInfo> Find(const FMachines& Machines, IGolemSessionBackend& Machine)
	{
		const TSharedRef<FAnswer> Answer = MakeShared<FAnswer>();
		Machine.FindSessions(FoundInto(Answer));
		Machines.Pump();
		return Answer->Rooms;
	}

	/** A game instance of its own, for the subsystem under test. */
	class FInstance final : public FNoncopyable
	{
	public:
		FInstance()
			: GameInstance(NewObject<UGameInstance>(GEngine))
		{
			GameInstance->InitializeStandalone();
		}

		~FInstance()
		{
			UWorld* World = GameInstance->GetWorld();
			GameInstance->Shutdown();
			if (World != nullptr)
			{
				World->DestroyWorld(false);
				GEngine->DestroyWorldContext(World);
			}
		}

		UGolemSessionSubsystem* Sessions() const
		{
			return GameInstance->GetSubsystem<UGolemSessionSubsystem>();
		}

		UWorld* World() const
		{
			return GameInstance->GetWorld();
		}

	private:
		TStrongObjectPtr<UGameInstance> GameInstance;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemSessionContractTest, "Golem.Session.BackendContract", GolemSessionTests::Flags)

bool FGolemSessionContractTest::RunTest(const FString& Parameters)
{
	using namespace GolemSessionTests;
	FMachines Machines;
	FGolemSessionSettings Settings;
	Settings.MaxPlayers = 2;
	Settings.Attributes.Add(GolemSessionKeys::Day, TEXT("1"));

	// Opening a room: answered later, exactly once.
	const TSharedRef<FAnswer> Host = MakeShared<FAnswer>();
	const TSharedRef<FAnswer> HostAgain = MakeShared<FAnswer>();
	Machines.Ann->HostSession(Settings, Done(Host));
	TestEqual(TEXT("A request is never answered inside the call"), Host->Calls, 0);
	Machines.Ann->HostSession(Settings, Done(HostAgain));
	Machines.Pump();
	TestTrue(TEXT("The room is open"), Host->Calls == 1 && Host->Result.IsSuccess() && Machines.Ann->IsHosting() && Machines.Ann->IsInSession());
	TestTrue(TEXT("A second request of the same kind while one is pending is a conflict"),
		HostAgain->Calls == 1 && HostAgain->Result.Error == EGolemError::Conflict);
	const TSharedRef<FAnswer> HostThird = MakeShared<FAnswer>();
	Machines.Ann->HostSession(Settings, Done(HostThird));
	Machines.Pump();
	TestEqual(TEXT("A host cannot open a second room"), HostThird->Result.Error, EGolemError::InvalidState);
	FGolemSessionSettings TooMany;
	TooMany.MaxPlayers = 4;
	TestFalse(TEXT("A room has three places at most"), TooMany.Validate().IsSuccess());

	// Finding it.
	TArray<FGolemSessionInfo> Rooms = Find(Machines, *Machines.Bao);
	TestEqual(TEXT("Another player finds the room"), Rooms.Num(), 1);
	TestEqual(TEXT("The host does not find its own room"), Find(Machines, *Machines.Ann).Num(), 0);
	if (Rooms.Num() != 1)
	{
		return false;
	}
	TestTrue(TEXT("What the host published can be read"), Rooms[0].HostName == TEXT("Ann") && Rooms[0].HostId == FGolemPlayerId(TEXT("id-ann"))
		&& Rooms[0].MaxPlayers == 2 && Rooms[0].OpenSlots == 1 && Rooms[0].GetAttribute(GolemSessionKeys::Day) == TEXT("1"));
	TMap<FName, FString> Updated = Settings.Attributes;
	Updated.Add(GolemSessionKeys::Day, TEXT("2"));
	Updated.Add(GolemSessionKeys::FreeGolems, TEXT("6"));
	Machines.Ann->UpdateSession(Updated, 1);
	Rooms = Find(Machines, *Machines.Bao);
	TestTrue(TEXT("An update of the host reaches the next search"), Rooms.Num() == 1 && Rooms[0].GetAttribute(GolemSessionKeys::Day) == TEXT("2")
		&& Rooms[0].GetAttribute(GolemSessionKeys::FreeGolems) == TEXT("6"));

	// Entering: an address for the engine's travel, a place taken.
	const TSharedRef<FAnswer> Join = MakeShared<FAnswer>();
	Machines.Bao->JoinSession(Rooms[0], JoinedInto(Join));
	TestEqual(TEXT("Joining is answered later too"), Join->Calls, 0);
	Machines.Pump();
	TestTrue(TEXT("The guest is in and knows where to travel"), Join->Calls == 1 && Join->Result.IsSuccess() && Join->Address == TEXT("10.0.0.1:7777")
		&& Machines.Bao->IsInSession() && !Machines.Bao->IsHosting());
	const TSharedRef<FAnswer> Full = MakeShared<FAnswer>();
	Machines.Chi->JoinSession(Rooms[0], JoinedInto(Full));
	Machines.Pump();
	TestTrue(TEXT("A full room refuses the third player"), Full->Result.Error == EGolemError::CapacityExceeded && Full->Result.Context == TEXT("SessionFull")
		&& !Machines.Chi->IsInSession());
	const TSharedRef<FAnswer> Twice = MakeShared<FAnswer>();
	Machines.Bao->JoinSession(Rooms[0], JoinedInto(Twice));
	Machines.Pump();
	TestEqual(TEXT("A guest cannot enter a second room"), Twice->Result.Error, EGolemError::InvalidState);

	// Leaving frees the place; leaving nothing is not an error.
	const TSharedRef<FAnswer> Leave = MakeShared<FAnswer>();
	Machines.Bao->LeaveSession(Done(Leave));
	Machines.Pump();
	TestTrue(TEXT("The guest is out"), Leave->Result.IsSuccess() && !Machines.Bao->IsInSession());
	Rooms = Find(Machines, *Machines.Chi);
	TestTrue(TEXT("The place is free again"), Rooms.Num() == 1 && Rooms[0].OpenSlots == 1);
	const TSharedRef<FAnswer> LeaveNothing = MakeShared<FAnswer>();
	Machines.Chi->LeaveSession(Done(LeaveNothing));
	Machines.Pump();
	TestTrue(TEXT("Leaving without a room succeeds"), LeaveNothing->Calls == 1 && LeaveNothing->Result.IsSuccess());

	// The host leaves: the room is gone for everybody.
	const FGolemSessionInfo Stale = Rooms.Num() == 1 ? Rooms[0] : FGolemSessionInfo();
	const TSharedRef<FAnswer> HostLeaves = MakeShared<FAnswer>();
	Machines.Ann->LeaveSession(Done(HostLeaves));
	Machines.Pump();
	TestTrue(TEXT("The host is out"), HostLeaves->Result.IsSuccess() && !Machines.Ann->IsHosting() && !Machines.Ann->IsInSession());
	TestEqual(TEXT("Nobody finds the room any more"), Find(Machines, *Machines.Chi).Num(), 0);
	const TSharedRef<FAnswer> Gone = MakeShared<FAnswer>();
	Machines.Chi->JoinSession(Stale, JoinedInto(Gone));
	Machines.Pump();
	TestTrue(TEXT("A room that is gone refuses by name"), Gone->Result.Error == EGolemError::NotFound && Gone->Result.Context == TEXT("SessionGone"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemSessionServiceBehaviourTest, "Golem.Session.LatencyFailurePrivacyAndInvites", GolemSessionTests::Flags)

bool FGolemSessionServiceBehaviourTest::RunTest(const FString& Parameters)
{
	using namespace GolemSessionTests;
	FMachines Machines;

	// A service that answers late: nothing arrives before its time, and then exactly once.
	Machines.Directory->LatencySeconds = 0.5f;
	const TSharedRef<FAnswer> Late = MakeShared<FAnswer>();
	Machines.Ann->HostSession(FGolemSessionSettings(), Done(Late));
	Machines.Pump(0.1f, 4);
	TestEqual(TEXT("After 0.4 s of a 0.5 s delay there is no answer yet"), Late->Calls, 0);
	TestFalse(TEXT("And no room"), Machines.Ann->IsHosting());
	Machines.Pump(0.1f, 2);
	TestTrue(TEXT("The answer arrives after the delay"), Late->Calls == 1 && Late->Result.IsSuccess());
	Machines.Directory->LatencySeconds = 0.0f;

	// A service that is away for one request: the refusal is delivered like an answer, and the next request works.
	Machines.Directory->FailNext = EGolemError::Cancelled;
	const TSharedRef<FAnswer> Failed = MakeShared<FAnswer>();
	Machines.Bao->FindSessions(FoundInto(Failed));
	Machines.Pump();
	TestTrue(TEXT("The search reports the failure"), Failed->Calls == 1 && Failed->Result.Error == EGolemError::Cancelled && Failed->Rooms.IsEmpty());
	TestEqual(TEXT("The next search works"), Find(Machines, *Machines.Bao).Num(), 1);

	// Friends and invitations.
	Machines.Directory->MakeFriends(Machines.Ann->GetLocalPlayerId(), Machines.Bao->GetLocalPlayerId());
	const TSharedRef<FAnswer> Friends = MakeShared<FAnswer>();
	Machines.Ann->ReadFriends(FriendsInto(Friends));
	Machines.Pump();
	TestTrue(TEXT("The host's friend list has Bao, online"), Friends->Result.IsSuccess() && Friends->Friends.Num() == 1
		&& Friends->Friends[0].DisplayName == TEXT("Bao") && Friends->Friends[0].bOnline);
	const TSharedRef<FAnswer> NotFriend = MakeShared<FAnswer>();
	Machines.Ann->InviteFriend(Machines.Chi->GetLocalPlayerId(), Done(NotFriend));
	Machines.Pump();
	TestTrue(TEXT("Only a friend can be invited"), NotFriend->Result.Error == EGolemError::NotFound && Machines.Chi->GetPendingInviteCount() == 0);
	const TSharedRef<FAnswer> NoRoom = MakeShared<FAnswer>();
	Machines.Bao->InviteFriend(Machines.Ann->GetLocalPlayerId(), Done(NoRoom));
	Machines.Pump();
	TestEqual(TEXT("Inviting needs a room"), NoRoom->Result.Error, EGolemError::InvalidState);
	const TSharedRef<FAnswer> Invite = MakeShared<FAnswer>();
	Machines.Ann->InviteFriend(Machines.Bao->GetLocalPlayerId(), Done(Invite));
	Machines.Pump();
	TestTrue(TEXT("The invitation reaches the friend"), Invite->Result.IsSuccess() && Machines.Bao->GetPendingInviteCount() == 1);
	FGolemSessionInfo Accepted;
	int32 AcceptedCalls = 0;
	Machines.Bao->OnInviteAccepted().AddLambda([&Accepted, &AcceptedCalls](const FGolemSessionInfo& Session)
	{
		Accepted = Session;
		++AcceptedCalls;
	});
	TestTrue(TEXT("The friend accepts"), Machines.Bao->AcceptNewestInvite());
	TestEqual(TEXT("The game hears about it later, not inside the call"), AcceptedCalls, 0);
	Machines.Pump();
	TestTrue(TEXT("The accepted invitation names the host's room"), AcceptedCalls == 1 && Accepted.HostId == Machines.Ann->GetLocalPlayerId());
	TestFalse(TEXT("There is no second invitation to accept"), Machines.Bao->AcceptNewestInvite());

	// Who sees a room.
	const TSharedRef<FAnswer> Closed = MakeShared<FAnswer>();
	Machines.Ann->LeaveSession(Done(Closed));
	Machines.Pump();
	FGolemSessionSettings FriendsOnly;
	FriendsOnly.Privacy = EGolemSessionPrivacy::FriendsOnly;
	Machines.Ann->HostSession(FriendsOnly, FGolemSessionDone());
	Machines.Pump();
	TestEqual(TEXT("A friend sees a friends-only room"), Find(Machines, *Machines.Bao).Num(), 1);
	TestEqual(TEXT("A stranger does not"), Find(Machines, *Machines.Chi).Num(), 0);
	Machines.Ann->LeaveSession(FGolemSessionDone());
	Machines.Pump();
	FGolemSessionSettings InviteOnly;
	InviteOnly.Privacy = EGolemSessionPrivacy::InviteOnly;
	Machines.Ann->HostSession(InviteOnly, FGolemSessionDone());
	Machines.Pump();
	TestEqual(TEXT("Nobody finds an invite-only room"), Find(Machines, *Machines.Bao).Num(), 0);

	// A machine that goes away takes its room along.
	Machines.Ann.Reset();
	TestEqual(TEXT("The room of a host that vanished is gone"), Machines.Directory->GetRooms().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemSessionRoomFlowTest, "Golem.Session.RoomFlowOfTheGame", GolemSessionTests::Flags)

bool FGolemSessionRoomFlowTest::RunTest(const FString& Parameters)
{
	using namespace GolemSessionTests;
	FMachines Machines;
	FInstance HostInstance;
	FInstance GuestInstance;
	UGolemSessionSubsystem* Host = HostInstance.Sessions();
	UGolemSessionSubsystem* Guest = GuestInstance.Sessions();
	if (!TestNotNull(TEXT("The host's session subsystem"), Host) || !TestNotNull(TEXT("The guest's session subsystem"), Guest))
	{
		return false;
	}
	Host->SetBackend(Machines.Ann);
	Guest->SetBackend(Machines.Bao);
	Host->SetTravelEnabled(false);
	Guest->SetTravelEnabled(false);
	const auto Pump = [&]()
	{
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Host->Tick(0.1f);
			Guest->Tick(0.1f);
			Machines.Chi->Tick(0.1f);
		}
	};
	const UGolemOnlineSettings* Config = GetDefault<UGolemOnlineSettings>();

	// The host opens a room and starts the game map as listen server.
	const TSharedRef<FAnswer> Opened = MakeShared<FAnswer>();
	Host->HostGame(FGolemSessionSettings(), Done(Opened));
	TestTrue(TEXT("The subsystem is busy until the service answered"), Host->IsBusy());
	const TSharedRef<FAnswer> Busy = MakeShared<FAnswer>();
	Host->HostGame(FGolemSessionSettings(), Done(Busy));
	TestEqual(TEXT("A second request meanwhile is a conflict"), Busy->Result.Error, EGolemError::Conflict);
	Pump();
	TestTrue(TEXT("The host is in its room"), Opened->Result.IsSuccess() && Host->GetRole() == EGolemSessionRole::Host && !Host->IsBusy());
	TestEqual(TEXT("And travels to the game map as listen server"), Host->GetLastTravelURL(), Config->GameMap + TEXT("?listen"));

	// The game publishes what a searching player reads.
	TMap<FName, FString> Attributes;
	Attributes.Add(GolemSessionKeys::Day, TEXT("3"));
	Attributes.Add(GolemSessionKeys::FreeGolems, TEXT("6"));
	Attributes.Add(GolemSessionKeys::Joinable, TEXT("1"));
	Host->PublishRoom(Attributes, 2);

	// The guest looks for rooms and enters with the Golem it chose.
	const TSharedRef<FAnswer> Search = MakeShared<FAnswer>();
	Guest->FindGames(FoundInto(Search));
	Pump();
	if (!TestTrue(TEXT("The guest finds the room with what the host published"), Search->Rooms.Num() == 1
		&& Search->Rooms[0].GetAttribute(GolemSessionKeys::FreeGolems) == TEXT("6") && Search->Rooms[0].OpenSlots == 2))
	{
		return false;
	}
	const TSharedRef<FAnswer> Entered = MakeShared<FAnswer>();
	Guest->JoinGame(Search->Rooms[0], 2, Done(Entered));
	Pump();
	TestTrue(TEXT("The guest is in the room"), Entered->Result.IsSuccess() && Guest->GetRole() == EGolemSessionRole::Guest
		&& Guest->GetJoinedSession().SessionId == Search->Rooms[0].SessionId);
	TestTrue(TEXT("Its travel goes to the address the service gave"), Guest->GetLastTravelURL().StartsWith(TEXT("10.0.0.1:7777?")));
	TestTrue(TEXT("And carries the chosen Golem and who the player is, never an address of its own"),
		Guest->GetLastTravelURL().Contains(TEXT("?GolemSlot=2")) && Guest->GetLastTravelURL().Contains(TEXT("?GolemPlayer=id-bao"))
		&& Guest->GetLastTravelURL().Contains(TEXT("?Name=Bao")));
	TestFalse(TEXT("Without a chosen Golem the option is left out"), Guest->MakeJoinOptions(INDEX_NONE).Contains(TEXT("GolemSlot")));
	const TSharedRef<FAnswer> SearchInRoom = MakeShared<FAnswer>();
	Guest->FindGames(FoundInto(SearchInRoom));
	TestEqual(TEXT("A player in a room does not look for rooms"), SearchInRoom->Result.Error, EGolemError::InvalidState);

	// The host goes away: the guest is back in the menu and is told why.
	// The engine itself writes an error line whenever a network failure is announced.
	AddExpectedError(TEXT("BroadcastNetworkFailure"), EAutomationExpectedErrorFlags::Contains, 1);
	GEngine->BroadcastNetworkFailure(GuestInstance.World(), nullptr, ENetworkFailure::ConnectionLost, TEXT("test"));
	Pump();
	TestTrue(TEXT("The guest is in no room and knows the host left"), Guest->GetRole() == EGolemSessionRole::None
		&& Guest->GetNotice().Key == TEXT("Session.HostLeft") && !Machines.Bao->IsInSession());
	TestEqual(TEXT("A failure in another game instance is not this host's business"), Host->GetRole(), EGolemSessionRole::Host);
	Guest->ClearNotice();
	TestTrue(TEXT("The notice is shown once"), Guest->GetNotice().IsEmpty());

	// Leaving by choice goes back to the menu map.
	const TSharedRef<FAnswer> Left = MakeShared<FAnswer>();
	Host->LeaveGame(Done(Left));
	Pump();
	TestTrue(TEXT("The host left"), Left->Result.IsSuccess() && Host->GetRole() == EGolemSessionRole::None);
	TestEqual(TEXT("And is taken to the menu map"), Host->GetLastTravelURL(), Config->FrontendMap);

	// An invitation accepted while in another room: leave that one, enter the new one.
	Machines.Directory->MakeFriends(Machines.Chi->GetLocalPlayerId(), Machines.Bao->GetLocalPlayerId());
	Host->HostGame(FGolemSessionSettings(), FGolemSessionDone());
	Pump();
	Machines.Chi->HostSession(FGolemSessionSettings(), FGolemSessionDone());
	Pump();
	const TSharedRef<FAnswer> Second = MakeShared<FAnswer>();
	Guest->FindGames(FoundInto(Second));
	Pump();
	const FGolemSessionInfo* AnnRoom = Second->Rooms.FindByPredicate([](const FGolemSessionInfo& Room) { return Room.HostName == TEXT("Ann"); });
	if (!TestNotNull(TEXT("Ann's second room is found"), AnnRoom))
	{
		return false;
	}
	Guest->JoinGame(*AnnRoom, INDEX_NONE);
	Pump();
	TestEqual(TEXT("The guest is in Ann's room"), Guest->GetJoinedSession().HostName, FString(TEXT("Ann")));
	Machines.Chi->InviteFriend(Machines.Bao->GetLocalPlayerId(), FGolemSessionDone());
	Pump();
	TestTrue(TEXT("Chi's invitation arrived"), Machines.Bao->AcceptNewestInvite());
	Pump();
	Pump();
	TestTrue(TEXT("Accepting it moved the guest into Chi's room"), Guest->GetRole() == EGolemSessionRole::Guest
		&& Guest->GetJoinedSession().HostName == TEXT("Chi") && Guest->GetLastTravelURL().StartsWith(TEXT("10.0.0.3:7777")));

	// The services the game ships with.
	TestTrue(TEXT("The local network and the in-process service are registered"), GolemSessionBackends::GetNames().Contains(FName(TEXT("Lan")))
		&& GolemSessionBackends::GetNames().Contains(FName(TEXT("Fake"))));
	const TSharedPtr<IGolemSessionBackend> Lan = GolemSessionBackends::Create(TEXT("Lan"), nullptr);
	if (TestTrue(TEXT("The LAN service can be made"), Lan.IsValid()))
	{
		TestTrue(TEXT("It has an id for the local player and a name to show"), Lan->GetLocalPlayerId().IsValid() && !Lan->GetLocalPlayerName().IsEmpty());
		TestFalse(TEXT("It has no friends"), Lan->SupportsFriends());
		const TSharedRef<FAnswer> LanInvite = MakeShared<FAnswer>();
		const TSharedRef<FAnswer> LanFriends = MakeShared<FAnswer>();
		Lan->InviteFriend(FGolemPlayerId(TEXT("anybody")), Done(LanInvite));
		Lan->ReadFriends(FriendsInto(LanFriends));
		TestEqual(TEXT("Also the LAN service answers later"), LanInvite->Calls + LanFriends->Calls, 0);
		Lan->Tick(0.1f);
		TestTrue(TEXT("Invitations are refused by name until a platform is connected"), LanInvite->Result.Error == EGolemError::InvalidState
			&& LanInvite->Result.Context == TEXT("InviteUnsupported"));
		TestTrue(TEXT("Its friend list is empty, not an error"), LanFriends->Calls == 1 && LanFriends->Result.IsSuccess() && LanFriends->Friends.IsEmpty());
	}
	Host->SetBackend(nullptr);
	Guest->SetBackend(nullptr);
	return true;
}

#endif
