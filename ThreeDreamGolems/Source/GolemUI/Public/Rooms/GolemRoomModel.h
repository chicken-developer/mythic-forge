#pragma once

#include "CoreMinimal.h"
#include "Session/GolemSessionSubsystem.h"
#include "Text/GolemText.h"
#include "UObject/Object.h"
#include "GolemRoomModel.generated.h"

UENUM(BlueprintType)
enum class EGolemRoomStatus : uint8
{
	/** Nothing is being asked of the session service. */
	Idle,
	Searching,
	Opening,
	Entering
};

/**
 * What the room screen shows and does (DEV_SPEC section 15, "Phòng chơi"), with no widget in it: the
 * rooms of the last search, the room and the Golem the player picked, what is going on, and why the
 * last request was refused. A screen draws this and calls its actions; tests drive it directly.
 * It talks to the session subsystem only, so it is the same on the local network and on a platform.
 */
UCLASS()
class GOLEMUI_API UGolemRoomModel : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(UGolemSessionSubsystem* InSessions);

	EGolemRoomStatus GetStatus() const { return Status; }
	const TArray<FGolemSessionInfo>& GetRooms() const { return Rooms; }
	int32 GetSelectedRoom() const { return SelectedRoom; }

	/** The Golem slot the player wants, 0 to 2, or INDEX_NONE for "any free one". */
	int32 GetSelectedGolem() const { return SelectedGolem; }

	/** One line about what is going on, or about the last refusal; empty when there is nothing to say. */
	FGolemLine GetStatusLine() const;

	/** Why the player is back here, when it was not their own choice (the host left). */
	FGolemLine GetNotice() const;

	/** The Golem slots of a room no human controls, from what the host published. */
	static TArray<int32> FreeGolems(const FGolemSessionInfo& Room);

	/** Whether a room can be entered right now; when not, OutWhy names the reason. */
	static bool CanEnter(const FGolemSessionInfo& Room, FGolemLine* OutWhy = nullptr);

	/** One line of the room list: host, day, phase, free places. */
	static FGolemLine DescribeRoom(const FGolemSessionInfo& Room);

	void SelectRoom(int32 Index);

	/** Picks a Golem of the selected room; a slot that is not free there falls back to "any". */
	void SelectGolem(int32 Slot);

	/** Opens a room and starts the game as host. */
	void Host(EGolemSessionPrivacy Privacy = EGolemSessionPrivacy::Public);

	/** Looks for rooms again. */
	void Refresh();

	/** Enters the selected room with the selected Golem. */
	void Enter();

	FSimpleMulticastDelegate OnChanged;

private:
	void Changed();
	void Refuse(const FGolemResult& Result);

	UPROPERTY(Transient)
	TObjectPtr<UGolemSessionSubsystem> Sessions;

	TArray<FGolemSessionInfo> Rooms;
	FGolemResult LastRefusal;
	EGolemRoomStatus Status = EGolemRoomStatus::Idle;
	int32 SelectedRoom = INDEX_NONE;
	int32 SelectedGolem = INDEX_NONE;
	bool bSearchedOnce = false;
};
