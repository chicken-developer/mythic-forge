#include "Dream/GolemDreamHUD.h"

#include "Assets/GolemAssetManager.h"
#include "Components/GolemDreamKitComponent.h"
#include "Components/GolemProfileComponent.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Dream/GolemDreamGameMode.h"
#include "Dream/GolemDreamPlayerController.h"
#include "Dream/GolemDreamState.h"
#include "Dream/GolemDreamViews.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Party/GolemPartyState.h"
#include "Princess/GolemLittlePrincess.h"
#include "Sites/GolemWorldPoint.h"

#define LOCTEXT_NAMESPACE "GolemDreamHUD"

namespace
{
	/** Seconds a notice or a line of Little Princess stays on screen. */
	constexpr double GolemDreamLineSeconds = 8.0;

	const TCHAR* GolemBookKeys[] = { TEXT("F1"), TEXT("F2"), TEXT("F3"), TEXT("F4") };
	const TCHAR* GolemCardKeys[] = { TEXT("F5"), TEXT("F6"), TEXT("F7") };
	const TCHAR* GolemShelfKeys[] = { TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("0") };

	FString GolemBookName(const TArray<FGolemSkillBookRow>& Rows, const FName BookId)
	{
		const FGolemSkillBookRow* Row = GolemBookShop::FindRow(Rows, BookId);
		return Row != nullptr && !Row->DisplayName.IsEmpty() ? Row->DisplayName.ToString() : BookId.ToString();
	}
}

FText AGolemDreamHUD::PhaseName(const EGolemGamePhase Phase)
{
	switch (Phase)
	{
	case EGolemGamePhase::Morning:
		return LOCTEXT("Morning", "MORNING");
	case EGolemGamePhase::Day:
		return LOCTEXT("Day", "DAY");
	case EGolemGamePhase::DreamGate:
		return LOCTEXT("DreamGate", "DREAM GATE");
	case EGolemGamePhase::DreamHall:
		return LOCTEXT("DreamHall", "DREAM HALL");
	case EGolemGamePhase::Arena:
		return LOCTEXT("Arena", "ARENA");
	case EGolemGamePhase::RestPoint:
		return LOCTEXT("RestPoint", "REST POINT");
	case EGolemGamePhase::Guardian:
		return LOCTEXT("Guardian", "GUARDIAN");
	default:
		return LOCTEXT("Wake", "WAKE");
	}
}

TArray<FString> AGolemDreamHUD::DescribeShelf(const AGolemDreamCharacter* Golem, const UGolemEconomyDefinition* Economy)
{
	TArray<FString> Lines;
	if (Golem == nullptr || Economy == nullptr || Golem->GetKit() == nullptr)
	{
		return Lines;
	}
	const TArray<FGolemSkillBookRow> Rows = Economy->GetSkillBooks();
	const TArray<FName>& Offer = Golem->GetKit()->GetShopOffer();
	for (int32 Index = 0; Index < Offer.Num() && Index < UE_ARRAY_COUNT(GolemShelfKeys); ++Index)
	{
		const FGolemSkillBookRow* Row = GolemBookShop::FindRow(Rows, Offer[Index]);
		const int32 Price = Row != nullptr ? GolemBookShop::PriceOf(*Row, Economy->GetBookRules()) : 0;
		Lines.Add(Golem->GetKit()->IsOfferPurchased(Index)
			? FString::Printf(TEXT("[%s] %s - sold"), GolemShelfKeys[Index], *GolemBookName(Rows, Offer[Index]))
			: FString::Printf(TEXT("[%s] %s - %d DreamCoin"), GolemShelfKeys[Index], *GolemBookName(Rows, Offer[Index]), Price));
	}
	return Lines;
}

FString AGolemDreamHUD::DescribeBooks(const AGolemDreamCharacter* Golem, const UGolemEconomyDefinition* Economy)
{
	FString Line(TEXT("Books:"));
	if (Golem == nullptr || Economy == nullptr || Golem->GetKit() == nullptr)
	{
		return Line;
	}
	const TArray<FGolemSkillBookRow> Rows = Economy->GetSkillBooks();
	const TArray<FName>& Books = Golem->GetKit()->GetBooks();
	for (int32 Slot = 0; Slot < Economy->GetBookRules().BagSize && Slot < UE_ARRAY_COUNT(GolemBookKeys); ++Slot)
	{
		Line += FString::Printf(TEXT("  %s %s"), GolemBookKeys[Slot], Books.IsValidIndex(Slot) ? *GolemBookName(Rows, Books[Slot]) : TEXT("-"));
	}
	return Line;
}

FString AGolemDreamHUD::DescribeCards(const AGolemDreamCharacter* Golem, const double HostNow)
{
	FString Line(TEXT("Tarot:"));
	if (Golem == nullptr || Golem->GetKit() == nullptr)
	{
		return Line;
	}
	const TArray<FName>& Cards = Golem->GetKit()->GetCards();
	for (int32 Slot = 0; Slot < UE_ARRAY_COUNT(GolemCardKeys); ++Slot)
	{
		Line += FString::Printf(TEXT("  %s %s"), GolemCardKeys[Slot], Cards.IsValidIndex(Slot) ? *Cards[Slot].ToString() : TEXT("-"));
	}
	if (!Golem->GetKit()->GetActiveCard().IsNone())
	{
		Line += FString::Printf(TEXT("  | active: %s %.0f s"), *Golem->GetKit()->GetActiveCard().ToString(),
			FMath::Max(0.0, Golem->GetKit()->GetActiveCardEndServerTime() - HostNow));
	}
	return Line;
}

const AGolemDreamGameState* AGolemDreamHUD::GetDreamState() const
{
	return GetWorld() != nullptr ? GetWorld()->GetGameState<AGolemDreamGameState>() : nullptr;
}

const UGolemEconomyDefinition* AGolemDreamHUD::GetEconomy() const
{
	if (CachedEconomy == nullptr)
	{
		UGolemAssetManager* Manager = UGolemAssetManager::GetGolemAssetManager();
		UGolemDefinition* Definition = nullptr;
		if (Manager != nullptr && Manager->ResolveDefinition(FPrimaryAssetId(TEXT("GolemEconomy"), TEXT("Default")),
			UGolemEconomyDefinition::StaticClass(), Definition).IsSuccess())
		{
			CachedEconomy = Cast<UGolemEconomyDefinition>(Definition);
		}
	}
	return CachedEconomy;
}

double AGolemDreamHUD::HostNow() const
{
	const UWorld* World = GetWorld();
	return World == nullptr ? 0.0 : World->GetGameState() != nullptr ? World->GetGameState()->GetServerWorldTimeSeconds()
		: World->GetTimeSeconds();
}

FText AGolemDreamHUD::GetArenaTitle() const
{
	const AGolemDreamGameState* State = GetDreamState();
	if (State == nullptr)
	{
		return LOCTEXT("TitlePending", "THREE DREAM GOLEMS");
	}
	const FGolemPhaseSnapshot& Phase = State->GetPhase();
	const FText Name = Phase.Phase == EGolemGamePhase::Arena
		? FText::Format(LOCTEXT("ArenaOf", "ARENA {0}"), FText::AsNumber(Phase.ArenaIndex + 1)) : PhaseName(Phase.Phase);
	if (Phase.PhaseEndServerTime > 0.0)
	{
		return FText::Format(LOCTEXT("TitleTimed", "DAY {0} - {1} - {2} s"), FText::AsNumber(Phase.DayNumber), Name,
			FText::AsNumber(FMath::Max(0, FMath::CeilToInt(Phase.PhaseEndServerTime - HostNow()))));
	}
	return FText::Format(LOCTEXT("Title", "DAY {0} - {1}"), FText::AsNumber(Phase.DayNumber), Name);
}

FText AGolemDreamHUD::GetObjectiveText() const
{
	const AGolemDreamGameState* State = GetDreamState();
	if (State == nullptr)
	{
		return FText::GetEmpty();
	}
	switch (State->GetPhase().Phase)
	{
	case EGolemGamePhase::Morning:
		return LOCTEXT("ObjMorning", "The city shows last night's result. Walk away from the wake point to start the day.");
	case EGolemGamePhase::Day:
		return LOCTEXT("ObjDay", "Three free hours: clue post, forge or talk (F at a post). The host goes to the DREAM GATE post when ready.");
	case EGolemGamePhase::DreamGate:
		return LOCTEXT("ObjGate", "Everybody into the circle at the dream gate.");
	case EGolemGamePhase::DreamHall:
		return LOCTEXT("ObjHall", "Stand at the SHELF to buy books (keys 5-0). The host confirms at the READY post (F).");
	case EGolemGamePhase::Arena:
		return Super::GetObjectiveText();
	case EGolemGamePhase::RestPoint:
		return LOCTEXT("ObjRest", "Last shelf before the guardian. The host confirms at the READY post (F).");
	case EGolemGamePhase::Guardian:
		return LOCTEXT("ObjGuardian", "Dodge its attack, then mix: its voids open only for a moment after each one. Four voids, then the white core.");
	default:
		return LOCTEXT("ObjWake", "The night is over. The next day starts by itself.");
	}
}

FText AGolemDreamHUD::GetPartyHelp() const
{
	return LOCTEXT("DreamKeys",
		"X signal a void | Tab switch Golem | E hold revive | F use a post | F1-F4 use book | F5-F7 turn card | G notebook");
}

FText AGolemDreamHUD::GetRecoveryHelp() const
{
	return LOCTEXT("DreamRules",
		"Down: 20 s to be raised (3 s hold). All three down: Little Princess helps once a night; the second time the night is lost.");
}

void AGolemDreamHUD::DrawHUD()
{
	Super::DrawHUD();
	const AGolemDreamGameState* State = GetDreamState();
	if (Canvas == nullptr || State == nullptr || PlayerOwner == nullptr)
	{
		return;
	}
	const double Now = HostNow();
	const EGolemGamePhase Phase = State->GetPhase().Phase;
	const AGolemDreamCharacter* OwnGolem = Cast<AGolemDreamCharacter>(PlayerOwner->GetPawn());
	const AGolemDreamPlayerState* PlayerState = PlayerOwner->GetPlayerState<AGolemDreamPlayerState>();
	const UGolemEconomyDefinition* Economy = GetEconomy();
	const float Unit = GetHudUnit();
	const float Right = FMath::Max(Canvas->SizeX - 560.0f * Unit, 25.0f * Unit);
	float Y = 20.0f * Unit;
	const auto DrawRight = [this, &Y, Right, Unit](const FString& Text, const FLinearColor Color = FLinearColor::White)
	{
		if (!Text.IsEmpty())
		{
			DrawHudLine(Text, Color, Right, Y);
			Y += 25.0f * Unit;
		}
	};

	// Free-hour slots: only by day, switched off as the hours are spent.
	if (Phase == EGolemGamePhase::Morning || Phase == EGolemGamePhase::Day)
	{
		DrawRight(FString::Printf(TEXT("Free hours %s"),
			*GolemDreamViews::HourSlots(State->GetWorldProgress().HoursLeft, State->GetHoursPerDay())), FLinearColor::Yellow);
		if (!State->GetNight().SuggestedDistrict.IsNone())
		{
			DrawRight(FString::Printf(TEXT("Little Princess suggests: %s"), *State->GetNight().SuggestedDistrict.ToString()));
		}
	}
	for (const FGolemDistrictProgress& District : State->GetWorldProgress().Districts)
	{
		DrawRight(FString::Printf(TEXT("%s: %s"), *District.DistrictId.ToString(), *GolemDreamViews::StateName(District.State).ToString()),
			FLinearColor(0.75f, 0.75f, 0.75f));
	}
	if (PlayerState != nullptr)
	{
		const AGolemPartyState* OwnParty = State->GetPartyState();
		const int32 Slot = OwnParty != nullptr ? OwnParty->GetControlledSlot(PlayerOwner) : INDEX_NONE;
		DrawRight(FString::Printf(TEXT("DreamCoin %d | weapon tier %d"), PlayerState->GetProfile()->GetDreamCoin(),
			PlayerState->GetProfile()->GetProfile().GetWeaponTier(FMath::Max(Slot, 0))), FLinearColor(1.0f, 0.85f, 0.3f));
	}
	if (GolemPhaseFlow::IsNightInProgress(Phase))
	{
		DrawRight(DescribeBooks(OwnGolem, Economy));
		DrawRight(DescribeCards(OwnGolem, Now));
	}

	// The post the Golem stands at, and the witch Princess's shelf when it is that one.
	const AGolemWorldPoint* Point = OwnGolem != nullptr ? AGolemWorldPoint::FindInRange(GetWorld(), OwnGolem->GetActorLocation()) : nullptr;
	if (Point != nullptr)
	{
		DrawRight(FString::Printf(TEXT("Here: %s"), *Point->GetLabel().ToString()), FLinearColor::Green);
		if (Point->GetKind() == EGolemWorldPointKind::WitchShop && (Phase == EGolemGamePhase::DreamHall || Phase == EGolemGamePhase::RestPoint))
		{
			for (const FString& Line : DescribeShelf(OwnGolem, Economy))
			{
				DrawRight(Line, FLinearColor(1.0f, 0.6f, 0.9f));
			}
		}
	}

	// What was said last: the host's notice and Little Princess's line.
	float Bottom = Canvas->SizeY - 150.0f * Unit;
	if (!State->GetNotice().IsEmpty() && Now - State->GetNoticeServerTime() < GolemDreamLineSeconds)
	{
		DrawHudLine(State->GetNotice().ToString(), FLinearColor::Yellow, 25.0f * Unit, Bottom, 1.3f, 30.0f);
		Bottom -= 30.0f * Unit;
	}
	const AGolemLittlePrincess* Princess = State->GetPrincess();
	if (Princess != nullptr && !Princess->GetLine().IsEmpty() && Now - Princess->GetLineServerTime() < GolemDreamLineSeconds)
	{
		DrawHudLine(FString::Printf(TEXT("Little Princess: %s"), *Princess->GetLine().ToString()), FLinearColor(1.0f, 0.95f, 0.7f),
			25.0f * Unit, Bottom, 1.3f, 30.0f);
	}

	// Night result at Wake; the notebook on request.
	float PanelY = Canvas->SizeY * 0.4f;
	const auto DrawPanel = [this, &PanelY, Unit](const TArray<FText>& Lines, const FLinearColor Color)
	{
		if (Lines.IsEmpty())
		{
			return;
		}
		// A dark sheet behind the lines: the panel lies over the Golems and the floor.
		const float Left = Canvas->SizeX * 0.3f;
		float Widest = 0.0f;
		for (const FText& Line : Lines)
		{
			float Width = 0.0f;
			float Height = 0.0f;
			GetTextSize(Line.ToString(), Width, Height, nullptr, 1.3f * Unit);
			Widest = FMath::Max(Widest, Width);
		}
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), Left - 18.0f * Unit, PanelY - 12.0f * Unit, Widest + 36.0f * Unit,
			(Lines.Num() * 28.0f + 20.0f) * Unit);
		for (const FText& Line : Lines)
		{
			DrawText(Line.ToString(), Color, Left, PanelY, nullptr, 1.3f * Unit);
			PanelY += 28.0f * Unit;
		}
		PanelY += 28.0f * Unit;
	};
	if (Phase == EGolemGamePhase::Wake)
	{
		DrawPanel(GolemDreamViews::NightResultLines(State->GetLastResult()), FLinearColor::White);
	}
	const AGolemDreamPlayerController* Controller = Cast<AGolemDreamPlayerController>(PlayerOwner);
	if (Controller != nullptr && Controller->IsNotebookOpen() && PlayerState != nullptr)
	{
		DrawPanel(GolemDreamViews::NotebookLines(State->GetWorldProgress(), PlayerState->GetNotebook(),
			FGolemDescribeGuardian::CreateStatic(&GolemDreamText::DescribeGuardian)), FLinearColor(0.8f, 0.95f, 1.0f));
	}
}

#undef LOCTEXT_NAMESPACE
