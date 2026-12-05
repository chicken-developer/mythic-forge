#include "Dev/GolemNetSmokeSubsystem.h"

#include "Components/GolemProfileComponent.h"
#include "Dream/GolemDreamGameMode.h"
#include "Dream/GolemDreamPlayerController.h"
#include "Dream/GolemDreamState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Party/GolemPartyState.h"
#include "Saves/GolemSaveSubsystem.h"
#include "Session/GolemSessionSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogGolemNetSmoke, Log, All);

namespace
{
	/** DreamCoin the host hands every guest, so that a guest can recognise the host's save moment in its own file. */
	constexpr int32 GolemSmokeCoins = 7;

	FString GolemJsonText(const FString& Text)
	{
		return Text.Replace(TEXT("\\"), TEXT("\\\\")).Replace(TEXT("\""), TEXT("\\\"")).Replace(TEXT("\n"), TEXT(" ")).Replace(TEXT("\r"), TEXT(" "));
	}
}

bool UGolemNetSmokeSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	FString Value;
	return FParse::Value(FCommandLine::Get(), TEXT("GolemNetSmoke="), Value) && !Value.IsEmpty();
#endif
}

void UGolemNetSmokeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UGolemSessionSubsystem>();
	FParse::Value(FCommandLine::Get(), TEXT("GolemNetSmoke="), Role);
	FParse::Value(FCommandLine::Get(), TEXT("GolemNetSmokeOut="), ReportFile);
	FParse::Value(FCommandLine::Get(), TEXT("GolemNetSmokeGuests="), ExpectedGuests);
	FParse::Value(FCommandLine::Get(), TEXT("GolemNetSmokeSlot="), DesiredSlot);
	FParse::Value(FCommandLine::Get(), TEXT("GolemNetSmokeSeconds="), TotalSeconds);
	bRejoin = FParse::Param(FCommandLine::Get(), TEXT("GolemNetSmokeRejoin"));
	bExpectReturn = FParse::Param(FCommandLine::Get(), TEXT("GolemNetSmokeExpectReturn"));
	Started = FPlatformTime::Seconds();
	StepStarted = Started;
	StepName = TEXT("settle");
	bActive = Role == TEXT("Host") || Role == TEXT("Guest");
	// The check is about rooms, not about the opening dream: the host's new world starts after the three story marks.
	if (IConsoleVariable* Skip = IConsoleManager::Get().FindConsoleVariable(TEXT("golem.SkipOnboarding")))
	{
		Skip->Set(1, ECVF_SetByCode);
	}
	Fact(TEXT("role"), Role);
	UE_LOG(LogGolemNetSmoke, Display, TEXT("Network check: %s, report %s."), *Role, *ReportFile);
}

TStatId UGolemNetSmokeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGolemNetSmokeSubsystem, STATGROUP_Tickables);
}

void UGolemNetSmokeSubsystem::Enter(const EStep Next, const TCHAR* Name)
{
	Step = Next;
	StepName = Name;
	StepStarted = FPlatformTime::Seconds();
	bWaitingForAnswer = false;
	UE_LOG(LogGolemNetSmoke, Display, TEXT("Step: %s"), Name);
	WriteReport(false);
}

void UGolemNetSmokeSubsystem::Fact(const TCHAR* Key, const FString& Value)
{
	Facts.Add(Key, Value);
	UE_LOG(LogGolemNetSmoke, Display, TEXT("Fact %s = %s"), Key, *Value);
}

void UGolemNetSmokeSubsystem::Fail(const FString& Why)
{
	Errors.Add(FString::Printf(TEXT("%s (in step '%s')"), *Why, *StepName));
	UE_LOG(LogGolemNetSmoke, Error, TEXT("Network check failed: %s (in step '%s')"), *Why, *StepName);
	Finish();
}

void UGolemNetSmokeSubsystem::Finish()
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;
	bActive = false;
	WriteReport(true);
	FPlatformMisc::RequestExit(false);
}

void UGolemNetSmokeSubsystem::WriteReport(const bool bFinal) const
{
	if (ReportFile.IsEmpty())
	{
		return;
	}
	TArray<FString> FactLines;
	for (const TPair<FString, FString>& Entry : Facts)
	{
		FactLines.Add(FString::Printf(TEXT("    \"%s\": \"%s\""), *GolemJsonText(Entry.Key), *GolemJsonText(Entry.Value)));
	}
	TArray<FString> ErrorLines;
	for (const FString& Error : Errors)
	{
		ErrorLines.Add(FString::Printf(TEXT("    \"%s\""), *GolemJsonText(Error)));
	}
	const FString Json = FString::Printf(TEXT("{\n  \"finished\": %s,\n  \"ok\": %s,\n  \"step\": \"%s\",\n  \"facts\": {\n%s\n  },\n  \"errors\": [\n%s\n  ]\n}\n"),
		bFinal ? TEXT("true") : TEXT("false"), bFinal && Errors.IsEmpty() ? TEXT("true") : TEXT("false"), *GolemJsonText(StepName),
		*FString::Join(FactLines, TEXT(",\n")), *FString::Join(ErrorLines, TEXT(",\n")));
	FFileHelper::SaveStringToFile(Json, *ReportFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UGolemNetSmokeSubsystem::Tick(float DeltaTime)
{
	if (!bActive || bFinished)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (Now - Started > TotalSeconds)
	{
		Fail(FString::Printf(TEXT("The whole check took longer than %.0f s"), TotalSeconds));
		return;
	}
	if (Step == EStep::Settle)
	{
		// Give the first map a moment before anything is asked of the session service.
		if (Now - StepStarted > 3.0)
		{
			if (Role == TEXT("Host"))
			{
				Enter(EStep::Hosting, TEXT("host: open the room"));
			}
			else
			{
				Enter(EStep::Finding, TEXT("guest: look for the room"));
			}
		}
		return;
	}
	if (Role == TEXT("Host"))
	{
		TickHost();
	}
	else
	{
		TickGuest();
	}
}

void UGolemNetSmokeSubsystem::TickHost()
{
	UGolemSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>();
	UWorld* World = GetWorld();
	AGolemDreamGameMode* Mode = World != nullptr ? World->GetAuthGameMode<AGolemDreamGameMode>() : nullptr;
	const AGolemDreamGameState* State = Mode != nullptr ? Mode->GetDreamState() : nullptr;
	const AGolemPartyState* Party = Mode != nullptr ? Mode->GetPartyState() : nullptr;
	const double Now = FPlatformTime::Seconds();
	const double InStep = Now - StepStarted;
	switch (Step)
	{
	case EStep::Hosting:
		if (!bWaitingForAnswer)
		{
			bWaitingForAnswer = true;
			Fact(TEXT("service"), Sessions->GetBackend() != nullptr ? Sessions->GetBackend()->GetBackendName().ToString() : FString(TEXT("none")));
			Sessions->HostGame(FGolemSessionSettings(), FGolemSessionDone::CreateWeakLambda(this, [this](const FGolemResult& Result)
			{
				if (!Result.IsSuccess())
				{
					Fail(FString::Printf(TEXT("The room could not be opened [%s]"), *Result.Context.ToString()));
					return;
				}
				Enter(EStep::HostWaitWorld, TEXT("host: wait for the game map as listen server"));
			}));
		}
		break;
	case EStep::HostWaitWorld:
		if (Mode != nullptr && World->GetNetMode() == NM_ListenServer && State != nullptr && State->GetPhase().Revision > 0 && Party != nullptr)
		{
			Fact(TEXT("netMode"), TEXT("ListenServer"));
			Fact(TEXT("port"), FString::FromInt(World->URL.Port));
			Enter(EStep::HostWaitGuests, TEXT("host: wait for the guests"));
		}
		else if (InStep > 90.0)
		{
			Fail(TEXT("The game map did not start as listen server"));
		}
		break;
	case EStep::HostWaitGuests:
		if (Party != nullptr && Party->GetHumanCount() == ExpectedGuests + 1)
		{
			TArray<FString> Owners;
			for (const FGolemRosterEntry& Entry : Party->GetRoster())
			{
				Owners.Add(Entry.OwnerKind == EGolemControllerOwner::Human ? TEXT("human") : TEXT("ai"));
			}
			Fact(TEXT("rosterWithGuests"), FString::Join(Owners, TEXT(",")));
			Fact(TEXT("humans"), FString::FromInt(Party->GetHumanCount()));
			Enter(EStep::HostWaitDay, TEXT("host: wait for the day"));
		}
		else if (InStep > 150.0)
		{
			Fail(FString::Printf(TEXT("Only %d of %d guests arrived"), Party != nullptr ? Party->GetHumanCount() - 1 : 0, ExpectedGuests));
		}
		break;
	case EStep::HostWaitDay:
		if (State != nullptr && State->GetPhase().Phase == EGolemGamePhase::Day)
		{
			Fact(TEXT("phase"), TEXT("Day"));
			Fact(TEXT("day"), FString::FromInt(State->GetPhase().DayNumber));
			if (bExpectReturn)
			{
				Enter(EStep::HostWaitReturn, TEXT("host: a guest leaves and comes back"));
			}
			else
			{
				Enter(EStep::HostPay, TEXT("host: give the guests DreamCoin at a save moment"));
			}
		}
		else if (InStep > 90.0)
		{
			Fail(TEXT("The day did not start"));
		}
		break;
	case EStep::HostWaitReturn:
		if (Party != nullptr && Party->GetHumanCount() < ExpectedGuests + 1)
		{
			bSawGuestLeave = true;
		}
		if (bSawGuestLeave && Party != nullptr && Party->GetHumanCount() == ExpectedGuests + 1)
		{
			Fact(TEXT("guestLeftAndReturned"), TEXT("true"));
			Enter(EStep::HostPay, TEXT("host: give the guests DreamCoin at a save moment"));
		}
		else if (InStep > 120.0)
		{
			Fail(bSawGuestLeave ? TEXT("The guest that left did not come back") : TEXT("No guest left the room"));
		}
		break;
	case EStep::HostPay:
	{
		int32 Ready = 0;
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			const AGolemDreamPlayerState* PlayerState = It->IsValid() && !(*It)->IsLocalController() ? (*It)->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
			Ready += PlayerState != nullptr && PlayerState->IsProfileReady() ? 1 : 0;
		}
		if (Ready == ExpectedGuests && Mode != nullptr)
		{
			for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			{
				AGolemDreamPlayerState* PlayerState = It->IsValid() && !(*It)->IsLocalController() ? (*It)->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
				if (PlayerState != nullptr)
				{
					PlayerState->GetProfile()->Earn(GolemSmokeCoins, TEXT("NetSmoke"));
				}
			}
			Mode->SaveAll();
			Fact(TEXT("guestFilesReceived"), FString::FromInt(Ready));
			Enter(EStep::HostHold, TEXT("host: stay for a moment, then leave"));
		}
		else if (InStep > 60.0)
		{
			Fail(FString::Printf(TEXT("Only %d of %d guests handed over their file"), Ready, ExpectedGuests));
		}
		break;
	}
	case EStep::HostHold:
		// Long enough for the guests to write their files and report; then the host goes, which the guests have to notice.
		if (InStep > 15.0)
		{
			Enter(EStep::Done, TEXT("done"));
			Finish();
		}
		break;
	default:
		break;
	}
}

void UGolemNetSmokeSubsystem::StartFind()
{
	UGolemSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>();
	bWaitingForAnswer = true;
	Sessions->FindGames(FGolemSessionsFound::CreateWeakLambda(this, [this](const FGolemResult& Result, const TArray<FGolemSessionInfo>& Rooms)
	{
		bWaitingForAnswer = false;
		NextFindTime = FPlatformTime::Seconds() + 2.0;
		Fact(TEXT("lastSearch"), FString::Printf(TEXT("%d rooms [%s]"), Rooms.Num(), *Result.Context.ToString()));
		for (const FGolemSessionInfo& Candidate : Rooms)
		{
			// Only a room that can be entered right now and still has the Golem this guest was told to take.
			const int32 FreeGolems = FCString::Atoi(*Candidate.GetAttribute(GolemSessionKeys::FreeGolems));
			if (Candidate.GetAttribute(GolemSessionKeys::Joinable) == TEXT("1") && Candidate.OpenSlots > 0
				&& (DesiredSlot == INDEX_NONE || (FreeGolems & (1 << DesiredSlot)) != 0))
			{
				Room = Candidate;
				Fact(TEXT("roomHost"), Candidate.HostName);
				Fact(TEXT("roomDay"), Candidate.GetAttribute(GolemSessionKeys::Day));
				Fact(TEXT("roomPhase"), Candidate.GetAttribute(GolemSessionKeys::Phase));
				Fact(TEXT("roomFreeGolems"), Candidate.GetAttribute(GolemSessionKeys::FreeGolems));
				Enter(EStep::Joining, TEXT("guest: enter the room"));
				return;
			}
		}
	}));
}

void UGolemNetSmokeSubsystem::TickGuest()
{
	UGolemSessionSubsystem* Sessions = GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>();
	UWorld* World = GetWorld();
	const double Now = FPlatformTime::Seconds();
	const double InStep = Now - StepStarted;
	AGolemDreamPlayerController* Player = World != nullptr ? Cast<AGolemDreamPlayerController>(World->GetFirstPlayerController()) : nullptr;
	const AGolemDreamPlayerState* PlayerState = Player != nullptr ? Player->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
	const AGolemDreamGameState* State = World != nullptr ? World->GetGameState<AGolemDreamGameState>() : nullptr;
	switch (Step)
	{
	case EStep::Finding:
		if (!bWaitingForAnswer && Now >= NextFindTime)
		{
			StartFind();
		}
		else if (InStep > 120.0)
		{
			Fail(TEXT("No room that can be entered was found"));
		}
		break;
	case EStep::Joining:
		if (!bWaitingForAnswer)
		{
			bWaitingForAnswer = true;
			Sessions->JoinGame(Room, DesiredSlot, FGolemSessionDone::CreateWeakLambda(this, [this](const FGolemResult& Result)
			{
				if (!Result.IsSuccess())
				{
					Fail(FString::Printf(TEXT("The room refused [%s]"), *Result.Context.ToString()));
					return;
				}
				Enter(EStep::GuestWaitRoom, TEXT("guest: wait for the room's world, a Golem and the wallet"));
			}));
		}
		break;
	case EStep::GuestWaitRoom:
		if (World != nullptr && World->GetNetMode() == NM_Client && Player != nullptr && Cast<AGolemDreamCharacter>(Player->GetPawn()) != nullptr
			&& PlayerState != nullptr && PlayerState->IsProfileReady() && State != nullptr && State->GetPhase().Revision > 0
			&& State->GetPartyState() != nullptr)
		{
			++RoomsEntered;
			const int32 Slot = State->GetPartyState()->GetControlledSlot(Player);
			Fact(TEXT("roomsEntered"), FString::FromInt(RoomsEntered));
			Fact(TEXT("golemSlot"), FString::FromInt(Slot));
			Fact(TEXT("slotAsAsked"), DesiredSlot == INDEX_NONE || Slot == DesiredSlot ? TEXT("true") : TEXT("false"));
			Fact(TEXT("phaseSeen"), FString::FromInt(static_cast<int32>(State->GetPhase().Phase)));
			Fact(TEXT("daySeen"), FString::FromInt(State->GetPhase().DayNumber));
			Fact(TEXT("districtsSeen"), FString::FromInt(State->GetWorldProgress().Districts.Num()));
			if (bRejoin && RoomsEntered == 1)
			{
				Enter(EStep::GuestLeave, TEXT("guest: leave the room"));
			}
			else
			{
				Enter(EStep::GuestWaitPaid, TEXT("guest: wait for the host's save moment"));
			}
		}
		else if (InStep > 90.0)
		{
			Fail(FString::Printf(TEXT("The room did not become playable: client %d, pawn %d, wallet %d, phase %d"),
				World != nullptr && World->GetNetMode() == NM_Client, Player != nullptr && Player->GetPawn() != nullptr,
				PlayerState != nullptr && PlayerState->IsProfileReady(), State != nullptr && State->GetPhase().Revision > 0));
		}
		break;
	case EStep::GuestLeave:
		// The day is a phase in which a room can be entered again.
		if (!bWaitingForAnswer && State != nullptr && State->GetPhase().Phase == EGolemGamePhase::Day && InStep > 3.0)
		{
			bWaitingForAnswer = true;
			Sessions->LeaveGame(FGolemSessionDone::CreateWeakLambda(this, [this](const FGolemResult&)
			{
				Enter(EStep::GuestWaitMenu, TEXT("guest: back on the map of the room screen"));
			}));
		}
		else if (InStep > 90.0)
		{
			Fail(TEXT("The day did not come, so the guest never left"));
		}
		break;
	case EStep::GuestWaitMenu:
		if (World != nullptr && World->GetNetMode() == NM_Standalone && Sessions->GetRole() == EGolemSessionRole::None && InStep > 4.0)
		{
			Fact(TEXT("leftByChoice"), TEXT("true"));
			NextFindTime = 0.0;
			Enter(EStep::Finding, TEXT("guest: look for the room again"));
		}
		else if (InStep > 60.0)
		{
			Fail(TEXT("Leaving did not bring the guest back to the map of the room screen"));
		}
		break;
	case EStep::GuestWaitPaid:
		if (PlayerState != nullptr && Player != nullptr && PlayerState->GetProfile()->GetDreamCoin() >= GolemSmokeCoins && Player->GetStoredSaveCount() > 0)
		{
			UGolemSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UGolemSaveSubsystem>();
			FGolemPlayerSaveData OnDisk;
			Saves->SetSlotPrefix(UGolemSaveSubsystem::ResolveSlotPrefix(World));
			const FGolemResult Loaded = Saves->LoadPlayer(OnDisk);
			Fact(TEXT("walletSeen"), FString::FromInt(PlayerState->GetProfile()->GetDreamCoin()));
			Fact(TEXT("ownFile"), Saves->GetPlayerSlotName());
			Fact(TEXT("ownFileCoins"), Loaded.IsSuccess() ? FString::FromInt(OnDisk.Profile.Wallet.DreamCoin) : FString(TEXT("unreadable")));
			if (!Loaded.IsSuccess() || OnDisk.Profile.Wallet.DreamCoin != PlayerState->GetProfile()->GetDreamCoin())
			{
				Fail(TEXT("The guest's own file does not hold what the host gave"));
				return;
			}
			Enter(EStep::GuestWaitHostGone, TEXT("guest: wait for the host to go away"));
		}
		else if (InStep > 150.0)
		{
			Fail(TEXT("The host's save moment never reached this guest"));
		}
		break;
	case EStep::GuestWaitHostGone:
		if (Sessions->GetRole() == EGolemSessionRole::None && !Sessions->GetNotice().IsEmpty())
		{
			Fact(TEXT("noticedHostGone"), Sessions->GetNotice().Key.ToString());
			Enter(EStep::Done, TEXT("done"));
			Finish();
		}
		else if (InStep > 150.0)
		{
			Fail(TEXT("The guest did not notice that the host went away"));
		}
		break;
	default:
		break;
	}
}
