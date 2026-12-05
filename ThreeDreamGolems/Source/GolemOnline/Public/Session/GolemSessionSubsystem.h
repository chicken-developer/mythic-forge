#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/EngineBaseTypes.h"
#include "Session/GolemSessionBackend.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Text/GolemText.h"
#include "Tickable.h"
#include "GolemSessionSubsystem.generated.h"

class UNetDriver;

/** Which session service the game uses and where rooms are played. Config/DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Golem Online"))
class GOLEMONLINE_API UGolemOnlineSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Name a backend registered itself under: "Lan" for the local network, "Fake" for the in-process service of tests. */
	UPROPERTY(Config, EditAnywhere, Category = "Session")
	FName SessionBackend = TEXT("Lan");

	/** The map a room is played on; the host opens it as listen server. */
	UPROPERTY(Config, EditAnywhere, Category = "Session")
	FString GameMap = TEXT("/Game/Golem/Maps/Playables/L_M1_Market");

	/** Where a player is when in no room. */
	UPROPERTY(Config, EditAnywhere, Category = "Session")
	FString FrontendMap = TEXT("/Game/Golem/Maps/Playables/L_Frontend");
};

UENUM(BlueprintType)
enum class EGolemSessionRole : uint8
{
	/** In no room. */
	None,
	Host,
	Guest
};

DECLARE_MULTICAST_DELEGATE(FOnGolemSessionChanged);

/**
 * The room flow of the game on top of whichever session service is configured: open a room and
 * start the game as host, look for rooms, enter one with a chosen Golem, leave, and come back to
 * the menu when the host is gone. Screens and game modes talk to this class only; none of them
 * knows which service is behind it.
 */
UCLASS()
class GOLEMONLINE_API UGolemSessionSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return !IsTemplate() && Backend.IsValid(); }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual bool IsTickableInEditor() const override { return false; }
	virtual UWorld* GetTickableGameObjectWorld() const override { return GetWorld(); }

	IGolemSessionBackend* GetBackend() const { return Backend.Get(); }

	/** Tests put a service of their own in place and switch travelling off. */
	void SetBackend(const TSharedPtr<IGolemSessionBackend>& InBackend);
	void SetTravelEnabled(bool bEnabled) { bTravelEnabled = bEnabled; }

	EGolemSessionRole GetRole() const { return Role; }
	bool IsBusy() const { return bBusy; }

	/** The room this machine is a guest of. */
	const FGolemSessionInfo& GetJoinedSession() const { return JoinedSession; }

	/** The last travel this class asked the engine for; with travelling off, the one it would have asked for. */
	const FString& GetLastTravelURL() const { return LastTravelURL; }

	/** Why the player is back in the menu, when it was not their own choice; empty otherwise. */
	const FGolemLine& GetNotice() const { return Notice; }
	void ClearNotice();

	/** Opens a room, then starts the game map as listen server. */
	void HostGame(const FGolemSessionSettings& Settings, FGolemSessionDone Done = FGolemSessionDone());

	/** Host only: what others read about the room. Called by the game whenever the day, the phase or the free Golems change. */
	void PublishRoom(const TMap<FName, FString>& Attributes, int32 OpenSlots);

	void FindGames(FGolemSessionsFound Done);

	/** Enters a room found before. DesiredGolemSlot is 0 to 2, or INDEX_NONE to take the first free Golem. */
	void JoinGame(const FGolemSessionInfo& Session, int32 DesiredGolemSlot, FGolemSessionDone Done = FGolemSessionDone());

	/** Leaves the room and goes back to the menu map. A host that leaves ends the room for everybody. */
	void LeaveGame(FGolemSessionDone Done = FGolemSessionDone());

	/** The options a guest's travel carries: the chosen Golem, who they are, their name. */
	FString MakeJoinOptions(int32 DesiredGolemSlot) const;

	FOnGolemSessionChanged OnSessionChanged;

private:
	void HandleInviteAccepted(const FGolemSessionInfo& Session);
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
	void Travel(const FString& URL, bool bAsClient);
	void SetRole(EGolemSessionRole InRole);
	void Finish(FGolemSessionDone& Done, const FGolemResult& Result);

	TSharedPtr<IGolemSessionBackend> Backend;
	FDelegateHandle InviteHandle;
	FDelegateHandle FailureHandle;
	FGolemSessionInfo JoinedSession;
	FGolemLine Notice;
	FString LastTravelURL;
	EGolemSessionRole Role = EGolemSessionRole::None;
	bool bBusy = false;
	bool bTravelEnabled = true;
};
