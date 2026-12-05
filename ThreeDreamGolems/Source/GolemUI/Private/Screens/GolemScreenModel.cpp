#include "Screens/GolemScreenModel.h"

#include "Rooms/GolemRoomModel.h"
#include "Text/GolemText.h"

const FName GolemScreens::Close(TEXT("Close"));
const FName GolemScreens::BuyBook(TEXT("BuyBook"));
const FName GolemScreens::NextGolem(TEXT("NextGolem"));
const FName GolemScreens::UpgradeWeapon(TEXT("UpgradeWeapon"));
const FName GolemScreens::HostRoom(TEXT("HostRoom"));
const FName GolemScreens::RefreshRooms(TEXT("RefreshRooms"));
const FName GolemScreens::SelectRoom(TEXT("SelectRoom"));
const FName GolemScreens::SelectGolem(TEXT("SelectGolem"));
const FName GolemScreens::EnterRoom(TEXT("EnterRoom"));
const FName GolemScreens::LeaveRoom(TEXT("LeaveRoom"));
const FName GolemScreens::ToggleLanguage(TEXT("ToggleLanguage"));
const FName GolemScreens::OpenNotebook(TEXT("OpenNotebook"));
const FName GolemScreens::OpenCityMap(TEXT("OpenCityMap"));
const FName GolemScreens::Quit(TEXT("Quit"));
const FName GolemScreens::DialogueNext(TEXT("DialogueNext"));
const FName GolemScreens::DialogueChoice(TEXT("DialogueChoice"));
const FName GolemScreens::OpenMenu(TEXT("OpenMenu"));

namespace
{
	const FLinearColor GolemGold(1.0f, 0.85f, 0.3f);
	const FLinearColor GolemWarn(1.0f, 0.55f, 0.35f);
	const FLinearColor GolemDim(0.6f, 0.6f, 0.58f);

	FString GolemNumberText(const int32 Value)
	{
		return FString::FromInt(Value);
	}

	FText GolemNamed(const TCHAR* Prefix, const FName Id)
	{
		return GolemText::GetOr(FName(*(FString(Prefix) + Id.ToString())), Id.ToString());
	}
}

FGolemScreenElement FGolemScreenElement::Line(const FText& InText, const FLinearColor& InColor)
{
	FGolemScreenElement Element;
	Element.Text = InText;
	Element.Color = InColor;
	return Element;
}

FGolemScreenElement FGolemScreenElement::Heading(const FText& InText)
{
	FGolemScreenElement Element;
	Element.Kind = EGolemScreenElement::Heading;
	Element.Text = InText;
	Element.Color = GolemGold;
	return Element;
}

FGolemScreenElement FGolemScreenElement::Button(const FText& InText, const FName InActionId, const int32 InArgument, const bool bInEnabled,
	const bool bInSelected)
{
	FGolemScreenElement Element;
	Element.Kind = EGolemScreenElement::Button;
	Element.Text = InText;
	Element.ActionId = InActionId;
	Element.Argument = InArgument;
	Element.bEnabled = bInEnabled;
	Element.bSelected = bInSelected;
	return Element;
}

FGolemScreenElement FGolemScreenElement::Space()
{
	FGolemScreenElement Element;
	Element.Kind = EGolemScreenElement::Space;
	return Element;
}

const FGolemScreenElement* FGolemScreenModel::FindButton(const FName ActionId, const int32 Argument) const
{
	return Elements.FindByPredicate([ActionId, Argument](const FGolemScreenElement& Element)
	{
		return Element.Kind == EGolemScreenElement::Button && Element.ActionId == ActionId && Element.Argument == Argument;
	});
}

int32 FGolemScreenModel::CountButtons() const
{
	int32 Count = 0;
	for (const FGolemScreenElement& Element : Elements)
	{
		Count += Element.Kind == EGolemScreenElement::Button ? 1 : 0;
	}
	return Count;
}

TArray<FString> FGolemScreenModel::ToLines() const
{
	TArray<FString> Lines;
	Lines.Add(Title.ToString());
	for (const FGolemScreenElement& Element : Elements)
	{
		if (Element.Kind == EGolemScreenElement::Button)
		{
			Lines.Add(FString::Printf(TEXT("%s[%s]%s"), Element.bSelected ? TEXT("> ") : TEXT(""), *Element.Text.ToString(),
				Element.bEnabled ? TEXT("") : TEXT(" (off)")));
		}
		else if (Element.Kind != EGolemScreenElement::Space)
		{
			Lines.Add(Element.Text.ToString());
		}
	}
	return Lines;
}

FText GolemScreens::HeroName(const FName HeroId)
{
	return GolemNamed(TEXT("Hero."), HeroId);
}

FText GolemScreens::BookName(const FName BookId)
{
	return GolemNamed(TEXT("Book."), BookId);
}

FText GolemScreens::TarotName(const FName CardId)
{
	return GolemNamed(TEXT("Tarot."), CardId);
}

FText GolemScreens::DistrictName(const FName DistrictId)
{
	return GolemNamed(TEXT("District."), DistrictId);
}

FGolemScreenModel GolemScreens::Shop(const FGolemShopView& View)
{
	FGolemScreenModel Model;
	Model.ScreenId = TEXT("Shop");
	Model.Title = GolemText::Get(TEXT("Screen.Shop.Title"));
	Model.Hint = GolemText::Get(TEXT("Screen.Hint.Choose"));
	Model.Elements.Add(FGolemScreenElement::Line(GolemText::Format(TEXT("Screen.Shop.Buyer"),
		{ HeroName(View.HeroId).ToString(), GolemNumberText(View.DreamCoin) }), GolemGold));
	const bool bBagFull = View.Bag.Num() >= View.BagSize;
	Model.Elements.Add(FGolemScreenElement::Heading(GolemText::Get(TEXT("Screen.Shop.Shelf"))));
	for (int32 Index = 0; Index < View.Offers.Num(); ++Index)
	{
		const FGolemShopOffer& Offer = View.Offers[Index];
		const FString Name = BookName(Offer.BookId).ToString();
		// A book that cannot be bought stays on the shelf with the reason in its row.
		const FName Row = Offer.bSold ? TEXT("Screen.Shop.OfferSold") : bBagFull ? TEXT("Screen.Shop.OfferBagFull")
			: Offer.Price > View.DreamCoin ? TEXT("Screen.Shop.OfferTooDear") : TEXT("Screen.Shop.Offer");
		Model.Elements.Add(FGolemScreenElement::Button(GolemText::Format(Row, { Name, GolemNumberText(Offer.Price) }), BuyBook, Index,
			Row == TEXT("Screen.Shop.Offer")));
	}
	if (View.Offers.IsEmpty())
	{
		Model.Elements.Add(FGolemScreenElement::Line(GolemText::Get(TEXT("Screen.Shop.Empty")), GolemDim));
	}
	Model.Elements.Add(FGolemScreenElement::Heading(GolemText::Format(TEXT("Screen.Shop.Bag"),
		{ GolemNumberText(View.Bag.Num()), GolemNumberText(View.BagSize) })));
	for (const FName BookId : View.Bag)
	{
		Model.Elements.Add(FGolemScreenElement::Line(BookName(BookId)));
	}
	if (View.Bag.IsEmpty())
	{
		Model.Elements.Add(FGolemScreenElement::Line(GolemText::Get(TEXT("Screen.Shop.BagEmpty")), GolemDim));
	}
	// Dream stones are sold here too (DEV_SPEC section 15); they arrive with the content milestone.
	Model.Elements.Add(FGolemScreenElement::Heading(GolemText::Get(TEXT("Screen.Shop.Stones"))));
	Model.Elements.Add(FGolemScreenElement::Line(GolemText::Get(TEXT("Screen.Stones.NotYet")), GolemDim));
	if (!View.LastRefusal.IsEmpty())
	{
		Model.Elements.Add(FGolemScreenElement::Line(View.LastRefusal, GolemWarn));
	}
	Model.Elements.Add(FGolemScreenElement::Space());
	if (View.bCanSwitchGolem)
	{
		Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Shop.NextGolem")), NextGolem));
	}
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Close")), Close));
	return Model;
}

FGolemScreenModel GolemScreens::Forge(const FGolemForgeView& View)
{
	FGolemScreenModel Model;
	Model.ScreenId = TEXT("Forge");
	Model.Title = GolemText::Get(TEXT("Screen.Forge.Title"));
	Model.Hint = GolemText::Get(TEXT("Screen.Hint.Choose"));
	Model.Elements.Add(FGolemScreenElement::Line(GolemText::Format(TEXT("Screen.Forge.Owner"),
		{ HeroName(View.HeroId).ToString(), GolemNumberText(View.DreamCoin) }), GolemGold));
	Model.Elements.Add(FGolemScreenElement::Line(GolemText::Format(TEXT("Screen.Forge.Tier"),
		{ GolemNumberText(View.WeaponTier), GolemNumberText(View.MaxTier) })));
	Model.Elements.Add(FGolemScreenElement::Line(GolemText::Format(TEXT("Screen.Forge.Hours"), { GolemNumberText(View.HoursLeft) })));
	const bool bTop = View.WeaponTier >= View.MaxTier || View.NextPrice <= 0;
	const FName Row = !View.bOpen ? TEXT("Screen.Forge.Closed") : bTop ? TEXT("Screen.Forge.Top") : View.HoursLeft <= 0 ? TEXT("Screen.Forge.NoHour")
		: View.NextPrice > View.DreamCoin ? TEXT("Screen.Forge.TooDear") : TEXT("Screen.Forge.Upgrade");
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Format(Row, { GolemNumberText(View.WeaponTier + 1), GolemNumberText(View.NextPrice) }),
		UpgradeWeapon, INDEX_NONE, Row == TEXT("Screen.Forge.Upgrade")));
	// The sockets for dream stones are part of this screen (DEV_SPEC section 15); the stones arrive with the content milestone.
	Model.Elements.Add(FGolemScreenElement::Heading(GolemText::Get(TEXT("Screen.Forge.Sockets"))));
	Model.Elements.Add(FGolemScreenElement::Line(GolemText::Get(TEXT("Screen.Stones.NotYet")), GolemDim));
	if (!View.LastRefusal.IsEmpty())
	{
		Model.Elements.Add(FGolemScreenElement::Line(View.LastRefusal, GolemWarn));
	}
	Model.Elements.Add(FGolemScreenElement::Space());
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Close")), Close));
	return Model;
}

FGolemScreenModel GolemScreens::Notebook(const FGolemWorldProgress& World, const FGolemNotebook& Notebook, const FGolemDescribeGuardian& Describe)
{
	FGolemScreenModel Model;
	Model.ScreenId = TEXT("Notebook");
	Model.Hint = GolemText::Get(TEXT("Screen.Hint.Read"));
	const FText Met = GolemText::Get(TEXT("View.Notebook.Met"));
	const FText Story = GolemText::Get(TEXT("View.Notebook.Story"));
	const TArray<FText> Lines = GolemDreamViews::NotebookLines(World, Notebook, Describe);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		if (Index == 0)
		{
			Model.Title = Lines[Index];
		}
		else if (Lines[Index].EqualTo(Met) || Lines[Index].EqualTo(Story))
		{
			Model.Elements.Add(FGolemScreenElement::Heading(Lines[Index]));
		}
		else
		{
			Model.Elements.Add(FGolemScreenElement::Line(Lines[Index]));
		}
	}
	Model.Elements.Add(FGolemScreenElement::Space());
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Close")), Close));
	return Model;
}

FGolemScreenModel GolemScreens::CityMap(const TArray<FGolemCityMapDistrict>& Districts, const int32 DayNumber)
{
	FGolemScreenModel Model;
	Model.ScreenId = TEXT("CityMap");
	Model.Title = GolemText::Format(TEXT("Screen.Map.Title"), { GolemNumberText(DayNumber) });
	Model.Hint = GolemText::Get(TEXT("Screen.Hint.Read"));
	for (const FGolemCityMapDistrict& District : Districts)
	{
		const FString Name = DistrictName(District.DistrictId).ToString();
		const FString State = GolemDreamViews::StateName(District.State).ToString();
		FText Line = District.State == EGolemDistrictState::Locked ? GolemText::Format(TEXT("Screen.Map.Locked"), { Name })
			: District.ClearedDifficulty > 0 ? GolemText::Format(TEXT("Screen.Map.Won"), { Name, State, GolemNumberText(District.ClearedDifficulty) })
			: GolemText::Format(TEXT("Screen.Map.Open"), { Name, State });
		if (District.bSuggested)
		{
			Line = GolemText::Format(TEXT("Screen.Map.Suggested"), { Line.ToString() });
		}
		Model.Elements.Add(FGolemScreenElement::Line(Line, District.State == EGolemDistrictState::Locked ? GolemDim
			: District.State == EGolemDistrictState::Critical ? GolemWarn : FLinearColor(0.85f, 0.85f, 0.78f)));
	}
	if (Districts.IsEmpty())
	{
		Model.Elements.Add(FGolemScreenElement::Line(GolemText::Get(TEXT("Screen.Map.Empty")), GolemDim));
	}
	Model.Elements.Add(FGolemScreenElement::Space());
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Close")), Close));
	return Model;
}

FGolemScreenModel GolemScreens::NightResult(const FGolemNightResult& Result, const bool bStoneRewardNew)
{
	FGolemScreenModel Model;
	Model.ScreenId = TEXT("NightResult");
	Model.Hint = GolemText::Get(TEXT("Screen.Hint.Read"));
	const TArray<FText> Lines = GolemDreamViews::NightResultLines(Result);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		if (Index == 0)
		{
			Model.Title = Lines[Index];
		}
		else
		{
			Model.Elements.Add(FGolemScreenElement::Line(Lines[Index]));
		}
	}
	if (bStoneRewardNew)
	{
		Model.Elements.Add(FGolemScreenElement::Line(GolemText::Get(TEXT("Screen.Result.StoneReward")), GolemGold));
	}
	Model.Elements.Add(FGolemScreenElement::Space());
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Close")), Close));
	return Model;
}

FGolemScreenModel GolemScreens::Room(const UGolemRoomModel& Rooms)
{
	FGolemScreenModel Model;
	Model.ScreenId = TEXT("Room");
	Model.Title = GolemText::Get(TEXT("Room.Title"));
	Model.Hint = GolemText::Get(TEXT("Screen.Hint.Choose"));
	Model.bCanClose = false;
	if (!Rooms.GetNotice().IsEmpty())
	{
		Model.Elements.Add(FGolemScreenElement::Line(Rooms.GetNotice().ToText(), GolemWarn));
	}
	const bool bIdle = Rooms.GetStatus() == EGolemRoomStatus::Idle;
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Room.Host")), HostRoom, INDEX_NONE, bIdle));
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Room.Refresh")), RefreshRooms, INDEX_NONE, bIdle));
	Model.Elements.Add(FGolemScreenElement::Heading(GolemText::Get(TEXT("Screen.Room.List"))));
	for (int32 Index = 0; Index < Rooms.GetRooms().Num(); ++Index)
	{
		const FGolemSessionInfo& Room = Rooms.GetRooms()[Index];
		FGolemLine Why;
		FString Line = UGolemRoomModel::DescribeRoom(Room).ToText().ToString();
		if (!UGolemRoomModel::CanEnter(Room, &Why))
		{
			Line += TEXT("  (") + Why.ToText().ToString() + TEXT(")");
		}
		Model.Elements.Add(FGolemScreenElement::Button(FText::FromString(Line), SelectRoom, Index, bIdle, Index == Rooms.GetSelectedRoom()));
	}
	if (Rooms.GetRooms().IsValidIndex(Rooms.GetSelectedRoom()))
	{
		// Which Golem to take: any free one, or one of the room's free Golems by name.
		Model.Elements.Add(FGolemScreenElement::Heading(GolemText::Get(TEXT("Screen.Room.Golem"))));
		Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Room.Golem.Any")), SelectGolem, INDEX_NONE, bIdle,
			Rooms.GetSelectedGolem() == INDEX_NONE));
		for (const int32 Slot : UGolemRoomModel::FreeGolems(Rooms.GetRooms()[Rooms.GetSelectedRoom()]))
		{
			Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(FName(*FString::Printf(TEXT("Room.Golem.%d"), Slot))), SelectGolem, Slot,
				bIdle, Rooms.GetSelectedGolem() == Slot));
		}
		Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Room.Enter")), EnterRoom, INDEX_NONE,
			bIdle && UGolemRoomModel::CanEnter(Rooms.GetRooms()[Rooms.GetSelectedRoom()])));
	}
	if (!Rooms.GetStatusLine().IsEmpty())
	{
		Model.Elements.Add(FGolemScreenElement::Line(Rooms.GetStatusLine().ToText(), bIdle ? GolemWarn : GolemGold));
	}
	Model.Elements.Add(FGolemScreenElement::Space());
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Language")), ToggleLanguage));
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Quit")), Quit));
	return Model;
}

FName GolemScreens::DialogueLineKey(const FName ConversationId, const FName NodeId)
{
	return FName(*FString::Printf(TEXT("Dialogue.%s.%s"), *ConversationId.ToString(), *NodeId.ToString()));
}

FName GolemScreens::DialogueChoiceKey(const FName ConversationId, const FName NodeId, const FName ChoiceId)
{
	return FName(*FString::Printf(TEXT("Dialogue.%s.%s.%s"), *ConversationId.ToString(), *NodeId.ToString(), *ChoiceId.ToString()));
}

FGolemScreenModel GolemScreens::Dialogue(const FGolemDialogueView& View)
{
	FGolemScreenModel Model;
	Model.ScreenId = TEXT("Dialogue");
	// A conversation is finished by going through it, not by closing the screen.
	Model.bCanClose = false;
	Model.Title = GolemNamed(TEXT("Speaker."), View.SpeakerId);
	Model.Hint = GolemText::Get(View.bHost ? TEXT("Screen.Dialogue.Hint") : TEXT("Screen.Dialogue.HostAdvances"));
	const FName LineKey = DialogueLineKey(View.ConversationId, View.NodeId);
	Model.Elements.Add(FGolemScreenElement::Line(GolemText::Has(LineKey) ? GolemText::Get(LineKey) : View.Fallback));
	Model.Elements.Add(FGolemScreenElement::Space());
	if (View.bHost)
	{
		for (int32 Index = 0; Index < View.Choices.Num(); ++Index)
		{
			const FName ChoiceKey = DialogueChoiceKey(View.ConversationId, View.NodeId, View.Choices[Index]);
			Model.Elements.Add(FGolemScreenElement::Button(GolemText::GetOr(ChoiceKey, View.Choices[Index].ToString()), DialogueChoice, Index));
		}
		if (View.Choices.IsEmpty())
		{
			Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Dialogue.Next")), DialogueNext));
		}
		Model.Elements.Add(FGolemScreenElement::Space());
	}
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Dialogue.Menu")), OpenMenu));
	return Model;
}

FGolemScreenModel GolemScreens::Pause(const EGolemSessionRole Role)
{
	FGolemScreenModel Model;
	Model.ScreenId = TEXT("Pause");
	Model.Title = GolemText::Get(TEXT("Screen.Pause.Title"));
	Model.Hint = GolemText::Get(TEXT("Screen.Hint.Choose"));
	// A room goes on while one player reads this: the host decides for everybody, nothing stops.
	Model.Elements.Add(FGolemScreenElement::Line(GolemText::Get(Role == EGolemSessionRole::Host ? TEXT("Screen.Pause.Host")
		: Role == EGolemSessionRole::Guest ? TEXT("Screen.Pause.Guest") : TEXT("Screen.Pause.Solo")), GolemDim));
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Pause.Resume")), Close));
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Pause.Notebook")), OpenNotebook));
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Pause.Map")), OpenCityMap));
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(TEXT("Screen.Language")), ToggleLanguage));
	Model.Elements.Add(FGolemScreenElement::Button(GolemText::Get(Role == EGolemSessionRole::Host ? TEXT("Screen.Pause.LeaveHost")
		: TEXT("Screen.Pause.Leave")), LeaveRoom));
	return Model;
}
