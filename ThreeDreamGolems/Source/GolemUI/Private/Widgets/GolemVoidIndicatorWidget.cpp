#include "Widgets/GolemVoidIndicatorWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Types/GolemElement.h"

TSharedRef<SWidget> UGolemVoidIndicatorWidget::RebuildWidget()
{
	if (WidgetTree == nullptr)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget == nullptr)
	{
		Frame = WidgetTree->ConstructWidget<UBorder>();
		Frame->SetPadding(FMargin(10.0f, 4.0f));
		Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
		WidgetTree->RootWidget = Frame;
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		Frame->SetContent(Column);
		Symbols = WidgetTree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = Symbols->GetFont();
		Font.Size = 26;
		Font.OutlineSettings.OutlineSize = 2;
		Font.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.9f);
		Symbols->SetFont(Font);
		Symbols->SetJustification(ETextJustify::Center);
		Column->AddChildToVerticalBox(Symbols)->SetHorizontalAlignment(HAlign_Center);
		Clock = WidgetTree->ConstructWidget<UProgressBar>();
		UVerticalBoxSlot* ClockSlot = Column->AddChildToVerticalBox(Clock);
		ClockSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
		Refresh();
	}
	return Super::RebuildWidget();
}

void UGolemVoidIndicatorWidget::SetView(const FGolemVoidIndicatorView& InView)
{
	View = InView;
	Refresh();
}

void UGolemVoidIndicatorWidget::Refresh()
{
	if (Frame == nullptr)
	{
		return;
	}
	const bool bShown = View.State != EGolemVoidIndicator::Hidden && View.State != EGolemVoidIndicator::Filled;
	Frame->SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!bShown)
	{
		return;
	}
	// The frame carries the colour the void needs, grey while it is locked; the symbols say which elements are still missing.
	const FLinearColor Needed = View.State == EGolemVoidIndicator::Dulled ? FLinearColor(0.45f, 0.45f, 0.45f) : GolemElements::DisplayColor(View.RequiredMask);
	Frame->SetBrush(FSlateRoundedBoxBrush(FLinearColor(0.02f, 0.02f, 0.03f, 0.8f), 6.0f, View.bSignalled ? FLinearColor::White : Needed,
		View.bSignalled ? 5.0f : 3.0f));
	Frame->SetBrushColor(FLinearColor::White);
	Symbols->SetText(FText::FromString(GolemHud::ElementSymbols(View.State == EGolemVoidIndicator::Dulled ? View.RequiredMask : View.MissingMask)));
	Symbols->SetColorAndOpacity(FSlateColor(Needed));
	const bool bClock = View.State == EGolemVoidIndicator::Primed || View.State == EGolemVoidIndicator::Dulled;
	Clock->SetVisibility(bClock ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	Clock->SetPercent(FMath::Clamp(View.TimeFraction, 0.0f, 1.0f));
	Clock->SetFillColorAndOpacity(View.State == EGolemVoidIndicator::Dulled ? FLinearColor(0.6f, 0.6f, 0.6f) : FLinearColor::White);
}
