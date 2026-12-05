#include "Dream/GolemDreamState.h"

#include "Components/GolemDreamKitComponent.h"
#include "Components/GolemProfileComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Princess/GolemLittlePrincess.h"
#include "Runtime/GolemDialogueComponent.h"

AGolemDreamGameState::AGolemDreamGameState()
{
	Dialogue = CreateDefaultSubobject<UGolemDialogueComponent>(TEXT("Dialogue"));
}

void AGolemDreamGameState::SetIntro(const FGolemIntroState& InIntro)
{
	if (HasAuthority())
	{
		Intro = InIntro;
		ForceNetUpdate();
		OnDreamStateChanged.Broadcast();
	}
}

void AGolemDreamGameState::SetGuideStep(const EGolemGuideStep InStep)
{
	if (HasAuthority() && GuideStep != InStep)
	{
		GuideStep = InStep;
		ForceNetUpdate();
		OnDreamStateChanged.Broadcast();
	}
}

void AGolemDreamGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGolemDreamGameState, Intro);
	DOREPLIFETIME(AGolemDreamGameState, GuideStep);
	DOREPLIFETIME(AGolemDreamGameState, WorldProgress);
	DOREPLIFETIME(AGolemDreamGameState, Night);
	DOREPLIFETIME(AGolemDreamGameState, LastResult);
	DOREPLIFETIME(AGolemDreamGameState, Princess);
	DOREPLIFETIME(AGolemDreamGameState, HoursPerDay);
	DOREPLIFETIME(AGolemDreamGameState, Notice);
	DOREPLIFETIME(AGolemDreamGameState, NoticeServerTime);
}

void AGolemDreamGameState::SetWorldProgress(const FGolemWorldProgress& InProgress, const int32 InHoursPerDay)
{
	if (HasAuthority())
	{
		WorldProgress = InProgress;
		HoursPerDay = InHoursPerDay;
		ForceNetUpdate();
		OnDreamStateChanged.Broadcast();
	}
}

void AGolemDreamGameState::SetNight(const FGolemDreamNight& InNight)
{
	if (HasAuthority())
	{
		Night = InNight;
		ForceNetUpdate();
		OnDreamStateChanged.Broadcast();
	}
}

void AGolemDreamGameState::SetLastResult(const FGolemNightResult& InResult)
{
	if (HasAuthority())
	{
		LastResult = InResult;
		ForceNetUpdate();
		OnDreamStateChanged.Broadcast();
	}
}

void AGolemDreamGameState::SetPrincess(AGolemLittlePrincess* InPrincess)
{
	if (HasAuthority())
	{
		Princess = InPrincess;
		ForceNetUpdate();
	}
}

void AGolemDreamGameState::SetNotice(const FGolemLine& InNotice)
{
	if (HasAuthority() && GetWorld() != nullptr)
	{
		Notice = InNotice;
		NoticeServerTime = GetWorld()->GetTimeSeconds();
		ForceNetUpdate();
	}
}

void AGolemDreamGameState::OnRep_Dream()
{
	OnDreamStateChanged.Broadcast();
}

AGolemDreamPlayerState::AGolemDreamPlayerState()
{
	Profile = CreateDefaultSubobject<UGolemProfileComponent>(TEXT("Profile"));
}

void AGolemDreamPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AGolemDreamPlayerState, Notebook);
	DOREPLIFETIME(AGolemDreamPlayerState, bProfileReady);
	DOREPLIFETIME(AGolemDreamPlayerState, bStoneRewardLastNight);
}

void AGolemDreamPlayerState::SetNotebook(const FGolemNotebook& InNotebook)
{
	if (HasAuthority())
	{
		Notebook = InNotebook;
		ForceNetUpdate();
	}
}

void AGolemDreamPlayerState::RecordGuardian(const FGolemGuardianPlan& Guardian, const int32 PartsKnown, const bool bDefeated)
{
	if (HasAuthority())
	{
		Notebook.RecordGuardian(Guardian, PartsKnown, bDefeated);
		ForceNetUpdate();
	}
}

void AGolemDreamPlayerState::SetProfileReady(const bool bReady)
{
	if (HasAuthority() && bProfileReady != bReady)
	{
		bProfileReady = bReady;
		ForceNetUpdate();
	}
}

void AGolemDreamPlayerState::SetStoneRewardLastNight(const bool bClaimed)
{
	if (HasAuthority() && bStoneRewardLastNight != bClaimed)
	{
		bStoneRewardLastNight = bClaimed;
		ForceNetUpdate();
	}
}

AGolemDreamCharacter::AGolemDreamCharacter()
{
	Kit = CreateDefaultSubobject<UGolemDreamKitComponent>(TEXT("DreamKit"));
}
