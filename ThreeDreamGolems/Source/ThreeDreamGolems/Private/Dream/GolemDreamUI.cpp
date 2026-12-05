#include "Dream/GolemDreamUI.h"

#include "CommonInputModeTypes.h"
#include "Components/GolemDreamKitComponent.h"
#include "Components/WidgetComponent.h"
#include "Dream/GolemDreamGameMode.h"
#include "Dream/GolemDreamPlayerController.h"
#include "Dream/GolemDreamState.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Runtime/GolemDialogueComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Session/GolemSessionSubsystem.h"
#include "Settings/GolemGameUserSettings.h"
#include "Sites/GolemWorldPoint.h"
#include "Text/GolemText.h"
#include "UObject/UObjectIterator.h"
#include "Voids/GolemColorVoidComponent.h"
#include "Widgets/GolemDreamHudWidget.h"
#include "Widgets/GolemScreenWidget.h"
#include "Widgets/GolemVoidIndicatorWidget.h"

namespace
{
	/** Everything of a model that the player can see, as one string: a screen is redrawn only when it changes. */
	FString GolemModelSignature(const FGolemScreenModel& Model)
	{
		FString Signature = Model.ScreenId.ToString() + TEXT("|") + Model.Title.ToString();
		for (const FGolemScreenElement& Element : Model.Elements)
		{
			Signature += FString::Printf(TEXT("|%d%d%d%s"), static_cast<int32>(Element.Kind), Element.bEnabled, Element.bSelected, *Element.Text.ToString());
		}
		return Signature;
	}
}

AGolemDreamUI::AGolemDreamUI()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AGolemDreamUI::BeginPlay()
{
	Super::BeginPlay();
	APlayerController* Player = GetOwningPlayerController();
	if (Player == nullptr || !Player->IsLocalController())
	{
		return;
	}
	UGolemGameUserSettings::ApplyLanguage();
	HudWidget = CreateWidget<UGolemDreamHudWidget>(Player, UGolemDreamHudWidget::StaticClass());
	ScreenWidget = CreateWidget<UGolemScreenWidget>(Player, UGolemScreenWidget::StaticClass());
	if (HudWidget != nullptr && GetWorld()->GetGameViewport() != nullptr)
	{
		HudWidget->AddToPlayerScreen(0);
	}
	if (ScreenWidget != nullptr)
	{
		ActionHandle = ScreenWidget->OnAction.AddUObject(this, &ThisClass::HandleAction);
	}
	if (AGolemPlayerController* Golem = Cast<AGolemPlayerController>(Player))
	{
		CommandHandle = Golem->OnCommandResult.AddUObject(this, &ThisClass::HandleCommandResult);
	}
}

void AGolemDreamUI::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AGolemPlayerController* Golem = Cast<AGolemPlayerController>(GetOwningPlayerController()))
	{
		Golem->OnCommandResult.Remove(CommandHandle);
	}
	if (ScreenWidget != nullptr)
	{
		ScreenWidget->OnAction.Remove(ActionHandle);
		if (ScreenWidget->IsActivated())
		{
			ScreenWidget->DeactivateWidget();
		}
		ScreenWidget->RemoveFromParent();
	}
	if (HudWidget != nullptr)
	{
		HudWidget->RemoveFromParent();
	}
	for (const TPair<TObjectPtr<UGolemColorVoidComponent>, TObjectPtr<UWidgetComponent>>& Indicator : Indicators)
	{
		if (IsValid(Indicator.Value))
		{
			Indicator.Value->DestroyComponent();
		}
	}
	Indicators.Reset();
	Super::EndPlay(EndPlayReason);
}

void AGolemDreamUI::HandleCommandResult(const FGolemResult& Result)
{
	// A "yes" clears the last "no": the line under a screen always belongs to the last thing the player asked for.
	LastRefusal = Result;
	RefusalTime = GetWorld() != nullptr ? GetWorld()->GetRealTimeSeconds() : 0.0;
}

void AGolemDreamUI::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* Player = GetOwningPlayerController();
	FGolemDreamUIContext Context;
	if (Player == nullptr || !Player->IsLocalController() || !GolemDreamUI::MakeContext(Player, Context))
	{
		return;
	}
	HudView = GolemDreamUI::BuildHud(Context, SelectedItem, LastRefusal, GetWorld()->GetRealTimeSeconds() - RefusalTime);
	if (HudWidget != nullptr)
	{
		// A screen that is open covers the middle of the picture; the HUD stays underneath.
		HudWidget->SetView(HudView);
	}
	UpdateScreen(Context);
	UpdateIndicators(Context);
}

FGolemScreenModel AGolemDreamUI::BuildModel(const EGolemDreamScreen Screen) const
{
	FGolemDreamUIContext Context;
	if (Screen == EGolemDreamScreen::None || !GolemDreamUI::MakeContext(GetOwningPlayerController(), Context))
	{
		return FGolemScreenModel();
	}
	const double RefusalAge = GetWorld()->GetRealTimeSeconds() - RefusalTime;
	const FText Refusal = !LastRefusal.IsSuccess() && RefusalAge < 8.0 ? GolemText::ForResult(LastRefusal) : FText::GetEmpty();
	switch (Screen)
	{
	case EGolemDreamScreen::Shop:
		return GolemScreens::Shop(GolemDreamUI::BuildShop(Context, Refusal));
	case EGolemDreamScreen::Forge:
	{
		FGolemForgeView View;
		return GolemDreamUI::BuildForge(Context, Refusal, View) ? GolemScreens::Forge(View) : FGolemScreenModel();
	}
	case EGolemDreamScreen::Notebook:
		return GolemScreens::Notebook(Context.State->GetWorldProgress(), Context.PlayerState->GetNotebook(),
			FGolemDescribeGuardian::CreateStatic(&GolemDreamText::DescribeGuardian));
	case EGolemDreamScreen::CityMap:
		return GolemScreens::CityMap(GolemDreamUI::BuildCityMap(Context), Context.State->GetPhase().DayNumber);
	case EGolemDreamScreen::NightResult:
		return GolemScreens::NightResult(Context.State->GetLastResult(), Context.PlayerState->GotStoneRewardLastNight());
	case EGolemDreamScreen::Dialogue:
	{
		FGolemDialogueView View;
		return GolemDreamUI::BuildDialogue(Context, View) ? GolemScreens::Dialogue(View) : FGolemScreenModel();
	}
	case EGolemDreamScreen::Pause:
	{
		const UGolemSessionSubsystem* Sessions = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>() : nullptr;
		return GolemScreens::Pause(Sessions != nullptr ? Sessions->GetRole() : EGolemSessionRole::None);
	}
	default:
		return FGolemScreenModel();
	}
}

void AGolemDreamUI::OpenScreen(const EGolemDreamScreen Screen)
{
	if (Screen == EGolemDreamScreen::None)
	{
		CloseScreen();
		return;
	}
	const FGolemScreenModel Model = BuildModel(Screen);
	if (Model.ScreenId.IsNone() || ScreenWidget == nullptr)
	{
		return;
	}
	// A screen starts without an old refusal under it.
	LastRefusal = FGolemResult::Success();
	OpenedScreen = Screen;
	const FGolemScreenModel Fresh = BuildModel(Screen);
	ShownSignature = GolemModelSignature(Fresh);
	ScreenWidget->SetModel(Fresh);
	if (AGolemPlayerController* Player = Cast<AGolemPlayerController>(GetOwningPlayerController()))
	{
		// The Golem stops where it stands while its player reads.
		Player->ResetControlInput();
	}
	if (!ScreenWidget->IsActivated() && GetWorld()->GetGameViewport() != nullptr)
	{
		ScreenWidget->AddToPlayerScreen(100);
		ScreenWidget->ActivateWidget();
	}
}

void AGolemDreamUI::CloseScreen()
{
	if (OpenedScreen == EGolemDreamScreen::None)
	{
		return;
	}
	OpenedScreen = EGolemDreamScreen::None;
	ShownSignature.Reset();
	if (ScreenWidget != nullptr && ScreenWidget->IsActivated())
	{
		ScreenWidget->DeactivateWidget();
		ScreenWidget->RemoveFromParent();
		RestoreGameInput();
	}
}

void AGolemDreamUI::RestoreGameInput()
{
	const APlayerController* Player = GetOwningPlayerController();
	ULocalPlayer* Local = Player != nullptr ? Player->GetLocalPlayer() : nullptr;
	UCommonUIActionRouterBase* Router = Local != nullptr ? Local->GetSubsystem<UCommonUIActionRouterBase>() : nullptr;
	if (Router != nullptr && GetWorld() != nullptr && !GetWorld()->bIsTearingDown)
	{
		Router->SetActiveUIInputConfig(FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown), this);
	}
}

bool AGolemDreamUI::TryOpenScreenForPoint()
{
	FGolemDreamUIContext Context;
	if (!GolemDreamUI::MakeContext(GetOwningPlayerController(), Context) || (Context.Point == nullptr && !Context.bAtShelf))
	{
		return false;
	}
	const EGolemGamePhase Phase = Context.State->GetPhase().Phase;
	if (Context.Point != nullptr && Context.Point->GetKind() == EGolemWorldPointKind::Forge && Phase == EGolemGamePhase::Day)
	{
		OpenScreen(EGolemDreamScreen::Forge);
		return OpenedScreen == EGolemDreamScreen::Forge;
	}
	if (Context.bAtShelf && (Phase == EGolemGamePhase::DreamHall || Phase == EGolemGamePhase::RestPoint))
	{
		OpenScreen(EGolemDreamScreen::Shop);
		return OpenedScreen == EGolemDreamScreen::Shop;
	}
	return false;
}

void AGolemDreamUI::UpdateScreen(const FGolemDreamUIContext& Context)
{
	const FGolemPhaseSnapshot& Phase = Context.State->GetPhase();
	// The result of the night opens by itself at Wake, once, on every machine.
	if (Phase.Phase == EGolemGamePhase::Wake && Context.State->GetLastResult().bValid && ResultShownRevision != Phase.Revision)
	{
		ResultShownRevision = Phase.Revision;
		OpenScreen(EGolemDreamScreen::NightResult);
	}
	// A conversation takes the screen for as long as it runs, on every machine. Only the menu may lie
	// over it, so that a player can always leave the room; closing the menu brings the conversation back.
	const bool bTalking = Context.State->GetDialogue() != nullptr && Context.State->GetDialogue()->GetSnapshot().bActive;
	if (bTalking && OpenedScreen != EGolemDreamScreen::Dialogue && OpenedScreen != EGolemDreamScreen::Pause)
	{
		OpenScreen(EGolemDreamScreen::Dialogue);
	}
	else if (!bTalking && OpenedScreen == EGolemDreamScreen::Dialogue)
	{
		CloseScreen();
	}
	if (OpenedScreen == EGolemDreamScreen::None)
	{
		return;
	}
	// A screen that belongs to a place or a moment goes away with it.
	const EGolemWorldPointKind Kind = Context.Point != nullptr ? Context.Point->GetKind() : EGolemWorldPointKind::WakePoint;
	const bool bDreamPlace = Phase.Phase == EGolemGamePhase::DreamHall || Phase.Phase == EGolemGamePhase::RestPoint;
	if ((OpenedScreen == EGolemDreamScreen::Shop && (!Context.bAtShelf || !bDreamPlace))
		|| (OpenedScreen == EGolemDreamScreen::Forge && (Kind != EGolemWorldPointKind::Forge || Context.Point == nullptr || Phase.Phase != EGolemGamePhase::Day))
		|| (OpenedScreen == EGolemDreamScreen::NightResult && Phase.Phase != EGolemGamePhase::Wake))
	{
		CloseScreen();
		return;
	}
	const FGolemScreenModel Model = BuildModel(OpenedScreen);
	const FString Signature = GolemModelSignature(Model);
	if (Signature != ShownSignature && ScreenWidget != nullptr)
	{
		ShownSignature = Signature;
		ScreenWidget->SetModel(Model);
	}
}

bool AGolemDreamUI::ChooseAction(const FName ActionId, const int32 Argument)
{
	return OpenedScreen != EGolemDreamScreen::None && ScreenWidget != nullptr && ScreenWidget->ChooseAction(ActionId, Argument);
}

void AGolemDreamUI::HandleAction(const FName ActionId, const int32 Argument)
{
	AGolemDreamPlayerController* Player = Cast<AGolemDreamPlayerController>(GetOwningPlayerController());
	if (Player == nullptr)
	{
		return;
	}
	if (ActionId == GolemScreens::Close)
	{
		CloseScreen();
	}
	else if (ActionId == GolemScreens::BuyBook)
	{
		Player->RequestBuyBook(Argument);
	}
	else if (ActionId == GolemScreens::NextGolem)
	{
		Player->RequestSwitchGolem(INDEX_NONE);
	}
	else if (ActionId == GolemScreens::UpgradeWeapon)
	{
		// The forge is the post the Golem stands at: the host does the rest (hour, price, tier).
		Player->RequestInteractWithHost();
	}
	else if (ActionId == GolemScreens::OpenMenu)
	{
		OpenScreen(EGolemDreamScreen::Pause);
	}
	else if (ActionId == GolemScreens::DialogueNext)
	{
		Player->RequestAdvanceDialogue(NAME_None);
	}
	else if (ActionId == GolemScreens::DialogueChoice)
	{
		FGolemDreamUIContext Context;
		FGolemDialogueView View;
		if (GolemDreamUI::MakeContext(Player, Context) && GolemDreamUI::BuildDialogue(Context, View) && View.Choices.IsValidIndex(Argument))
		{
			Player->RequestAdvanceDialogue(View.Choices[Argument]);
		}
	}
	else if (ActionId == GolemScreens::OpenNotebook)
	{
		OpenScreen(EGolemDreamScreen::Notebook);
	}
	else if (ActionId == GolemScreens::OpenCityMap)
	{
		OpenScreen(EGolemDreamScreen::CityMap);
	}
	else if (ActionId == GolemScreens::ToggleLanguage)
	{
		UGolemGameUserSettings::CycleLanguage();
		ShownSignature.Reset();
	}
	else if (ActionId == GolemScreens::LeaveRoom)
	{
		CloseScreen();
		UGolemSessionSubsystem* Sessions = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UGolemSessionSubsystem>() : nullptr;
		if (Sessions != nullptr && Sessions->GetRole() != EGolemSessionRole::None)
		{
			Sessions->LeaveGame();
		}
		else
		{
			// A game that was started on its map directly has no room to leave; the room screen is still where "out" is.
			UGameplayStatics::OpenLevel(this, FName(*GetDefault<UGolemOnlineSettings>()->FrontendMap));
		}
	}
}

void AGolemDreamUI::StepSelectedItem(const int32 Direction)
{
	SelectedItem = (SelectedItem + Direction % GolemDreamUI::ItemSlots + GolemDreamUI::ItemSlots) % GolemDreamUI::ItemSlots;
}

void AGolemDreamUI::UseSelectedItem()
{
	AGolemDreamPlayerController* Player = Cast<AGolemDreamPlayerController>(GetOwningPlayerController());
	if (Player == nullptr)
	{
		return;
	}
	if (SelectedItem < GolemDreamUI::BookSlots)
	{
		Player->RequestUseBook(SelectedItem);
	}
	else
	{
		Player->RequestActivateCard(SelectedItem - GolemDreamUI::BookSlots);
	}
}

void AGolemDreamUI::UpdateIndicators(const FGolemDreamUIContext& Context)
{
	// Indicators are pictures: a process that never draws has none.
	if (!FApp::CanEverRender())
	{
		return;
	}
	UWorld* World = GetWorld();
	TSet<UGolemColorVoidComponent*> Seen;
	for (TObjectIterator<UGolemColorVoidComponent> It; It; ++It)
	{
		UGolemColorVoidComponent* Void = *It;
		if (!IsValid(Void) || Void->GetWorld() != World || !Void->IsRegistered() || !IsValid(Void->GetOwner()))
		{
			continue;
		}
		const FGolemVoidIndicatorView View = GolemDreamUI::BuildVoidIndicator(Void, Void->GetHostTimeSeconds());
		if (View.State == EGolemVoidIndicator::Hidden || View.State == EGolemVoidIndicator::Filled)
		{
			continue;
		}
		Seen.Add(Void);
		TObjectPtr<UWidgetComponent>& Component = Indicators.FindOrAdd(Void);
		if (!IsValid(Component))
		{
			// The indicator belongs to the void: it is a component of the void's own actor, placed on the void.
			Component = NewObject<UWidgetComponent>(Void->GetOwner());
			Component->SetWidgetSpace(EWidgetSpace::Screen);
			Component->SetDrawAtDesiredSize(true);
			Component->SetPivot(FVector2D(0.5, 1.2));
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Component->SetWidgetClass(UGolemVoidIndicatorWidget::StaticClass());
			Component->SetupAttachment(Void);
			Component->RegisterComponent();
		}
		if (UGolemVoidIndicatorWidget* Widget = Cast<UGolemVoidIndicatorWidget>(Component->GetUserWidgetObject()))
		{
			Widget->SetView(View);
		}
	}
	for (auto It = Indicators.CreateIterator(); It; ++It)
	{
		if (!Seen.Contains(It.Key()))
		{
			if (IsValid(It.Value()))
			{
				It.Value()->DestroyComponent();
			}
			It.RemoveCurrent();
		}
	}
}
