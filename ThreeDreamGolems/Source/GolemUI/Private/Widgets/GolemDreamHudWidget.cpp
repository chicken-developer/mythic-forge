#include "Widgets/GolemDreamHudWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Settings/GolemGameUserSettings.h"
#include "Text/GolemText.h"
#include "Types/GolemElement.h"

FString GolemHud::ElementSymbols(const uint8 ElementMask)
{
	FString Symbols;
	if ((ElementMask & GolemElements::Mask(EGolemElement::Earth)) != 0)
	{
		Symbols += TEXT("▲");
	}
	if ((ElementMask & GolemElements::Mask(EGolemElement::Sky)) != 0)
	{
		Symbols += TEXT("●");
	}
	if ((ElementMask & GolemElements::Mask(EGolemElement::Sea)) != 0)
	{
		Symbols += TEXT("≈");
	}
	return Symbols;
}

FString GolemHud::HourMarks(const int32 HoursLeft, const int32 HoursPerDay)
{
	FString Marks;
	const int32 Total = FMath::Max(HoursPerDay, 0);
	const int32 Left = FMath::Clamp(HoursLeft, 0, Total);
	for (int32 Index = 0; Index < Total; ++Index)
	{
		Marks += Index < Left ? TEXT("◆ ") : TEXT("◇ ");
	}
	return Marks.TrimEnd();
}

UTextBlock* UGolemDreamHudWidget::MakeText(const int32 Size, const FLinearColor& Color)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = Size;
	Font.OutlineSettings.OutlineSize = 2;
	Font.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.85f);
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(Color));
	Text->SetShadowOffset(FVector2D(1.0, 1.0));
	Text->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f));
	return Text;
}

TSharedRef<SWidget> UGolemDreamHudWidget::RebuildWidget()
{
	if (WidgetTree == nullptr)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget == nullptr)
	{
		Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		Root->SetVisibility(ESlateVisibility::HitTestInvisible);
		WidgetTree->RootWidget = Root;
		const auto Place = [this](UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position)
		{
			UCanvasPanelSlot* Placed = Root->AddChildToCanvas(Widget);
			Placed->SetAnchors(Anchors);
			Placed->SetAlignment(Alignment);
			Placed->SetPosition(Position);
			Placed->SetAutoSize(true);
			return Placed;
		};
		const FLinearColor Light(0.92f, 0.92f, 0.86f);
		const FLinearColor Gold(1.0f, 0.85f, 0.3f);

		// Top centre: where in the day or the night the team is, and what to do.
		UVerticalBox* Top = WidgetTree->ConstructWidget<UVerticalBox>();
		BannerText = MakeText(26, Gold);
		BannerText->SetJustification(ETextJustify::Center);
		ObjectiveText = MakeText(17, Light);
		ObjectiveText->SetJustification(ETextJustify::Center);
		Top->AddChildToVerticalBox(BannerText)->SetHorizontalAlignment(HAlign_Center);
		Top->AddChildToVerticalBox(ObjectiveText)->SetHorizontalAlignment(HAlign_Center);
		Place(Top, FAnchors(0.5f, 0.0f), FVector2D(0.5, 0.0), FVector2D(0.0, 22.0));

		// Top left: the three Golems.
		UVerticalBox* PartyBox = WidgetTree->ConstructWidget<UVerticalBox>();
		for (int32 Index = 0; Index < 3; ++Index)
		{
			UTextBlock* Name = MakeText(17, Light);
			UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>();
			Bar->SetPercent(1.0f);
			PartyBox->AddChildToVerticalBox(Name)->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 1.0f));
			UVerticalBoxSlot* BarSlot = PartyBox->AddChildToVerticalBox(Bar);
			BarSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 2.0f));
			PartyNames.Add(Name);
			PartyBars.Add(Bar);
		}
		UCanvasPanelSlot* PartySlot = Place(PartyBox, FAnchors(0.0f, 0.0f), FVector2D(0.0, 0.0), FVector2D(28.0, 22.0));
		PartySlot->SetAutoSize(false);
		PartySlot->SetSize(FVector2D(300.0, 190.0));

		// Top right: free hours by day, DreamCoin.
		CornerText = MakeText(19, Gold);
		CornerText->SetJustification(ETextJustify::Right);
		Place(CornerText, FAnchors(1.0f, 0.0f), FVector2D(1.0, 0.0), FVector2D(-28.0, 22.0));

		// Bottom centre: the bag, the cards, the two cooldowns.
		KitText = MakeText(17, Light);
		KitText->SetJustification(ETextJustify::Center);
		Place(KitText, FAnchors(0.5f, 1.0f), FVector2D(0.5, 1.0), FVector2D(0.0, -24.0));

		// Lower middle: what the post here offers.
		PromptText = MakeText(20, FLinearColor(0.5f, 1.0f, 0.6f));
		PromptText->SetJustification(ETextJustify::Center);
		Place(PromptText, FAnchors(0.5f, 0.72f), FVector2D(0.5, 0.5), FVector2D(0.0, 0.0));

		// Bottom left: what was said last.
		UVerticalBox* Said = WidgetTree->ConstructWidget<UVerticalBox>();
		FeedbackText = MakeText(17, FLinearColor(1.0f, 0.55f, 0.35f));
		PrincessText = MakeText(18, FLinearColor(1.0f, 0.95f, 0.7f));
		NoticeText = MakeText(18, Gold);
		for (UTextBlock* Line : { FeedbackText.Get(), PrincessText.Get(), NoticeText.Get() })
		{
			Line->SetAutoWrapText(true);
			Said->AddChildToVerticalBox(Line)->SetPadding(FMargin(0.0f, 3.0f));
		}
		UCanvasPanelSlot* SaidSlot = Place(Said, FAnchors(0.0f, 1.0f), FVector2D(0.0, 1.0), FVector2D(28.0, -110.0));
		SaidSlot->SetAutoSize(false);
		SaidSlot->SetSize(FVector2D(760.0, 150.0));

		// The team's signal, placed every frame.
		SignalText = MakeText(30, FLinearColor::White);
		Place(SignalText, FAnchors(0.0f, 0.0f), FVector2D(0.5, 0.5), FVector2D(0.0, 0.0));
		Refresh();
	}
	return Super::RebuildWidget();
}

void UGolemDreamHudWidget::SetView(const FGolemHudView& InView)
{
	View = InView;
	Refresh();
}

void UGolemDreamHudWidget::Refresh()
{
	if (Root == nullptr)
	{
		return;
	}
	BannerText->SetText(View.Banner);
	ObjectiveText->SetText(View.Objective);
	NoticeText->SetText(View.Notice);
	PrincessText->SetText(View.PrincessLine);
	FeedbackText->SetText(View.Feedback);
	PromptText->SetText(View.Prompt);
	for (int32 Index = 0; Index < PartyNames.Num(); ++Index)
	{
		const bool bShown = View.Party.IsValidIndex(Index);
		PartyNames[Index]->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		PartyBars[Index]->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (!bShown)
		{
			continue;
		}
		const FGolemHudGolem& Golem = View.Party[Index];
		PartyNames[Index]->SetText(FText::FromString(FString::Printf(TEXT("%s%s%s"), Golem.bOwn ? TEXT("▶ ") : TEXT(""),
			*Golem.Name.ToString(), Golem.State.IsEmpty() ? TEXT("") : *(FString(TEXT("  ")) + Golem.State.ToString()))));
		PartyNames[Index]->SetColorAndOpacity(FSlateColor(Golem.Color));
		PartyBars[Index]->SetPercent(FMath::Clamp(Golem.HealthFraction, 0.0f, 1.0f));
		PartyBars[Index]->SetFillColorAndOpacity(Golem.Color);
	}
	FString Corner;
	if (View.bShowHours)
	{
		Corner += GolemText::Format(TEXT("Hud.Hours"), { GolemHud::HourMarks(View.HoursLeft, View.HoursPerDay) }).ToString() + TEXT("\n");
	}
	Corner += GolemText::Format(TEXT("Hud.Coins"), { FString::FromInt(View.DreamCoin) }).ToString();
	CornerText->SetText(FText::FromString(Corner));

	FString Kit;
	if (View.bNight)
	{
		const auto SlotText = [](const FGolemHudSlot& Item)
		{
			FString Text = FString::Printf(TEXT("%s%s %s"), Item.bSelected ? TEXT("▸") : TEXT(""), *Item.Key.ToString(),
				Item.Label.IsEmpty() ? TEXT("–") : *Item.Label.ToString());
			if (Item.bActive)
			{
				Text += FString::Printf(TEXT(" (%.0f)"), Item.SecondsLeft);
			}
			return Text;
		};
		TArray<FString> Books;
		for (const FGolemHudSlot& Item : View.Books)
		{
			Books.Add(SlotText(Item));
		}
		TArray<FString> Cards;
		for (const FGolemHudSlot& Item : View.Cards)
		{
			Cards.Add(SlotText(Item));
		}
		Kit += GolemText::Format(TEXT("Hud.Books"), { FString::Join(Books, TEXT("   ")) }).ToString() + TEXT("\n");
		Kit += GolemText::Format(TEXT("Hud.Cards"), { FString::Join(Cards, TEXT("   ")) }).ToString() + TEXT("\n");
	}
	const auto Cooldown = [](const float Seconds)
	{
		return Seconds > 0.05f ? FString::Printf(TEXT("%.1f"), Seconds) : GolemText::GetString(TEXT("Hud.Ready"));
	};
	Kit += GolemText::Format(TEXT("Hud.Cooldowns"), { Cooldown(View.DodgeSecondsLeft), View.ClassMoveName.ToString(), Cooldown(View.ClassMoveSecondsLeft) }).ToString();
	KitText->SetText(FText::FromString(Kit));

	SignalText->SetVisibility(View.bSignal ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (View.bSignal)
	{
		// On the screen the mark sits on the void; off the screen it sits at the edge, on the side the void is on.
		const FVector2D Size = UWidgetLayoutLibrary::GetViewportSize(this) / FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), 0.01f);
		const FVector2D Clamped(FMath::Clamp(View.SignalScreen.X, 0.04, 0.96), FMath::Clamp(View.SignalScreen.Y, 0.08, 0.9));
		SignalText->SetText(FText::FromString(View.bSignalOnScreen ? FString::Printf(TEXT("▼ %s"), *View.SignalSymbols.ToString())
			: FString::Printf(TEXT("%s %s"), View.SignalScreen.X < 0.5 ? TEXT("◀") : TEXT("▶"), *View.SignalSymbols.ToString())));
		SignalText->SetColorAndOpacity(FSlateColor(View.SignalColor));
		if (UCanvasPanelSlot* SignalSlot = Cast<UCanvasPanelSlot>(SignalText->Slot))
		{
			SignalSlot->SetPosition(FVector2D(Clamped.X * Size.X, Clamped.Y * Size.Y - (View.bSignalOnScreen ? 46.0 : 0.0)));
		}
	}
}
