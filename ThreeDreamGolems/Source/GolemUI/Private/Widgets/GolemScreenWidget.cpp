#include "Widgets/GolemScreenWidget.h"

#include "Blueprint/WidgetTree.h"
#include "CommonInputModeTypes.h"
#include "Components/Border.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"
#include "Settings/GolemGameUserSettings.h"
#include "Widgets/GolemButton.h"

UGolemScreenWidget::UGolemScreenWidget()
{
	// Escape and the gamepad's back button are handled here: the project has no CommonUI back-action asset.
	bIsBackHandler = false;
	bIsModal = true;
	bSupportsActivationFocus = true;
	bAutoActivate = false;
}

TOptional<FUIInputConfig> UGolemScreenWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture, false);
}

TSharedRef<SWidget> UGolemScreenWidget::RebuildWidget()
{
	if (WidgetTree == nullptr)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget == nullptr)
	{
		UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>();
		Scale->SetStretch(EStretch::ScaleToFit);
		WidgetTree->RootWidget = Scale;
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(1100.0f);
		Size->SetHeightOverride(760.0f);
		Scale->SetContent(Size);
		UBorder* Frame = WidgetTree->ConstructWidget<UBorder>();
		Frame->SetPadding(FMargin(28.0f, 22.0f));
		Frame->SetBrushColor(FLinearColor(0.016f, 0.021f, 0.028f, 0.96f));
		Size->SetContent(Frame);
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		Frame->SetContent(Column);
		TitleText = WidgetTree->ConstructWidget<UTextBlock>();
		TitleText->SetAutoWrapText(true);
		TitleText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.3f)));
		Column->AddChildToVerticalBox(TitleText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		Scroll = WidgetTree->ConstructWidget<UScrollBox>();
		UVerticalBoxSlot* ScrollSlot = Column->AddChildToVerticalBox(Scroll);
		ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Body = WidgetTree->ConstructWidget<UVerticalBox>();
		Scroll->AddChild(Body);
		HintText = WidgetTree->ConstructWidget<UTextBlock>();
		HintText->SetAutoWrapText(true);
		HintText->SetColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.6f, 0.58f)));
		Column->AddChildToVerticalBox(HintText)->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));
		Rebuild();
	}
	return Super::RebuildWidget();
}

void UGolemScreenWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
}

void UGolemScreenWidget::SetModel(const FGolemScreenModel& InModel)
{
	// Remember where the player was, so a refreshed screen does not throw the focus back to its top.
	FocusAction = NAME_None;
	FocusArgument = INDEX_NONE;
	if (GetOwningPlayer() != nullptr)
	{
		for (int32 Index = 0; Index < Buttons.Num(); ++Index)
		{
			if (Buttons[Index] != nullptr && Model.Elements.IsValidIndex(ButtonElements[Index])
				&& (Buttons[Index]->HasUserFocus(GetOwningPlayer()) || Buttons[Index]->HasUserFocusedDescendants(GetOwningPlayer())))
			{
				FocusAction = Model.Elements[ButtonElements[Index]].ActionId;
				FocusArgument = Model.Elements[ButtonElements[Index]].Argument;
			}
		}
	}
	Model = InModel;
	Rebuild();
	if (IsActivated() && GetOwningPlayer() != nullptr)
	{
		if (UWidget* Target = NativeGetDesiredFocusTarget())
		{
			Target->SetUserFocus(GetOwningPlayer());
		}
	}
}

void UGolemScreenWidget::Rebuild()
{
	if (WidgetTree == nullptr || Body == nullptr)
	{
		return;
	}
	const UGolemGameUserSettings* Settings = UGolemGameUserSettings::Get();
	const float TextScale = Settings != nullptr ? FMath::Clamp(Settings->TextScale, 0.75f, 1.5f) : 1.0f;
	const auto Sized = [TextScale](UTextBlock* Text, const int32 Size)
	{
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = FMath::RoundToInt(Size * TextScale);
		Text->SetFont(Font);
	};
	TitleText->SetText(Model.Title);
	Sized(TitleText, 30);
	HintText->SetText(Model.Hint);
	Sized(HintText, 14);
	Body->ClearChildren();
	Buttons.Reset();
	ButtonElements.Reset();
	for (int32 Index = 0; Index < Model.Elements.Num(); ++Index)
	{
		const FGolemScreenElement& Element = Model.Elements[Index];
		switch (Element.Kind)
		{
		case EGolemScreenElement::Button:
		{
			UGolemButton* Button = WidgetTree->ConstructWidget<UGolemButton>();
			Button->SetCaption(Element.Text);
			Button->SetFontSize(FMath::RoundToInt(18 * TextScale));
			Button->SetChosen(Element.bSelected);
			Button->SetIsEnabled(Element.bEnabled);
			Button->OnClicked().AddWeakLambda(this, [this, Index]() { HandleButton(Index); });
			Body->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 3.0f));
			Buttons.Add(Button);
			ButtonElements.Add(Index);
			break;
		}
		case EGolemScreenElement::Space:
		{
			USpacer* Gap = WidgetTree->ConstructWidget<USpacer>();
			Gap->SetSize(FVector2D(1.0, 14.0));
			Body->AddChildToVerticalBox(Gap);
			break;
		}
		default:
		{
			UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
			Text->SetAutoWrapText(true);
			Text->SetText(Element.Text);
			Text->SetColorAndOpacity(FSlateColor(Element.Color));
			Sized(Text, Element.Kind == EGolemScreenElement::Heading ? 20 : 17);
			Body->AddChildToVerticalBox(Text)->SetPadding(FMargin(0.0f, Element.Kind == EGolemScreenElement::Heading ? 12.0f : 3.0f, 0.0f, 3.0f));
			break;
		}
		}
	}
}

void UGolemScreenWidget::HandleButton(const int32 ElementIndex)
{
	if (Model.Elements.IsValidIndex(ElementIndex) && Model.Elements[ElementIndex].bEnabled)
	{
		// Copy first: the owner may answer by giving this screen a new model.
		const FName ActionId = Model.Elements[ElementIndex].ActionId;
		const int32 Argument = Model.Elements[ElementIndex].Argument;
		OnAction.Broadcast(ActionId, Argument);
	}
}

bool UGolemScreenWidget::ChooseAction(const FName ActionId, const int32 Argument)
{
	const int32 Index = Model.Elements.IndexOfByPredicate([ActionId, Argument](const FGolemScreenElement& Element)
	{
		return Element.Kind == EGolemScreenElement::Button && Element.ActionId == ActionId && Element.Argument == Argument;
	});
	if (Index == INDEX_NONE || !Model.Elements[Index].bEnabled)
	{
		return false;
	}
	HandleButton(Index);
	return true;
}

bool UGolemScreenWidget::RequestClose()
{
	if (!Model.bCanClose)
	{
		return false;
	}
	OnAction.Broadcast(GolemScreens::Close, INDEX_NONE);
	return true;
}

UWidget* UGolemScreenWidget::NativeGetDesiredFocusTarget() const
{
	// Keep the focus where it is while CommonUI asks again (it does on every change of input device).
	if (IsActivated() && GetOwningPlayer() != nullptr)
	{
		for (UGolemButton* Button : Buttons)
		{
			if (Button != nullptr && Button->GetIsEnabled() && (Button->HasUserFocus(GetOwningPlayer()) || Button->HasUserFocusedDescendants(GetOwningPlayer())))
			{
				return Button;
			}
		}
	}
	UGolemButton* First = nullptr;
	UGolemButton* Chosen = nullptr;
	for (int32 Index = 0; Index < Buttons.Num(); ++Index)
	{
		UGolemButton* Button = Buttons[Index];
		if (Button == nullptr || !Button->GetIsEnabled() || !Model.Elements.IsValidIndex(ButtonElements[Index]))
		{
			continue;
		}
		const FGolemScreenElement& Element = Model.Elements[ButtonElements[Index]];
		if (!FocusAction.IsNone() && Element.ActionId == FocusAction && Element.Argument == FocusArgument)
		{
			return Button;
		}
		First = First != nullptr ? First : Button;
		Chosen = Chosen != nullptr || !Element.bSelected ? Chosen : Button;
	}
	return Chosen != nullptr ? Chosen : First;
}

FReply UGolemScreenWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right)
	{
		RequestClose();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

bool UGolemScreenWidget::NativeOnHandleBackAction()
{
	return RequestClose();
}
