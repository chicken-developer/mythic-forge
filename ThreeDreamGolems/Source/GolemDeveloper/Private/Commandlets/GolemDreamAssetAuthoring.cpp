#include "Commandlets/GolemDreamAssetAuthoring.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Definitions/GolemConversationDefinition.h"
#include "Definitions/GolemDistrictDefinition.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Definitions/GolemPhaseRulesDefinition.h"
#include "Engine/DataTable.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "Onboarding/GolemOnboarding.h"
#include "Misc/Paths.h"
#include "Tags/GolemGameplayTags.h"
#include "Types/GolemElement.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Xenon/GolemXenonDefinition.h"

DEFINE_LOG_CATEGORY_STATIC(LogGolemDreamAuthoring, Log, All);

namespace GolemDreamAssetAuthoring
{
	const TCHAR* Root = TEXT("/Game/Golem/Definitions/Dream/");

	bool SaveAsset(UObject* Asset)
	{
		UPackage* Package = Asset->GetPackage();
		const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);
		Asset->SetFlags(RF_Public | RF_Standalone);
		Package->MarkPackageDirty();
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		Args.SaveFlags = SAVE_NoError;
		const bool bSaved = UPackage::SavePackage(Package, Asset, *Filename, Args) && IFileManager::Get().FileSize(*Filename) > 0;
		UE_CLOG(!bSaved, LogGolemDreamAuthoring, Error, TEXT("Could not save %s."), *Filename);
		UE_CLOG(bSaved, LogGolemDreamAuthoring, Display, TEXT("Saved %s."), *Filename);
		return bSaved;
	}

	template <typename AssetType>
	AssetType* FindOrCreate(const FString& PackageName, bool& bOutCreated)
	{
		bOutCreated = false;
		const bool bExists = FPackageName::DoesPackageExist(PackageName);
		UPackage* Package = bExists ? LoadPackage(nullptr, *PackageName, LOAD_None) : CreatePackage(*PackageName);
		if (Package == nullptr)
		{
			return nullptr;
		}
		const FString AssetName = FPackageName::GetLongPackageAssetName(PackageName);
		UObject* Existing = FindObject<UObject>(Package, *AssetName);
		AssetType* Asset = Cast<AssetType>(Existing);
		if ((Existing != nullptr || bExists) && Asset == nullptr)
		{
			UE_LOG(LogGolemDreamAuthoring, Error, TEXT("%s holds another kind of asset."), *PackageName);
			return nullptr;
		}
		if (Asset == nullptr)
		{
			Asset = NewObject<AssetType>(Package, FName(*AssetName), RF_Public | RF_Standalone);
			bOutCreated = true;
			FAssetRegistryModule::AssetCreated(Asset);
		}
		return Asset;
	}

	FGolemSkillBookRow Book(const TCHAR* Id, const FText& Name, const FGameplayTag& ClassTag, const EGolemBookEffect Effect,
		const bool bAppliesColor, const float Radius, const float Range, const float Duration, const float Magnitude,
		const float Lifetime = 0.0f)
	{
		FGolemSkillBookRow Row;
		Row.BookId = Id;
		Row.DisplayName = Name;
		Row.ClassTag = ClassTag;
		Row.Tier = 1;
		Row.bAppliesColor = bAppliesColor;
		Row.Effect = Effect;
		Row.Radius = Radius;
		Row.Range = Range;
		Row.Duration = Duration;
		Row.Magnitude = Magnitude;
		Row.Lifetime = Lifetime;
		return Row;
	}

	/**
	 * DEV_SPEC section 8, the eleven tier-1 books. Reaches the spec does not give (the orb, the eye,
	 * the two rescue books: 25 to 30 m; the trap: 2 m wide, lying for 60 s) are starting values of this
	 * table like every other number in it.
	 */
	TArray<FGolemSkillBookRow> TierOneBooks()
	{
		using namespace GolemGameplayTags;
		return {
			Book(TEXT("GroundSlam"), NSLOCTEXT("GolemBooks", "GroundSlam", "Ground Slam"), Class_Warrior,
				EGolemBookEffect::ColorShockwave, true, 400.0f, 0.0f, 0.0f, 0.0f),
			Book(TEXT("Provoke"), NSLOCTEXT("GolemBooks", "Provoke", "Provoke"), Class_Warrior, EGolemBookEffect::Taunt, false,
				0.0f, 0.0f, 6.0f, 0.0f),
			Book(TEXT("StoneSkin"), NSLOCTEXT("GolemBooks", "StoneSkin", "Stone Skin"), Class_Warrior,
				EGolemBookEffect::DamageReduction, false, 0.0f, 0.0f, 8.0f, 0.5f),
			Book(TEXT("WindArrow"), NSLOCTEXT("GolemBooks", "WindArrow", "Wind Arrow"), Class_Hunter,
				EGolemBookEffect::PiercingColorShot, true, 0.0f, 4000.0f, 0.0f, 0.0f),
			Book(TEXT("SnareTrap"), NSLOCTEXT("GolemBooks", "SnareTrap", "Snare Trap"), Class_Hunter, EGolemBookEffect::SlowTrap, false,
				200.0f, 0.0f, 5.0f, 0.5f, 60.0f),
			Book(TEXT("EagleEye"), NSLOCTEXT("GolemBooks", "EagleEye", "Eagle Eye"), Class_Hunter, EGolemBookEffect::RevealVoids, false,
				0.0f, 3000.0f, 10.0f, 0.0f),
			Book(TEXT("WaterOrb"), NSLOCTEXT("GolemBooks", "WaterOrb", "Water Orb"), Class_Mage, EGolemBookEffect::HomingColorShot, true,
				0.0f, 2500.0f, 0.0f, 0.0f),
			Book(TEXT("Mist"), NSLOCTEXT("GolemBooks", "Mist", "Mist"), Class_Mage, EGolemBookEffect::SlowField, false,
				600.0f, 0.0f, 6.0f, 1.3f),
			Book(TEXT("HealingDrop"), NSLOCTEXT("GolemBooks", "HealingDrop", "Healing Drop"), Class_Mage, EGolemBookEffect::HealAlly, false,
				0.0f, 2500.0f, 0.0f, 0.3f),
			Book(TEXT("Tonic"), NSLOCTEXT("GolemBooks", "Tonic", "Tonic"), Class_Any, EGolemBookEffect::HealSelf, false,
				0.0f, 0.0f, 0.0f, 0.4f),
			Book(TEXT("GetUp"), NSLOCTEXT("GolemBooks", "GetUp", "Get Up"), Class_Any, EGolemBookEffect::ReviveAlly, false,
				0.0f, 2500.0f, 0.0f, 0.3f)
		};
	}

	/** Six of the ten starting cards of DEV_SPEC section 9, the ones milestone M1 asks for. */
	TArray<FGolemTarotCardRow> FirstCards()
	{
		TArray<FGolemTarotCardRow> Cards;
		const auto Add = [&Cards](const TCHAR* Id, const FText& Name) -> FGolemTarotCardRow&
		{
			FGolemTarotCardRow& Row = Cards.AddDefaulted_GetRef();
			Row.CardId = Id;
			Row.DisplayName = Name;
			Row.Effect = UGolemTarotEffect::StaticClass();
			return Row;
		};
		Add(TEXT("TheEmpress"), NSLOCTEXT("GolemTarot", "TheEmpress", "The Empress")).RegenPerSecond = 0.02f;
		Add(TEXT("TheChariot"), NSLOCTEXT("GolemTarot", "TheChariot", "The Chariot")).MoveSpeedScale = 1.3f;
		Add(TEXT("Strength"), NSLOCTEXT("GolemTarot", "Strength", "Strength")).PowerScale = 1.5f;
		Add(TEXT("TheHermit"), NSLOCTEXT("GolemTarot", "TheHermit", "The Hermit")).bUntargetable = true;
		Add(TEXT("TheStar"), NSLOCTEXT("GolemTarot", "TheStar", "The Star")).ColorHoldBonus = 2.0f;
		Add(TEXT("TheSun"), NSLOCTEXT("GolemTarot", "TheSun", "The Sun")).bNoDull = true;
		return Cards;
	}

	bool CreateEconomy()
	{
		bool bCreated = false;
		UDataTable* Books = FindOrCreate<UDataTable>(FString(Root) + TEXT("DT_Golem_SkillBooks"), bCreated);
		UDataTable* Cards = FindOrCreate<UDataTable>(FString(Root) + TEXT("DT_Golem_TarotCards"), bCreated);
		if (Books == nullptr || Cards == nullptr)
		{
			return false;
		}
		// Design numbers are rewritten on every run: a changed draft is a rerun.
		Books->RowStruct = FGolemSkillBookRow::StaticStruct();
		Books->EmptyTable();
		for (const FGolemSkillBookRow& Row : TierOneBooks())
		{
			Books->AddRow(Row.BookId, Row);
		}
		Cards->RowStruct = FGolemTarotCardRow::StaticStruct();
		Cards->EmptyTable();
		for (const FGolemTarotCardRow& Row : FirstCards())
		{
			Cards->AddRow(Row.CardId, Row);
		}
		if (!SaveAsset(Books) || !SaveAsset(Cards))
		{
			return false;
		}
		UGolemEconomyDefinition* Economy = FindOrCreate<UGolemEconomyDefinition>(FString(Root) + TEXT("DA_Golem_Economy_Default"), bCreated);
		if (Economy == nullptr || (bCreated && !Economy->TrySetIdentity(TEXT("Default"), TEXT("GolemEconomy"))))
		{
			return false;
		}
		// DEV_SPEC section 11: 15 / 7 / 70 DreamCoin, x 1.0 / 1.25 / 1.5; books 10 / 25 / 60, four to a bag,
		// a shelf of 3 + 2 + 1; tarot 3 held, 30 s, 35% / 100%; weapon tiers 1 to 5.
		const int32 Costs[] = { 0, 80, 160, 280, 450 };
		const float Power[] = { 1.0f, 1.1f, 1.2f, 1.3f, 1.4f };
		const float Health[] = { 1.0f, 1.08f, 1.16f, 1.24f, 1.32f };
		const int32 Sockets[] = { 1, 1, 2, 2, 3 };
		TArray<FGolemWeaponTierRow> Tiers;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			FGolemWeaponTierRow& Tier = Tiers.AddDefaulted_GetRef();
			Tier.UpgradeCost = Costs[Index];
			Tier.PowerScale = Power[Index];
			Tier.HealthScale = Health[Index];
			Tier.StoneSlots = Sockets[Index];
		}
		if (!Economy->TrySetEconomy(FGolemCoinSources(), FGolemBookRules(), FGolemTarotRules(), Tiers).IsSuccess()
			|| !Economy->TrySetTables(Books, Cards).IsSuccess() || !Economy->ValidateEconomy().IsSuccess())
		{
			UE_LOG(LogGolemDreamAuthoring, Error, TEXT("Economy authoring was rejected."));
			return false;
		}
		Economy->SetDisplayName(NSLOCTEXT("GolemDream", "Economy", "DreamCoin, books, tarot and weapons"));
		return SaveAsset(Economy);
	}

	bool CreateRules()
	{
		bool bCreated = false;
		UGolemPhaseRulesDefinition* Phase = FindOrCreate<UGolemPhaseRulesDefinition>(FString(Root) + TEXT("DA_Golem_PhaseRules_Default"), bCreated);
		if (Phase == nullptr || (bCreated && !Phase->TrySetIdentity(TEXT("Default"), TEXT("GolemPhaseRules"))))
		{
			return false;
		}
		// DEV_SPEC sections 2, 10 and 12: the struct defaults are the starting values of the spec.
		if (!Phase->TrySetTuning(FGolemPhaseTuning()).IsSuccess() || !Phase->TrySetNightTuning(FGolemNightTuning()).IsSuccess()
			|| !Phase->TrySetAssistTuning(FGolemAssistTuning()).IsSuccess() || !Phase->ValidateRules().IsSuccess() || !SaveAsset(Phase))
		{
			return false;
		}
		UGolemWorldRulesDefinition* World = FindOrCreate<UGolemWorldRulesDefinition>(FString(Root) + TEXT("DA_Golem_WorldRules_Default"), bCreated);
		if (World == nullptr || (bCreated && !World->TrySetIdentity(TEXT("Default"), TEXT("GolemWorldRules"))))
		{
			return false;
		}
		// DEV_SPEC section 11: three shared hours; 100% / 60% / 25% / grey; 3 s blend. One district in M1.
		if (!World->TrySetRules(3, { TEXT("Market") }, 1.0f, 0.6f, 0.25f, 0.0f, 3.0f, 400.0f).IsSuccess()
			|| !World->ValidateRules().IsSuccess() || !SaveAsset(World))
		{
			return false;
		}
		return true;
	}

	FGolemXenonMove Move(const TCHAR* Id, const float StartRange, const float Telegraph, const float Recover, const float Range,
		const float HalfAngle, const float DamageScale, const float Knockback = 0.0f)
	{
		FGolemXenonMove Result;
		Result.MoveId = Id;
		Result.StartRange = StartRange;
		Result.TelegraphSeconds = Telegraph;
		Result.RecoverSeconds = Recover;
		Result.Range = Range;
		Result.HalfAngleDegrees = HalfAngle;
		Result.DamageScale = DamageScale;
		Result.Knockback = Knockback;
		return Result;
	}

	FGolemGuardianLayout Layout(const TArray<FVector2D>& Places)
	{
		FGolemGuardianLayout Result;
		for (const FVector2D& Place : Places)
		{
			// Before the 3.0 body scale: 135 cm above the floor, where a hammer swing and a level shot both reach.
			FGolemXenonVoidSlot& Slot = Result.Slots.AddDefaulted_GetRef();
			Slot.Offset = FVector(Place.X, Place.Y, -45.0);
			Slot.Radius = 20.0f;
		}
		return Result;
	}

	/**
	 * The one guardian frame of milestone M1 (DEV_SPEC section 7). The spec fixes the structure (4
	 * colour sets, 2 of 4 moves, 3 weak layouts, 4 voids two at a time, 1.5 s stun, 10% faster per
	 * fill, white core, a wide attack in phase 2); health, damage and the moves themselves are starting
	 * values chosen here.
	 */
	bool CreateGuardianFrame()
	{
		bool bCreated = false;
		UGolemXenonDefinition* Frame = FindOrCreate<UGolemXenonDefinition>(TEXT("/Game/Golem/Definitions/Xenon/DA_Golem_Xenon_Sentinel"), bCreated);
		if (Frame == nullptr || (bCreated && !Frame->TrySetIdentity(TEXT("Sentinel"), TEXT("GolemXenon"))))
		{
			return false;
		}
		Frame->SetDisplayName(NSLOCTEXT("GolemXenon", "Sentinel", "Sentinel"));
		FGolemVoidHostTuning Voids;
		Voids.VoidsToFill = 4;
		Voids.MaxOpenVoids = 2;
		Voids.bHasWhiteCore = true;
		Voids.StaggerSeconds = 1.5f;
		Voids.ExposeSecondsAfterMove = 4.0f;
		const FGolemGuardianLayout Cross = Layout({ FVector2D(40.0, 0.0), FVector2D(-40.0, 0.0), FVector2D(0.0, 40.0), FVector2D(0.0, -40.0) });
		FGolemXenonBehavior Behavior;
		Behavior.MoveSpeed = 180.0f;
		Behavior.TurnRateDegrees = 90.0f;
		Behavior.SpeedGainPerFill = 0.1f;
		Behavior.Moves = {
			Move(TEXT("Slam"), 320.0f, 1.0f, 1.4f, 380.0f, 50.0f, 1.0f),
			Move(TEXT("Sweep"), 340.0f, 1.2f, 1.5f, 420.0f, 100.0f, 0.8f),
			Move(TEXT("Thrust"), 520.0f, 0.9f, 1.3f, 600.0f, 20.0f, 1.2f, 700.0f),
			Move(TEXT("Stomp"), 300.0f, 1.3f, 1.2f, 360.0f, 180.0f, 0.8f)
		};
		FGolemGuardianFrame Guardian;
		const uint8 Red = GolemElements::Mask(EGolemElement::Earth);
		const uint8 Yellow = GolemElements::Mask(EGolemElement::Sky);
		const uint8 Blue = GolemElements::Mask(EGolemElement::Sea);
		const uint8 Orange = GolemElements::Mask(EGolemElement::Earth, EGolemElement::Sky);
		const uint8 Green = GolemElements::Mask(EGolemElement::Sky, EGolemElement::Sea);
		const uint8 Purple = GolemElements::Mask(EGolemElement::Earth, EGolemElement::Sea);
		const uint8 Sets[4][4] = { { Orange, Orange, Purple, Red }, { Green, Green, Orange, Blue }, { Purple, Purple, Green, Yellow },
			{ Orange, Green, Purple, Red } };
		for (const auto& Set : Sets)
		{
			Guardian.ColorSets.AddDefaulted_GetRef().Masks = { Set[0], Set[1], Set[2], Set[3] };
		}
		Guardian.WeakLayouts = {
			Cross,
			Layout({ FVector2D(30.0, 30.0), FVector2D(30.0, -30.0), FVector2D(-30.0, 30.0), FVector2D(-30.0, -30.0) }),
			Layout({ FVector2D(40.0, 0.0), FVector2D(28.0, 28.0), FVector2D(28.0, -28.0), FVector2D(-40.0, 0.0) })
		};
		Guardian.PhaseTwoMove = Move(TEXT("Quake"), 700.0f, 1.6f, 1.8f, 800.0f, 180.0f, 1.0f);
		Guardian.PhaseTwoMoveEvery = 2;
		Guardian.ClueTelegraphBonus = 0.3f;
		FGolemXenonVoidSlot Core;
		Core.Offset = FVector(46.0, 0.0, -30.0);
		Core.Radius = 26.0f;
		if (!Frame->TrySetXenon(1500.0f, 30.0f, 3.0f, Voids, Cross.Slots, 0.0f, false).IsSuccess()
			|| !Frame->TrySetCoreSlot(Core).IsSuccess() || !Frame->TrySetBehavior(Behavior).IsSuccess()
			|| !Frame->TrySetGuardianFrame(Guardian).IsSuccess() || !Frame->ValidateXenon().IsSuccess())
		{
			UE_LOG(LogGolemDreamAuthoring, Error, TEXT("Guardian frame authoring was rejected."));
			return false;
		}
		return SaveAsset(Frame);
	}

	bool CreateDistrict()
	{
		bool bCreated = false;
		UGolemDistrictDefinition* Market = FindOrCreate<UGolemDistrictDefinition>(FString(Root) + TEXT("DA_Golem_District_Market"), bCreated);
		if (Market == nullptr || (bCreated && !Market->TrySetIdentity(TEXT("Market"), TEXT("GolemDistrict"))))
		{
			return false;
		}
		Market->SetDisplayName(NSLOCTEXT("GolemDream", "Market", "Market district"));
		const FPrimaryAssetId Grunt(TEXT("GolemXenon"), TEXT("Grunt"));
		const FPrimaryAssetId Shield(TEXT("GolemXenon"), TEXT("Shield"));
		// DEV_SPEC section 6, difficulty 1: one ordinary Xenon, then two, then one elite. Elites arrive
		// with milestone M3; until then the third arena holds a Shield whose voids are all mixed and
		// which drops a card like an elite. Difficulties 2 and 3 get their rows with the elites.
		FGolemDifficultyRow Row;
		Row.XenonHealthScale = 1.0f;
		Row.XenonDamageScale = 1.0f;
		Row.MixedVoidChance = 0.3f;
		Row.Arenas.SetNum(3);
		Row.Arenas[0].Xenons.AddDefaulted_GetRef().XenonId = Grunt;
		Row.Arenas[1].Xenons.AddDefaulted_GetRef().XenonId = Grunt;
		Row.Arenas[1].Xenons.AddDefaulted_GetRef().XenonId = Shield;
		FGolemArenaXenon& EliteStandIn = Row.Arenas[2].Xenons.AddDefaulted_GetRef();
		EliteStandIn.XenonId = Shield;
		EliteStandIn.bElite = true;
		EliteStandIn.MixedVoidChance = 1.0f;
		// The market's own day function is not decided (DEV_SPEC section 18, point 1); Master Boro's
		// temporary forge here reaches tier 3 (section 11).
		FGolemDayFunction DayFunction;
		DayFunction.DayFunction = TEXT("Market");
		if (!Market->TrySetDistrict(FPrimaryAssetId(TEXT("GolemXenon"), TEXT("Sentinel")), FGolemGuardianShape(), 5, 3, DayFunction, { Row }).IsSuccess()
			|| !Market->ValidateDistrict().IsSuccess())
		{
			UE_LOG(LogGolemDreamAuthoring, Error, TEXT("District authoring was rejected."));
			return false;
		}
		return SaveAsset(Market);
	}

	/**
	 * Xeros as the opening dream needs him (DEV_SPEC section 16): huge, strong, and sealed, so that no
	 * colour reaches him and the fight cannot be won. It is a stand-in: the fight with Xeros at the
	 * palace is designed later (section 18, point 6). Health, damage and his two attacks are values chosen here.
	 */
	bool CreateXeros()
	{
		bool bCreated = false;
		UGolemXenonDefinition* Xeros = FindOrCreate<UGolemXenonDefinition>(TEXT("/Game/Golem/Definitions/Xenon/DA_Golem_Xenon_Xeros"), bCreated);
		if (Xeros == nullptr || (bCreated && !Xeros->TrySetIdentity(TEXT("Xeros"), TEXT("GolemXenon"))))
		{
			return false;
		}
		Xeros->SetDisplayName(NSLOCTEXT("GolemXenon", "Xeros", "Xeros"));
		FGolemVoidHostTuning Voids;
		Voids.VoidsToFill = 1;
		Voids.MaxOpenVoids = 1;
		Voids.bSealed = true;
		TArray<FGolemXenonVoidSlot> Slots;
		Slots.SetNum(2);
		Slots[0].Offset = FVector(42.0, 0.0, -36.0);
		Slots[0].Radius = 22.0f;
		Slots[1].Offset = FVector(-42.0, 0.0, -36.0);
		Slots[1].Radius = 22.0f;
		FGolemXenonBehavior Behavior;
		Behavior.MoveSpeed = 230.0f;
		Behavior.TurnRateDegrees = 120.0f;
		Behavior.Moves = {
			Move(TEXT("XerosSweep"), 420.0f, 1.0f, 1.2f, 520.0f, 110.0f, 1.0f, 600.0f),
			Move(TEXT("XerosCrush"), 320.0f, 1.2f, 1.4f, 400.0f, 50.0f, 1.6f)
		};
		if (!Xeros->TrySetXenon(100000.0f, 28.0f, 4.0f, Voids, Slots, 0.0f, false).IsSuccess() || !Xeros->TrySetBehavior(Behavior).IsSuccess()
			|| !Xeros->ValidateXenon().IsSuccess())
		{
			UE_LOG(LogGolemDreamAuthoring, Error, TEXT("Xeros authoring was rejected."));
			return false;
		}
		return SaveAsset(Xeros);
	}

	struct FLineSeed
	{
		const TCHAR* NodeId;
		/** Working English of the line; the text table holds the line in every language. */
		const TCHAR* Text;
		const TCHAR* NextNodeId;
		/** Answers: choice id and the node it leads to. */
		TArray<TPair<const TCHAR*, const TCHAR*>> Choices;
	};

	bool CreateConversation(const TCHAR* ConversationId, const TCHAR* SpeakerId, const TArray<FLineSeed>& Lines)
	{
		bool bCreated = false;
		UGolemConversationDefinition* Conversation = FindOrCreate<UGolemConversationDefinition>(
			FString(Root) + TEXT("Conversations/DA_Golem_Conversation_") + ConversationId, bCreated);
		if (Conversation == nullptr || Lines.IsEmpty() || (bCreated && !Conversation->TrySetIdentity(ConversationId, TEXT("GolemConversation"))))
		{
			return false;
		}
		Conversation->NpcId = SpeakerId;
		Conversation->FirstNodeId = Lines[0].NodeId;
		Conversation->Nodes.Reset();
		for (const FLineSeed& Line : Lines)
		{
			FGolemDialogueNode& Node = Conversation->Nodes.AddDefaulted_GetRef();
			Node.NodeId = Line.NodeId;
			Node.Text = FText::FromString(Line.Text);
			Node.NextNodeId = Line.NextNodeId != nullptr ? FName(Line.NextNodeId) : FName();
			for (const TPair<const TCHAR*, const TCHAR*>& Choice : Line.Choices)
			{
				Node.Choices.Add(Choice.Key, Choice.Value);
			}
		}
		if (!Conversation->ValidateConversation().IsSuccess())
		{
			UE_LOG(LogGolemDreamAuthoring, Error, TEXT("Conversation %s was rejected."), ConversationId);
			return false;
		}
		return SaveAsset(Conversation);
	}

	/**
	 * The two conversations of the first day, written from the story of the overview (working drafts;
	 * the sentences a player reads are the rows "Dialogue.<conversation>.<node>" of the text table).
	 */
	bool CreateConversations()
	{
		return CreateConversation(TEXT("PrincessWake"), TEXT("LittlePrincess"), {
				{ TEXT("Wake1"), TEXT("You are awake. All three of you dreamed the same dream. So did I."), TEXT("Wake2"), {} },
				{ TEXT("Wake2"), TEXT("That fight is a thousand years old. Last night Xeros fought it again, and this time he won."), TEXT("Wake3"), {} },
				{ TEXT("Wake3"), TEXT("We have to go back into the dream and win the city back, district by district."), nullptr,
					{ { TEXT("Why"), TEXT("WakeWhy") }, { TEXT("How"), TEXT("WakeHow") } } },
				{ TEXT("WakeWhy"), TEXT("Each of you carries one pure element, like the first three Golems."), TEXT("Wake4"), {} },
				{ TEXT("WakeHow"), TEXT("Not by breaking them. A dark Xenon has voids where its colour should be."), TEXT("Wake4"), {} },
				{ TEXT("Wake4"), TEXT("First let us find out what guards the market tonight. Come, I will show you."), nullptr, {} } })
			&& CreateConversation(TEXT("Story_Market_Elder"), TEXT("Story_Market_Elder"), {
				{ TEXT("Elder1"), TEXT("You are Boro's apprentices, aren't you? Sit a moment."), TEXT("Elder2"), {} },
				{ TEXT("Elder2"), TEXT("When I was small this market had every colour."), TEXT("Elder3"), {} },
				{ TEXT("Elder3"), TEXT("And now I wake up tired, as if I had fought all night."), nullptr,
					{ { TEXT("Dream"), TEXT("ElderDream") }, { TEXT("Help"), TEXT("ElderHelp") } } },
				{ TEXT("ElderDream"), TEXT("A wall, and something huge and grey behind it. I never see its face."), TEXT("Elder4"), {} },
				{ TEXT("ElderHelp"), TEXT("You? Three small ones... Well. The first three were small too, they say."), TEXT("Elder4"), {} },
				{ TEXT("Elder4"), TEXT("Go on then. And tell old Boro his awning is the only red one left."), nullptr, {} } });
	}

	/** DEV_SPEC section 16, first three rows. The counts of the practice steps are values chosen here. */
	bool CreateOnboarding()
	{
		bool bCreated = false;
		UGolemOnboardingDefinition* Onboarding = FindOrCreate<UGolemOnboardingDefinition>(FString(Root) + TEXT("DA_Golem_Onboarding_Default"), bCreated);
		if (Onboarding == nullptr || (bCreated && !Onboarding->TrySetIdentity(TEXT("Default"), TEXT("GolemOnboarding"))))
		{
			return false;
		}
		TArray<FGolemIntroStep> Steps;
		Steps.Add({ TEXT("LightAttack"), 3 });
		Steps.Add({ TEXT("HeavyAttack"), 2 });
		Steps.Add({ TEXT("Dodge"), 2 });
		Steps.Add({ TEXT("RestoreXenon"), 1 });
		// The spec: the team is certain to fall 60 to 90 seconds after Xeros appears; the first arena of
		// the first night teaches the mixed void and always gives the first tarot card.
		if (!Onboarding->TrySetIntro(Steps, FPrimaryAssetId(TEXT("GolemXenon"), TEXT("Grunt")), FPrimaryAssetId(TEXT("GolemXenon"), TEXT("Xeros")),
				60.0f, 90.0f, 0.2f).IsSuccess()
			|| !Onboarding->TrySetFirstNight(1.0f, true).IsSuccess()
			|| !Onboarding->TrySetConversations(FPrimaryAssetId(TEXT("GolemConversation"), TEXT("PrincessWake"))).IsSuccess()
			|| !Onboarding->ValidateOnboarding().IsSuccess())
		{
			UE_LOG(LogGolemDreamAuthoring, Error, TEXT("Onboarding authoring was rejected."));
			return false;
		}
		return SaveAsset(Onboarding);
	}

	bool CreateDreamAssets()
	{
		return CreateRules() && CreateEconomy() && CreateGuardianFrame() && CreateDistrict() && CreateXeros() && CreateConversations()
			&& CreateOnboarding();
	}
}
