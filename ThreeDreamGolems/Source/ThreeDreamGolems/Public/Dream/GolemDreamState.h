#pragma once

#include "CoreMinimal.h"
#include "Day/GolemDayActions.h"
#include "Districts/GolemDistrictTypes.h"
#include "Dream/GolemDreamViews.h"
#include "Framework/GolemGameState.h"
#include "Onboarding/GolemOnboarding.h"
#include "PartyArena/GolemArenaCharacter.h"
#include "Player/GolemPlayerState.h"
#include "Saves/GolemSaveSubsystem.h"
#include "Text/GolemText.h"
#include "GolemDreamState.generated.h"

class AGolemLittlePrincess;
class UGolemDialogueComponent;
class UGolemDreamKitComponent;
class UGolemProfileComponent;

/** What every machine needs to know about the night that is being played. */
USTRUCT(BlueprintType)
struct THREEDREAMGOLEMS_API FGolemDreamNight
{
	GENERATED_BODY()

	/** District of tonight's dream; None by day. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Dream")
	FName DistrictId;

	UPROPERTY(BlueprintReadOnly, Category = "Golem|Dream")
	int32 Difficulty = 1;

	/** The arena volumes of the night, in path order. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Dream")
	TArray<int32> ArenaVolumes;

	/** Little Princess's hint of the morning. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Dream")
	FName SuggestedDistrict;

	/** The host's name for this night, new at every dream gate; empty by day. A guest's file names the night it left by it. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Dream")
	FString NightKey;
};

DECLARE_MULTICAST_DELEGATE(FOnGolemDreamStateChanged);

/** Game state of the day and night loop: the phase of the base class plus the world everybody plays in. */
UCLASS()
class THREEDREAMGOLEMS_API AGolemDreamGameState : public AGolemGameState
{
	GENERATED_BODY()

public:
	AGolemDreamGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	const FGolemWorldProgress& GetWorldProgress() const { return WorldProgress; }

	/** Where the team is in the opening dream; not active in any later session. */
	const FGolemIntroState& GetIntro() const { return Intro; }

	/** What the guided first day asks for next; None on every other day. */
	EGolemGuideStep GetGuideStep() const { return GuideStep; }

	/** The one conversation everybody in the room reads; the host moves it on. */
	UGolemDialogueComponent* GetDialogue() const { return Dialogue; }
	const FGolemDreamNight& GetNight() const { return Night; }
	const FGolemNightResult& GetLastResult() const { return LastResult; }
	AGolemLittlePrincess* GetPrincess() const { return Princess; }
	int32 GetHoursPerDay() const { return HoursPerDay; }

	/** The last thing that happened that every player should read, and when the host said it. */
	FText GetNotice() const { return Notice.ToText(); }
	const FGolemLine& GetNoticeLine() const { return Notice; }
	double GetNoticeServerTime() const { return NoticeServerTime; }

	/** Authority only. */
	void SetWorldProgress(const FGolemWorldProgress& InProgress, int32 InHoursPerDay);
	void SetNight(const FGolemDreamNight& InNight);
	void SetLastResult(const FGolemNightResult& InResult);
	void SetPrincess(AGolemLittlePrincess* InPrincess);
	void SetNotice(const FGolemLine& InNotice);
	void SetIntro(const FGolemIntroState& InIntro);
	void SetGuideStep(EGolemGuideStep InStep);

	FOnGolemDreamStateChanged OnDreamStateChanged;

private:
	UFUNCTION()
	void OnRep_Dream();

	UPROPERTY(ReplicatedUsing = OnRep_Dream)
	FGolemWorldProgress WorldProgress;

	UPROPERTY(ReplicatedUsing = OnRep_Dream)
	FGolemDreamNight Night;

	UPROPERTY(ReplicatedUsing = OnRep_Dream)
	FGolemNightResult LastResult;

	UPROPERTY(Replicated)
	TObjectPtr<AGolemLittlePrincess> Princess;

	UPROPERTY(Replicated)
	int32 HoursPerDay = 3;

	UPROPERTY(Replicated)
	FGolemLine Notice;

	UPROPERTY(Replicated)
	double NoticeServerTime = 0.0;

	UPROPERTY(ReplicatedUsing = OnRep_Dream)
	FGolemIntroState Intro;

	UPROPERTY(ReplicatedUsing = OnRep_Dream)
	EGolemGuideStep GuideStep = EGolemGuideStep::None;

	UPROPERTY(VisibleAnywhere, Category = "Golem|Dream")
	TObjectPtr<UGolemDialogueComponent> Dialogue;
};

/** A player in the room: connection identity of the base class plus wallet, weapons and notebook. */
UCLASS()
class THREEDREAMGOLEMS_API AGolemDreamPlayerState : public AGolemPlayerState
{
	GENERATED_BODY()

public:
	AGolemDreamPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UGolemProfileComponent* GetProfile() const { return Profile; }
	const FGolemNotebook& GetNotebook() const { return Notebook; }

	/**
	 * True once the host holds this player's own file: the host's from its disk, a guest's sent by
	 * the guest after it entered. Until then the wallet is empty and nothing can be bought.
	 */
	bool IsProfileReady() const { return bProfileReady; }

	/** The first-win reward of last night's district and difficulty was new for this player (DEV_SPEC section 14). */
	bool GotStoneRewardLastNight() const { return bStoneRewardLastNight; }

	/** Authority only. */
	void SetNotebook(const FGolemNotebook& InNotebook);
	void RecordGuardian(const FGolemGuardianPlan& Guardian, int32 PartsKnown, bool bDefeated);
	void SetProfileReady(bool bReady);
	void SetStoneRewardLastNight(bool bClaimed);

	/** Authority only: who the session service says this player is, and the player's file as the host holds it. */
	const FString& GetSessionPlayerId() const { return SessionPlayerId; }
	void SetSessionPlayerId(const FString& InId) { SessionPlayerId = InId; }
	const FGolemPlayerSaveData& GetSaveData() const { return SaveData; }
	FGolemPlayerSaveData& GetMutableSaveData() { return SaveData; }

	/** Authority only: DreamCoin of tonight this player was already paid elsewhere after leaving; taken off the night's payment. */
	int32 GetNightCoinsPaidElsewhere() const { return NightCoinsPaidElsewhere; }
	void SetNightCoinsPaidElsewhere(const int32 Coins) { NightCoinsPaidElsewhere = FMath::Max(Coins, 0); }

private:
	UPROPERTY(VisibleAnywhere, Category = "Golem|Dream")
	TObjectPtr<UGolemProfileComponent> Profile;

	UPROPERTY(Replicated)
	FGolemNotebook Notebook;

	UPROPERTY(Replicated)
	bool bProfileReady = false;

	UPROPERTY(Replicated)
	bool bStoneRewardLastNight = false;

	FString SessionPlayerId;
	FGolemPlayerSaveData SaveData;
	int32 NightCoinsPaidElsewhere = 0;
};

/** A Golem of the day and night loop: the arena Golem plus what it carries through a night. */
UCLASS()
class THREEDREAMGOLEMS_API AGolemDreamCharacter : public AGolemArenaCharacter
{
	GENERATED_BODY()

public:
	AGolemDreamCharacter();

	UGolemDreamKitComponent* GetKit() const { return Kit; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Golem|Dream")
	TObjectPtr<UGolemDreamKitComponent> Kit;
};
