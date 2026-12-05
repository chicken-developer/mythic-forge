#include "Dream/GolemDreamGameMode.h"

#include "AIController.h"
#include "Assets/GolemAssetManager.h"
#include "Books/GolemBookEffects.h"
#include "Components/GolemAbilitySystemComponent.h"
#include "Components/GolemCombatComponent.h"
#include "Components/GolemDreamKitComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Components/GolemProfileComponent.h"
#include "Day/GolemDayActions.h"
#include "Definitions/GolemConversationDefinition.h"
#include "Definitions/GolemDistrictDefinition.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Definitions/GolemHeroDefinition.h"
#include "Definitions/GolemPhaseRulesDefinition.h"
#include "Dream/GolemDreamUI.h"
#include "Dream/GolemDreamPlayerController.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Party/GolemPartyState.h"
#include "Kismet/GameplayStatics.h"
#include "Onboarding/GolemOnboarding.h"
#include "Princess/GolemLittlePrincess.h"
#include "Runtime/GolemDialogueComponent.h"
#include "Session/GolemSessionSubsystem.h"
#include "Settings/GolemSettings.h"
#include "Sites/GolemArenaVolume.h"
#include "Sites/GolemDistrictActor.h"
#include "Sites/GolemWorldPoint.h"
#include "Status/GolemStatusComponent.h"
#include "Tags/GolemGameplayTags.h"
#include "Text/GolemText.h"
#include "Types/GolemSeed.h"
#include "Voids/GolemVoidHostComponent.h"
#include "Xenon/GolemXenon.h"
#include "Xenon/GolemXenonBrainComponent.h"
#include "Xenon/GolemXenonDefinition.h"

DEFINE_LOG_CATEGORY_STATIC(LogGolemDream, Log, All);

namespace
{
	/** Automated scenarios of the loop itself, and work on later parts of the game, start after the three story marks. */
	TAutoConsoleVariable<int32> CVarGolemSkipOnboarding(TEXT("golem.SkipOnboarding"), 0,
		TEXT("1: a new world starts with the opening dream, the guided first day and the first night marked as done."));

	/** 0 takes a seed from the clock when a new world is made. */
	TAutoConsoleVariable<int32> CVarGolemWorldSeed(TEXT("golem.WorldSeed"), 0,
		TEXT("World seed used when no world save exists; 0 picks one."));

	template <typename DefinitionType>
	DefinitionType* GolemResolve(const FPrimaryAssetId& Id, FGolemResult& OutResult)
	{
		UGolemAssetManager* Manager = UGolemAssetManager::GetGolemAssetManager();
		UGolemDefinition* Definition = nullptr;
		OutResult = Manager != nullptr ? Manager->ResolveDefinition(Id, DefinitionType::StaticClass(), Definition)
			: FGolemResult::Failure(EGolemError::InvalidState, TEXT("AssetManager"), FText::GetEmpty());
		return OutResult.IsSuccess() ? Cast<DefinitionType>(Definition) : nullptr;
	}

	FString GolemSlotDirection(const FVector& Offset)
	{
		const bool bSide = FMath::Abs(Offset.Y) > FMath::Abs(Offset.X) * 2.0;
		const bool bStraight = FMath::Abs(Offset.X) > FMath::Abs(Offset.Y) * 2.0;
		const TCHAR* Depth = Offset.X >= 0.0 ? TEXT("Front") : TEXT("Back");
		const TCHAR* Side = Offset.Y >= 0.0 ? TEXT("Right") : TEXT("Left");
		return bSide ? FString::Printf(TEXT("@Dir.%s"), Side) : bStraight ? FString::Printf(TEXT("@Dir.%s"), Depth)
			: FString::Printf(TEXT("@Dir.%s%s"), Depth, Side);
	}
}

FName GolemDreamText::ColorKey(const uint8 ElementMask)
{
	switch (ElementMask)
	{
	case GolemElements::Mask(EGolemElement::Earth):
		return TEXT("Color.Red");
	case GolemElements::Mask(EGolemElement::Sky):
		return TEXT("Color.Yellow");
	case GolemElements::Mask(EGolemElement::Sea):
		return TEXT("Color.Blue");
	case GolemElements::Mask(EGolemElement::Earth, EGolemElement::Sky):
		return TEXT("Color.Orange");
	case GolemElements::Mask(EGolemElement::Sky, EGolemElement::Sea):
		return TEXT("Color.Green");
	case GolemElements::Mask(EGolemElement::Earth, EGolemElement::Sea):
		return TEXT("Color.Purple");
	case GolemElements::AllMask:
		return TEXT("Color.White");
	default:
		return TEXT("Color.Unknown");
	}
}

FString GolemDreamText::ColorName(const uint8 ElementMask)
{
	return GolemText::GetString(ColorKey(ElementMask));
}

FString GolemDreamText::DistrictArg(const FName DistrictId)
{
	return FGolemLine::Ref(FName(*(FString(TEXT("District.")) + DistrictId.ToString())));
}

FGolemGuardianWords GolemDreamText::GuardianArgs(const FGolemGuardianPlan& Plan)
{
	// Without the frame's data the numbers of the plan are still better than nothing.
	FGolemGuardianWords Words;
	Words.Colors = FString::Printf(TEXT("#%d"), Plan.ColorSet + 1);
	Words.WeakLayout = FString::Printf(TEXT("#%d"), Plan.WeakLayout + 1);
	Words.Moves = FString::Printf(TEXT("#%d"), Plan.MoveSet + 1);
	FGolemResult Result;
	const UGolemXenonDefinition* Frame = GolemResolve<UGolemXenonDefinition>(FPrimaryAssetId(TEXT("GolemXenon"), Plan.FrameId), Result);
	if (Frame == nullptr || !Frame->IsGuardianFrame())
	{
		return Words;
	}
	const FGolemGuardianFrame& Data = Frame->GetGuardianFrame();
	if (Data.ColorSets.IsValidIndex(Plan.ColorSet))
	{
		TArray<FString> Names;
		for (const uint8 Mask : Data.ColorSets[Plan.ColorSet].Masks)
		{
			Names.Add(FGolemLine::Ref(ColorKey(Mask)));
		}
		Words.Colors = FString::Join(Names, TEXT("|, |"));
	}
	if (Data.WeakLayouts.IsValidIndex(Plan.WeakLayout))
	{
		TArray<FString> Places;
		for (const FGolemXenonVoidSlot& Slot : Data.WeakLayouts[Plan.WeakLayout].Slots)
		{
			Places.Add(GolemSlotDirection(Slot.Offset));
		}
		Words.WeakLayout = FString::Join(Places, TEXT("|, |"));
	}
	int32 First = INDEX_NONE;
	int32 Second = INDEX_NONE;
	const TArray<FGolemXenonMove>& Moves = Frame->GetBehavior().Moves;
	if (GolemGuardianGenerator::MovesOfSet(Plan.MoveSet, Moves.Num(), First, Second))
	{
		Words.Moves = FString::Printf(TEXT("@Move.%s| + |@Move.%s"), *Moves[First].MoveId.ToString(), *Moves[Second].MoveId.ToString());
	}
	return Words;
}

FGolemGuardianWords GolemDreamText::DescribeGuardian(const FGolemGuardianPlan& Plan)
{
	FGolemGuardianWords Words = GuardianArgs(Plan);
	Words.Colors = GolemText::ResolveArg(Words.Colors);
	Words.WeakLayout = GolemText::ResolveArg(Words.WeakLayout);
	Words.Moves = GolemText::ResolveArg(Words.Moves);
	return Words;
}

AGolemDreamGameMode::AGolemDreamGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	GameStateClass = AGolemDreamGameState::StaticClass();
	PlayerStateClass = AGolemDreamPlayerState::StaticClass();
	GolemCharacterClass = AGolemDreamCharacter::StaticClass();
	PlayerControllerClass = AGolemDreamPlayerController::StaticClass();
	HUDClass = AGolemDreamUI::StaticClass();
	bEnforcePhaseJoinRule = true;
	PhaseRulesId = FPrimaryAssetId(TEXT("GolemPhaseRules"), TEXT("Default"));
	WorldRulesId = FPrimaryAssetId(TEXT("GolemWorldRules"), TEXT("Default"));
	EconomyId = FPrimaryAssetId(TEXT("GolemEconomy"), TEXT("Default"));
	OnboardingId = FPrimaryAssetId(TEXT("GolemOnboarding"), TEXT("Default"));
	DreamInitializationResult = FGolemResult::Failure(EGolemError::InvalidState, TEXT("DreamPending"), FText::GetEmpty());
}

AGolemDreamGameState* AGolemDreamGameMode::GetDreamState() const
{
	return GetGameState<AGolemDreamGameState>();
}

FGolemResult AGolemDreamGameMode::ResolveDefinitions()
{
	FGolemResult Result;
	PhaseRules = GolemResolve<UGolemPhaseRulesDefinition>(PhaseRulesId, Result);
	if (PhaseRules == nullptr)
	{
		return Result;
	}
	WorldRules = GolemResolve<UGolemWorldRulesDefinition>(WorldRulesId, Result);
	if (WorldRules == nullptr)
	{
		return Result;
	}
	Economy = GolemResolve<UGolemEconomyDefinition>(EconomyId, Result);
	if (Economy == nullptr)
	{
		return Result;
	}
	Onboarding = GolemResolve<UGolemOnboardingDefinition>(OnboardingId, Result);
	if (Onboarding == nullptr)
	{
		return Result;
	}
	Result = PhaseRules->ValidateRules();
	if (Result.IsSuccess())
	{
		Result = Onboarding->ValidateOnboarding();
	}
	if (Result.IsSuccess())
	{
		Result = WorldRules->ValidateRules();
	}
	if (Result.IsSuccess())
	{
		Result = Economy->ValidateEconomy();
	}
	if (!Result.IsSuccess())
	{
		return Result;
	}
	Districts.Reset();
	for (const FName DistrictId : WorldRules->GetDistrictOrder())
	{
		UGolemDistrictDefinition* District = GolemResolve<UGolemDistrictDefinition>(FPrimaryAssetId(TEXT("GolemDistrict"), DistrictId), Result);
		if (District == nullptr)
		{
			return Result;
		}
		Result = District->ValidateDistrict();
		if (!Result.IsSuccess())
		{
			return Result;
		}
		Districts.Add(District);
	}
	return FGolemResult::Success();
}

void AGolemDreamGameMode::InitGameState()
{
	Super::InitGameState();
	DreamInitializationResult = GetArenaInitializationResult();
	if (DreamInitializationResult.IsSuccess())
	{
		DreamInitializationResult = ResolveDefinitions();
	}
	if (!DreamInitializationResult.IsSuccess())
	{
		UE_LOG(LogGolemDream, Error, TEXT("The day and night loop cannot start [%s]."), *DreamInitializationResult.Context.ToString());
		return;
	}
	const FGolemNightTuning& NightTuning = PhaseRules->GetNightTuning();
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		AGolemDreamCharacter* Golem = Cast<AGolemDreamCharacter>(Entry.Golem);
		if (Golem == nullptr)
		{
			DreamInitializationResult = FGolemResult::Failure(EGolemError::TypeMismatch, TEXT("DreamGolem"), FText::GetEmpty());
			return;
		}
		// The night's rules for going down (DEV_SPEC section 10) and the Golem's bag for the dream.
		FGolemResult Result = Golem->GetLifeComponent()->TrySetLifeTuning(NightTuning.BleedoutSeconds, NightTuning.ReviveHoldSeconds,
			NightTuning.ReviveRange, NightTuning.ReviveHealthFraction);
		Golem->GetLifeComponent()->SetHitRestartsRevive(NightTuning.bHitOnRescuerRestartsHold);
		if (Result.IsSuccess())
		{
			Result = Golem->GetKit()->ConfigureKit(Economy);
		}
		if (!Result.IsSuccess())
		{
			DreamInitializationResult = Result;
			return;
		}
		GolemBookEffects::BindKit(*Golem->GetKit());
	}
	LoadWorld();
	bDreamReady = DreamInitializationResult.IsSuccess();
}

void AGolemDreamGameMode::LoadWorld()
{
	UGolemSaveSubsystem* Saves = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UGolemSaveSubsystem>() : nullptr;
	if (Saves == nullptr)
	{
		DreamInitializationResult = FGolemResult::Failure(EGolemError::InvalidState, TEXT("SaveSubsystem"), FText::GetEmpty());
		return;
	}
	Saves->SetSlotPrefix(UGolemSaveSubsystem::ResolveSlotPrefix(GetWorld()));
	const FGolemResult Loaded = Saves->LoadWorld(Progress);
	if (Loaded.Error == EGolemError::NotFound)
	{
		int32 Seed = CVarGolemWorldSeed.GetValueOnGameThread();
		if (Seed == 0)
		{
			Seed = static_cast<int32>(FDateTime::UtcNow().GetTicks() & 0x7FFFFFFF) | 1;
		}
		Progress = GolemWorldRules::NewWorld(Seed, WorldRules->GetDistrictOrder());
		if (CVarGolemSkipOnboarding.GetValueOnGameThread() != 0)
		{
			GolemDayActions::AddStoryFlag(Progress, UGolemOnboardingDefinition::IntroFlag);
			GolemDayActions::AddStoryFlag(Progress, UGolemOnboardingDefinition::FirstDayFlag);
			GolemDayActions::AddStoryFlag(Progress, UGolemOnboardingDefinition::FirstNightFlag);
		}
		UE_LOG(LogGolemDream, Display, TEXT("New world, seed %d."), Seed);
	}
	else if (!Loaded.IsSuccess())
	{
		// A file that cannot be read is left alone: playing on would write a new world over it.
		DreamInitializationResult = Loaded;
		UE_LOG(LogGolemDream, Error, TEXT("World save %s could not be used [%s]."), *Saves->GetWorldSlotName(), *Loaded.Context.ToString());
	}
}

void AGolemDreamGameMode::LoadPlayerProfile(APlayerController* Player)
{
	AGolemDreamPlayerState* PlayerState = IsValid(Player) ? Player->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
	UGolemSaveSubsystem* Saves = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UGolemSaveSubsystem>() : nullptr;
	if (PlayerState == nullptr || Saves == nullptr || !Player->IsLocalController())
	{
		// A guest's own file lives on the guest's machine: the guest's controller sends it (AcceptPlayerSave).
		return;
	}
	Saves->SetSlotPrefix(UGolemSaveSubsystem::ResolveSlotPrefix(GetWorld()));
	FGolemPlayerSaveData Data;
	const FGolemResult Loaded = Saves->LoadPlayer(Data);
	if (Loaded.IsSuccess() || Loaded.Error == EGolemError::NotFound)
	{
		AcceptPlayerSave(Player, Loaded.IsSuccess() ? Data : FGolemPlayerSaveData());
	}
	else
	{
		DreamInitializationResult = Loaded;
		bDreamReady = false;
		UE_LOG(LogGolemDream, Error, TEXT("Player save %s could not be used [%s]."), *Saves->GetPlayerSlotName(), *Loaded.Context.ToString());
	}
}

FString AGolemDreamGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId,
	const FString& Options, const FString& Portal)
{
	const FString Error = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
	if (Error.IsEmpty())
	{
		LoginPlayerIds.Add(NewPlayerController, UGameplayStatics::ParseOption(Options, TEXT("GolemPlayer")).Left(64));
	}
	return Error;
}

void AGolemDreamGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if (AGolemDreamPlayerState* PlayerState = IsValid(NewPlayer) ? NewPlayer->GetPlayerState<AGolemDreamPlayerState>() : nullptr)
	{
		PlayerState->SetSessionPlayerId(LoginPlayerIds.FindRef(NewPlayer));
	}
	LoginPlayerIds.Remove(NewPlayer);
	LoadPlayerProfile(NewPlayer);
	PublishRoom();
}

void AGolemDreamGameMode::Logout(AController* Exiting)
{
	LoginPlayerIds.Remove(Cast<APlayerController>(Exiting));
	const AGolemDreamPlayerState* Leaver = Exiting != nullptr ? Exiting->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
	if (Leaver != nullptr && Progress.bNightInProgress && !Leaver->GetSessionPlayerId().IsEmpty() && !Exiting->IsLocalController())
	{
		// What the guest's file says they are still owed for tonight; needed if they are back before the night ends.
		NightLeavers.Add(Leaver->GetSessionPlayerId(), GetNightCoinsSoFar());
	}
	// The base class hands the Golem to an AI controller as it is: its health, books and cards stay on it.
	Super::Logout(Exiting);
	if (GetWorld() != nullptr && !GetWorld()->bIsTearingDown)
	{
		PublishRoom();
	}
}

FGolemResult AGolemDreamGameMode::AcceptPlayerSave(APlayerController* Player, const FGolemPlayerSaveData& InData)
{
	AGolemDreamPlayerState* PlayerState = IsValid(Player) ? Player->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
	if (!HasAuthority() || PlayerState == nullptr)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("PlayerSave"), FText::GetEmpty());
	}
	if (PlayerState->IsProfileReady())
	{
		return FGolemResult::Failure(EGolemError::Conflict, TEXT("PlayerSaveTwice"), FText::GetEmpty());
	}
	FGolemPlayerSaveData Data = InData;
	const FGolemResult Valid = GolemSaveRules::ValidatePlayer(Data);
	if (!Valid.IsSuccess())
	{
		UE_LOG(LogGolemDream, Warning, TEXT("A player's file was refused [%s]."), *Valid.Context.ToString());
		return Valid;
	}
	// A night this player left earlier is paid now, unless it is tonight's: then the end of the night pays.
	const bool bStillPendingTonight = Data.PendingNight.IsSet() && !Night.NightKey.IsEmpty() && Data.PendingNight.NightKey == Night.NightKey;
	const int32 Settled = GolemSaveRules::SettlePendingNight(Data, Night.NightKey);
	int32 OwedAtLeaving = 0;
	if (NightLeavers.RemoveAndCopyValue(PlayerState->GetSessionPlayerId(), OwedAtLeaving))
	{
		// Back in the night they left: whatever was paid for it elsewhere in between comes off the night's payment.
		PlayerState->SetNightCoinsPaidElsewhere(OwedAtLeaving - GolemSaveRules::NightPayout(OwedAtLeaving, OwedAtLeaving, bStillPendingTonight));
	}
	PlayerState->GetProfile()->SetProfile(Data.Profile);
	PlayerState->SetNotebook(Data.Notebook);
	PlayerState->GetMutableSaveData() = Data;
	PlayerState->SetProfileReady(true);
	UE_LOG(LogGolemDream, Display, TEXT("Player file accepted (%s): %d DreamCoin, %d paid for a night left earlier."),
		Player->IsLocalController() ? TEXT("host") : TEXT("guest"), Data.Profile.Wallet.DreamCoin, Settled);
	if (bDreamReady && GetPartyState() != nullptr)
	{
		// The weapon tiers of the player's own file count for the Golem they control.
		ApplyWeaponStats();
	}
	return FGolemResult::Success();
}

int32 AGolemDreamGameMode::GetNightCoinsSoFar() const
{
	return Progress.bNightInProgress && Economy != nullptr
		? GolemEconomyRules::NightCoinsPerGolem(Economy->GetCoinSources(), Progress.NightEarnings.bGatePassed,
			Progress.NightEarnings.ArenasCleared, false, Progress.NightEarnings.Difficulty)
		: 0;
}

void AGolemDreamGameMode::PublishRoom()
{
	UGolemSessionSubsystem* Sessions = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>() : nullptr;
	const AGolemDreamGameState* State = GetDreamState();
	if (Sessions == nullptr || Sessions->GetRole() != EGolemSessionRole::Host || State == nullptr || GetPartyState() == nullptr)
	{
		return;
	}
	int32 FreeGolems = 0;
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (Entry.OwnerKind != EGolemControllerOwner::Human)
		{
			FreeGolems |= 1 << Entry.Slot;
		}
	}
	const EGolemGamePhase Phase = State->GetPhase().Phase;
	TMap<FName, FString> Attributes;
	Attributes.Add(GolemSessionKeys::Day, FString::FromInt(State->GetPhase().DayNumber));
	Attributes.Add(GolemSessionKeys::Phase, StaticEnum<EGolemGamePhase>()->GetNameStringByValue(static_cast<int64>(Phase)));
	Attributes.Add(GolemSessionKeys::District, (Night.DistrictId.IsNone() ? Night.SuggestedDistrict : Night.DistrictId).ToString());
	Attributes.Add(GolemSessionKeys::Difficulty, FString::FromInt(Night.Difficulty));
	Attributes.Add(GolemSessionKeys::FreeGolems, FString::FromInt(FreeGolems));
	Attributes.Add(GolemSessionKeys::Joinable, bRoomForming || GolemPhaseFlow::AllowsJoin(Phase) ? TEXT("1") : TEXT("0"));
	Sessions->PublishRoom(Attributes, UGolemSettings::CanonicalPartySize - GetPartyState()->GetHumanCount());
}

void AGolemDreamGameMode::BeginPlay()
{
	Super::BeginPlay();
	AGolemDreamGameState* State = GetDreamState();
	if (!bDreamReady || State == nullptr)
	{
		return;
	}
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Princess = GetWorld()->SpawnActor<AGolemLittlePrincess>(AGolemLittlePrincess::StaticClass(), FTransform(FVector(0.0, 0.0, 300.0)), Parameters);
	if (Princess != nullptr)
	{
		Princess->ConfigurePrincess(PhaseRules->GetAssistTuning());
		State->SetPrincess(Princess);
	}
	const double Now = GetWorld()->GetTimeSeconds();
	bSessionStarted = true;
	if (Progress.bNightInProgress)
	{
		// The game was closed during a night: it counts as lost and pays what had been earned (DEV_SPEC section 2).
		CommitPhase(GolemPhaseFlow::ResumeInterruptedNight(Progress.DayNumber, Progress.NightEarnings.ArenasCleared,
			PhaseRules->GetTuning(), Now));
		Night.DistrictId = Progress.NightEarnings.DistrictId;
		Night.Difficulty = Progress.NightEarnings.Difficulty;
		ApplyWeaponStats();
		ApplyDistrictColours();
		FinishNight(false, true, Now);
		return;
	}
	if (GolemOnboarding::ShouldPlayIntro(Progress))
	{
		BeginIntro(Now);
		return;
	}
	// A world saved on the result screen of a night goes on with the next day.
	CommitPhase(GolemPhaseFlow::StartDay(Progress.DayNumber + (Progress.bDayOver ? 1 : 0), PhaseRules->GetTuning(), Now));
	BeginMorning(Now);
}

void AGolemDreamGameMode::CommitPhase(const FGolemPhaseSnapshot& NewPhase)
{
	AGolemDreamGameState* State = GetDreamState();
	if (State == nullptr)
	{
		return;
	}
	// The room stops forming with the first change of phase after the world opened.
	if (State->GetPhase().Revision > 0)
	{
		bRoomForming = false;
	}
	const FGolemResult Result = State->CommitPhase(NewPhase);
	if (!Result.IsSuccess())
	{
		UE_LOG(LogGolemDream, Error, TEXT("Phase commit refused [%s]."), *Result.Context.ToString());
		return;
	}
	UE_LOG(LogGolemDream, Display, TEXT("Phase %d, day %d, arena %d."), static_cast<int32>(NewPhase.Phase), NewPhase.DayNumber,
		NewPhase.ArenaIndex);
	PublishRoom();
}

bool AGolemDreamGameMode::AdvancePhase(const double Now)
{
	AGolemDreamGameState* State = GetDreamState();
	FGolemPhaseSnapshot Phase = State->GetPhase();
	if (!GolemPhaseFlow::TryAdvance(Phase, PhaseRules->GetTuning(), Now).IsSuccess())
	{
		return false;
	}
	if (Phase.Phase == EGolemGamePhase::DreamGate)
	{
		Phase.NightSeed = GolemNightPlan::NightSeed(Progress.WorldSeed, Progress.DayNumber, Night.DistrictId);
	}
	CommitPhase(Phase);
	return true;
}

void AGolemDreamGameMode::PushProgress()
{
	if (AGolemDreamGameState* State = GetDreamState())
	{
		State->SetWorldProgress(Progress, WorldRules->GetHoursPerDay());
		State->SetNight(Night);
		UpdateGuide();
	}
}

void AGolemDreamGameMode::Notify(const FGolemLine& Message)
{
	if (AGolemDreamGameState* State = GetDreamState())
	{
		State->SetNotice(Message);
	}
	UE_LOG(LogGolemDream, Display, TEXT("Notice %s: %s"), *Message.Key.ToString(), *Message.ToText().ToString());
}

UGolemProfileComponent* AGolemDreamGameMode::ProfileOf(const APlayerController* Player) const
{
	const AGolemDreamPlayerState* PlayerState = IsValid(Player) ? Player->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
	return PlayerState != nullptr ? PlayerState->GetProfile() : nullptr;
}

UGolemProfileComponent* AGolemDreamGameMode::GetHostProfile() const
{
	const UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return nullptr;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (It->IsValid() && (*It)->IsLocalController())
		{
			return ProfileOf(It->Get());
		}
	}
	return nullptr;
}

UGolemProfileComponent* AGolemDreamGameMode::ProfileForSlot(const int32 Slot) const
{
	// A player gets the share of the Golem they control; an AI Golem's share goes to the host, who pays for it.
	const FGolemRosterEntry* Entry = GetPartyState() != nullptr ? GetPartyState()->FindSlot(Slot) : nullptr;
	const APlayerController* Human = Entry != nullptr ? Cast<APlayerController>(Entry->Golem->GetController()) : nullptr;
	UGolemProfileComponent* Profile = ProfileOf(Human);
	return Profile != nullptr ? Profile : GetHostProfile();
}

AGolemDreamCharacter* AGolemDreamGameMode::DreamGolemOf(const APlayerController* Player) const
{
	return IsValid(Player) ? Cast<AGolemDreamCharacter>(Player->GetPawn()) : nullptr;
}

const UGolemDistrictDefinition* AGolemDreamGameMode::FindDistrict(const FName DistrictId) const
{
	for (const UGolemDistrictDefinition* District : Districts)
	{
		if (District != nullptr && District->GetDistrictId() == DistrictId)
		{
			return District;
		}
	}
	return nullptr;
}

TArray<FGolemDistrictSetup> AGolemDreamGameMode::MakeSetups() const
{
	TArray<FGolemDistrictSetup> Setups;
	for (const UGolemDistrictDefinition* District : Districts)
	{
		Setups.Add(District->MakeSetup());
	}
	return Setups;
}

void AGolemDreamGameMode::SaveAll()
{
	UGolemSaveSubsystem* Saves = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UGolemSaveSubsystem>() : nullptr;
	if (Saves == nullptr || !bDreamReady)
	{
		return;
	}
	const FGolemResult World = Saves->SaveWorld(Progress);
	if (!World.IsSuccess())
	{
		UE_LOG(LogGolemDream, Error, TEXT("World save failed [%s]."), *World.Context.ToString());
	}
	// Every player's file is written at the same moments (DEV_SPEC section 14): the host's here, a guest's on the guest's machine.
	const int32 CoinsIfLeavingNow = GetNightCoinsSoFar();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGolemDreamPlayerState* PlayerState = It->IsValid() ? (*It)->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
		if (PlayerState == nullptr || !PlayerState->IsProfileReady())
		{
			continue;
		}
		const bool bLocal = (*It)->IsLocalController();
		FGolemPlayerSaveData& Data = PlayerState->GetMutableSaveData();
		Data.Profile = PlayerState->GetProfile()->GetProfile();
		Data.Notebook = PlayerState->GetNotebook();
		// What a guest who leaves now still gets for this night. The host's own cut night is known from the world save.
		Data.PendingNight = FGolemPendingNight();
		if (!bLocal && Progress.bNightInProgress && !Night.NightKey.IsEmpty())
		{
			Data.PendingNight.NightKey = Night.NightKey;
			Data.PendingNight.Coins = CoinsIfLeavingNow;
		}
		if (bLocal)
		{
			const FGolemResult Player = Saves->SavePlayer(Data);
			if (!Player.IsSuccess())
			{
				UE_LOG(LogGolemDream, Error, TEXT("Player save failed [%s]."), *Player.Context.ToString());
			}
		}
		else if (AGolemDreamPlayerController* Guest = Cast<AGolemDreamPlayerController>(It->Get()))
		{
			Guest->ClientStorePlayerSave(Data);
		}
	}
}

void AGolemDreamGameMode::ApplyWeaponStats()
{
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		const UGolemHeroDefinition* Hero = Entry.Golem->GetHeroDefinition();
		const UGolemProfileComponent* Profile = ProfileForSlot(Entry.Slot);
		const FGolemWeaponTierRow* Tier = Profile != nullptr
			? GolemWeaponRules::FindTier(Economy->GetWeaponTiers(), Profile->GetProfile().GetWeaponTier(Entry.Slot)) : nullptr;
		if (Hero != nullptr && Tier != nullptr)
		{
			Entry.Golem->GetGolemAbilitySystem()->SetAttributeDefaults(GolemWeaponRules::ApplyTier(Hero->GetBaseStats(), *Tier));
		}
	}
}

void AGolemDreamGameMode::ApplyDistrictColours()
{
	for (const FGolemDistrictProgress& District : Progress.Districts)
	{
		if (AGolemDistrictActor* Actor = AGolemDistrictActor::Find(GetWorld(), District.DistrictId))
		{
			Actor->SetDistrictState(District.State, WorldRules->GetSaturation(District.State), WorldRules->GetSaturationBlendSeconds());
		}
	}
}

void AGolemDreamGameMode::PlaceParty(const FVector& Center, const float Yaw)
{
	const FRotator Rotation(0.0, Yaw, 0.0);
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		AGolemCharacter* Golem = Entry.Golem;
		const FVector Location = Center + Rotation.RotateVector(FVector(0.0, (Entry.Slot - 1) * 180.0, 0.0)) + FVector(0.0, 0.0, 100.0);
		Golem->GetCharacterMovement()->StopMovementImmediately();
		Golem->SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
		if (AController* Controller = Golem->GetController())
		{
			Controller->StopMovement();
			if (Controller->IsPlayerController())
			{
				Controller->SetControlRotation(Rotation);
			}
		}
		Golem->ForceNetUpdate();
	}
}

bool AGolemDreamGameMode::IsAnyHumanBeyond(const FVector& Location, const float Distance) const
{
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (Entry.OwnerKind == EGolemControllerOwner::Human
			&& FVector::DistSquared2D(Entry.Golem->GetActorLocation(), Location) > FMath::Square(static_cast<double>(Distance)))
		{
			return true;
		}
	}
	return false;
}

bool AGolemDreamGameMode::AreAllHumansWithin(const AGolemWorldPoint* Point) const
{
	int32 Humans = 0;
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (Entry.OwnerKind == EGolemControllerOwner::Human)
		{
			++Humans;
			if (Point == nullptr || !Point->IsInRange(Entry.Golem->GetActorLocation()))
			{
				return false;
			}
		}
	}
	return Humans > 0;
}

void AGolemDreamGameMode::ReturnRestingGolems()
{
	// A Golem nobody raised rested through the sector and comes back for the next one (DEV_SPEC section 10).
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (Entry.Golem->GetLifeComponent()->IsDead())
		{
			Entry.Golem->GetLifeComponent()->RestoreToLife(PhaseRules->GetNightTuning().RestReturnHealthFraction);
		}
	}
}

void AGolemDreamGameMode::BeginMorning(const double Now)
{
	Progress.DayNumber = GetDreamState()->GetPhase().DayNumber;
	Progress.bDayOver = false;
	GolemWorldRules::BeginDay(Progress, WorldRules->GetHoursPerDay(), MakeSetups());
	Night = FGolemDreamNight();
	Night.SuggestedDistrict = GolemWorldRules::SuggestDistrict(Progress);
	bGuardianMetTonight = false;
	bFirstNightTonight = false;
	bFirstCardGiven = false;
	GuideSpoken = EGolemGuideStep::None;
	DayPointsNamed.Reset();
	// She gives the team a moment to look around before she first points somewhere.
	NextDayPointTime = Now + PhaseRules->GetAssistTuning().PrincessDayPointInterval;
	ClearEncounter();
	ApplyDistrictColours();
	ApplyWeaponStats();
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		// A new day: everybody is on their feet with full health and an empty bag.
		if (!Entry.Golem->GetLifeComponent()->IsAlive())
		{
			Entry.Golem->GetLifeComponent()->RestoreToLife(1.0f);
		}
		Entry.Golem->GetGolemAbilitySystem()->ResetAttributesForCheckpoint();
		if (AGolemDreamCharacter* Golem = Cast<AGolemDreamCharacter>(Entry.Golem))
		{
			Golem->GetKit()->ClearForWake();
		}
		if (UGolemStatusComponent* Status = Entry.Golem->GetStatusComponent())
		{
			Status->ClearStatuses();
		}
	}
	const AGolemWorldPoint* Wake = AGolemWorldPoint::FindByKind(GetWorld(), EGolemWorldPointKind::WakePoint);
	if (Wake != nullptr)
	{
		PlaceParty(Wake->GetActorLocation(), static_cast<float>(Wake->GetActorRotation().Yaw));
	}
	if (Princess != nullptr)
	{
		Princess->SetEncounterActive(false);
		const FGolemRosterEntry* Lead = GetPartyState()->FindSlot(0);
		for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
		{
			if (Entry.OwnerKind == EGolemControllerOwner::Human)
			{
				Lead = &Entry;
				break;
			}
		}
		Princess->SetFollowTarget(Lead != nullptr ? Lead->Golem.Get() : nullptr);
		if (!Night.SuggestedDistrict.IsNone())
		{
			Princess->Say(FGolemLine(TEXT("Princess.MorningHint"), { GolemDreamText::DistrictArg(Night.SuggestedDistrict) }));
		}
		if (GolemOnboarding::IsFirstDayGuided(Progress))
		{
			// The first morning: she tells the three what the dream was (DEV_SPEC section 16).
			StartConversation(Onboarding->GetWakeConversationId(), NAME_None);
		}
	}
	PushProgress();
	SaveAll();
}

FGolemResult AGolemDreamGameMode::BeginDreamGate(const FName DistrictId, const double Now)
{
	const UGolemDistrictDefinition* District = FindDistrict(DistrictId);
	const FGolemDistrictProgress* State = Progress.FindDistrict(DistrictId);
	if (District == nullptr || State == nullptr || !GolemDistrictRules::IsOpen(State->State) || Progress.FindGuardian(DistrictId) == nullptr
		|| GetDreamState()->GetPhase().Phase != EGolemGamePhase::Day)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("DreamGate"), FText::GetEmpty());
	}
	// A conversation that is still open ends with the day.
	GetDreamState()->GetDialogue()->CancelConversation();
	PendingTalkFlag = NAME_None;
	bFirstNightTonight = GolemOnboarding::IsFirstNight(Progress);
	bFirstCardGiven = false;
	GolemDayActions::AddStoryFlag(Progress, UGolemOnboardingDefinition::FirstDayFlag);
	Night.DistrictId = DistrictId;
	Night.NightKey = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	// Only difficulty 1 has data in this milestone; the host's choice among unlocked ones comes with M3.
	Night.Difficulty = 1;
	const int32 Seed = GolemNightPlan::NightSeed(Progress.WorldSeed, Progress.DayNumber, DistrictId);
	Night.ArenaVolumes = GolemNightPlan::ChooseArenas(Seed, District->GetArenaVolumeCount(), PhaseRules->GetTuning().ArenaCount);
	if (!AdvancePhase(Now))
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("DreamGatePhase"), FText::GetEmpty());
	}
	// From here on closing the game counts as a lost night.
	Progress.bNightInProgress = true;
	Progress.NightEarnings = FGolemNightEarnings();
	Progress.NightEarnings.DistrictId = DistrictId;
	Progress.NightEarnings.Difficulty = Night.Difficulty;
	WipeTracker.ResetForNight();
	bGuardianMetTonight = false;
	if (Princess != nullptr)
	{
		AGolemWorldPoint* Gate = AGolemWorldPoint::FindByKind(GetWorld(), EGolemWorldPointKind::DreamGate, DistrictId);
		Princess->SetFollowTarget(Gate);
		Princess->Say(FGolemLine(TEXT("Princess.GateCall")));
	}
	PushProgress();
	SaveAll();
	return FGolemResult::Success();
}

void AGolemDreamGameMode::GiveShelves(const int32 Visit)
{
	const int32 Seed = GetDreamState()->GetPhase().NightSeed;
	const TArray<FGolemSkillBookRow> Rows = Economy->GetSkillBooks();
	const UGolemProfileComponent* Host = GetHostProfile();
	const TArray<FName> Unlocked = Host != nullptr ? Host->GetProfile().UnlockedBooks : TArray<FName>();
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		AGolemDreamCharacter* Golem = Cast<AGolemDreamCharacter>(Entry.Golem);
		const UGolemHeroDefinition* Hero = Golem != nullptr ? Golem->GetHeroDefinition() : nullptr;
		if (Hero == nullptr)
		{
			continue;
		}
		if (Visit == 0)
		{
			// The dream hall gives every Golem one tier-1 book of its own class.
			const FName Free = GolemBookShop::FreeBook(Seed, Entry.Slot, Hero->GetClassTag(), Rows, Unlocked);
			if (!Free.IsNone())
			{
				Golem->GetKit()->TryAddBook(Free);
			}
		}
		Golem->GetKit()->SetShopOffer(GolemBookShop::BuildOffer(Seed, Visit, Entry.Slot, Hero->GetClassTag(), Rows,
			Economy->GetBookRules(), Unlocked));
	}
}

void AGolemDreamGameMode::EnterDreamHall(const double Now)
{
	Progress.NightEarnings.bGatePassed = true;
	if (!AdvancePhase(Now))
	{
		return;
	}
	const AGolemWorldPoint* Hall = AGolemWorldPoint::FindByKind(GetWorld(), EGolemWorldPointKind::DreamHall, Night.DistrictId);
	if (Hall != nullptr)
	{
		PlaceParty(Hall->GetActorLocation(), static_cast<float>(Hall->GetActorRotation().Yaw));
	}
	GiveShelves(0);
	if (Princess != nullptr)
	{
		Princess->SetFollowTarget(GetPartyState()->FindSlot(0) != nullptr ? GetPartyState()->FindSlot(0)->Golem.Get() : nullptr);
		Princess->Say(FGolemLine(bFirstNightTonight ? TEXT("Princess.FirstHall") : TEXT("Princess.Hall")));
	}
	Notify(FGolemLine(TEXT("Notice.Hall")));
	PushProgress();
	SaveAll();
}

void AGolemDreamGameMode::ClearEncounter()
{
	for (AGolemXenon* Xenon : EncounterXenons)
	{
		if (IsValid(Xenon))
		{
			Xenon->GetVoidHost()->OnRestored.RemoveAll(this);
			Xenon->Destroy();
		}
	}
	EncounterXenons.Reset();
	Guardian = nullptr;
	if (IsValid(EncounterVolume))
	{
		EncounterVolume->SetSealed(false);
	}
	EncounterVolume = nullptr;
	EncounterClearTime = -1.0;
	if (Princess != nullptr)
	{
		Princess->SetEncounterActive(false);
	}
}

void AGolemDreamGameMode::SetupArena(const int32 ArenaOrdinal, const double Now)
{
	ClearEncounter();
	ReturnRestingGolems();
	const UGolemDistrictDefinition* District = FindDistrict(Night.DistrictId);
	const FGolemDifficultyRow* Row = District != nullptr ? District->FindDifficulty(Night.Difficulty) : nullptr;
	EncounterVolume = Night.ArenaVolumes.IsValidIndex(ArenaOrdinal)
		? AGolemArenaVolume::Find(GetWorld(), Night.DistrictId, EGolemArenaVolumeKind::Arena, Night.ArenaVolumes[ArenaOrdinal]) : nullptr;
	if (Row == nullptr || Row->Arenas.IsEmpty() || EncounterVolume == nullptr)
	{
		UE_LOG(LogGolemDream, Error, TEXT("Arena %d of %s has no data or no volume."), ArenaOrdinal, *Night.DistrictId.ToString());
		return;
	}
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (AGolemDreamCharacter* Golem = Cast<AGolemDreamCharacter>(Entry.Golem))
		{
			Golem->GetKit()->ClearShopOffer();
		}
	}
	PlaceParty(EncounterVolume->GetPartyEntryLocation(1) - FVector(0.0, 0.0, 100.0),
		static_cast<float>(EncounterVolume->GetActorRotation().Yaw) + 90.0f);
	const FGolemArenaEncounter& Encounter = Row->Arenas[FMath::Min(ArenaOrdinal, Row->Arenas.Num() - 1)];
	const int32 Seed = GetDreamState()->GetPhase().NightSeed;
	for (int32 Index = 0; Index < Encounter.Xenons.Num(); ++Index)
	{
		FGolemResult Result;
		const UGolemXenonDefinition* Definition = GolemResolve<UGolemXenonDefinition>(Encounter.Xenons[Index].XenonId, Result);
		if (Definition == nullptr)
		{
			UE_LOG(LogGolemDream, Error, TEXT("Arena Xenon %s is missing."), *Encounter.Xenons[Index].XenonId.ToString());
			continue;
		}
		const FVector Location = EncounterVolume->GetXenonSpawnLocation(Index, Encounter.Xenons.Num())
			+ FVector(0.0, 0.0, 90.0 * Definition->GetBodyScale());
		FActorSpawnParameters Parameters;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AGolemXenon* Xenon = GetWorld()->SpawnActor<AGolemXenon>(AGolemXenon::StaticClass(),
			FTransform(FRotator(0.0, EncounterVolume->GetActorRotation().Yaw - 90.0, 0.0), Location), Parameters);
		if (Xenon == nullptr)
		{
			continue;
		}
		FGolemXenonScale Scale;
		Scale.Health = Row->XenonHealthScale;
		Scale.Damage = Row->XenonDamageScale;
		// The first arena of the first night teaches the mixed void (DEV_SPEC section 16): from its first void on.
		Scale.bFirstVoidMayMix = bFirstNightTonight && ArenaOrdinal == 0;
		const float Mixed = bFirstNightTonight && ArenaOrdinal == 0 ? Onboarding->GetFirstNightMixedVoidChance()
			: Encounter.Xenons[Index].MixedVoidChance >= 0.0f ? Encounter.Xenons[Index].MixedVoidChance : Row->MixedVoidChance;
		const int32 XenonSeed = static_cast<int32>(GolemSeed::Mix(static_cast<uint32>(Seed), static_cast<uint32>(ArenaOrdinal * 16 + Index)));
		if (!Xenon->InitializeXenon(Definition, XenonSeed, Mixed, Scale).IsSuccess())
		{
			Xenon->Destroy();
			continue;
		}
		const bool bElite = Encounter.Xenons[Index].bElite;
		const int32 XenonIndex = EncounterXenons.Add(Xenon);
		Xenon->GetVoidHost()->OnRestored.AddWeakLambda(this, [this, XenonIndex, bElite](AActor* InstigatorActor)
		{
			HandleXenonRestored(InstigatorActor, XenonIndex, bElite);
		});
	}
	// The barrier of night closes behind the team and the Xenons start to fight.
	EncounterVolume->SetSealed(true);
	if (Princess != nullptr)
	{
		Princess->BeginEncounter();
	}
	Notify(bFirstNightTonight && ArenaOrdinal == 0 ? FGolemLine(TEXT("Notice.FirstMixed"))
		: FGolemLine(TEXT("Notice.Arena"), { FGolemLine::Number(ArenaOrdinal + 1), FGolemLine::Number(PhaseRules->GetTuning().ArenaCount) }));
	if (bFirstNightTonight && ArenaOrdinal == 0 && Princess != nullptr)
	{
		Princess->Say(FGolemLine(TEXT("Princess.FirstMixed")));
	}
	PushProgress();
}

void AGolemDreamGameMode::SetupRestPoint(const double Now)
{
	ClearEncounter();
	ReturnRestingGolems();
	const AGolemWorldPoint* Rest = AGolemWorldPoint::FindByKind(GetWorld(), EGolemWorldPointKind::RestPoint, Night.DistrictId);
	if (Rest != nullptr)
	{
		PlaceParty(Rest->GetActorLocation(), static_cast<float>(Rest->GetActorRotation().Yaw));
	}
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (Entry.Golem->GetLifeComponent()->IsAlive())
		{
			Entry.Golem->GetLifeComponent()->EnsureHealthFraction(PhaseRules->GetNightTuning().RestPointMinHealthFraction);
		}
	}
	GiveShelves(1);
	Notify(FGolemLine(TEXT("Notice.Rest")));
	PushProgress();
}

FGolemResult AGolemDreamGameMode::SetupGuardian(const double Now)
{
	const UGolemDistrictDefinition* District = FindDistrict(Night.DistrictId);
	const FGolemDifficultyRow* Row = District != nullptr ? District->FindDifficulty(Night.Difficulty) : nullptr;
	const FGolemGuardianPlan* Plan = Progress.FindGuardian(Night.DistrictId);
	FGolemResult Result;
	const UGolemXenonDefinition* Frame = District != nullptr
		? GolemResolve<UGolemXenonDefinition>(District->GetGuardianFrameId(), Result) : nullptr;
	AGolemArenaVolume* Volume = AGolemArenaVolume::Find(GetWorld(), Night.DistrictId, EGolemArenaVolumeKind::Guardian, 0);
	if (Row == nullptr || Plan == nullptr || Frame == nullptr || Volume == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotFound, TEXT("GuardianSetup"), FText::GetEmpty());
	}
	FGolemGuardianBuild Build;
	Build.ColorSet = Plan->ColorSet;
	Build.WeakLayout = Plan->WeakLayout;
	GolemGuardianGenerator::MovesOfSet(Plan->MoveSet, Frame->GetBehavior().Moves.Num(), Build.FirstMove, Build.SecondMove);
	// What the team found out by day (DEV_SPEC section 7): marked voids, longer warnings.
	Build.bLayoutKnown = Progress.KnowsPart(Night.DistrictId, EGolemCluePart::WeakLayout);
	Build.bMovesKnown = Progress.KnowsPart(Night.DistrictId, EGolemCluePart::MoveSet);
	Result = Frame->ValidateGuardianBuild(Build);
	if (!Result.IsSuccess())
	{
		return Result;
	}
	if (!AdvancePhase(Now))
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("GuardianPhase"), FText::GetEmpty());
	}
	ClearEncounter();
	ReturnRestingGolems();
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (AGolemDreamCharacter* Golem = Cast<AGolemDreamCharacter>(Entry.Golem))
		{
			Golem->GetKit()->ClearShopOffer();
		}
	}
	EncounterVolume = Volume;
	PlaceParty(Volume->GetPartyEntryLocation(1) - FVector(0.0, 0.0, 100.0), static_cast<float>(Volume->GetActorRotation().Yaw) + 90.0f);
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Location = Volume->GetXenonSpawnLocation(0, 1) + FVector(0.0, 0.0, 90.0 * Frame->GetBodyScale());
	AGolemXenon* Xenon = GetWorld()->SpawnActor<AGolemXenon>(AGolemXenon::StaticClass(),
		FTransform(FRotator(0.0, Volume->GetActorRotation().Yaw - 90.0, 0.0), Location), Parameters);
	FGolemXenonScale Scale;
	Scale.Health = Row->XenonHealthScale;
	Scale.Damage = Row->XenonDamageScale;
	Result = Xenon != nullptr ? Xenon->InitializeGuardian(Frame, Build, Scale)
		: FGolemResult::Failure(EGolemError::InvalidState, TEXT("GuardianSpawn"), FText::GetEmpty());
	if (!Result.IsSuccess())
	{
		if (Xenon != nullptr)
		{
			Xenon->Destroy();
		}
		UE_LOG(LogGolemDream, Error, TEXT("The guardian could not be placed [%s]."), *Result.Context.ToString());
		return Result;
	}
	EncounterXenons.Add(Xenon);
	Guardian = Xenon;
	bGuardianMetTonight = true;
	Volume->SetSealed(true);
	if (Princess != nullptr)
	{
		Princess->BeginEncounter();
	}
	Notify(FGolemLine(TEXT("Notice.Guardian")));
	PushProgress();
	return FGolemResult::Success();
}

void AGolemDreamGameMode::HandleXenonRestored(AActor* InstigatorActor, const int32 XenonIndex, const bool bElite)
{
	AGolemDreamGameState* State = GetDreamState();
	if (State == nullptr || State->GetPhase().Phase != EGolemGamePhase::Arena)
	{
		return;
	}
	// Tarot (DEV_SPEC section 9): a restored Xenon may drop a card; Little Princess brings it to the
	// Golem that holds the fewest and still has room.
	FGolemSeedStream Stream(GolemSeed::Mix(static_cast<uint32>(State->GetPhase().NightSeed),
		0x7A20u + static_cast<uint32>(State->GetPhase().ArenaIndex * 8 + XenonIndex)));
	// The first tarot card of the first night drops in its first arena, whatever the dice say (DEV_SPEC section 16).
	const bool bFirstCard = bFirstNightTonight && !bFirstCardGiven && Onboarding->IsCardAtFirstArena() && State->GetPhase().ArenaIndex == 0;
	if (!GolemTarotRules::RollDrop(Stream, bElite, Economy->GetTarotRules()) && !bFirstCard)
	{
		return;
	}
	const UGolemProfileComponent* Host = GetHostProfile();
	const FName Card = GolemTarotRules::PickCard(Stream, Economy->GetTarotCards(),
		Host != nullptr ? Host->GetProfile().UnlockedTarot : TArray<FName>());
	TArray<int32> Held;
	TArray<AGolemDreamCharacter*> Golems;
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		AGolemDreamCharacter* Golem = Cast<AGolemDreamCharacter>(Entry.Golem);
		Golems.Add(Golem);
		Held.Add(Golem != nullptr ? Golem->GetKit()->GetCards().Num() : MAX_int32);
	}
	const int32 Receiver = GolemTarotRules::ChooseReceiver(Held, Economy->GetTarotRules().HoldSize);
	if (Card.IsNone() || !Golems.IsValidIndex(Receiver) || Golems[Receiver] == nullptr
		|| !Golems[Receiver]->GetKit()->TryAddCard(Card).IsSuccess())
	{
		return;
	}
	bFirstCardGiven = true;
	if (Princess != nullptr)
	{
		Princess->VisitActor(Golems[Receiver], 2.0f);
		Princess->Say(FGolemLine(bFirstCard ? TEXT("Princess.FirstCard") : TEXT("Princess.Card"), { FGolemLine::Ref(FName(*(FString(TEXT("Hero.")) + Golems[Receiver]->GetHeroDefinitionId().PrimaryAssetName.ToString()))),
			FGolemLine::Ref(FName(*(FString(TEXT("Tarot.")) + Card.ToString()))) }));
	}
}

void AGolemDreamGameMode::HandlePartyDown(const double Now)
{
	const FGolemNightTuning& Tuning = PhaseRules->GetNightTuning();
	if (WipeTracker.OnPartyDown(Tuning) == EGolemWipeOutcome::NightLost)
	{
		FinishNight(false, false, Now);
		return;
	}
	// First fall of the night: Little Princess pulls everybody up, enemies are thrown back and stunned.
	FVector Center = FVector::ZeroVector;
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		Entry.Golem->GetLifeComponent()->RestoreToLife(Tuning.PrincessRescueHealthFraction);
		Center += Entry.Golem->GetActorLocation() / FMath::Max(GetPartyState()->GetRoster().Num(), 1);
	}
	for (AGolemXenon* Xenon : EncounterXenons)
	{
		if (!IsValid(Xenon) || Xenon->IsRestored())
		{
			continue;
		}
		Xenon->GetVoidHost()->StunFor(Tuning.PrincessRescueStunSeconds);
		FVector Away = (Xenon->GetActorLocation() - Center).GetSafeNormal2D();
		if (Away.IsNearlyZero())
		{
			Away = Xenon->GetActorForwardVector() * -1.0;
		}
		Xenon->LaunchCharacter(Away * Tuning.PrincessRescueKnockback, true, true);
	}
	if (Princess != nullptr)
	{
		Princess->Say(FGolemLine(TEXT("Princess.Rescue")));
	}
	Notify(FGolemLine(TEXT("Notice.Rescue")));
}

void AGolemDreamGameMode::StepCompanionBooks(const double Now)
{
	const FGolemAssistTuning& Tuning = PhaseRules->GetAssistTuning();
	if (Now < NextCompanionBookTime)
	{
		return;
	}
	NextCompanionBookTime = Now + Tuning.CompanionBookInterval;
	const TArray<FGolemSkillBookRow> Rows = Economy->GetSkillBooks();
	const TArray<FGolemRosterEntry>& Roster = GetPartyState()->GetRoster();
	for (const FGolemRosterEntry& Entry : Roster)
	{
		AGolemDreamCharacter* Golem = Cast<AGolemDreamCharacter>(Entry.Golem);
		if (Golem == nullptr || Entry.OwnerKind != EGolemControllerOwner::Companion || !Golem->GetLifeComponent()->IsAlive()
			|| Golem->GetKit()->GetBooks().IsEmpty())
		{
			continue;
		}
		TArray<EGolemBookEffect> Effects;
		for (const FName BookId : Golem->GetKit()->GetBooks())
		{
			const FGolemSkillBookRow* Row = GolemBookShop::FindRow(Rows, BookId);
			// A book the table no longer knows counts as one the AI never uses by itself.
			Effects.Add(Row != nullptr ? Row->Effect : EGolemBookEffect::Taunt);
		}
		bool bAllyDowned = false;
		float LowestAlly = 1.0f;
		for (const FGolemRosterEntry& Other : Roster)
		{
			if (Other.Golem == Golem)
			{
				continue;
			}
			const UGolemAttributeSet* Attributes = Other.Golem->GetGolemAttributeSet();
			bAllyDowned |= Other.Golem->GetLifeComponent()->IsDowned();
			if (Other.Golem->GetLifeComponent()->IsAlive() && Attributes != nullptr)
			{
				LowestAlly = FMath::Min(LowestAlly, Attributes->GetHealth() / FMath::Max(Attributes->GetMaxHealth(), 1.0f));
			}
		}
		const UGolemAttributeSet* Own = Golem->GetGolemAttributeSet();
		const float Self = Own != nullptr ? Own->GetHealth() / FMath::Max(Own->GetMaxHealth(), 1.0f) : 1.0f;
		const int32 Slot = GolemBookAssist::ChooseBook(Effects, Self, bAllyDowned, LowestAlly, Tuning);
		if (Slot != INDEX_NONE)
		{
			Golem->GetKit()->TryUseBook(Slot);
		}
	}
}

void AGolemDreamGameMode::StepDayGuide(const double Now)
{
	if (Princess == nullptr || Now < NextDayPointTime)
	{
		return;
	}
	const FGolemAssistTuning& Tuning = PhaseRules->GetAssistTuning();
	NextDayPointTime = Now + Tuning.PrincessDayPointInterval;
	const AActor* Lead = Princess->GetFollowTarget();
	if (Lead == nullptr)
	{
		return;
	}
	const EGolemGuideStep Guide = GetDreamState()->GetGuideStep();
	if (Guide != EGolemGuideStep::None)
	{
		// On the guided first day she leads to the one post the day asks for next, stays there until the
		// step is done, and says so once.
		NextDayPointTime = Now + Tuning.PrincessDayPointSeconds;
		if (AGolemWorldPoint* Target = FindGuidePoint(Guide))
		{
			Princess->PointAt(Target, Tuning.PrincessDayPointSeconds + 1.0f);
		}
		if (GuideSpoken != Guide && !GetDreamState()->GetDialogue()->GetSnapshot().bActive)
		{
			GuideSpoken = Guide;
			Princess->Say(FGolemLine(Guide == EGolemGuideStep::Investigate ? TEXT("Princess.Guide.Investigate")
				: Guide == EGolemGuideStep::Talk ? TEXT("Princess.Guide.Talk") : TEXT("Princess.Guide.Gate")));
		}
		return;
	}
	TArray<AGolemWorldPoint*> Points;
	TArray<FGolemDayPointerCandidate> Candidates;
	for (TActorIterator<AGolemWorldPoint> It(GetWorld()); It; ++It)
	{
		AGolemWorldPoint* Point = *It;
		const bool bClue = Point->GetKind() == EGolemWorldPointKind::CluePoint;
		if (!bClue && Point->GetKind() != EGolemWorldPointKind::StoryNpc)
		{
			continue;
		}
		const FGolemDistrictProgress* District = Progress.FindDistrict(Point->GetDistrictId());
		FGolemDayPointerCandidate Candidate;
		Candidate.bClue = bClue;
		Candidate.bUseful = bClue
			? District != nullptr && GolemDistrictRules::IsOpen(District->State) && Progress.FindGuardian(Point->GetDistrictId()) != nullptr
				&& Progress.GetCluesKnown(Point->GetDistrictId()) < GolemCluePartCount
			: !Point->GetPointId().IsNone() && !GolemDayActions::HasStoryFlag(Progress, Point->GetPointId());
		Candidate.DistanceSquared = FVector::DistSquared2D(Point->GetActorLocation(), Lead->GetActorLocation());
		Points.Add(Point);
		Candidates.Add(Candidate);
	}
	const int32 Chosen = GolemPrincessRules::ChooseDayPointer(Candidates, Progress.HoursLeft);
	if (!Points.IsValidIndex(Chosen))
	{
		return;
	}
	Princess->PointAt(Points[Chosen], Tuning.PrincessDayPointSeconds);
	// She names a place once a day; after that she only flies there.
	if (!DayPointsNamed.Contains(Points[Chosen]))
	{
		DayPointsNamed.Add(Points[Chosen]);
		Princess->Say(FGolemLine(Candidates[Chosen].bClue ? TEXT("Princess.PointClue") : TEXT("Princess.PointStory")));
	}
}

AGolemXenon* AGolemDreamGameMode::SpawnIntroXenon(const FPrimaryAssetId& DefinitionId, const int32 Seed)
{
	FGolemResult Result;
	const UGolemXenonDefinition* Definition = GolemResolve<UGolemXenonDefinition>(DefinitionId, Result);
	if (Definition == nullptr || !IsValid(EncounterVolume))
	{
		UE_LOG(LogGolemDream, Error, TEXT("The opening dream's Xenon %s is missing."), *DefinitionId.ToString());
		return nullptr;
	}
	const FVector Location = EncounterVolume->GetXenonSpawnLocation(0, 1) + FVector(0.0, 0.0, 90.0 * Definition->GetBodyScale());
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGolemXenon* Xenon = GetWorld()->SpawnActor<AGolemXenon>(AGolemXenon::StaticClass(),
		FTransform(FRotator(0.0, EncounterVolume->GetActorRotation().Yaw - 90.0, 0.0), Location), Parameters);
	// A one-colour void: the opening dream teaches the mixed one a night later.
	if (Xenon != nullptr && !Xenon->InitializeXenon(Definition, Seed, 0.0f).IsSuccess())
	{
		Xenon->Destroy();
		return nullptr;
	}
	if (Xenon != nullptr)
	{
		EncounterXenons.Add(Xenon);
	}
	return Xenon;
}

void AGolemDreamGameMode::BeginIntro(const double Now)
{
	// DEV_SPEC section 16: the game starts inside a dream, in a fight that is set up by hand and cannot be won.
	CommitPhase(GolemPhaseFlow::StartIntro(PhaseRules->GetTuning(), Now));
	Progress.DayNumber = 1;
	Night = FGolemDreamNight();
	Intro = GolemOnboarding::StartIntro(Onboarding->GetIntroSteps());
	IntroMovesSeen.Reset();
	IntroGolemsTaken = 0;
	ClearEncounter();
	ApplyWeaponStats();
	ApplyDistrictColours();
	const FName DistrictId = WorldRules->GetDistrictOrder().IsEmpty() ? FName() : WorldRules->GetDistrictOrder()[0];
	EncounterVolume = AGolemArenaVolume::Find(GetWorld(), DistrictId, EGolemArenaVolumeKind::Arena, 0);
	if (IsValid(EncounterVolume))
	{
		PlaceParty(EncounterVolume->GetPartyEntryLocation(1) - FVector(0.0, 0.0, 100.0), static_cast<float>(EncounterVolume->GetActorRotation().Yaw) + 90.0f);
		EncounterVolume->SetSealed(true);
	}
	if (Princess != nullptr)
	{
		Princess->SetEncounterActive(false);
		Princess->SetFollowTarget(GetPartyState()->FindSlot(0) != nullptr ? GetPartyState()->FindSlot(0)->Golem.Get() : nullptr);
		Princess->Say(FGolemLine(TEXT("Princess.IntroStart")));
	}
	GetDreamState()->SetIntro(Intro);
	Notify(FGolemLine(TEXT("Notice.IntroStart")));
	PushProgress();
}

void AGolemDreamGameMode::StepIntro(const double Now)
{
	if (!Intro.bActive || Onboarding == nullptr)
	{
		return;
	}
	const TArray<FGolemIntroStep>& Steps = Onboarding->GetIntroSteps();
	const FGolemIntroState Before = Intro;
	if (!Intro.bXeros)
	{
		// Count what the players do: every light blow, heavy attack and dodge a player's Golem has started
		// since the last look. The first look only notes where each Golem's counts stand.
		const bool bFirstLook = IntroMovesSeen.IsEmpty();
		IntroMovesSeen.SetNumZeroed(UGolemSettings::CanonicalPartySize);
		for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
		{
			const UGolemCombatComponent* Combat = Entry.Golem->GetCombatComponent();
			if (Combat == nullptr || !IntroMovesSeen.IsValidIndex(Entry.Slot))
			{
				continue;
			}
			const FIntVector Moves(Combat->GetLightAttackCount(), Combat->GetHeavyAttackCount(), Combat->GetDodgeCount());
			const FIntVector Seen = IntroMovesSeen[Entry.Slot];
			IntroMovesSeen[Entry.Slot] = Moves;
			if (bFirstLook || Entry.OwnerKind != EGolemControllerOwner::Human)
			{
				continue;
			}
			for (int32 Count = Seen.X; Count < Moves.X; ++Count)
			{
				GolemOnboarding::CountIntroAction(Intro, Steps, TEXT("LightAttack"));
			}
			for (int32 Count = Seen.Y; Count < Moves.Y; ++Count)
			{
				GolemOnboarding::CountIntroAction(Intro, Steps, TEXT("HeavyAttack"));
			}
			for (int32 Count = Seen.Z; Count < Moves.Z; ++Count)
			{
				GolemOnboarding::CountIntroAction(Intro, Steps, TEXT("Dodge"));
			}
		}
		// The last step is a Xenon with a one-colour void: it comes when the step does, and counts when it has its colour back.
		if (Intro.StepId == TEXT("RestoreXenon"))
		{
			if (EncounterXenons.IsEmpty())
			{
				SpawnIntroXenon(Onboarding->GetPracticeXenonId(), 20261206);
				Notify(FGolemLine(TEXT("Notice.IntroXenon")));
			}
			else if (IsValid(EncounterXenons[0]) && EncounterXenons[0]->IsRestored())
			{
				GolemOnboarding::CountIntroAction(Intro, Steps, TEXT("RestoreXenon"));
			}
		}
		if (GolemOnboarding::IsXerosDue(Intro, Steps))
		{
			// Xeros: nothing the team does reaches him (his voids are sealed in his definition).
			for (AGolemXenon* Xenon : EncounterXenons)
			{
				if (IsValid(Xenon))
				{
					Xenon->Destroy();
				}
			}
			EncounterXenons.Reset();
			if (SpawnIntroXenon(Onboarding->GetXerosId(), 20261207) != nullptr)
			{
				Intro.bXeros = true;
				Intro.XerosStartServerTime = Now;
				IntroGolemsTaken = 0;
				Notify(FGolemLine(TEXT("Notice.IntroXeros")));
				if (Princess != nullptr)
				{
					Princess->Say(FGolemLine(TEXT("Princess.IntroXeros")));
				}
			}
			else
			{
				// Without him the dream still has to end.
				FinishIntro(Now);
				return;
			}
		}
	}
	else
	{
		// The team is certain to fall between the two times of the definition: before the first nobody
		// goes down for good, after it Xeros takes one Golem after another, the players' last.
		const double Seconds = Now - Intro.XerosStartServerTime;
		const TArray<FGolemRosterEntry>& Roster = GetPartyState()->GetRoster();
		const int32 MustBeTaken = GolemOnboarding::GolemsXerosTakes(Seconds, Onboarding->GetXerosMinSeconds(), Onboarding->GetXerosMaxSeconds(), Roster.Num());
		AGolemXenon* Xeros = EncounterXenons.IsEmpty() ? nullptr : EncounterXenons[0].Get();
		// AI Golems go first, then the humans; within each group from the last slot to the first.
		TArray<AGolemCharacter*> Order;
		for (const bool bHumans : { false, true })
		{
			for (int32 Index = Roster.Num() - 1; Index >= 0; --Index)
			{
				if ((Roster[Index].OwnerKind == EGolemControllerOwner::Human) == bHumans)
				{
					Order.Add(Roster[Index].Golem);
				}
			}
		}
		for (int32 Index = 0; Index < Order.Num(); ++Index)
		{
			UGolemLifeComponent* Life = Order[Index]->GetLifeComponent();
			if (Index < MustBeTaken)
			{
				// Down, and then out: a Golem Xeros has taken cannot be raised again.
				for (int32 Blow = 0; Blow < 2 && !Life->IsDead(); ++Blow)
				{
					UGolemAbilitySystemComponent::ApplyDamage(Xeros, Order[Index], 1000000.0f);
				}
			}
			else if (!Life->IsAlive())
			{
				Life->RestoreToLife(Onboarding->GetProtectHealthFraction());
			}
			else
			{
				Life->EnsureHealthFraction(Onboarding->GetProtectHealthFraction());
			}
		}
		IntroGolemsTaken = MustBeTaken;
		if (MustBeTaken >= Roster.Num())
		{
			FinishIntro(Now);
			return;
		}
	}
	if (Intro.StepIndex != Before.StepIndex || Intro.Done != Before.Done || Intro.bXeros != Before.bXeros)
	{
		GetDreamState()->SetIntro(Intro);
	}
}

void AGolemDreamGameMode::FinishIntro(const double Now)
{
	AGolemDreamGameState* State = GetDreamState();
	FGolemPhaseSnapshot Phase = State->GetPhase();
	if (!GolemPhaseFlow::TryLose(Phase, PhaseRules->GetTuning(), Now).IsSuccess())
	{
		UE_LOG(LogGolemDream, Error, TEXT("The opening dream could not end from phase %d."), static_cast<int32>(State->GetPhase().Phase));
		return;
	}
	CommitPhase(Phase);
	// No Little Princess to pull the team up, no DreamCoin, no district changed: only the mark that it was seen.
	GolemDayActions::AddStoryFlag(Progress, UGolemOnboardingDefinition::IntroFlag);
	Intro = FGolemIntroState();
	State->SetIntro(Intro);
	ClearEncounter();
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (UGolemStatusComponent* Status = Entry.Golem->GetStatusComponent())
		{
			Status->ClearStatuses();
		}
		// It was a dream: everybody wakes whole.
		if (!Entry.Golem->GetLifeComponent()->IsAlive())
		{
			Entry.Golem->GetLifeComponent()->RestoreToLife(1.0f);
		}
	}
	FGolemNightResult Result;
	Result.bValid = true;
	Result.bIntro = true;
	Result.DayNumber = 1;
	State->SetLastResult(Result);
	Notify(FGolemLine(TEXT("Notice.IntroLost")));
	PushProgress();
	SaveAll();
}

void AGolemDreamGameMode::UpdateGuide()
{
	AGolemDreamGameState* State = GetDreamState();
	if (State == nullptr)
	{
		return;
	}
	const EGolemGamePhase Phase = State->GetPhase().Phase;
	const bool bByDay = !State->GetPhase().bIntro && (Phase == EGolemGamePhase::Morning || Phase == EGolemGamePhase::Day);
	const EGolemGuideStep Step = bByDay ? GolemOnboarding::FirstDayStep(Progress, Night.SuggestedDistrict, StoryFlagsOf(Night.SuggestedDistrict))
		: EGolemGuideStep::None;
	if (Step != EGolemGuideStep::None && Step != State->GetGuideStep())
	{
		// A new step: Little Princess turns to its post at once instead of at her next look.
		NextDayPointTime = 0.0;
	}
	State->SetGuideStep(Step);
}

TArray<FName> AGolemDreamGameMode::StoryFlagsOf(const FName DistrictId) const
{
	TArray<FName> Flags;
	for (TActorIterator<AGolemWorldPoint> It(GetWorld()); It; ++It)
	{
		if (It->GetKind() == EGolemWorldPointKind::StoryNpc && It->GetDistrictId() == DistrictId && !It->GetPointId().IsNone())
		{
			Flags.Add(It->GetPointId());
		}
	}
	return Flags;
}

AGolemWorldPoint* AGolemDreamGameMode::FindGuidePoint(const EGolemGuideStep Step) const
{
	const EGolemWorldPointKind Kind = Step == EGolemGuideStep::Investigate ? EGolemWorldPointKind::CluePoint
		: Step == EGolemGuideStep::Talk ? EGolemWorldPointKind::StoryNpc : EGolemWorldPointKind::DreamGate;
	return Step == EGolemGuideStep::None ? nullptr : AGolemWorldPoint::FindByKind(GetWorld(), Kind, Night.SuggestedDistrict);
}

FGolemResult AGolemDreamGameMode::StartConversation(const FPrimaryAssetId& ConversationId, const FName TalkFlag)
{
	AGolemDreamGameState* State = GetDreamState();
	FGolemResult Result;
	UGolemConversationDefinition* Conversation = State != nullptr ? GolemResolve<UGolemConversationDefinition>(ConversationId, Result) : nullptr;
	if (Conversation == nullptr)
	{
		return FGolemResult::Failure(EGolemError::NotFound, TEXT("Conversation"), FText::GetEmpty());
	}
	Result = State->GetDialogue()->StartConversation(Conversation);
	if (Result.IsSuccess())
	{
		PendingTalkFlag = TalkFlag;
	}
	return Result;
}

FGolemResult AGolemDreamGameMode::RequestAdvanceDialogue(APlayerController* Player, const int64 ExpectedRevision, const FName ChoiceId)
{
	AGolemDreamGameState* State = GetDreamState();
	if (!HasAuthority() || State == nullptr || !IsValid(Player))
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("Dialogue"), FText::GetEmpty());
	}
	if (!Player->IsLocalController())
	{
		// DEV_SPEC section 16: the host moves a shared scene on; a guest reads along.
		return FGolemResult::Failure(EGolemError::NotOwned, TEXT("DialogueHost"), FText::GetEmpty());
	}
	bool bFinished = false;
	const FGolemResult Result = State->GetDialogue()->AdvanceConversation(true, ExpectedRevision, ChoiceId, bFinished);
	if (!Result.IsSuccess() || !bFinished)
	{
		return Result.IsSuccess() ? Result : FGolemResult::Failure(Result.Error, TEXT("DialogueStep"), FText::GetEmpty());
	}
	const FName TalkFlag = PendingTalkFlag;
	PendingTalkFlag = NAME_None;
	if (!TalkFlag.IsNone() && State->GetPhase().Phase == EGolemGamePhase::Day && GolemDayActions::TryTalk(Progress, TalkFlag).IsSuccess())
	{
		// Heard to the end: the hour is spent and the piece of story is the team's.
		Notify(FGolemLine(TEXT("Notice.Talk"), { FGolemLine::Ref(FName(*(FString(TEXT("Story.")) + TalkFlag.ToString()))) }));
		PushProgress();
		SaveAll();
	}
	return FGolemResult::Success();
}

void AGolemDreamGameMode::StepEncounter(const double Now)
{
	AGolemDreamGameState* State = GetDreamState();
	const EGolemGamePhase Phase = State->GetPhase().Phase;
	int32 Standing = 0;
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		Standing += Entry.Golem->GetLifeComponent()->IsAlive() ? 1 : 0;
	}
	bool bAllRestored = !EncounterXenons.IsEmpty();
	for (const AGolemXenon* Xenon : EncounterXenons)
	{
		bAllRestored &= IsValid(Xenon) && Xenon->IsRestored();
	}
	if (Standing == 0 && !bAllRestored)
	{
		HandlePartyDown(Now);
		return;
	}
	StepCompanionBooks(Now);
	if (!bAllRestored)
	{
		return;
	}
	if (Phase == EGolemGamePhase::Guardian)
	{
		Progress.NightEarnings.bGuardianDefeated = true;
		FinishNight(true, false, Now);
		return;
	}
	if (EncounterClearTime < 0.0)
	{
		// Every Xenon of the arena has its colour back: the barrier opens and the arena is paid and saved.
		EncounterClearTime = Now;
		if (IsValid(EncounterVolume))
		{
			EncounterVolume->SetSealed(false);
		}
		if (Princess != nullptr)
		{
			Princess->SetEncounterActive(false);
		}
		++Progress.NightEarnings.ArenasCleared;
		Notify(FGolemLine(TEXT("Notice.ArenaCleared"), { FGolemLine::Number(Progress.NightEarnings.ArenasCleared),
			FGolemLine::Number(PhaseRules->GetTuning().ArenaCount) }));
		PushProgress();
		SaveAll();
		return;
	}
	if (Now - EncounterClearTime >= PhaseRules->GetTuning().ArenaExitSeconds && AdvancePhase(Now))
	{
		if (State->GetPhase().Phase == EGolemGamePhase::Arena)
		{
			SetupArena(State->GetPhase().ArenaIndex, Now);
		}
		else
		{
			SetupRestPoint(Now);
		}
	}
}

void AGolemDreamGameMode::FinishNight(const bool bWon, const bool bInterrupted, const double Now)
{
	AGolemDreamGameState* State = GetDreamState();
	if (!bInterrupted)
	{
		FGolemPhaseSnapshot Phase = State->GetPhase();
		const FGolemResult Result = bWon ? GolemPhaseFlow::TryAdvance(Phase, PhaseRules->GetTuning(), Now)
			: GolemPhaseFlow::TryLose(Phase, PhaseRules->GetTuning(), Now);
		if (!Result.IsSuccess() || Phase.Phase != EGolemGamePhase::Wake)
		{
			UE_LOG(LogGolemDream, Error, TEXT("The night could not end from phase %d."), static_cast<int32>(State->GetPhase().Phase));
			return;
		}
		CommitPhase(Phase);
	}
	const FGolemNightEarnings Earnings = Progress.NightEarnings;
	FGolemNightResult Result;
	Result.bValid = true;
	Result.DayNumber = Progress.DayNumber;
	Result.bWon = bWon;
	Result.bInterrupted = bInterrupted;
	Result.ArenasCleared = Earnings.ArenasCleared;
	Result.ArenaCount = PhaseRules->GetTuning().ArenaCount;
	Result.DistrictId = Earnings.DistrictId;
	Result.CoinsPerGolem = GolemEconomyRules::NightCoinsPerGolem(Economy->GetCoinSources(), Earnings.bGatePassed, Earnings.ArenasCleared,
		Earnings.bGuardianDefeated, Earnings.Difficulty);
	// DreamCoin is counted per Golem; an AI Golem's share goes to the host.
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (UGolemProfileComponent* Profile = ProfileForSlot(Entry.Slot))
		{
			Profile->Earn(Result.CoinsPerGolem, TEXT("NightReward"));
		}
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		// A guest who left tonight, was paid for it elsewhere and came back gets only the rest.
		AGolemDreamPlayerState* PlayerState = It->IsValid() ? (*It)->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
		if (PlayerState != nullptr && PlayerState->GetNightCoinsPaidElsewhere() > 0)
		{
			PlayerState->GetProfile()->TrySpend(FMath::Min(PlayerState->GetNightCoinsPaidElsewhere(), PlayerState->GetProfile()->GetDreamCoin()),
				TEXT("NightPaidElsewhere"));
			PlayerState->SetNightCoinsPaidElsewhere(0);
		}
	}
	NightLeavers.Reset();
	FGolemNightChange Change;
	if (GolemWorldRules::ApplyNightResult(Progress, Earnings.DistrictId, bWon, Earnings.Difficulty, WorldRules->GetDistrictOrder(), Change).IsSuccess())
	{
		Result.StateBefore = Change.Before;
		Result.StateAfter = Change.After;
		Result.UnlockedDistrict = Change.UnlockedDistrict;
		Result.bFirstWin = Change.bFirstWin;
	}
	const FGolemGuardianPlan* Plan = Progress.FindGuardian(Earnings.DistrictId);
	Result.bGuardianMet = bGuardianMetTonight && Plan != nullptr;
	if (Plan != nullptr)
	{
		Result.Guardian = *Plan;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AGolemDreamPlayerState* PlayerState = It->IsValid() ? (*It)->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
		if (PlayerState == nullptr)
		{
			continue;
		}
		if (Result.bGuardianMet)
		{
			PlayerState->RecordGuardian(*Plan, Progress.GetCluesKnown(Earnings.DistrictId), bWon);
		}
		if (Change.bFirstWin)
		{
			// Unlock conditions later tarot cards and books name in their rows.
			PlayerState->GetProfile()->UnlockTarot(FName(*FString::Printf(TEXT("FirstWin_%s"), *Earnings.DistrictId.ToString())));
		}
		// The first-win reward is the player's, in whoever's world they win it, once for a district and difficulty.
		// The dream stone itself arrives with the content milestone; the claim is recorded already.
		PlayerState->SetStoneRewardLastNight(bWon && !bInterrupted && PlayerState->IsProfileReady()
			&& GolemSaveRules::TryClaimStoneReward(PlayerState->GetMutableSaveData(), Earnings.DistrictId, Earnings.Difficulty));
	}
	// Waking takes everything of the dream: Xenons, barriers, books, cards.
	ClearEncounter();
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (AGolemDreamCharacter* Golem = Cast<AGolemDreamCharacter>(Entry.Golem))
		{
			Golem->GetKit()->ClearForWake();
		}
		if (UGolemStatusComponent* Status = Entry.Golem->GetStatusComponent())
		{
			Status->ClearStatuses();
		}
	}
	// However it ended, the first night after the opening dream is behind the team now.
	if (GolemDayActions::HasStoryFlag(Progress, UGolemOnboardingDefinition::FirstDayFlag))
	{
		GolemDayActions::AddStoryFlag(Progress, UGolemOnboardingDefinition::FirstNightFlag);
	}
	bFirstNightTonight = false;
	Progress.bNightInProgress = false;
	Progress.NightEarnings = FGolemNightEarnings();
	// The day is over once its night is: a game closed on the result screen opens on the next morning,
	// with a new guardian, instead of on the same day again.
	Progress.bDayOver = true;
	bGuardianMetTonight = false;
	State->SetLastResult(Result);
	ApplyDistrictColours();
	Notify(FGolemLine(bInterrupted ? TEXT("Notice.WakeInterrupted") : bWon ? TEXT("Notice.WakeWon") : TEXT("Notice.WakeLost")));
	PushProgress();
	SaveAll();
}

void AGolemDreamGameMode::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetWorld() != nullptr)
	{
		StepFlow(GetWorld()->GetTimeSeconds());
	}
}

void AGolemDreamGameMode::StepFlow(const double Now)
{
	AGolemDreamGameState* State = GetDreamState();
	if (!bDreamReady || !bSessionStarted || State == nullptr || GetPartyState() == nullptr)
	{
		return;
	}
	const FGolemPhaseSnapshot& Phase = State->GetPhase();
	const bool bTimerDone = Phase.PhaseEndServerTime > 0.0 && Now >= Phase.PhaseEndServerTime;
	switch (Phase.Phase)
	{
	case EGolemGamePhase::Morning:
	{
		const AGolemWorldPoint* Wake = AGolemWorldPoint::FindByKind(GetWorld(), EGolemWorldPointKind::WakePoint);
		if (bTimerDone || (Wake != nullptr && IsAnyHumanBeyond(Wake->GetActorLocation(), WorldRules->GetWakeLeaveDistance())))
		{
			AdvancePhase(Now);
			Notify(FGolemLine(TEXT("Notice.Day")));
		}
		break;
	}
	case EGolemGamePhase::Day:
		if (Progress.HoursLeft <= 0)
		{
			// The hours are used up: the dream of the suggested district is next.
			BeginDreamGate(Night.SuggestedDistrict, Now);
		}
		else
		{
			StepDayGuide(Now);
		}
		break;
	case EGolemGamePhase::DreamGate:
	{
		const AGolemWorldPoint* Gate = AGolemWorldPoint::FindByKind(GetWorld(), EGolemWorldPointKind::DreamGate, Night.DistrictId);
		// Little Princess needs everybody in the circle; whoever is late when the time is up is taken along.
		if (bTimerDone || AreAllHumansWithin(Gate))
		{
			EnterDreamHall(Now);
		}
		break;
	}
	case EGolemGamePhase::Arena:
	case EGolemGamePhase::Guardian:
		if (Phase.bIntro)
		{
			StepIntro(Now);
		}
		else
		{
			StepEncounter(Now);
		}
		break;
	case EGolemGamePhase::Wake:
		if (bTimerDone && AdvancePhase(Now))
		{
			BeginMorning(Now);
		}
		break;
	default:
		break;
	}
}

FGolemResult AGolemDreamGameMode::InteractDay(APlayerController* Player, AGolemWorldPoint* Point, const double Now)
{
	const FName DistrictId = Point->GetDistrictId();
	const EGolemGuideStep Guide = GetDreamState()->GetGuideStep();
	if (Guide != EGolemGuideStep::None)
	{
		// The guided first day (DEV_SPEC section 16): one clue, one talk, then the gate, in that order.
		const EGolemWorldPointKind Wanted = Guide == EGolemGuideStep::Investigate ? EGolemWorldPointKind::CluePoint
			: Guide == EGolemGuideStep::Talk ? EGolemWorldPointKind::StoryNpc : EGolemWorldPointKind::DreamGate;
		if (Point->GetKind() != Wanted)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, Guide == EGolemGuideStep::Investigate ? TEXT("GuideInvestigate")
				: Guide == EGolemGuideStep::Talk ? TEXT("GuideTalk") : TEXT("GuideGate"), FText::GetEmpty());
		}
	}
	switch (Point->GetKind())
	{
	case EGolemWorldPointKind::CluePoint:
	{
		EGolemCluePart Part = EGolemCluePart::ColorSet;
		const FGolemResult Result = GolemDayActions::TryInvestigate(Progress, DistrictId, Part);
		if (!Result.IsSuccess())
		{
			return Result;
		}
		const FGolemGuardianWords Words = GolemDreamText::GuardianArgs(*Progress.FindGuardian(DistrictId));
		Notify(Part == EGolemCluePart::ColorSet ? FGolemLine(TEXT("Notice.ClueColors"), { Words.Colors })
			: Part == EGolemCluePart::WeakLayout ? FGolemLine(TEXT("Notice.ClueLayout"), { Words.WeakLayout })
				: FGolemLine(TEXT("Notice.ClueMoves"), { Words.Moves }));
		break;
	}
	case EGolemWorldPointKind::Forge:
	{
		const UGolemDistrictDefinition* District = FindDistrict(DistrictId);
		const FGolemDistrictProgress* State = Progress.FindDistrict(DistrictId);
		UGolemProfileComponent* Profile = ProfileOf(Player);
		const int32 Slot = GetPartyState()->GetControlledSlot(Player);
		if (District == nullptr || State == nullptr || Profile == nullptr || Slot == INDEX_NONE)
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("Forge"), FText::GetEmpty());
		}
		const AGolemDreamPlayerState* Payer = Player->GetPlayerState<AGolemDreamPlayerState>();
		if (Payer == nullptr || !Payer->IsProfileReady())
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ProfileNotReady"), FText::GetEmpty());
		}
		// The forge's own day function decides what a faded district does to it; the data shape is there,
		// the functions themselves are an open design point (DEV_SPEC section 18, point 1).
		const bool bForgeFunction = District->GetDayFunction().DayFunction == FName(TEXT("Forge"));
		FGolemResult Result = GolemDayActions::CanUseForge(Progress, DistrictId, !bForgeFunction || District->GetDayFunction().bOpenWhenCritical);
		if (!Result.IsSuccess())
		{
			return Result;
		}
		const float PriceScale = bForgeFunction && State->State == EGolemDistrictState::Weakened
			? District->GetDayFunction().WeakenedPriceScale : 1.0f;
		Result = Profile->TryUpgradeWeapon(Slot, Economy->GetWeaponTiers(), District->GetForgeMaxTier(), PriceScale);
		if (!Result.IsSuccess())
		{
			return Result;
		}
		GolemDayActions::TrySpendHour(Progress);
		ApplyWeaponStats();
		Notify(FGolemLine(TEXT("Notice.Forge"), { FGolemLine::Number(Profile->GetProfile().GetWeaponTier(Slot)) }));
		break;
	}
	case EGolemWorldPointKind::StoryNpc:
	{
		const FGolemResult CanTalk = GolemDayActions::CanTalk(Progress, Point->GetPointId());
		if (!CanTalk.IsSuccess())
		{
			return CanTalk;
		}
		// A talk is a short conversation everybody reads; its hour is spent when it has been heard to the end.
		if (StartConversation(FPrimaryAssetId(TEXT("GolemConversation"), Point->GetPointId()), Point->GetPointId()).IsSuccess())
		{
			return FGolemResult::Success();
		}
		// A Golem without a written conversation tells its piece in one line, as before.
		const FGolemResult Result = GolemDayActions::TryTalk(Progress, Point->GetPointId());
		if (!Result.IsSuccess())
		{
			return Result;
		}
		Notify(FGolemLine(TEXT("Notice.Talk"), { FGolemLine::Ref(FName(*(FString(TEXT("Story.")) + Point->GetPointId().ToString()))) }));
		break;
	}
	case EGolemWorldPointKind::DreamGate:
		if (!Player->IsLocalController())
		{
			return FGolemResult::Failure(EGolemError::NotOwned, TEXT("GateHost"), FText::GetEmpty());
		}
		return BeginDreamGate(DistrictId, Now);
	default:
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("DayPoint"), FText::GetEmpty());
	}
	PushProgress();
	SaveAll();
	return FGolemResult::Success();
}

FGolemResult AGolemDreamGameMode::TryInteract(APlayerController* Player)
{
	AGolemDreamGameState* State = GetDreamState();
	const AGolemDreamCharacter* Golem = DreamGolemOf(Player);
	if (!HasAuthority() || !bDreamReady || State == nullptr || Golem == nullptr || !Golem->GetLifeComponent()->IsAlive())
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("DreamInteract"), FText::GetEmpty());
	}
	AGolemWorldPoint* Point = AGolemWorldPoint::FindInRange(GetWorld(), Golem->GetActorLocation());
	if (Point == nullptr)
	{
		return FGolemResult::Failure(EGolemError::OutOfRange, TEXT("DreamNothingHere"), FText::GetEmpty());
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const EGolemGamePhase Phase = State->GetPhase().Phase;
	if (State->GetDialogue()->GetSnapshot().bActive)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("DialogueOpen"), FText::GetEmpty());
	}
	if (Phase == EGolemGamePhase::Day)
	{
		return InteractDay(Player, Point, Now);
	}
	if (Point->GetKind() == EGolemWorldPointKind::ReadyGate && (Phase == EGolemGamePhase::DreamHall || Phase == EGolemGamePhase::RestPoint))
	{
		if (!Player->IsLocalController())
		{
			return FGolemResult::Failure(EGolemError::NotOwned, TEXT("ReadyHost"), FText::GetEmpty());
		}
		if (Phase == EGolemGamePhase::RestPoint)
		{
			return SetupGuardian(Now);
		}
		if (!AdvancePhase(Now))
		{
			return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ReadyPhase"), FText::GetEmpty());
		}
		SetupArena(State->GetPhase().ArenaIndex, Now);
		return FGolemResult::Success();
	}
	if (Point->GetKind() == EGolemWorldPointKind::WitchShop && (Phase == EGolemGamePhase::DreamHall || Phase == EGolemGamePhase::RestPoint))
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ShopKeys"), FText::GetEmpty());
	}
	return FGolemResult::Failure(EGolemError::InvalidState, TEXT("DreamInteractPhase"), FText::GetEmpty());
}

FGolemResult AGolemDreamGameMode::TryRestartDrill(APlayerController* Player)
{
	return FGolemResult::Failure(EGolemError::InvalidState, TEXT("DreamRestart"), FText::GetEmpty());
}

FGolemResult AGolemDreamGameMode::RequestBuyBook(APlayerController* Player, const int32 OfferIndex)
{
	AGolemDreamGameState* State = GetDreamState();
	AGolemDreamCharacter* Golem = DreamGolemOf(Player);
	UGolemProfileComponent* Profile = ProfileOf(Player);
	if (!HasAuthority() || !bDreamReady || State == nullptr || Golem == nullptr || Profile == nullptr)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("BuyBook"), FText::GetEmpty());
	}
	const AGolemDreamPlayerState* Payer = Player->GetPlayerState<AGolemDreamPlayerState>();
	if (Payer == nullptr || !Payer->IsProfileReady())
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ProfileNotReady"), FText::GetEmpty());
	}
	const EGolemGamePhase Phase = State->GetPhase().Phase;
	if (Phase != EGolemGamePhase::DreamHall && Phase != EGolemGamePhase::RestPoint)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("BuyBookPhase"), FText::GetEmpty());
	}
	// The Golem that buys stands at the shelf. A player who plays alone goes from Golem to Golem to buy
	// (DEV_SPEC section 15), so for them it is enough that one Golem of the team stands there.
	bool bAtShelf = false;
	for (const FGolemRosterEntry& Entry : GetPartyState()->GetRoster())
	{
		if (Entry.Golem == Golem || GetPartyState()->GetHumanCount() == 1)
		{
			const AGolemWorldPoint* Point = AGolemWorldPoint::FindInRange(GetWorld(), Entry.Golem->GetActorLocation());
			bAtShelf |= Point != nullptr && Point->GetKind() == EGolemWorldPointKind::WitchShop;
		}
	}
	if (!bAtShelf)
	{
		return FGolemResult::Failure(EGolemError::OutOfRange, TEXT("BuyBookRange"), FText::GetEmpty());
	}
	// The player pays, also for the book of an AI Golem they have switched to.
	return Golem->GetKit()->TryBuyOffer(OfferIndex, Profile);
}

FGolemResult AGolemDreamGameMode::RequestUseBook(APlayerController* Player, const int32 BagSlot)
{
	AGolemDreamGameState* State = GetDreamState();
	AGolemDreamCharacter* Golem = DreamGolemOf(Player);
	if (!HasAuthority() || !bDreamReady || State == nullptr || Golem == nullptr)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("UseBook"), FText::GetEmpty());
	}
	return Golem->GetKit()->TryUseBook(BagSlot);
}

FGolemResult AGolemDreamGameMode::RequestActivateCard(APlayerController* Player, const int32 HoldSlot)
{
	AGolemDreamGameState* State = GetDreamState();
	AGolemDreamCharacter* Golem = DreamGolemOf(Player);
	if (!HasAuthority() || !bDreamReady || State == nullptr || Golem == nullptr)
	{
		return FGolemResult::Failure(EGolemError::InvalidState, TEXT("ActivateCard"), FText::GetEmpty());
	}
	return Golem->GetKit()->TryActivateCard(HoldSlot);
}
