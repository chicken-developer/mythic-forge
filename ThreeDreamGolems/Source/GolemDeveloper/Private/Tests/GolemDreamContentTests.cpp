#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Assets/GolemAssetManager.h"
#include "Definitions/GolemDistrictDefinition.h"
#include "Definitions/GolemEconomyDefinition.h"
#include "Definitions/GolemPhaseRulesDefinition.h"
#include "Dream/GolemDreamGameMode.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/PackageName.h"
#include "Sites/GolemArenaVolume.h"
#include "Sites/GolemDistrictActor.h"
#include "Sites/GolemWorldPoint.h"
#include "Tags/GolemGameplayTags.h"
#include "UObject/Package.h"
#include "Xenon/GolemXenonDefinition.h"

namespace GolemDreamContentTests
{
	template <typename DefinitionType>
	DefinitionType* Resolve(FAutomationTestBase& Test, const TCHAR* Type, const TCHAR* Name)
	{
		UGolemAssetManager* Manager = UGolemAssetManager::GetGolemAssetManager();
		UGolemDefinition* Definition = nullptr;
		if (Manager == nullptr || !Manager->ValidateDefinitionCatalog().IsSuccess()
			|| !Manager->ResolveDefinition(FPrimaryAssetId(Type, Name), DefinitionType::StaticClass(), Definition).IsSuccess())
		{
			Test.AddError(FString::Printf(TEXT("%s:%s does not resolve through the asset manager."), Type, Name));
			return nullptr;
		}
		return Cast<DefinitionType>(Definition);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDreamContentTest, "Golem.Dream.AuthoredContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemDreamContentTest::RunTest(const FString& Parameters)
{
	using namespace GolemDreamContentTests;
	const UGolemPhaseRulesDefinition* Phase = Resolve<UGolemPhaseRulesDefinition>(*this, TEXT("GolemPhaseRules"), TEXT("Default"));
	const UGolemWorldRulesDefinition* World = Resolve<UGolemWorldRulesDefinition>(*this, TEXT("GolemWorldRules"), TEXT("Default"));
	const UGolemEconomyDefinition* Economy = Resolve<UGolemEconomyDefinition>(*this, TEXT("GolemEconomy"), TEXT("Default"));
	const UGolemDistrictDefinition* Market = Resolve<UGolemDistrictDefinition>(*this, TEXT("GolemDistrict"), TEXT("Market"));
	const UGolemXenonDefinition* Sentinel = Resolve<UGolemXenonDefinition>(*this, TEXT("GolemXenon"), TEXT("Sentinel"));
	if (Phase == nullptr || World == nullptr || Economy == nullptr || Market == nullptr || Sentinel == nullptr)
	{
		return false;
	}

	// DEV_SPEC section 2 and 10.
	TestTrue(TEXT("Phase rules are valid"), Phase->ValidateRules().IsSuccess());
	TestEqual(TEXT("Morning 30 s"), Phase->GetTuning().MorningSeconds, 30.0f);
	TestEqual(TEXT("Dream gate 20 s"), Phase->GetTuning().DreamGateSeconds, 20.0f);
	TestEqual(TEXT("Wake 30 s"), Phase->GetTuning().WakeSeconds, 30.0f);
	TestEqual(TEXT("Three arenas a night"), Phase->GetTuning().ArenaCount, 3);
	TestEqual(TEXT("20 s to be rescued"), Phase->GetNightTuning().BleedoutSeconds, 20.0f);
	TestEqual(TEXT("3 s hold"), Phase->GetNightTuning().ReviveHoldSeconds, 3.0f);
	TestEqual(TEXT("Up with 30%"), Phase->GetNightTuning().ReviveHealthFraction, 0.3f);
	TestEqual(TEXT("One rescue a night"), Phase->GetNightTuning().PrincessRescuesPerNight, 1);
	TestEqual(TEXT("Little Princess blends under 1 s"), Phase->GetAssistTuning().PrincessBlendBelowSeconds, 1.0f);

	// DEV_SPEC section 11: the day and the city.
	TestTrue(TEXT("World rules are valid"), World->ValidateRules().IsSuccess());
	TestEqual(TEXT("Three free hours"), World->GetHoursPerDay(), 3);
	TestTrue(TEXT("One district in M1: the market"), World->GetDistrictOrder().Num() == 1 && World->GetDistrictOrder()[0] == FName(TEXT("Market")));
	TestEqual(TEXT("Weakened shows 60% colour"), World->GetSaturation(EGolemDistrictState::Weakened), 0.6f);
	TestEqual(TEXT("Critical shows 25% colour"), World->GetSaturation(EGolemDistrictState::Critical), 0.25f);
	TestEqual(TEXT("Colour blends over 3 s"), World->GetSaturationBlendSeconds(), 3.0f);

	// DEV_SPEC sections 8, 9 and 11: the economy.
	TestTrue(TEXT("The economy is valid"), Economy->ValidateEconomy().IsSuccess());
	TestEqual(TEXT("15 DreamCoin at the gate"), Economy->GetCoinSources().DreamGate, 15);
	TestEqual(TEXT("7 per arena"), Economy->GetCoinSources().PerArena, 7);
	TestEqual(TEXT("70 for the guardian"), Economy->GetCoinSources().Guardian, 70);
	TestEqual(TEXT("A won night at difficulty 1 pays 106"), GolemEconomyRules::NightCoinsPerGolem(Economy->GetCoinSources(), true, 3, true, 1), 106);
	TestEqual(TEXT("Four books to a bag"), Economy->GetBookRules().BagSize, 4);
	TestEqual(TEXT("A shelf of six"), Economy->GetBookRules().OfferCount(), 6);
	TestTrue(TEXT("Books cost 10 / 25 / 60"), Economy->GetBookRules().TierPrices == TArray<int32>({ 10, 25, 60 }));
	TestEqual(TEXT("Three cards held"), Economy->GetTarotRules().HoldSize, 3);
	TestEqual(TEXT("A card lasts 30 s"), Economy->GetTarotRules().ActiveSeconds, 30.0f);
	TestEqual(TEXT("35% drop from an ordinary Xenon"), Economy->GetTarotRules().NormalDropChance, 0.35f);
	const TArray<FGolemSkillBookRow> Books = Economy->GetSkillBooks();
	TestEqual(TEXT("Eleven tier-1 books"), Books.Num(), 11);
	int32 Warrior = 0;
	int32 Hunter = 0;
	int32 Mage = 0;
	int32 Common = 0;
	int32 ColorBooks = 0;
	for (const FGolemSkillBookRow& Row : Books)
	{
		TestTrue(TEXT("Every book row is valid"), Row.Validate().IsSuccess());
		TestEqual(TEXT("Every book is tier 1"), Row.Tier, 1);
		TestFalse(TEXT("Every book has a name"), Row.DisplayName.IsEmpty());
		Warrior += Row.ClassTag == GolemGameplayTags::Class_Warrior ? 1 : 0;
		Hunter += Row.ClassTag == GolemGameplayTags::Class_Hunter ? 1 : 0;
		Mage += Row.ClassTag == GolemGameplayTags::Class_Mage ? 1 : 0;
		Common += Row.ClassTag == GolemGameplayTags::Class_Any ? 1 : 0;
		ColorBooks += Row.bAppliesColor ? 1 : 0;
		const bool bColorEffect = Row.Effect == EGolemBookEffect::ColorShockwave || Row.Effect == EGolemBookEffect::PiercingColorShot
			|| Row.Effect == EGolemBookEffect::HomingColorShot;
		TestEqual(TEXT("The colour flag matches the effect"), Row.bAppliesColor, bColorEffect);
	}
	TestTrue(TEXT("Three books per class and two common"), Warrior == 3 && Hunter == 3 && Mage == 3 && Common == 2);
	TestEqual(TEXT("One colour book per class"), ColorBooks, 3);
	const FGolemSkillBookRow* GroundSlam = GolemBookShop::FindRow(Books, TEXT("GroundSlam"));
	const FGolemSkillBookRow* StoneSkin = GolemBookShop::FindRow(Books, TEXT("StoneSkin"));
	const FGolemSkillBookRow* Mist = GolemBookShop::FindRow(Books, TEXT("Mist"));
	const FGolemSkillBookRow* GetUp = GolemBookShop::FindRow(Books, TEXT("GetUp"));
	TestTrue(TEXT("Ground Slam reaches 4 m"), GroundSlam != nullptr && GroundSlam->Radius == 400.0f);
	TestTrue(TEXT("Stone Skin: half damage for 8 s"), StoneSkin != nullptr && StoneSkin->Magnitude == 0.5f && StoneSkin->Duration == 8.0f);
	TestTrue(TEXT("Mist: 6 m, 30% slower, 6 s"), Mist != nullptr && Mist->Radius == 600.0f && Mist->Magnitude == 1.3f && Mist->Duration == 6.0f);
	TestTrue(TEXT("Get Up: 30% health"), GetUp != nullptr && GetUp->Magnitude == 0.3f);
	const TArray<FGolemTarotCardRow> Cards = Economy->GetTarotCards();
	TestEqual(TEXT("Six tarot cards"), Cards.Num(), 6);
	for (const FGolemTarotCardRow& Row : Cards)
	{
		TestTrue(TEXT("Every card row is valid and has its timed effect"), Row.Validate().IsSuccess() && Row.Effect != nullptr);
		TestTrue(TEXT("Every card of the first set is unlocked from the start"), Row.UnlockCondition.IsNone());
	}
	const FGolemTarotCardRow* Strength = GolemTarotRules::FindRow(Cards, TEXT("Strength"));
	TestTrue(TEXT("Strength: +50% Power"), Strength != nullptr && Strength->PowerScale == 1.5f);
	const TArray<FGolemWeaponTierRow>& Tiers = Economy->GetWeaponTiers();
	TestEqual(TEXT("Five weapon tiers in the table"), Tiers.Num(), 5);
	TestTrue(TEXT("Tier 3 costs 160 and gives 120% / 116%"), Tiers.Num() == 5 && Tiers[2].UpgradeCost == 160
		&& Tiers[2].PowerScale == 1.2f && Tiers[2].HealthScale == 1.16f);

	// DEV_SPEC section 7: the one guardian frame.
	TestTrue(TEXT("The Sentinel is a valid guardian frame"), Sentinel->ValidateXenon().IsSuccess() && Sentinel->IsGuardianFrame());
	TestEqual(TEXT("Four colour sets"), Sentinel->GetGuardianFrame().ColorSets.Num(), 4);
	TestEqual(TEXT("Four moves"), Sentinel->GetBehavior().Moves.Num(), 4);
	TestEqual(TEXT("Three weak layouts"), Sentinel->GetGuardianFrame().WeakLayouts.Num(), 3);
	TestEqual(TEXT("Four ordinary voids"), Sentinel->GetVoidTuning().VoidsToFill, 4);
	TestEqual(TEXT("Two at a time"), Sentinel->GetVoidTuning().MaxOpenVoids, 2);
	TestTrue(TEXT("A white core"), Sentinel->GetVoidTuning().bHasWhiteCore);
	TestEqual(TEXT("Stunned 1.5 s"), Sentinel->GetVoidTuning().StaggerSeconds, 1.5f);
	TestEqual(TEXT("Voids open 4 s after a move"), Sentinel->GetVoidTuning().ExposeSecondsAfterMove, 4.0f);
	TestEqual(TEXT("10% faster per fill"), Sentinel->GetBehavior().SpeedGainPerFill, 0.1f);
	TestEqual(TEXT("A known move warns 0.3 s longer"), Sentinel->GetGuardianFrame().ClueTelegraphBonus, 0.3f);
	TestEqual(TEXT("The wide attack covers the full circle"), Sentinel->GetGuardianFrame().PhaseTwoMove.HalfAngleDegrees, 180.0f);
	const float FloorToCentre = 90.0f * Sentinel->GetBodyScale();
	for (const FGolemGuardianLayout& Layout : Sentinel->GetGuardianFrame().WeakLayouts)
	{
		for (const FGolemXenonVoidSlot& Slot : Layout.Slots)
		{
			const float Height = FloorToCentre + static_cast<float>(Slot.Offset.Z) * Sentinel->GetBodyScale();
			TestTrue(TEXT("Every void sits where a hammer reaches"), Height > 80.0f && Height < 190.0f);
		}
	}
	const float CoreHeight = FloorToCentre + static_cast<float>(Sentinel->GetCoreSlot().Offset.Z) * Sentinel->GetBodyScale();
	TestTrue(TEXT("So does the white core"), CoreHeight > 80.0f && CoreHeight < 190.0f);

	// The district and the generator agree with the frame.
	TestTrue(TEXT("The market is valid"), Market->ValidateDistrict().IsSuccess());
	TestEqual(TEXT("Its guardian frame is the Sentinel"), Market->GetGuardianFrameId(), FPrimaryAssetId(TEXT("GolemXenon"), TEXT("Sentinel")));
	TestTrue(TEXT("The generator's shape matches the frame"), Market->GetGuardianShape().ColorSets == Sentinel->GetGuardianFrame().ColorSets.Num()
		&& Market->GetGuardianShape().Moves == Sentinel->GetBehavior().Moves.Num()
		&& Market->GetGuardianShape().WeakLayouts == Sentinel->GetGuardianFrame().WeakLayouts.Num());
	TestEqual(TEXT("72 guardians"), Market->GetGuardianShape().Combinations(), 72);
	TestEqual(TEXT("Five arena volumes"), Market->GetArenaVolumeCount(), 5);
	TestEqual(TEXT("The temporary forge reaches tier 3"), Market->GetForgeMaxTier(), 3);
	const FGolemDifficultyRow* Easy = Market->FindDifficulty(1);
	TestNotNull(TEXT("Difficulty 1 exists"), Easy);
	if (Easy != nullptr)
	{
		TestTrue(TEXT("Arenas hold 1, 2 and 1 Xenons"), Easy->Arenas.Num() == 3 && Easy->Arenas[0].Xenons.Num() == 1
			&& Easy->Arenas[1].Xenons.Num() == 2 && Easy->Arenas[2].Xenons.Num() == 1);
		TestEqual(TEXT("30% mixed voids at difficulty 1"), Easy->MixedVoidChance, 0.3f);
		for (const FGolemArenaEncounter& Arena : Easy->Arenas)
		{
			for (const FGolemArenaXenon& Xenon : Arena.Xenons)
			{
				TestNotNull(TEXT("Every arena Xenon resolves"), Resolve<UGolemXenonDefinition>(*this, TEXT("GolemXenon"),
					*Xenon.XenonId.PrimaryAssetName.ToString()));
			}
		}
	}
	FGolemGuardianPlan Plan = GolemGuardianGenerator::Generate(1234, 3, Market->MakeSetup());
	const FGolemGuardianWords Words = GolemDreamText::DescribeGuardian(Plan);
	TestTrue(TEXT("A generated guardian can be described in words"), Words.Colors.Contains(TEXT(",")) && Words.WeakLayout.Contains(TEXT(","))
		&& Words.Moves.Contains(TEXT("+")));

	// The grey-box map.
	const TCHAR* MapName = TEXT("/Game/Golem/Maps/Playables/L_M1_Market");
	TestTrue(TEXT("The market map exists"), FPackageName::DoesPackageExist(MapName));
	UPackage* MapPackage = LoadPackage(nullptr, MapName, LOAD_None);
	UWorld* Map = MapPackage != nullptr ? UWorld::FindWorldInPackage(MapPackage) : nullptr;
	TestNotNull(TEXT("The map holds a world"), Map);
	if (Map == nullptr || Map->PersistentLevel == nullptr)
	{
		return false;
	}
	TestTrue(TEXT("The map runs the day and night game mode"), Map->GetWorldSettings() != nullptr
		&& Map->GetWorldSettings()->DefaultGameMode == AGolemDreamGameMode::StaticClass());
	TSet<int32> ArenaIndices;
	int32 GuardianPlaces = 0;
	int32 Districts = 0;
	TMap<EGolemWorldPointKind, int32> Points;
	for (const AActor* Actor : Map->PersistentLevel->Actors)
	{
		if (const AGolemArenaVolume* Volume = Cast<AGolemArenaVolume>(Actor))
		{
			TestEqual(TEXT("Every volume belongs to the market"), Volume->GetDistrictId(), FName(TEXT("Market")));
			if (Volume->GetKind() == EGolemArenaVolumeKind::Arena)
			{
				ArenaIndices.Add(Volume->GetVolumeIndex());
			}
			else
			{
				++GuardianPlaces;
			}
		}
		else if (const AGolemWorldPoint* Point = Cast<AGolemWorldPoint>(Actor))
		{
			++Points.FindOrAdd(Point->GetKind());
		}
		else if (Cast<AGolemDistrictActor>(Actor) != nullptr)
		{
			++Districts;
		}
	}
	TestEqual(TEXT("Five arena volumes, numbered 0 to 4"), ArenaIndices.Num(), 5);
	TestEqual(TEXT("One fixed place for the guardian"), GuardianPlaces, 1);
	TestEqual(TEXT("One district colour actor"), Districts, 1);
	TestEqual(TEXT("A wake point"), Points.FindRef(EGolemWorldPointKind::WakePoint), 1);
	TestEqual(TEXT("A clue post"), Points.FindRef(EGolemWorldPointKind::CluePoint), 1);
	TestEqual(TEXT("A forge"), Points.FindRef(EGolemWorldPointKind::Forge), 1);
	TestEqual(TEXT("A Golem to talk to"), Points.FindRef(EGolemWorldPointKind::StoryNpc), 1);
	TestEqual(TEXT("A dream gate"), Points.FindRef(EGolemWorldPointKind::DreamGate), 1);
	TestEqual(TEXT("A dream hall"), Points.FindRef(EGolemWorldPointKind::DreamHall), 1);
	TestEqual(TEXT("A rest point"), Points.FindRef(EGolemWorldPointKind::RestPoint), 1);
	TestEqual(TEXT("Two shelves: hall and rest point"), Points.FindRef(EGolemWorldPointKind::WitchShop), 2);
	TestEqual(TEXT("Two ready posts"), Points.FindRef(EGolemWorldPointKind::ReadyGate), 2);
	return true;
}

#endif
