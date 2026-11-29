#include "Districts/GolemDistrictTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
#include "Definitions/GolemDistrictDefinition.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Sites/GolemArenaVolume.h"
#include "Sites/GolemDistrictActor.h"
#include "Sites/GolemWorldPoint.h"

namespace GolemWorldRulesTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FGolemDistrictSetup Setup(const TCHAR* District)
	{
		FGolemDistrictSetup Result;
		Result.DistrictId = District;
		Result.FrameId = TEXT("Sentinel");
		return Result;
	}

	class FWorld final : public FNoncopyable
	{
	public:
		FWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		}

		~FWorld()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}

		UWorld* World = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDistrictStateTest, "Golem.World.DistrictStateSteps", GolemWorldRulesTests::Flags)

bool FGolemDistrictStateTest::RunTest(const FString& Parameters)
{
	// DEV_SPEC section 11: one step up per win to Normal, one step down per loss to Critical.
	TestEqual(TEXT("Critical, won"), GolemDistrictRules::AfterWin(EGolemDistrictState::Critical), EGolemDistrictState::Weakened);
	TestEqual(TEXT("Weakened, won"), GolemDistrictRules::AfterWin(EGolemDistrictState::Weakened), EGolemDistrictState::Normal);
	TestEqual(TEXT("Normal, won"), GolemDistrictRules::AfterWin(EGolemDistrictState::Normal), EGolemDistrictState::Normal);
	TestEqual(TEXT("Normal, lost"), GolemDistrictRules::AfterLoss(EGolemDistrictState::Normal), EGolemDistrictState::Weakened);
	TestEqual(TEXT("Weakened, lost"), GolemDistrictRules::AfterLoss(EGolemDistrictState::Weakened), EGolemDistrictState::Critical);
	TestEqual(TEXT("A district is never lost for good"), GolemDistrictRules::AfterLoss(EGolemDistrictState::Critical),
		EGolemDistrictState::Critical);
	TestEqual(TEXT("A locked district stays locked"), GolemDistrictRules::AfterWin(EGolemDistrictState::Locked), EGolemDistrictState::Locked);

	const TArray<FName> Order = { TEXT("Market"), TEXT("Plaza"), TEXT("Forge") };
	FGolemWorldProgress Progress = GolemWorldRules::NewWorld(99, Order);
	TestEqual(TEXT("The market starts Weakened"), Progress.FindDistrict(TEXT("Market"))->State, EGolemDistrictState::Weakened);
	TestEqual(TEXT("The plaza starts Locked"), Progress.FindDistrict(TEXT("Plaza"))->State, EGolemDistrictState::Locked);
	TestEqual(TEXT("The forge district starts Locked"), Progress.FindDistrict(TEXT("Forge"))->State, EGolemDistrictState::Locked);
	TestTrue(TEXT("A new world validates"), GolemWorldRules::Validate(Progress).IsSuccess());
	TestEqual(TEXT("Only the market is open, so it is the hint"), GolemWorldRules::SuggestDistrict(Progress), FName(TEXT("Market")));

	FGolemNightChange Change;
	TestEqual(TEXT("No night in a locked district"),
		GolemWorldRules::ApplyNightResult(Progress, TEXT("Plaza"), true, 1, Order, Change).Error, EGolemError::InvalidState);
	TestEqual(TEXT("No night in an unknown district"),
		GolemWorldRules::ApplyNightResult(Progress, TEXT("Nowhere"), true, 1, Order, Change).Error, EGolemError::NotFound);

	// Two losses: Weakened, Critical, and it stays there.
	TestTrue(TEXT("A loss applies"), GolemWorldRules::ApplyNightResult(Progress, TEXT("Market"), false, 1, Order, Change).IsSuccess());
	TestEqual(TEXT("Lost once"), Change.After, EGolemDistrictState::Critical);
	GolemWorldRules::ApplyNightResult(Progress, TEXT("Market"), false, 1, Order, Change);
	TestEqual(TEXT("Lost twice"), Progress.FindDistrict(TEXT("Market"))->State, EGolemDistrictState::Critical);
	TestTrue(TEXT("A loss opens nothing"), Change.UnlockedDistrict.IsNone() && !Change.bFirstWin);

	// First win: one step better, and the next district opens Weakened.
	Progress.DayNumber = 5;
	GolemWorldRules::ApplyNightResult(Progress, TEXT("Market"), true, 1, Order, Change);
	TestEqual(TEXT("State before the win"), Change.Before, EGolemDistrictState::Critical);
	TestEqual(TEXT("State after the win"), Change.After, EGolemDistrictState::Weakened);
	TestTrue(TEXT("It was the first win"), Change.bFirstWin);
	TestEqual(TEXT("The first win opens the plaza"), Change.UnlockedDistrict, FName(TEXT("Plaza")));
	TestEqual(TEXT("The plaza opens Weakened"), Progress.FindDistrict(TEXT("Plaza"))->State, EGolemDistrictState::Weakened);
	TestEqual(TEXT("The plaza remembers the day it opened"), Progress.FindDistrict(TEXT("Plaza"))->UnlockedOnDay, 5);
	TestEqual(TEXT("The third district is still locked"), Progress.FindDistrict(TEXT("Forge"))->State, EGolemDistrictState::Locked);
	TestEqual(TEXT("Difficulty 1 is recorded"), Progress.FindDistrict(TEXT("Market"))->ClearedDifficulty, 1);

	// Little Princess: worst state first; on a tie the district that opened last.
	TestEqual(TEXT("Both Weakened: the newer plaza is the hint"), GolemWorldRules::SuggestDistrict(Progress), FName(TEXT("Plaza")));
	GolemWorldRules::ApplyNightResult(Progress, TEXT("Market"), false, 1, Order, Change);
	TestEqual(TEXT("The market is Critical again and becomes the hint"), GolemWorldRules::SuggestDistrict(Progress), FName(TEXT("Market")));

	// A second win opens nothing new and keeps the highest difficulty.
	GolemWorldRules::ApplyNightResult(Progress, TEXT("Market"), true, 2, Order, Change);
	TestFalse(TEXT("Not a first win"), Change.bFirstWin);
	TestTrue(TEXT("Nothing opens on a repeat win"), Change.UnlockedDistrict.IsNone());
	TestEqual(TEXT("Highest difficulty is kept"), Progress.FindDistrict(TEXT("Market"))->ClearedDifficulty, 2);
	GolemWorldRules::ApplyNightResult(Progress, TEXT("Market"), true, 1, Order, Change);
	TestEqual(TEXT("A lower difficulty does not lower the record"), Progress.FindDistrict(TEXT("Market"))->ClearedDifficulty, 2);
	TestEqual(TEXT("Two wins from Critical reach Normal"), Progress.FindDistrict(TEXT("Market"))->State, EGolemDistrictState::Normal);

	FGolemWorldProgress Broken = Progress;
	Broken.Districts.Add(Progress.Districts[0]);
	TestFalse(TEXT("A duplicated district is rejected"), GolemWorldRules::Validate(Broken).IsSuccess());
	Broken = Progress;
	Broken.HoursLeft = -1;
	TestFalse(TEXT("Negative hours are rejected"), GolemWorldRules::Validate(Broken).IsSuccess());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemGuardianGeneratorTest, "Golem.World.GuardianGeneratorFromSeed", GolemWorldRulesTests::Flags)

bool FGolemGuardianGeneratorTest::RunTest(const FString& Parameters)
{
	const FGolemDistrictSetup Market = GolemWorldRulesTests::Setup(TEXT("Market"));
	TestEqual(TEXT("4 colour sets x 6 move sets x 3 layouts"), Market.Shape.Combinations(), 72);
	TestEqual(TEXT("Two of four moves: six sets"), Market.Shape.MoveSetCount(), 6);

	// Six move sets are the six different pairs of four moves.
	TSet<int32> Pairs;
	for (int32 MoveSet = 0; MoveSet < 6; ++MoveSet)
	{
		int32 First = INDEX_NONE;
		int32 Second = INDEX_NONE;
		TestTrue(TEXT("Move set resolves"), GolemGuardianGenerator::MovesOfSet(MoveSet, 4, First, Second));
		TestTrue(TEXT("Two different moves, lower first"), First >= 0 && First < Second && Second < 4);
		Pairs.Add(First * 10 + Second);
	}
	TestEqual(TEXT("All six pairs are different"), Pairs.Num(), 6);
	int32 First = 0;
	int32 Second = 0;
	TestFalse(TEXT("A seventh set does not exist"), GolemGuardianGenerator::MovesOfSet(6, 4, First, Second));

	bool bRepeats = true;
	bool bInRange = true;
	bool bNeverTwice = true;
	TSet<int32> Seen;
	for (const int32 Seed : { 1, 77, 20261129, -5 })
	{
		FGolemGuardianPlan Yesterday;
		for (int32 Day = 1; Day <= 240; ++Day)
		{
			const FGolemGuardianPlan Plan = GolemGuardianGenerator::Generate(Seed, Day, Market);
			const FGolemGuardianPlan Again = GolemGuardianGenerator::Generate(Seed, Day, Market);
			bRepeats &= Plan.SameCombination(Again) && Plan.DayNumber == Day && Plan.DistrictId == Market.DistrictId;
			bInRange &= Plan.ColorSet >= 0 && Plan.ColorSet < 4 && Plan.MoveSet >= 0 && Plan.MoveSet < 6
				&& Plan.WeakLayout >= 0 && Plan.WeakLayout < 3;
			bNeverTwice &= Day == 1 || !Plan.SameCombination(Yesterday);
			Seen.Add(Plan.ColorSet + 4 * Plan.MoveSet + 24 * Plan.WeakLayout);
			Yesterday = Plan;
		}
	}
	TestTrue(TEXT("The same seed, day and district give the same guardian"), bRepeats);
	TestTrue(TEXT("Every index is inside the frame's data"), bInRange);
	TestTrue(TEXT("Two days in a row never give the same combination"), bNeverTwice);
	TestTrue(TEXT("The generator reaches (nearly) all 72 combinations"), Seen.Num() >= 68);

	// Districts and seeds are independent inputs.
	int32 Different = 0;
	for (int32 Day = 1; Day <= 40; ++Day)
	{
		const FGolemGuardianPlan A = GolemGuardianGenerator::Generate(77, Day, Market);
		Different += A.SameCombination(GolemGuardianGenerator::Generate(77, Day, GolemWorldRulesTests::Setup(TEXT("Plaza")))) ? 0 : 1;
		Different += A.SameCombination(GolemGuardianGenerator::Generate(78, Day, Market)) ? 0 : 1;
	}
	TestTrue(TEXT("Another district or another world seed gives other guardians"), Different > 60);

	// A frame with a single combination cannot differ; it must still be valid.
	FGolemDistrictSetup Single = Market;
	Single.Shape.ColorSets = 1;
	Single.Shape.Moves = 2;
	Single.Shape.WeakLayouts = 1;
	const FGolemGuardianPlan Only = GolemGuardianGenerator::Generate(5, 9, Single);
	TestTrue(TEXT("A one-combination frame gives that combination"), Only.ColorSet == 0 && Only.MoveSet == 0 && Only.WeakLayout == 0);

	// Morning: every open district gets a guardian, locked ones do not; hours and clues reset.
	FGolemWorldProgress Progress = GolemWorldRules::NewWorld(77, { TEXT("Market"), TEXT("Plaza") });
	Progress.DayNumber = 3;
	Progress.CluesFound.AddDefaulted_GetRef().DistrictId = TEXT("Market");
	GolemWorldRules::BeginDay(Progress, 3, { Market, GolemWorldRulesTests::Setup(TEXT("Plaza")) });
	TestEqual(TEXT("One open district, one guardian"), Progress.TodayGuardians.Num(), 1);
	TestNotNull(TEXT("The market has today's guardian"), Progress.FindGuardian(TEXT("Market")));
	TestNull(TEXT("The locked plaza has none"), Progress.FindGuardian(TEXT("Plaza")));
	TestTrue(TEXT("The stored guardian is the generated one"), Progress.FindGuardian(TEXT("Market")) != nullptr
		&& Progress.FindGuardian(TEXT("Market"))->SameCombination(GolemGuardianGenerator::Generate(77, 3, Market)));
	TestEqual(TEXT("Clues of yesterday are gone"), Progress.CluesFound.Num(), 0);
	TestEqual(TEXT("Three hours"), Progress.HoursLeft, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemArenaPickTest, "Golem.World.ThreeOfFiveArenasBySeed", GolemWorldRulesTests::Flags)

bool FGolemArenaPickTest::RunTest(const FString& Parameters)
{
	bool bValid = true;
	bool bRepeats = true;
	TSet<int32> Used;
	TSet<int32> Orders;
	for (int32 Day = 1; Day <= 120; ++Day)
	{
		const int32 Seed = GolemNightPlan::NightSeed(31337, Day, TEXT("Market"));
		bValid &= Seed != 0;
		const TArray<int32> Picked = GolemNightPlan::ChooseArenas(Seed, 5, 3);
		bRepeats &= Picked == GolemNightPlan::ChooseArenas(Seed, 5, 3);
		bValid &= Picked.Num() == 3 && Picked[0] != Picked[1] && Picked[0] != Picked[2] && Picked[1] != Picked[2];
		for (const int32 Volume : Picked)
		{
			bValid &= Volume >= 0 && Volume < 5;
			Used.Add(Volume);
		}
		if (Picked.Num() == 3)
		{
			Orders.Add(Picked[0] * 100 + Picked[1] * 10 + Picked[2]);
		}
	}
	TestTrue(TEXT("Every night picks three different volumes out of five"), bValid);
	TestTrue(TEXT("The same night seed gives the same path"), bRepeats);
	TestEqual(TEXT("Over many nights all five volumes are used"), Used.Num(), 5);
	TestTrue(TEXT("Nights differ from one another"), Orders.Num() > 20);
	TestEqual(TEXT("The night seed follows from world seed, day and district"),
		GolemNightPlan::NightSeed(31337, 4, TEXT("Market")), GolemNightPlan::NightSeed(31337, 4, TEXT("Market")));
	TestNotEqual(TEXT("Another day, another night seed"),
		GolemNightPlan::NightSeed(31337, 4, TEXT("Market")), GolemNightPlan::NightSeed(31337, 5, TEXT("Market")));
	TestEqual(TEXT("Asking for more than exist gives them all"), GolemNightPlan::ChooseArenas(9, 2, 3).Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDistrictDefinitionTest, "Golem.World.DefinitionsAndSaturation", GolemWorldRulesTests::Flags)

bool FGolemDistrictDefinitionTest::RunTest(const FString& Parameters)
{
	UGolemWorldRulesDefinition* Rules = NewObject<UGolemWorldRulesDefinition>();
	Rules->TrySetIdentity(TEXT("TestWorldRules"), TEXT("GolemWorldRules"));
	TestFalse(TEXT("Rules need a district order"), Rules->ValidateRules().IsSuccess());
	TestTrue(TEXT("Rules accept the design values"),
		Rules->TrySetRules(3, { TEXT("Market") }, 1.0f, 0.6f, 0.25f, 0.0f, 3.0f, 400.0f).IsSuccess());
	TestTrue(TEXT("Rules validate"), Rules->ValidateRules().IsSuccess());
	TestEqual(TEXT("Normal is full colour"), Rules->GetSaturation(EGolemDistrictState::Normal), 1.0f);
	TestEqual(TEXT("Weakened is 60%"), Rules->GetSaturation(EGolemDistrictState::Weakened), 0.6f);
	TestEqual(TEXT("Critical is 25%"), Rules->GetSaturation(EGolemDistrictState::Critical), 0.25f);
	TestEqual(TEXT("Locked is grey"), Rules->GetSaturation(EGolemDistrictState::Locked), 0.0f);
	TestFalse(TEXT("A saturation above 1 is rejected"),
		Rules->TrySetRules(3, { TEXT("Market") }, 1.5f, 0.6f, 0.25f, 0.0f, 3.0f, 400.0f).IsSuccess());
	TestFalse(TEXT("A repeated district is rejected"),
		Rules->TrySetRules(3, { TEXT("Market"), TEXT("Market") }, 1.0f, 0.6f, 0.25f, 0.0f, 3.0f, 400.0f).IsSuccess());
	TestEqual(TEXT("Rejected values leave the rules alone"), Rules->GetSaturation(EGolemDistrictState::Normal), 1.0f);

	UGolemDistrictDefinition* District = NewObject<UGolemDistrictDefinition>();
	District->TrySetIdentity(TEXT("Market"), TEXT("GolemDistrict"));
	FGolemDifficultyRow Row;
	FGolemArenaEncounter& Arena = Row.Arenas.AddDefaulted_GetRef();
	Arena.Xenons.AddDefaulted_GetRef().XenonId = FPrimaryAssetId(TEXT("GolemXenon"), TEXT("Grunt"));
	const FPrimaryAssetId Frame(TEXT("GolemXenon"), TEXT("Sentinel"));
	TestTrue(TEXT("A district with one difficulty is accepted"),
		District->TrySetDistrict(Frame, FGolemGuardianShape(), 5, 3, FGolemDayFunction(), { Row }).IsSuccess());
	TestTrue(TEXT("The district validates"), District->ValidateDistrict().IsSuccess());
	TestNotNull(TEXT("Difficulty 1 exists"), District->FindDifficulty(1));
	TestNull(TEXT("Difficulty 2 is not authored"), District->FindDifficulty(2));
	TestEqual(TEXT("The setup carries the district id"), District->MakeSetup().DistrictId, FName(TEXT("Market")));
	TestEqual(TEXT("The setup carries the frame id"), District->MakeSetup().FrameId, FName(TEXT("Sentinel")));
	FGolemDifficultyRow Crowded = Row;
	const FGolemArenaXenon Extra = Crowded.Arenas[0].Xenons[0];
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Crowded.Arenas[0].Xenons.Add(Extra);
	}
	TestFalse(TEXT("An arena never holds more than three Xenons"),
		District->TrySetDistrict(Frame, FGolemGuardianShape(), 5, 3, FGolemDayFunction(), { Crowded }).IsSuccess());
	TestFalse(TEXT("A district needs at least one difficulty"),
		District->TrySetDistrict(Frame, FGolemGuardianShape(), 5, 3, FGolemDayFunction(), {}).IsSuccess());
	TestEqual(TEXT("Rejected values leave the district alone"), District->GetDifficulties().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemDistrictSitesTest, "Golem.World.SitesBarrierAndColourBlend", GolemWorldRulesTests::Flags)

bool FGolemDistrictSitesTest::RunTest(const FString& Parameters)
{
	GolemWorldRulesTests::FWorld Fixture;
	UWorld* World = Fixture.World;

	// Colour of a district: the host sets a target, every machine blends to it over the given seconds.
	AGolemDistrictActor* District = World->SpawnActor<AGolemDistrictActor>();
	District->ConfigureDistrict(TEXT("Market"), FVector(3000.0, 3000.0, 1000.0));
	District->SetDistrictState(EGolemDistrictState::Normal, 1.0f, 0.0f);
	TestEqual(TEXT("A change with no blend time shows at once"), District->GetShownSaturation(), 1.0f);
	District->SetDistrictState(EGolemDistrictState::Weakened, 0.6f, 3.0f);
	TestEqual(TEXT("The blend starts from the shown colour"), District->GetShownSaturation(), 1.0f);
	District->AdvanceBlend(1.5f);
	TestTrue(TEXT("Halfway after 1.5 s"), FMath::IsNearlyEqual(District->GetShownSaturation(), 0.8f, 0.001f));
	District->AdvanceBlend(1.5f);
	TestTrue(TEXT("At the target after 3 s"), FMath::IsNearlyEqual(District->GetShownSaturation(), 0.6f, 0.001f));
	District->AdvanceBlend(5.0f);
	TestTrue(TEXT("It stays at the target"), FMath::IsNearlyEqual(District->GetShownSaturation(), 0.6f, 0.001f));
	TestEqual(TEXT("The actor reports its state"), District->GetDistrictState(), EGolemDistrictState::Weakened);
	TestTrue(TEXT("The district is found by id"), AGolemDistrictActor::Find(World, TEXT("Market")) == District);

	// An arena volume: a box with a barrier the host raises and drops.
	AGolemArenaVolume* Arena = World->SpawnActor<AGolemArenaVolume>(FVector(5000.0, 0.0, 300.0), FRotator::ZeroRotator);
	Arena->ConfigureVolume(TEXT("Market"), 2, EGolemArenaVolumeKind::Arena, FVector(900.0, 900.0, 300.0));
	TestTrue(TEXT("The centre is inside"), Arena->ContainsLocation(FVector(5000.0, 0.0, 0.0)));
	TestTrue(TEXT("A corner is inside"), Arena->ContainsLocation(FVector(5850.0, -850.0, 0.0)));
	TestFalse(TEXT("Beyond the edge is outside"), Arena->ContainsLocation(FVector(5950.0, 0.0, 0.0)));
	TestTrue(TEXT("Xenons appear inside the volume"), Arena->ContainsLocation(Arena->GetXenonSpawnLocation(0, 3))
		&& Arena->ContainsLocation(Arena->GetXenonSpawnLocation(2, 3)));
	TestFalse(TEXT("Three Xenons do not share one spot"),
		Arena->GetXenonSpawnLocation(0, 3).Equals(Arena->GetXenonSpawnLocation(2, 3), 50.0));
	TestTrue(TEXT("The team enters inside the volume"), Arena->ContainsLocation(Arena->GetPartyEntryLocation(0))
		&& Arena->ContainsLocation(Arena->GetPartyEntryLocation(2)));
	TArray<UStaticMeshComponent*> Walls;
	Arena->GetComponents<UStaticMeshComponent>(Walls);
	TestEqual(TEXT("Four barrier walls"), Walls.Num(), 4);
	TestFalse(TEXT("An open arena does not block"), Walls.Num() > 0 && Walls[0]->GetCollisionEnabled() != ECollisionEnabled::NoCollision);
	Arena->SetSealed(true);
	TestTrue(TEXT("The arena reports sealed"), Arena->IsSealed());
	bool bAllBlock = Walls.Num() == 4;
	for (const UStaticMeshComponent* Wall : Walls)
	{
		bAllBlock &= Wall->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics
			&& Wall->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block && Wall->IsVisible();
	}
	TestTrue(TEXT("A sealed arena is walled in on four sides"), bAllBlock);
	Arena->SetSealed(false);
	TestTrue(TEXT("The barrier drops again"), Walls.Num() > 0 && Walls[0]->GetCollisionEnabled() == ECollisionEnabled::NoCollision
		&& !Walls[0]->IsVisible());
	AGolemArenaVolume* Guardian = World->SpawnActor<AGolemArenaVolume>(FVector(9000.0, 0.0, 300.0), FRotator::ZeroRotator);
	Guardian->ConfigureVolume(TEXT("Market"), 0, EGolemArenaVolumeKind::Guardian, FVector(1200.0, 1200.0, 300.0));
	TestTrue(TEXT("Arena 3 is found by index"), AGolemArenaVolume::Find(World, TEXT("Market"), EGolemArenaVolumeKind::Arena, 2) == Arena);
	TestNull(TEXT("Arena 5 does not exist here"), AGolemArenaVolume::Find(World, TEXT("Market"), EGolemArenaVolumeKind::Arena, 4));
	TestTrue(TEXT("The guardian's place is found"),
		AGolemArenaVolume::Find(World, TEXT("Market"), EGolemArenaVolumeKind::Guardian, 0) == Guardian);

	// Marked places: found by reach and by kind.
	AGolemWorldPoint* Clue = World->SpawnActor<AGolemWorldPoint>(FVector(0.0, 1000.0, 0.0), FRotator::ZeroRotator);
	Clue->ConfigurePoint(EGolemWorldPointKind::CluePoint, TEXT("Market"), NAME_None, FText::FromString(TEXT("Clue")), 300.0f);
	AGolemWorldPoint* Forge = World->SpawnActor<AGolemWorldPoint>(FVector(0.0, 1500.0, 0.0), FRotator::ZeroRotator);
	Forge->ConfigurePoint(EGolemWorldPointKind::Forge, TEXT("Market"), NAME_None, FText::FromString(TEXT("Forge")), 300.0f);
	TestTrue(TEXT("Standing at the clue point reaches it"), AGolemWorldPoint::FindInRange(World, FVector(50.0, 1050.0, 90.0)) == Clue);
	TestTrue(TEXT("Between two points the nearer one wins"), AGolemWorldPoint::FindInRange(World, FVector(0.0, 1290.0, 90.0)) == Forge);
	TestNull(TEXT("Far from every point there is nothing to use"), AGolemWorldPoint::FindInRange(World, FVector(4000.0, 4000.0, 0.0)));
	TestTrue(TEXT("The forge is found by kind"), AGolemWorldPoint::FindByKind(World, EGolemWorldPointKind::Forge, TEXT("Market")) == Forge);
	TestNull(TEXT("There is no shop in this test world"), AGolemWorldPoint::FindByKind(World, EGolemWorldPointKind::WitchShop));
	return true;
}

#endif
