#include "Rooms/GolemRoomModel.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Session/GolemFakeSessionBackend.h"
#include "UObject/StrongObjectPtr.h"

namespace GolemRoomModelTests
{
	/** A game instance with a session subsystem on a fake service of the test's own. */
	class FPlayer final : public FNoncopyable
	{
	public:
		FPlayer(const TSharedRef<FGolemFakeSessionDirectory>& Directory, const TCHAR* Id, const TCHAR* Name, const TCHAR* Address)
			: GameInstance(NewObject<UGameInstance>(GEngine))
			, Machine(MakeShared<FGolemFakeSessionBackend>(Directory, FGolemPlayerId(Id), Name, Address))
		{
			GameInstance->InitializeStandalone();
			Machine->Connect();
			Sessions()->SetBackend(Machine);
			Sessions()->SetTravelEnabled(false);
			Model.Reset(NewObject<UGolemRoomModel>());
			Model->Initialize(Sessions());
		}

		~FPlayer()
		{
			Model.Reset();
			Sessions()->SetBackend(nullptr);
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

		void Pump() const
		{
			for (int32 Index = 0; Index < 4; ++Index)
			{
				Sessions()->Tick(0.1f);
			}
		}

		TStrongObjectPtr<UGameInstance> GameInstance;
		TSharedRef<FGolemFakeSessionBackend> Machine;
		TStrongObjectPtr<UGolemRoomModel> Model;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemRoomModelTest, "Golem.UI.RoomScreenModel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemRoomModelTest::RunTest(const FString& Parameters)
{
	using namespace GolemRoomModelTests;
	const FString LanguageBefore = GolemText::GetLanguage();
	GolemText::SetLanguage(TEXT("en"));
	const TSharedRef<FGolemFakeSessionDirectory> Directory = MakeShared<FGolemFakeSessionDirectory>();
	FPlayer Host(Directory, TEXT("id-host"), TEXT("Ann"), TEXT("10.0.0.1:7777"));
	FPlayer Guest(Directory, TEXT("id-guest"), TEXT("Bao"), TEXT("10.0.0.2:7777"));
	int32 Changes = 0;
	Guest.Model->OnChanged.AddLambda([&Changes]() { ++Changes; });

	// Nothing found yet.
	Guest.Model->Refresh();
	TestEqual(TEXT("While the service is asked the screen says it is looking"), Guest.Model->GetStatus(), EGolemRoomStatus::Searching);
	TestEqual(TEXT("In words of the text table"), Guest.Model->GetStatusLine().ToText().ToString(), GolemText::GetString(TEXT("Room.Status.Searching")));
	Guest.Pump();
	TestTrue(TEXT("With no room the screen says so"), Guest.Model->GetStatus() == EGolemRoomStatus::Idle && Guest.Model->GetRooms().IsEmpty()
		&& Guest.Model->GetStatusLine().Key == TEXT("Room.Status.NoRooms"));
	Guest.Model->Enter();
	TestEqual(TEXT("Entering without a room is refused in words"), Guest.Model->GetStatusLine().Key, FName(TEXT("Result.RoomNotChosen")));
	TestTrue(TEXT("The screen was told about every change"), Changes >= 3);

	// The host opens a room; the game publishes what others read.
	Host.Model->Host();
	TestEqual(TEXT("Opening is shown while it is on its way"), Host.Model->GetStatus(), EGolemRoomStatus::Opening);
	Host.Pump();
	TestTrue(TEXT("The host is in its room and travels to the game"), Host.Sessions()->GetRole() == EGolemSessionRole::Host
		&& Host.Sessions()->GetLastTravelURL().EndsWith(TEXT("?listen")));
	TMap<FName, FString> Attributes;
	Attributes.Add(GolemSessionKeys::Day, TEXT("2"));
	Attributes.Add(GolemSessionKeys::Phase, TEXT("Day"));
	Attributes.Add(GolemSessionKeys::FreeGolems, TEXT("6"));
	Attributes.Add(GolemSessionKeys::Joinable, TEXT("1"));
	Host.Sessions()->PublishRoom(Attributes, 2);

	Guest.Model->Refresh();
	Guest.Pump();
	if (!TestEqual(TEXT("The guest's list has the room"), Guest.Model->GetRooms().Num(), 1))
	{
		GolemText::SetLanguage(LanguageBefore);
		return false;
	}
	const FGolemSessionInfo Room = Guest.Model->GetRooms()[0];
	TestEqual(TEXT("The first room is selected"), Guest.Model->GetSelectedRoom(), 0);
	TestEqual(TEXT("Its line names host, day, phase and free places"), UGolemRoomModel::DescribeRoom(Room).ToText().ToString(),
		FString(TEXT("Ann | day 2 | day | 2 of 3 places free")));
	TestTrue(TEXT("Jupiter and Neptune are free, Mars is the host's"), UGolemRoomModel::FreeGolems(Room) == TArray<int32>({ 1, 2 }));
	Guest.Model->SelectGolem(0);
	TestEqual(TEXT("A Golem that is taken cannot be picked"), Guest.Model->GetSelectedGolem(), static_cast<int32>(INDEX_NONE));
	Guest.Model->SelectGolem(2);
	TestEqual(TEXT("A free one can"), Guest.Model->GetSelectedGolem(), 2);

	// A room in the middle of a fight, and a full one.
	FGolemSessionInfo Fighting = Room;
	Fighting.Attributes.Add(GolemSessionKeys::Joinable, TEXT("0"));
	FGolemLine Why;
	TestFalse(TEXT("A room in a fight cannot be entered"), UGolemRoomModel::CanEnter(Fighting, &Why));
	TestEqual(TEXT("And the reason is the phase"), Why.Key, FName(TEXT("Result.SessionPhaseClosed")));
	FGolemSessionInfo FullRoom = Room;
	FullRoom.OpenSlots = 0;
	TestTrue(TEXT("A full room cannot be entered"), !UGolemRoomModel::CanEnter(FullRoom, &Why) && Why.Key == TEXT("Result.SessionFull"));
	TestTrue(TEXT("This one can"), UGolemRoomModel::CanEnter(Room, &Why) && Why.IsEmpty());

	// Going in with the chosen Golem.
	Guest.Model->Enter();
	TestEqual(TEXT("Entering is shown while it is on its way"), Guest.Model->GetStatus(), EGolemRoomStatus::Entering);
	Guest.Pump();
	TestTrue(TEXT("The guest is in the room and travels with its choice"), Guest.Sessions()->GetRole() == EGolemSessionRole::Guest
		&& Guest.Sessions()->GetLastTravelURL().StartsWith(TEXT("10.0.0.1:7777")) && Guest.Sessions()->GetLastTravelURL().Contains(TEXT("?GolemSlot=2")));

	// A service that fails: the reason is on the screen and the screen can be used again.
	FPlayer Third(Directory, TEXT("id-third"), TEXT("Chi"), TEXT("10.0.0.3:7777"));
	Directory->FailNext = EGolemError::Cancelled;
	Third.Model->Refresh();
	Third.Pump();
	TestTrue(TEXT("A failed search leaves the screen idle with the refusal in words"), Third.Model->GetStatus() == EGolemRoomStatus::Idle
		&& Third.Model->GetStatusLine().Key == TEXT("Result.SessionService"));
	Third.Model->Refresh();
	Third.Pump();
	TestTrue(TEXT("Looking again works and keeps the first room selected"), Third.Model->GetRooms().Num() == 1 && Third.Model->GetSelectedRoom() == 0
		&& Third.Model->GetStatusLine().IsEmpty());
	GolemText::SetLanguage(LanguageBefore);
	return true;
}

#endif
