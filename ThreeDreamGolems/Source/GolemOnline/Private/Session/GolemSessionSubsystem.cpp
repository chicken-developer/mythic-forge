#include "Session/GolemSessionSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Session/GolemFakeSessionBackend.h"
#include "Session/GolemLanSessionBackend.h"
#include "Settings/GolemProfile.h"

DEFINE_LOG_CATEGORY_STATIC(LogGolemSession, Log, All);

namespace
{
	FGolemResult GolemSessionRefusal(const EGolemError Error, const TCHAR* Context)
	{
		return FGolemResult::Failure(Error, Context, FText::GetEmpty());
	}

	void GolemRegisterBuiltInBackends()
	{
		static bool bRegistered = false;
		if (bRegistered)
		{
			return;
		}
		bRegistered = true;
		GolemSessionBackends::Register(TEXT("Lan"), [](UGameInstance* GameInstance) -> TSharedPtr<IGolemSessionBackend>
		{
			return MakeShared<FGolemLanSessionBackend>(GameInstance);
		});
		GolemSessionBackends::Register(TEXT("Fake"), [](UGameInstance* GameInstance) -> TSharedPtr<IGolemSessionBackend>
		{
			const TSharedRef<FGolemFakeSessionBackend> Machine = MakeShared<FGolemFakeSessionBackend>(FGolemFakeSessionDirectory::Shared(),
				FGolemPlayerId(GolemProfile::GetLocalId()), GolemProfile::GetDisplayName());
			Machine->Connect();
			return Machine;
		});
	}
}

void UGolemSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GolemRegisterBuiltInBackends();
	FName Name = GetDefault<UGolemOnlineSettings>()->SessionBackend;
	FString Override;
	if (FParse::Value(FCommandLine::Get(), TEXT("GolemSession="), Override) && !Override.IsEmpty())
	{
		Name = FName(*Override);
	}
	TSharedPtr<IGolemSessionBackend> Created = GolemSessionBackends::Create(Name, GetGameInstance());
	if (!Created.IsValid())
	{
		UE_LOG(LogGolemSession, Error, TEXT("No session service is registered under the name %s; rooms on the local network are used."), *Name.ToString());
		Created = GolemSessionBackends::Create(TEXT("Lan"), GetGameInstance());
	}
	SetBackend(Created);
	if (GEngine != nullptr)
	{
		FailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &ThisClass::HandleNetworkFailure);
	}
}

void UGolemSessionSubsystem::Deinitialize()
{
	if (GEngine != nullptr && FailureHandle.IsValid())
	{
		GEngine->OnNetworkFailure().Remove(FailureHandle);
	}
	SetBackend(nullptr);
	Super::Deinitialize();
}

void UGolemSessionSubsystem::SetBackend(const TSharedPtr<IGolemSessionBackend>& InBackend)
{
	if (Backend.IsValid() && InviteHandle.IsValid())
	{
		Backend->OnInviteAccepted().Remove(InviteHandle);
	}
	InviteHandle.Reset();
	Backend = InBackend;
	Role = EGolemSessionRole::None;
	bBusy = false;
	JoinedSession = FGolemSessionInfo();
	if (Backend.IsValid())
	{
		InviteHandle = Backend->OnInviteAccepted().AddUObject(this, &ThisClass::HandleInviteAccepted);
		UE_LOG(LogGolemSession, Display, TEXT("Session service: %s, player %s."), *Backend->GetBackendName().ToString(),
			*Backend->GetLocalPlayerName());
	}
}

void UGolemSessionSubsystem::Tick(const float DeltaTime)
{
	if (Backend.IsValid())
	{
		const TSharedPtr<IGolemSessionBackend> KeepAlive = Backend;
		KeepAlive->Tick(DeltaTime);
	}
}

TStatId UGolemSessionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGolemSessionSubsystem, STATGROUP_Tickables);
}

void UGolemSessionSubsystem::ClearNotice()
{
	if (!Notice.IsEmpty())
	{
		Notice = FGolemLine();
		OnSessionChanged.Broadcast();
	}
}

void UGolemSessionSubsystem::SetRole(const EGolemSessionRole InRole)
{
	if (Role != InRole)
	{
		Role = InRole;
		OnSessionChanged.Broadcast();
	}
}

void UGolemSessionSubsystem::Finish(FGolemSessionDone& Done, const FGolemResult& Result)
{
	bBusy = false;
	if (!Result.IsSuccess())
	{
		UE_LOG(LogGolemSession, Warning, TEXT("Session request refused [%s]."), *Result.Context.ToString());
	}
	Done.ExecuteIfBound(Result);
	OnSessionChanged.Broadcast();
}

void UGolemSessionSubsystem::Travel(const FString& URL, const bool bAsClient)
{
	LastTravelURL = URL;
	UWorld* World = GetWorld();
	if (!bTravelEnabled || World == nullptr)
	{
		return;
	}
	UE_LOG(LogGolemSession, Display, TEXT("Travel: %s"), *URL);
	if (bAsClient)
	{
		if (APlayerController* Player = World->GetFirstPlayerController())
		{
			Player->ClientTravel(URL, TRAVEL_Absolute);
		}
		return;
	}
	FString Map = URL;
	FString Options;
	URL.Split(TEXT("?"), &Map, &Options);
	UGameplayStatics::OpenLevel(World, FName(*Map), true, Options);
}

FString UGolemSessionSubsystem::MakeJoinOptions(const int32 DesiredGolemSlot) const
{
	FString Options;
	if (DesiredGolemSlot != INDEX_NONE)
	{
		Options += FString::Printf(TEXT("?GolemSlot=%d"), DesiredGolemSlot);
	}
	if (Backend.IsValid())
	{
		// A travel address takes letters, digits, '_' and '-' as they are; everything else of a name becomes '_'.
		FString Name;
		for (const TCHAR Character : Backend->GetLocalPlayerName())
		{
			Name.AppendChar(FChar::IsAlnum(Character) || Character == TEXT('-') ? Character : TEXT('_'));
		}
		Options += FString::Printf(TEXT("?GolemPlayer=%s"), *GolemProfile::Sanitize(Backend->GetLocalPlayerId().Value, TEXT("Unknown")));
		Options += FString::Printf(TEXT("?Name=%s"), *Name);
	}
	return Options;
}

void UGolemSessionSubsystem::HostGame(const FGolemSessionSettings& Settings, FGolemSessionDone Done)
{
	if (!Backend.IsValid() || bBusy || Role != EGolemSessionRole::None)
	{
		Done.ExecuteIfBound(GolemSessionRefusal(bBusy ? EGolemError::Conflict : EGolemError::InvalidState,
			bBusy ? TEXT("SessionBusy") : Backend.IsValid() ? TEXT("SessionAlreadyIn") : TEXT("SessionService")));
		return;
	}
	bBusy = true;
	Notice = FGolemLine();
	Backend->HostSession(Settings, FGolemSessionDone::CreateWeakLambda(this, [this, Done](const FGolemResult& Result) mutable
	{
		if (Result.IsSuccess())
		{
			Role = EGolemSessionRole::Host;
			Travel(GetDefault<UGolemOnlineSettings>()->GameMap + TEXT("?listen"), false);
		}
		Finish(Done, Result);
	}));
}

void UGolemSessionSubsystem::PublishRoom(const TMap<FName, FString>& Attributes, const int32 OpenSlots)
{
	if (Backend.IsValid() && Role == EGolemSessionRole::Host)
	{
		Backend->UpdateSession(Attributes, OpenSlots);
	}
}

void UGolemSessionSubsystem::FindGames(FGolemSessionsFound Done)
{
	if (!Backend.IsValid() || Role != EGolemSessionRole::None)
	{
		Done.ExecuteIfBound(GolemSessionRefusal(EGolemError::InvalidState, Backend.IsValid() ? TEXT("SessionAlreadyIn") : TEXT("SessionService")),
			TArray<FGolemSessionInfo>());
		return;
	}
	Backend->FindSessions(Done);
}

void UGolemSessionSubsystem::JoinGame(const FGolemSessionInfo& Session, const int32 DesiredGolemSlot, FGolemSessionDone Done)
{
	if (!Backend.IsValid() || bBusy || Role != EGolemSessionRole::None || !Session.IsValid())
	{
		Done.ExecuteIfBound(GolemSessionRefusal(bBusy ? EGolemError::Conflict : EGolemError::InvalidState,
			bBusy ? TEXT("SessionBusy") : !Session.IsValid() ? TEXT("SessionGone") : Backend.IsValid() ? TEXT("SessionAlreadyIn") : TEXT("SessionService")));
		return;
	}
	bBusy = true;
	Notice = FGolemLine();
	Backend->JoinSession(Session, FGolemSessionJoined::CreateWeakLambda(this,
		[this, Session, DesiredGolemSlot, Done](const FGolemResult& Result, const FString& ConnectAddress) mutable
	{
		if (Result.IsSuccess())
		{
			Role = EGolemSessionRole::Guest;
			JoinedSession = Session;
			Travel(ConnectAddress + MakeJoinOptions(DesiredGolemSlot), true);
		}
		Finish(Done, Result);
	}));
}

void UGolemSessionSubsystem::LeaveGame(FGolemSessionDone Done)
{
	if (!Backend.IsValid() || bBusy)
	{
		Done.ExecuteIfBound(GolemSessionRefusal(bBusy ? EGolemError::Conflict : EGolemError::InvalidState,
			bBusy ? TEXT("SessionBusy") : TEXT("SessionService")));
		return;
	}
	bBusy = true;
	const bool bWasInRoom = Role != EGolemSessionRole::None;
	Backend->LeaveSession(FGolemSessionDone::CreateWeakLambda(this, [this, bWasInRoom, Done](const FGolemResult& Result) mutable
	{
		Role = EGolemSessionRole::None;
		JoinedSession = FGolemSessionInfo();
		if (bWasInRoom)
		{
			Travel(GetDefault<UGolemOnlineSettings>()->FrontendMap, false);
		}
		Finish(Done, Result);
	}));
}

void UGolemSessionSubsystem::HandleInviteAccepted(const FGolemSessionInfo& Session)
{
	// An invitation can arrive anywhere: in the menu, or in another room that has to be left first.
	if (!Backend.IsValid() || bBusy || !Session.IsValid())
	{
		return;
	}
	if (Role == EGolemSessionRole::None)
	{
		JoinGame(Session, INDEX_NONE);
		return;
	}
	bBusy = true;
	Backend->LeaveSession(FGolemSessionDone::CreateWeakLambda(this, [this, Session](const FGolemResult&)
	{
		bBusy = false;
		Role = EGolemSessionRole::None;
		JoinedSession = FGolemSessionInfo();
		JoinGame(Session, INDEX_NONE);
	}));
}

void UGolemSessionSubsystem::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, const ENetworkFailure::Type FailureType,
	const FString& ErrorString)
{
	if (World == nullptr || World->GetGameInstance() != GetGameInstance() || Role != EGolemSessionRole::Guest)
	{
		return;
	}
	// The engine takes a guest that lost its host back to the default map; this records why and frees the place in the service.
	UE_LOG(LogGolemSession, Display, TEXT("The room is gone (%s): %s"), ENetworkFailure::ToString(FailureType), *ErrorString);
	Notice = FGolemLine(FailureType == ENetworkFailure::PendingConnectionFailure || FailureType == ENetworkFailure::ConnectionTimeout
		? TEXT("Session.CouldNotConnect") : TEXT("Session.HostLeft"));
	Role = EGolemSessionRole::None;
	JoinedSession = FGolemSessionInfo();
	if (Backend.IsValid())
	{
		Backend->LeaveSession(FGolemSessionDone());
	}
	OnSessionChanged.Broadcast();
}

#if !UE_BUILD_SHIPPING

namespace
{
	UGolemSessionSubsystem* GolemSessionsOf(const UWorld* World)
	{
		return World != nullptr && World->GetGameInstance() != nullptr ? World->GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>() : nullptr;
	}

	/** The rooms of the last "golem.Session.Find", for "golem.Session.Join <number>". */
	TArray<FGolemSessionInfo> GolemConsoleRooms;

	FAutoConsoleCommandWithWorldAndArgs GolemSessionHostCommand(TEXT("golem.Session.Host"),
		TEXT("Opens a room on the configured session service and starts the game map as host."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
		{
			if (UGolemSessionSubsystem* Sessions = GolemSessionsOf(World))
			{
				Sessions->HostGame(FGolemSessionSettings());
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GolemSessionFindCommand(TEXT("golem.Session.Find"),
		TEXT("Looks for rooms and lists them in the log."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
		{
			if (UGolemSessionSubsystem* Sessions = GolemSessionsOf(World))
			{
				Sessions->FindGames(FGolemSessionsFound::CreateLambda([](const FGolemResult& Result, const TArray<FGolemSessionInfo>& Rooms)
				{
					GolemConsoleRooms = Rooms;
					UE_LOG(LogGolemSession, Display, TEXT("Rooms found: %d [%s]"), Rooms.Num(), *Result.Context.ToString());
					for (int32 Index = 0; Index < Rooms.Num(); ++Index)
					{
						UE_LOG(LogGolemSession, Display, TEXT("  %d: %s, %d of %d places free, day %s, phase %s, free Golems %s"), Index,
							*Rooms[Index].HostName, Rooms[Index].OpenSlots, Rooms[Index].MaxPlayers, *Rooms[Index].GetAttribute(GolemSessionKeys::Day),
							*Rooms[Index].GetAttribute(GolemSessionKeys::Phase), *Rooms[Index].GetAttribute(GolemSessionKeys::FreeGolems));
					}
				}));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GolemSessionJoinCommand(TEXT("golem.Session.Join"),
		TEXT("golem.Session.Join <room number of the last Find> [Golem slot 0-2]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGolemSessionSubsystem* Sessions = GolemSessionsOf(World);
			const int32 Room = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
			if (Sessions != nullptr && GolemConsoleRooms.IsValidIndex(Room))
			{
				Sessions->JoinGame(GolemConsoleRooms[Room], Args.Num() > 1 ? FCString::Atoi(*Args[1]) : INDEX_NONE);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GolemSessionLeaveCommand(TEXT("golem.Session.Leave"),
		TEXT("Leaves the room and goes back to the menu map."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
		{
			if (UGolemSessionSubsystem* Sessions = GolemSessionsOf(World))
			{
				Sessions->LeaveGame();
			}
		}));
}

#endif
