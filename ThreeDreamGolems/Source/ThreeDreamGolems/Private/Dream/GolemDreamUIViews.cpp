#include "Dream/GolemDreamUIViews.h"

#include "Assets/GolemAssetManager.h"
#include "Attributes/GolemAttributeSet.h"
#include "Components/GolemCombatComponent.h"
#include "Components/GolemDreamKitComponent.h"
#include "Components/GolemLifeComponent.h"
#include "Components/GolemProfileComponent.h"
#include "Definitions/GolemConversationDefinition.h"
#include "Definitions/GolemDistrictDefinition.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Definitions/GolemHeroDefinition.h"
#include "Dream/GolemDreamState.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Party/GolemPartyState.h"
#include "Princess/GolemLittlePrincess.h"
#include "Runtime/GolemDialogueComponent.h"
#include "Sites/GolemWorldPoint.h"
#include "Text/GolemText.h"
#include "UObject/UObjectIterator.h"
#include "Voids/GolemColorVoidComponent.h"
#include "Voids/GolemVoidHostComponent.h"

namespace
{
	/** Seconds a notice, a line of Little Princess or a refusal stays on the screen. */
	constexpr double GolemHudLineSeconds = 8.0;

	const TCHAR* GolemBookKeys[] = { TEXT("F1"), TEXT("F2"), TEXT("F3"), TEXT("F4") };
	const TCHAR* GolemCardKeys[] = { TEXT("F5"), TEXT("F6"), TEXT("F7") };

	template <typename DefinitionType>
	const DefinitionType* GolemUIDefinition(const FPrimaryAssetId& Id)
	{
		UGolemAssetManager* Manager = UGolemAssetManager::GetGolemAssetManager();
		UGolemDefinition* Definition = nullptr;
		return Manager != nullptr && Manager->ResolveDefinition(Id, DefinitionType::StaticClass(), Definition).IsSuccess()
			? Cast<DefinitionType>(Definition) : nullptr;
	}

	FName GolemHeroIdOf(const AGolemCharacter* Golem)
	{
		return Golem != nullptr ? Golem->GetHeroDefinitionId().PrimaryAssetName : NAME_None;
	}

	FString GolemPhaseKey(const EGolemGamePhase Phase)
	{
		return FString(TEXT("Phase.")) + StaticEnum<EGolemGamePhase>()->GetNameStringByValue(static_cast<int64>(Phase));
	}
}

bool GolemDreamUI::MakeContext(const APlayerController* Player, FGolemDreamUIContext& OutContext)
{
	OutContext = FGolemDreamUIContext();
	const UWorld* World = IsValid(Player) ? Player->GetWorld() : nullptr;
	OutContext.Player = Player;
	OutContext.State = World != nullptr ? World->GetGameState<AGolemDreamGameState>() : nullptr;
	OutContext.PlayerState = Player != nullptr ? Player->GetPlayerState<AGolemDreamPlayerState>() : nullptr;
	OutContext.Golem = Player != nullptr ? Cast<AGolemDreamCharacter>(Player->GetPawn()) : nullptr;
	OutContext.Economy = GolemUIDefinition<UGolemEconomyDefinition>(FPrimaryAssetId(TEXT("GolemEconomy"), TEXT("Default")));
	if (OutContext.State == nullptr || OutContext.PlayerState == nullptr || OutContext.Golem == nullptr || OutContext.Economy == nullptr)
	{
		return false;
	}
	OutContext.HostNow = OutContext.State->GetServerWorldTimeSeconds();
	const AGolemPartyState* Party = OutContext.State->GetPartyState();
	OutContext.Slot = Party != nullptr ? Party->GetControlledSlot(Player) : INDEX_NONE;
	OutContext.bHost = World->GetNetMode() != NM_Client;
	OutContext.bSolo = Party != nullptr && Party->GetHumanCount() == 1;
	OutContext.Point = AGolemWorldPoint::FindInRange(World, OutContext.Golem->GetActorLocation());
	OutContext.bAtShelf = OutContext.Point != nullptr && OutContext.Point->GetKind() == EGolemWorldPointKind::WitchShop;
	if (!OutContext.bAtShelf && OutContext.bSolo && Party != nullptr)
	{
		for (const FGolemRosterEntry& Entry : Party->GetRoster())
		{
			const AGolemWorldPoint* Near = Entry.Golem != nullptr ? AGolemWorldPoint::FindInRange(World, Entry.Golem->GetActorLocation()) : nullptr;
			OutContext.bAtShelf |= Near != nullptr && Near->GetKind() == EGolemWorldPointKind::WitchShop;
		}
	}
	return true;
}

FText GolemDreamUI::Banner(const FGolemPhaseSnapshot& Phase, const double HostNow)
{
	if (Phase.bIntro && Phase.Phase != EGolemGamePhase::Wake)
	{
		// The opening dream is no day and no arena of the loop.
		return GolemText::Get(TEXT("Hud.BannerIntro"));
	}
	const FString Day = FString::FromInt(Phase.DayNumber);
	const FString Name = Phase.Phase == EGolemGamePhase::Arena
		? GolemText::Format(TEXT("Hud.Arena"), { FString::FromInt(Phase.ArenaIndex + 1) }).ToString()
		: GolemText::GetString(FName(*GolemPhaseKey(Phase.Phase)));
	if (Phase.PhaseEndServerTime > 0.0)
	{
		return GolemText::Format(TEXT("Hud.BannerTimed"), { Day, Name,
			FString::FromInt(FMath::Max(0, FMath::CeilToInt(Phase.PhaseEndServerTime - HostNow))) });
	}
	return GolemText::Format(TEXT("Hud.Banner"), { Day, Name });
}

FText GolemDreamUI::Objective(const FGolemDreamUIContext& Context)
{
	const EGolemGamePhase Phase = Context.State->GetPhase().Phase;
	const FGolemIntroState& Intro = Context.State->GetIntro();
	if (Intro.bActive)
	{
		// The opening dream says what to try next, with the count; once Xeros is there, only that.
		return Intro.bXeros ? GolemText::Get(TEXT("Intro.Xeros"))
			: GolemText::Format(FName(*(FString(TEXT("Intro.Step.")) + Intro.StepId.ToString())), { FString::FromInt(Intro.Done), FString::FromInt(Intro.Required) });
	}
	if (Context.State->GetGuideStep() != EGolemGuideStep::None && (Phase == EGolemGamePhase::Morning || Phase == EGolemGamePhase::Day))
	{
		// The guided first day names its one next step.
		const EGolemGuideStep Guide = Context.State->GetGuideStep();
		return GolemText::Get(Guide == EGolemGuideStep::Investigate ? TEXT("Guide.Investigate") : Guide == EGolemGuideStep::Talk ? TEXT("Guide.Talk") : TEXT("Guide.Gate"));
	}
	if (Phase == EGolemGamePhase::Arena)
	{
		// Progress is read from the voids, never from a health bar of the Xenon.
		int32 Total = 0;
		int32 Restored = 0;
		for (TObjectIterator<UGolemVoidHostComponent> It; It; ++It)
		{
			if (IsValid(*It) && It->GetWorld() == Context.Player->GetWorld() && It->GetTotalFills() > 0)
			{
				++Total;
				Restored += It->IsRestored() ? 1 : 0;
			}
		}
		return GolemText::Format(TEXT("Hud.Objective.Arena"), { FString::FromInt(Restored), FString::FromInt(Total) });
	}
	return GolemText::Get(FName(*(FString(TEXT("Hud.Objective.")) + StaticEnum<EGolemGamePhase>()->GetNameStringByValue(static_cast<int64>(Phase)))));
}

FText GolemDreamUI::PointPrompt(const FGolemDreamUIContext& Context)
{
	if (Context.Point == nullptr || !Context.Golem->GetLifeComponent()->IsAlive())
	{
		return FText::GetEmpty();
	}
	const EGolemGamePhase Phase = Context.State->GetPhase().Phase;
	const bool bDreamPlace = Phase == EGolemGamePhase::DreamHall || Phase == EGolemGamePhase::RestPoint;
	const EGolemGuideStep Guide = Context.State->GetGuideStep();
	if (Phase == EGolemGamePhase::Day && Guide != EGolemGuideStep::None)
	{
		// On the guided first day a post that is not the next step says what comes first, as the host would.
		const EGolemWorldPointKind Wanted = Guide == EGolemGuideStep::Investigate ? EGolemWorldPointKind::CluePoint
			: Guide == EGolemGuideStep::Talk ? EGolemWorldPointKind::StoryNpc : EGolemWorldPointKind::DreamGate;
		const EGolemWorldPointKind Kind = Context.Point->GetKind();
		const bool bDayPost = Kind == EGolemWorldPointKind::CluePoint || Kind == EGolemWorldPointKind::Forge
			|| Kind == EGolemWorldPointKind::StoryNpc || Kind == EGolemWorldPointKind::DreamGate;
		if (bDayPost && Kind != Wanted)
		{
			return GolemText::Get(Guide == EGolemGuideStep::Investigate ? TEXT("Result.GuideInvestigate")
				: Guide == EGolemGuideStep::Talk ? TEXT("Result.GuideTalk") : TEXT("Result.GuideGate"));
		}
	}
	switch (Context.Point->GetKind())
	{
	case EGolemWorldPointKind::CluePoint:
		return Phase == EGolemGamePhase::Day ? GolemText::Get(TEXT("Hud.Prompt.Clue")) : FText::GetEmpty();
	case EGolemWorldPointKind::Forge:
		return Phase == EGolemGamePhase::Day ? GolemText::Get(TEXT("Hud.Prompt.Forge")) : FText::GetEmpty();
	case EGolemWorldPointKind::StoryNpc:
		return Phase == EGolemGamePhase::Day ? GolemText::Get(TEXT("Hud.Prompt.Talk")) : FText::GetEmpty();
	case EGolemWorldPointKind::DreamGate:
		return Phase != EGolemGamePhase::Day ? FText::GetEmpty()
			: GolemText::Get(Context.bHost ? TEXT("Hud.Prompt.Gate") : TEXT("Hud.Prompt.GateGuest"));
	case EGolemWorldPointKind::WitchShop:
		return bDreamPlace ? GolemText::Get(TEXT("Hud.Prompt.Shop")) : FText::GetEmpty();
	case EGolemWorldPointKind::ReadyGate:
		return !bDreamPlace ? FText::GetEmpty() : GolemText::Get(Context.bHost ? TEXT("Hud.Prompt.Ready") : TEXT("Hud.Prompt.ReadyGuest"));
	default:
		return FText::GetEmpty();
	}
}

FGolemHudView GolemDreamUI::BuildHud(const FGolemDreamUIContext& Context, const int32 SelectedItem, const FGolemResult& Refusal,
	const double RefusalAge)
{
	FGolemHudView View;
	const FGolemPhaseSnapshot& Phase = Context.State->GetPhase();
	View.Banner = Banner(Phase, Context.HostNow);
	View.Objective = Objective(Context);
	View.Prompt = PointPrompt(Context);
	if (!Context.State->GetNoticeLine().IsEmpty() && Context.HostNow - Context.State->GetNoticeServerTime() < GolemHudLineSeconds)
	{
		View.Notice = Context.State->GetNotice();
	}
	const AGolemLittlePrincess* Princess = Context.State->GetPrincess();
	if (Princess != nullptr && !Princess->GetLineData().IsEmpty() && Context.HostNow - Princess->GetLineServerTime() < GolemHudLineSeconds)
	{
		View.PrincessLine = GolemText::Format(TEXT("Hud.Princess"), { Princess->GetLine().ToString() });
	}
	if (!Refusal.IsSuccess() && RefusalAge < GolemHudLineSeconds)
	{
		View.Feedback = GolemText::ForResult(Refusal);
	}

	if (const AGolemPartyState* Party = Context.State->GetPartyState())
	{
		for (const FGolemRosterEntry& Entry : Party->GetRoster())
		{
			const AGolemCharacter* Golem = Entry.Golem;
			if (Golem == nullptr || Golem->GetLifeComponent() == nullptr)
			{
				continue;
			}
			FGolemHudGolem& Row = View.Party.AddDefaulted_GetRef();
			Row.Name = GolemScreens::HeroName(GolemHeroIdOf(Golem));
			Row.Color = Golem->GetHeroDefinition() != nullptr ? Golem->GetHeroDefinition()->GetBodyColor() : FLinearColor::White;
			const UGolemAttributeSet* Attributes = Golem->GetGolemAttributeSet();
			Row.HealthFraction = Attributes != nullptr ? Attributes->GetHealth() / FMath::Max(Attributes->GetMaxHealth(), 1.0f) : 0.0f;
			Row.bOwn = Golem == Context.Golem;
			const UGolemLifeComponent* Life = Golem->GetLifeComponent();
			if (Life->IsDowned())
			{
				Row.State = GolemText::Format(TEXT("Hud.State.Down"),
					{ FString::FromInt(FMath::Max(0, FMath::CeilToInt(Life->GetBleedoutEndServerTime() - Context.HostNow))) });
			}
			else if (Life->IsDead())
			{
				Row.State = GolemText::Get(TEXT("Hud.State.Rest"));
			}
		}
	}

	View.bNight = GolemPhaseFlow::IsNightInProgress(Phase.Phase);
	const UGolemDreamKitComponent* Kit = Context.Golem->GetKit();
	if (View.bNight && Kit != nullptr)
	{
		const int32 BagSize = FMath::Min(Context.Economy->GetBookRules().BagSize, BookSlots);
		for (int32 Index = 0; Index < BagSize; ++Index)
		{
			FGolemHudSlot& Slot = View.Books.AddDefaulted_GetRef();
			Slot.Key = FText::FromString(GolemBookKeys[Index]);
			Slot.bSelected = SelectedItem == Index;
			if (Kit->GetBooks().IsValidIndex(Index))
			{
				Slot.Label = GolemScreens::BookName(Kit->GetBooks()[Index]);
			}
		}
		for (int32 Index = 0; Index < CardSlots; ++Index)
		{
			FGolemHudSlot& Slot = View.Cards.AddDefaulted_GetRef();
			Slot.Key = FText::FromString(GolemCardKeys[Index]);
			Slot.bSelected = SelectedItem == BookSlots + Index;
			if (Kit->GetCards().IsValidIndex(Index))
			{
				Slot.Label = GolemScreens::TarotName(Kit->GetCards()[Index]);
			}
		}
		if (!Kit->GetActiveCard().IsNone())
		{
			// The card that is turned up left its slot; it is shown as an extra, running entry.
			FGolemHudSlot& Active = View.Cards.AddDefaulted_GetRef();
			Active.Label = GolemScreens::TarotName(Kit->GetActiveCard());
			Active.bActive = true;
			Active.SecondsLeft = static_cast<float>(FMath::Max(0.0, Kit->GetActiveCardEndServerTime() - Context.HostNow));
		}
	}
	if (const UGolemCombatComponent* Combat = Context.Golem->GetCombatComponent())
	{
		View.DodgeSecondsLeft = Combat->GetDodgeCooldownRemaining(Context.HostNow);
		View.ClassMoveSecondsLeft = Combat->GetClassMoveCooldownRemaining(Context.HostNow);
		const EGolemClassMove Move = Combat->GetHeroMoves().ClassMove;
		View.ClassMoveName = GolemText::Get(Move == EGolemClassMove::BackflipShot ? TEXT("Move.Class.BackflipShot")
			: Move == EGolemClassMove::Barrier ? TEXT("Move.Class.Barrier") : TEXT("Move.Class.Guard"));
	}
	View.bShowHours = Phase.Phase == EGolemGamePhase::Morning || Phase.Phase == EGolemGamePhase::Day;
	View.HoursLeft = Context.State->GetWorldProgress().HoursLeft;
	View.HoursPerDay = Context.State->GetHoursPerDay();
	View.DreamCoin = Context.PlayerState->GetProfile()->GetDreamCoin();

	// The team's signal: on the void when it is on the screen, at the edge when it is not.
	for (TObjectIterator<UGolemColorVoidComponent> It; It; ++It)
	{
		const UGolemColorVoidComponent* Void = *It;
		if (!IsValid(Void) || Void->GetWorld() != Context.Player->GetWorld() || !Void->IsRegistered() || !Void->IsSignaledAt(Void->GetHostTimeSeconds()))
		{
			continue;
		}
		View.bSignal = true;
		View.SignalSymbols = FText::FromString(GolemHud::ElementSymbols(Void->GetMissingMask()));
		View.SignalColor = GolemElements::DisplayColor(Void->GetRequiredMask());
		FVector2D Screen;
		int32 SizeX = 0;
		int32 SizeY = 0;
		Context.Player->GetViewportSize(SizeX, SizeY);
		const bool bProjected = SizeX > 0 && SizeY > 0 && Context.Player->ProjectWorldLocationToScreen(Void->GetComponentLocation(), Screen, false);
		View.bSignalOnScreen = bProjected && Screen.X >= 0.0 && Screen.X <= SizeX && Screen.Y >= 0.0 && Screen.Y <= SizeY;
		if (View.bSignalOnScreen)
		{
			View.SignalScreen = FVector2D(Screen.X / SizeX, Screen.Y / SizeY);
		}
		else
		{
			// Which side of the screen the void is on, from where it lies in the view.
			FVector ViewLocation;
			FRotator ViewRotation;
			Context.Player->GetPlayerViewPoint(ViewLocation, ViewRotation);
			const FVector Local = ViewRotation.UnrotateVector(Void->GetComponentLocation() - ViewLocation);
			View.SignalScreen = FVector2D(Local.Y < 0.0 ? 0.0 : 1.0, FMath::Clamp(0.5 - Local.Z / 2000.0, 0.1, 0.9));
		}
		break;
	}
	return View;
}

FGolemShopView GolemDreamUI::BuildShop(const FGolemDreamUIContext& Context, const FText& LastRefusal)
{
	FGolemShopView View;
	View.HeroId = GolemHeroIdOf(Context.Golem);
	View.DreamCoin = Context.PlayerState->GetProfile()->GetDreamCoin();
	View.BagSize = Context.Economy->GetBookRules().BagSize;
	View.bCanSwitchGolem = Context.bSolo;
	View.LastRefusal = LastRefusal;
	const UGolemDreamKitComponent* Kit = Context.Golem->GetKit();
	if (Kit == nullptr)
	{
		return View;
	}
	View.Bag = Kit->GetBooks();
	const TArray<FGolemSkillBookRow> Rows = Context.Economy->GetSkillBooks();
	const TArray<FName>& Offer = Kit->GetShopOffer();
	for (int32 Index = 0; Index < Offer.Num(); ++Index)
	{
		const FGolemSkillBookRow* Row = GolemBookShop::FindRow(Rows, Offer[Index]);
		FGolemShopOffer& Entry = View.Offers.AddDefaulted_GetRef();
		Entry.BookId = Offer[Index];
		Entry.Price = Row != nullptr ? GolemBookShop::PriceOf(*Row, Context.Economy->GetBookRules()) : 0;
		Entry.bSold = Kit->IsOfferPurchased(Index);
	}
	return View;
}

bool GolemDreamUI::BuildForge(const FGolemDreamUIContext& Context, const FText& LastRefusal, FGolemForgeView& OutView)
{
	OutView = FGolemForgeView();
	if (Context.Point == nullptr || Context.Point->GetKind() != EGolemWorldPointKind::Forge || Context.Slot == INDEX_NONE)
	{
		return false;
	}
	const FName DistrictId = Context.Point->GetDistrictId();
	const UGolemDistrictDefinition* District = GolemUIDefinition<UGolemDistrictDefinition>(FPrimaryAssetId(TEXT("GolemDistrict"), DistrictId));
	const FGolemDistrictProgress* Progress = Context.State->GetWorldProgress().FindDistrict(DistrictId);
	if (District == nullptr || Progress == nullptr)
	{
		return false;
	}
	OutView.HeroId = GolemHeroIdOf(Context.Golem);
	OutView.DreamCoin = Context.PlayerState->GetProfile()->GetDreamCoin();
	OutView.WeaponTier = Context.PlayerState->GetProfile()->GetProfile().GetWeaponTier(Context.Slot);
	OutView.MaxTier = District->GetForgeMaxTier();
	OutView.HoursLeft = Context.State->GetWorldProgress().HoursLeft;
	OutView.LastRefusal = LastRefusal;
	// The same rules the host applies when the button is pressed (AGolemDreamGameMode::InteractDay).
	const bool bForgeFunction = District->GetDayFunction().DayFunction == FName(TEXT("Forge"));
	OutView.bOpen = GolemDistrictRules::IsOpen(Progress->State)
		&& (Progress->State != EGolemDistrictState::Critical || !bForgeFunction || District->GetDayFunction().bOpenWhenCritical);
	const float PriceScale = bForgeFunction && Progress->State == EGolemDistrictState::Weakened ? District->GetDayFunction().WeakenedPriceScale : 1.0f;
	int32 Price = 0;
	if (GolemWeaponRules::GetUpgradePrice(Context.Economy->GetWeaponTiers(), OutView.WeaponTier, OutView.MaxTier, PriceScale, Price).IsSuccess())
	{
		OutView.NextPrice = Price;
	}
	return true;
}

TArray<FGolemCityMapDistrict> GolemDreamUI::BuildCityMap(const FGolemDreamUIContext& Context)
{
	TArray<FGolemCityMapDistrict> Districts;
	for (const FGolemDistrictProgress& Progress : Context.State->GetWorldProgress().Districts)
	{
		FGolemCityMapDistrict& District = Districts.AddDefaulted_GetRef();
		District.DistrictId = Progress.DistrictId;
		District.State = Progress.State;
		District.ClearedDifficulty = Progress.ClearedDifficulty;
		District.bSuggested = Progress.DistrictId == Context.State->GetNight().SuggestedDistrict;
	}
	return Districts;
}

bool GolemDreamUI::BuildDialogue(const FGolemDreamUIContext& Context, FGolemDialogueView& OutView)
{
	OutView = FGolemDialogueView();
	const UGolemDialogueComponent* Dialogue = Context.State != nullptr ? Context.State->GetDialogue() : nullptr;
	if (Dialogue == nullptr || !Dialogue->GetSnapshot().bActive)
	{
		return false;
	}
	const FGolemDialogueSnapshot& Snapshot = Dialogue->GetSnapshot();
	OutView.ConversationId = Snapshot.ConversationId.PrimaryAssetName;
	OutView.NodeId = Snapshot.NodeId;
	OutView.SpeakerId = Snapshot.NpcId;
	OutView.bHost = Context.bHost;
	OutView.Fallback = Snapshot.Text;
	// The answers of the line are read from the conversation's own data, the same on every machine.
	if (const UGolemConversationDefinition* Conversation = GolemUIDefinition<UGolemConversationDefinition>(Snapshot.ConversationId))
	{
		if (const FGolemDialogueNode* Node = Conversation->FindNode(Snapshot.NodeId))
		{
			Node->Choices.GetKeys(OutView.Choices);
			OutView.Choices.Sort(FNameLexicalLess());
		}
	}
	return true;
}

FGolemVoidIndicatorView GolemDreamUI::BuildVoidIndicator(const UGolemColorVoidComponent* Void, const double HostNow)
{
	FGolemVoidIndicatorView View;
	if (Void == nullptr)
	{
		return View;
	}
	View.RequiredMask = Void->GetRequiredMask();
	View.MissingMask = Void->GetMissingMask();
	View.bSignalled = Void->IsSignaledAt(HostNow);
	const FGolemVoidTuning& Tuning = Void->GetTuning();
	const float Remaining = static_cast<float>(Void->GetTimerEndServerTime() - HostNow);
	switch (Void->GetVoidState())
	{
	case EGolemVoidState::Open:
		View.State = EGolemVoidIndicator::Open;
		break;
	case EGolemVoidState::Primed:
		View.State = EGolemVoidIndicator::Primed;
		// ColorHold can make the window longer than the base value; the clock is simply full until then.
		View.TimeFraction = FMath::Clamp(Remaining / FMath::Max(Void->GetRequiredMask() == GolemElements::AllMask
			? Tuning.WhiteCoreWindowSeconds : Tuning.MixWindowSeconds, 0.1f), 0.0f, 1.0f);
		break;
	case EGolemVoidState::Dulled:
		View.State = EGolemVoidIndicator::Dulled;
		View.TimeFraction = FMath::Clamp(Remaining / FMath::Max(Tuning.DulledSeconds, 0.1f), 0.0f, 1.0f);
		break;
	case EGolemVoidState::Filled:
		View.State = EGolemVoidIndicator::Filled;
		break;
	default:
		View.State = EGolemVoidIndicator::Hidden;
		break;
	}
	return View;
}
