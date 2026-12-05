#pragma once

#include "CoreMinimal.h"
#include "Day/GolemDayActions.h"
#include "Districts/GolemDistrictTypes.h"
#include "Dream/GolemDreamViews.h"
#include "Session/GolemSessionSubsystem.h"

class UGolemRoomModel;

/** What one row of a screen is. */
enum class EGolemScreenElement : uint8
{
	/** A line of text. */
	Line,
	/** A smaller heading above a group of rows. */
	Heading,
	/** Something the player can choose: it carries an action. */
	Button,
	/** Empty space between groups. */
	Space
};

/** One row of a screen: text, and for a button the action it asks for. */
struct GOLEMUI_API FGolemScreenElement
{
	EGolemScreenElement Kind = EGolemScreenElement::Line;
	FText Text;

	/** What choosing this button asks for; the owner of the screen decides what it means. */
	FName ActionId;

	/** A number the action needs: a shelf place, a Golem slot, a room of the list. */
	int32 Argument = INDEX_NONE;

	/** A button that is shown but cannot be chosen right now; its text says why. */
	bool bEnabled = true;

	/** The row the player's choice sits on in a list (the selected room, the selected Golem). */
	bool bSelected = false;
	FLinearColor Color = FLinearColor(0.85f, 0.85f, 0.78f);

	static FGolemScreenElement Line(const FText& InText, const FLinearColor& InColor = FLinearColor(0.85f, 0.85f, 0.78f));
	static FGolemScreenElement Heading(const FText& InText);
	static FGolemScreenElement Button(const FText& InText, FName InActionId, int32 InArgument = INDEX_NONE, bool bInEnabled = true,
		bool bInSelected = false);
	static FGolemScreenElement Space();
};

/**
 * A whole screen as data: a title, rows, and a line of hints. The screens of DEV_SPEC section 15
 * that are lists of things to read and to choose (shop, forge, notebook, city map, night result,
 * room, pause) are all built as such a model from game state, with every word taken from the text
 * table. One widget draws any of them in the working style; the art track restyles that widget.
 * Building a model needs no widget and no world, so the content of every screen is tested as data.
 */
struct GOLEMUI_API FGolemScreenModel
{
	/** Which screen this is: "Shop", "Forge", "Notebook", "CityMap", "NightResult", "Room", "Pause". */
	FName ScreenId;
	FText Title;
	TArray<FGolemScreenElement> Elements;

	/** Last line: what the keys do. */
	FText Hint;

	/** False for a screen that stays until the game takes it away. */
	bool bCanClose = true;

	const FGolemScreenElement* FindButton(FName ActionId, int32 Argument = INDEX_NONE) const;
	int32 CountButtons() const;

	/** Every row's text, top to bottom, the title first: what tests and logs read. */
	TArray<FString> ToLines() const;
};

/** One book on the witch Princess's shelf as the shop screen shows it. */
struct GOLEMUI_API FGolemShopOffer
{
	FName BookId;
	int32 Price = 0;
	bool bSold = false;
};

/** What the shop screen needs to know (DEV_SPEC section 15, "Cửa hàng phù thủy"). */
struct GOLEMUI_API FGolemShopView
{
	/** The Golem that is shopping. */
	FName HeroId;
	int32 DreamCoin = 0;
	TArray<FGolemShopOffer> Offers;

	/** Books in the bag, and how many it holds. */
	TArray<FName> Bag;
	int32 BagSize = 4;

	/** A single player can go from Golem to Golem to buy for each. */
	bool bCanSwitchGolem = false;

	/** The host's answer to the last purchase, when it was a refusal. */
	FText LastRefusal;
};

/** What the forge screen needs to know (DEV_SPEC section 15, "Lò rèn"). */
struct GOLEMUI_API FGolemForgeView
{
	FName HeroId;
	int32 DreamCoin = 0;
	int32 WeaponTier = 1;

	/** The highest tier this forge can make. */
	int32 MaxTier = 1;

	/** Price of the next tier; 0 when there is none. */
	int32 NextPrice = 0;
	int32 HoursLeft = 0;

	/** False while the district has lost its colour. */
	bool bOpen = true;
	FText LastRefusal;
};

/** One line of a conversation as the dialogue screen shows it (DEV_SPEC section 16, short talks by day). */
struct GOLEMUI_API FGolemDialogueView
{
	/** The conversation and where it stands; together they name the rows of the text table. */
	FName ConversationId;
	FName NodeId;

	/** Who speaks: the row "Speaker.<id>". */
	FName SpeakerId;

	/** The answers the line offers; empty for a line that simply goes on. */
	TArray<FName> Choices;

	/** The host moves a shared conversation on; a guest reads along. */
	bool bHost = false;

	/** What is shown when the table has no row for the line. */
	FText Fallback;
};

/** One district on the city map. */
struct GOLEMUI_API FGolemCityMapDistrict
{
	FName DistrictId;
	EGolemDistrictState State = EGolemDistrictState::Locked;

	/** Highest difficulty won here; 0 when none. */
	int32 ClearedDifficulty = 0;
	bool bSuggested = false;
};

namespace GolemScreens
{
	/** Actions the screens ask for. */
	GOLEMUI_API extern const FName Close;
	GOLEMUI_API extern const FName BuyBook;
	GOLEMUI_API extern const FName NextGolem;
	GOLEMUI_API extern const FName UpgradeWeapon;
	GOLEMUI_API extern const FName HostRoom;
	GOLEMUI_API extern const FName RefreshRooms;
	GOLEMUI_API extern const FName SelectRoom;
	GOLEMUI_API extern const FName SelectGolem;
	GOLEMUI_API extern const FName EnterRoom;
	GOLEMUI_API extern const FName LeaveRoom;
	GOLEMUI_API extern const FName ToggleLanguage;
	GOLEMUI_API extern const FName OpenNotebook;
	GOLEMUI_API extern const FName OpenCityMap;
	GOLEMUI_API extern const FName Quit;
	GOLEMUI_API extern const FName DialogueNext;
	GOLEMUI_API extern const FName DialogueChoice;

	/** From a screen that cannot be closed (a conversation) to the menu, so a player can always leave the room. */
	GOLEMUI_API extern const FName OpenMenu;

	/** Name of a Golem, book, tarot card or district as the text table has it; the id when it has no row. */
	GOLEMUI_API FText HeroName(FName HeroId);
	GOLEMUI_API FText BookName(FName BookId);
	GOLEMUI_API FText TarotName(FName CardId);
	GOLEMUI_API FText DistrictName(FName DistrictId);

	GOLEMUI_API FGolemScreenModel Shop(const FGolemShopView& View);
	GOLEMUI_API FGolemScreenModel Forge(const FGolemForgeView& View);
	GOLEMUI_API FGolemScreenModel Notebook(const FGolemWorldProgress& World, const FGolemNotebook& Notebook, const FGolemDescribeGuardian& Describe);
	GOLEMUI_API FGolemScreenModel CityMap(const TArray<FGolemCityMapDistrict>& Districts, int32 DayNumber);
	GOLEMUI_API FGolemScreenModel NightResult(const FGolemNightResult& Result, bool bStoneRewardNew);
	GOLEMUI_API FGolemScreenModel Room(const UGolemRoomModel& Model);
	GOLEMUI_API FGolemScreenModel Pause(EGolemSessionRole Role);

	/** The rows a conversation's line and answers are read from: "Dialogue.<conversation>.<node>" and "...<node>.<choice>". */
	GOLEMUI_API FName DialogueLineKey(FName ConversationId, FName NodeId);
	GOLEMUI_API FName DialogueChoiceKey(FName ConversationId, FName NodeId, FName ChoiceId);
	GOLEMUI_API FGolemScreenModel Dialogue(const FGolemDialogueView& View);
}
