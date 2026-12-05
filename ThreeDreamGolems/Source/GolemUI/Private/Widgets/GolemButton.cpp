#include "Widgets/GolemButton.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "CommonUITypes.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Engine/DataTable.h"
#include "InputCoreTypes.h"

namespace
{
	struct FGolemAcceptActionData : public FCommonInputActionDataBase
	{
		FGolemAcceptActionData()
		{
			DisplayName = FText::FromString(TEXT("Accept"));
			DefaultGamepadInputTypeInfo.SetKey(EKeys::Gamepad_FaceButton_Bottom);
		}
	};
}

UGolemButton::UGolemButton()
{
	SetIsFocusable(true);
	SetMinDimensions(0, 40);
}

bool UGolemButton::Initialize()
{
	if (AcceptInputTable == nullptr)
	{
		AcceptInputTable = NewObject<UDataTable>(this, TEXT("FocusedAcceptInput"), RF_Transient);
		AcceptInputTable->RowStruct = FCommonInputActionDataBase::StaticStruct();
		AcceptInputTable->AddRow(TEXT("Accept"), FGolemAcceptActionData());
	}
	// CommonButtonBase wraps the content that exists when Initialize runs, before Slate rebuilds it.
	if (WidgetTree == nullptr)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget == nullptr)
	{
		Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ButtonBackground"));
		Caption = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ButtonCaption"));
		Caption->SetText(CaptionText);
		Caption->SetAutoWrapText(true);
		Background->SetContent(Caption);
		WidgetTree->RootWidget = Background;
		RefreshStyle();
	}
	return Super::Initialize();
}

void UGolemButton::SetCaption(const FText& InCaption)
{
	CaptionText = InCaption;
	if (Caption != nullptr)
	{
		Caption->SetText(CaptionText);
	}
}

void UGolemButton::SetChosen(const bool bInChosen)
{
	bChosen = bInChosen;
	RefreshStyle();
}

void UGolemButton::SetFontSize(const int32 InSize)
{
	FontSize = FMath::Clamp(InSize, 8, 64);
	RefreshStyle();
}

void UGolemButton::RefreshStyle()
{
	if (Background == nullptr || Caption == nullptr)
	{
		return;
	}
	const bool bLit = bPointed || bFocused;
	const bool bOn = GetIsEnabled();
	const FLinearColor Outline = bLit ? FLinearColor::White : bChosen ? FLinearColor(1.0f, 0.85f, 0.3f) : FLinearColor(0.3f, 0.36f, 0.4f);
	const FLinearColor Fill = bLit ? FLinearColor(0.12f, 0.2f, 0.26f) : bChosen ? FLinearColor(0.2f, 0.17f, 0.08f) : FLinearColor(0.04f, 0.07f, 0.09f);
	Background->SetBrush(FSlateRoundedBoxBrush(Fill, 4.0f, Outline, bLit ? 3.0f : 2.0f));
	Background->SetBrushColor(FLinearColor::White);
	Background->SetPadding(FMargin(14.0f, 8.0f));
	FSlateFontInfo Font = Caption->GetFont();
	Font.Size = FontSize;
	Caption->SetFont(Font);
	Caption->SetColorAndOpacity(FSlateColor(bOn ? FLinearColor::White : FLinearColor(0.5f, 0.5f, 0.5f)));
}

void UGolemButton::NativeOnHovered()
{
	Super::NativeOnHovered();
	bPointed = true;
	RefreshStyle();
}

void UGolemButton::NativeOnUnhovered()
{
	Super::NativeOnUnhovered();
	bPointed = false;
	RefreshStyle();
}

void UGolemButton::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	if (AcceptInputTable != nullptr)
	{
		FDataTableRowHandle Accept;
		Accept.DataTable = AcceptInputTable;
		Accept.RowName = TEXT("Accept");
		// CommonUI sends the gamepad's accept to the focused button through this action.
		SetTriggeringInputAction(Accept);
	}
	bFocused = true;
	RefreshStyle();
}

void UGolemButton::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	SetTriggeringInputAction(FDataTableRowHandle());
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	bFocused = false;
	RefreshStyle();
}

void UGolemButton::NativeOnEnabled()
{
	Super::NativeOnEnabled();
	RefreshStyle();
}

void UGolemButton::NativeOnDisabled()
{
	Super::NativeOnDisabled();
	RefreshStyle();
}

void UGolemButton::NativeDestruct()
{
	SetTriggeringInputAction(FDataTableRowHandle());
	Super::NativeDestruct();
}
