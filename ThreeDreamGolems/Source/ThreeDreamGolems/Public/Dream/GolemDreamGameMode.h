#pragma once

#include "CoreMinimal.h"
#include "Dream/GolemDreamState.h"
#include "Dream/GolemDreamViews.h"
#include "PartyArena/GolemPartyArenaGameMode.h"
#include "Phase/GolemGamePhase.h"
#include "Saves/GolemSaveSubsystem.h"
#include "GolemDreamGameMode.generated.h"

class AGolemArenaVolume;
class AGolemDreamCharacter;
class AGolemLittlePrincess;
class AGolemWorldPoint;
class AGolemXenon;
class UGolemDistrictDefinition;
class UGolemConversationDefinition;
class UGolemEconomyDefinition;
class UGolemOnboardingDefinition;
class UGolemPhaseRulesDefinition;
class UGolemProfileComponent;
class UGolemWorldRulesDefinition;
class UGolemXenonDefinition;
struct FGolemGuardianBuild;

/** Words for the parts of a guardian, from the frame's data; works on the host and on clients. */
namespace GolemDreamText
{
	/** Row of the text table that names a colour. */
	THREEDREAMGOLEMS_API FName ColorKey(uint8 ElementMask);
	THREEDREAMGOLEMS_API FString ColorName(uint8 ElementMask);

	/** The three parts as arguments of a line (rows of the text table), for a notice every machine reads in its own language. */
	THREEDREAMGOLEMS_API FGolemGuardianWords GuardianArgs(const FGolemGuardianPlan& Plan);

	/** The three parts in this machine's language. */
	THREEDREAMGOLEMS_API FGolemGuardianWords DescribeGuardian(const FGolemGuardianPlan& Plan);

	THREEDREAMGOLEMS_API FString DistrictArg(FName DistrictId);
}

/**
 * The core loop of milestone M1 on one grey-box district (DEV_SPEC sections 2, 10 and 11): the host
 * walks the eight phases, runs the day's actions, opens the dream, places the Xenons of each arena
 * and the guardian of the day, pays DreamCoin, moves the district's colour and saves. Every rule it
 * applies lives in a domain module with its own tests; this class only connects them to the map.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemDreamGameMode : public AGolemPartyArenaGameMode
{
	GENERATED_BODY()

public:
	AGolemDreamGameMode();

	virtual void InitGameState() override;
	virtual FString InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId,
		const FString& Options, const FString& Portal = TEXT("")) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FGolemResult TryInteract(APlayerController* Player) override;
	virtual FGolemResult TryRestartDrill(APlayerController* Player) override;

	/** Host-side commands of a player's controller; each checks phase, place and ownership. */
	FGolemResult RequestBuyBook(APlayerController* Player, int32 OfferIndex);
	FGolemResult RequestUseBook(APlayerController* Player, int32 BagSlot);
	FGolemResult RequestActivateCard(APlayerController* Player, int32 HoldSlot);

	/**
	 * The host takes a player's own file: its own from disk, a guest's as the guest sent it. What a
	 * night the player left earlier still owes is paid first. Once per stay in the room.
	 */
	FGolemResult AcceptPlayerSave(APlayerController* Player, const FGolemPlayerSaveData& Data);

	/** DreamCoin each Golem has earned so far tonight: what a guest who leaves now still gets. 0 by day. */
	int32 GetNightCoinsSoFar() const;

	/**
	 * The host moves the shared conversation on, with the answer chosen where the line offers some.
	 * A guest's request is refused. When a talk with a Golem of the district ends, its hour is spent
	 * and its piece of story recorded.
	 */
	FGolemResult RequestAdvanceDialogue(APlayerController* Player, int64 ExpectedRevision, FName ChoiceId);

	const UGolemOnboardingDefinition* GetOnboarding() const { return Onboarding; }

	/** Tells the session service what a player who looks for rooms reads about this one. */
	void PublishRoom();

	/** One step of the flow at host time Now. The tick calls it. */
	void StepFlow(double Now);

	AGolemDreamGameState* GetDreamState() const;
	const FGolemWorldProgress& GetWorldProgress() const { return Progress; }
	const FGolemResult& GetDreamInitializationResult() const { return DreamInitializationResult; }
	const TArray<TObjectPtr<AGolemXenon>>& GetEncounterXenons() const { return EncounterXenons; }
	AGolemXenon* GetGuardian() const { return Guardian; }
	AGolemLittlePrincess* GetPrincess() const { return Princess; }
	AGolemArenaVolume* GetEncounterVolume() const { return EncounterVolume; }
	const FGolemWipeTracker& GetWipeTracker() const { return WipeTracker; }
	const UGolemEconomyDefinition* GetEconomy() const { return Economy; }
	const UGolemPhaseRulesDefinition* GetPhaseRules() const { return PhaseRules; }

	/** The player whose wallet pays for an AI Golem: the host. */
	UGolemProfileComponent* GetHostProfile() const;

	/** Writes both save files now. */
	void SaveAll();

protected:
	virtual void BeginPlay() override;

private:
	FGolemResult ResolveDefinitions();
	void LoadWorld();
	void LoadPlayerProfile(APlayerController* Player);

	void CommitPhase(const FGolemPhaseSnapshot& NewPhase);
	bool AdvancePhase(double Now);
	void PushProgress();
	void Notify(const FGolemLine& Message);

	void BeginMorning(double Now);
	FGolemResult BeginDreamGate(FName DistrictId, double Now);
	void EnterDreamHall(double Now);
	void SetupArena(int32 ArenaOrdinal, double Now);
	void SetupRestPoint(double Now);
	FGolemResult SetupGuardian(double Now);
	void FinishNight(bool bWon, bool bInterrupted, double Now);

	void StepEncounter(double Now);
	void StepCompanionBooks(double Now);

	/** The opening dream (DEV_SPEC section 16): practice, one Xenon, then Xeros and the fall. */
	void BeginIntro(double Now);
	void StepIntro(double Now);
	void FinishIntro(double Now);
	AGolemXenon* SpawnIntroXenon(const FPrimaryAssetId& DefinitionId, int32 Seed);

	/** The guided first day and the conversation every machine reads. */
	void UpdateGuide();
	AGolemWorldPoint* FindGuidePoint(EGolemGuideStep Step) const;
	TArray<FName> StoryFlagsOf(FName DistrictId) const;
	FGolemResult StartConversation(const FPrimaryAssetId& ConversationId, FName TalkFlag);
	void StepDayGuide(double Now);
	void HandlePartyDown(double Now);
	void HandleXenonRestored(AActor* InstigatorActor, int32 XenonIndex, bool bElite);
	void ClearEncounter();

	FGolemResult InteractDay(APlayerController* Player, AGolemWorldPoint* Point, double Now);
	void GiveShelves(int32 Visit);
	void ApplyWeaponStats();
	void ApplyDistrictColours();
	void ReturnRestingGolems();
	void PlaceParty(const FVector& Center, float Yaw);
	bool IsAnyHumanBeyond(const FVector& Location, float Distance) const;
	bool AreAllHumansWithin(const AGolemWorldPoint* Point) const;
	UGolemProfileComponent* ProfileOf(const APlayerController* Player) const;
	UGolemProfileComponent* ProfileForSlot(int32 Slot) const;
	AGolemDreamCharacter* DreamGolemOf(const APlayerController* Player) const;
	const UGolemDistrictDefinition* FindDistrict(FName DistrictId) const;
	TArray<FGolemDistrictSetup> MakeSetups() const;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Dream")
	FPrimaryAssetId PhaseRulesId;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Dream")
	FPrimaryAssetId WorldRulesId;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Dream")
	FPrimaryAssetId EconomyId;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Dream")
	FPrimaryAssetId OnboardingId;

	UPROPERTY(Transient)
	TObjectPtr<UGolemPhaseRulesDefinition> PhaseRules;

	UPROPERTY(Transient)
	TObjectPtr<UGolemWorldRulesDefinition> WorldRules;

	UPROPERTY(Transient)
	TObjectPtr<UGolemEconomyDefinition> Economy;

	UPROPERTY(Transient)
	TObjectPtr<UGolemOnboardingDefinition> Onboarding;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGolemDistrictDefinition>> Districts;

	UPROPERTY(Transient)
	TObjectPtr<AGolemLittlePrincess> Princess;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AGolemXenon>> EncounterXenons;

	UPROPERTY(Transient)
	TObjectPtr<AGolemXenon> Guardian;

	UPROPERTY(Transient)
	TObjectPtr<AGolemArenaVolume> EncounterVolume;

	FGolemWorldProgress Progress;

	/** Who the session service says a player is, from the options of their login, until their player state exists. */
	TMap<TWeakObjectPtr<APlayerController>, FString> LoginPlayerIds;

	/** Players who left during tonight's dream, by their session id, with the DreamCoin they were owed at that moment. */
	TMap<FString, int32> NightLeavers;
	FGolemDreamNight Night;
	FGolemWipeTracker WipeTracker;
	FGolemResult DreamInitializationResult;
	double EncounterClearTime = -1.0;
	double NextCompanionBookTime = 0.0;
	double NextDayPointTime = 0.0;

	/** Places Little Princess has already spoken about today. */
	TSet<TWeakObjectPtr<const AGolemWorldPoint>> DayPointsNamed;
	bool bDreamReady = false;
	bool bSessionStarted = false;
	bool bGuardianMetTonight = false;

	/** The opening dream as the host runs it. */
	FGolemIntroState Intro;

	/** Per Golem slot: light blows, heavy attacks and dodges started so far, at the last look. The intro counts the new ones. */
	TArray<FIntVector> IntroMovesSeen;
	int32 IntroGolemsTaken = 0;

	/** The story flag the running conversation tells; None for a conversation that is no talk of the day. */
	FName PendingTalkFlag;

	/** The step Little Princess spoke about last, so she says each step's line once. */
	EGolemGuideStep GuideSpoken = EGolemGuideStep::None;

	/** Tonight is the first night after the opening dream; its first tarot card has been given. */
	bool bFirstNightTonight = false;
	bool bFirstCardGiven = false;
};
