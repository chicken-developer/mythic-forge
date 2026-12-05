#pragma once

#include "CoreMinimal.h"
#include "Session/GolemSessionTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "GolemNetSmokeSubsystem.generated.h"

/**
 * A scripted player for the network check of Scripts/NetSmoke.ps1: several game processes on one
 * machine, each a player of its own, on the real session service and a real connection. It exists
 * only when the command line asks for it ("-GolemNetSmoke=Host" or "=Guest") and never in a
 * shipping build.
 *
 * The host opens a room from the room screen's map, waits for its guests, lets one of them leave
 * and come back, gives every guest DreamCoin at a save moment, writes its report and quits. A guest
 * looks for the room, enters with the Golem it was told to take, optionally leaves and enters again,
 * waits until its own file holds what the host gave, then waits for the host to go away. Every
 * process writes what it saw as JSON; the script compares the reports.
 */
UCLASS()
class UGolemNetSmokeSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return !IsTemplate() && bActive; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual UWorld* GetTickableGameObjectWorld() const override { return GetWorld(); }

private:
	enum class EStep : uint8
	{
		Settle,
		// Host.
		Hosting,
		HostWaitWorld,
		HostWaitGuests,
		HostWaitDay,
		HostWaitReturn,
		HostPay,
		HostHold,
		// Guest.
		Finding,
		Joining,
		GuestWaitRoom,
		GuestLeave,
		GuestWaitMenu,
		GuestWaitPaid,
		GuestWaitHostGone,
		Done
	};

	void Enter(EStep Next, const TCHAR* Name);
	void Fact(const TCHAR* Key, const FString& Value);
	void Fail(const FString& Why);
	void Finish();
	void WriteReport(bool bFinal) const;

	void TickHost();
	void TickGuest();
	void StartFind();

	FString Role;
	FString ReportFile;
	FString StepName;
	TMap<FString, FString> Facts;
	TArray<FString> Errors;
	FGolemSessionInfo Room;
	EStep Step = EStep::Settle;
	double StepStarted = 0.0;
	double Started = 0.0;
	double NextFindTime = 0.0;
	double TotalSeconds = 240.0;
	int32 ExpectedGuests = 1;
	int32 DesiredSlot = INDEX_NONE;
	int32 RoomsEntered = 0;
	bool bRejoin = false;
	bool bExpectReturn = false;
	bool bSawGuestLeave = false;
	bool bWaitingForAnswer = false;
	bool bActive = false;
	bool bFinished = false;
};
