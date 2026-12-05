#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Internationalization/Regex.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Text/GolemText.h"

namespace GolemTextAudit
{
	/** A text written in code with a namespace and a key. */
	struct FCodeText
	{
		FString Namespace;
		FString Key;
	};

	/** Every LOCTEXT and NSLOCTEXT of one source file. False when the file cannot be read. */
	bool Collect(const FString& RelativePath, TArray<FCodeText>& OutTexts)
	{
		FString Source;
		if (!FFileHelper::LoadFileToString(Source, *(FPaths::GameSourceDir() / RelativePath)))
		{
			return false;
		}
		FString FileNamespace;
		FRegexMatcher Define(FRegexPattern(TEXT("#define\\s+LOCTEXT_NAMESPACE\\s+\"([^\"]+)\"")), Source);
		if (Define.FindNext())
		{
			FileNamespace = Define.GetCaptureGroup(1);
		}
		FRegexMatcher Named(FRegexPattern(TEXT("NSLOCTEXT\\(\\s*\"([^\"]+)\"\\s*,\\s*\"([^\"]+)\"")), Source);
		while (Named.FindNext())
		{
			OutTexts.Add({ Named.GetCaptureGroup(1), Named.GetCaptureGroup(2) });
		}
		FRegexMatcher Plain(FRegexPattern(TEXT("(?<![A-Z])LOCTEXT\\(\\s*\"([^\"]+)\"")), Source);
		while (Plain.FindNext())
		{
			OutTexts.Add({ FileNamespace, Plain.GetCaptureGroup(1) });
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemTextAuditTest, "Golem.Text.WhatAPlayerReadsComesFromTheTable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemTextAuditTest::RunTest(const FString& Parameters)
{
	using namespace GolemTextAudit;
	// DEV_SPEC section 15: every text comes from the localization table. This reads the source itself.

	// 1. Code of the day and night loop and of its screens names rows only: it has no text of its own at all.
	const TCHAR* TableOnly[] = {
		TEXT("ThreeDreamGolems/Private/Dream/GolemDreamGameMode.cpp"),
		TEXT("ThreeDreamGolems/Private/Dream/GolemDreamUI.cpp"),
		TEXT("ThreeDreamGolems/Private/Dream/GolemDreamUIViews.cpp"),
		TEXT("ThreeDreamGolems/Private/Dream/GolemDreamPlayerController.cpp"),
		TEXT("ThreeDreamGolems/Private/Dream/GolemDreamState.cpp"),
		TEXT("ThreeDreamGolems/Private/Frontend/GolemFrontendUI.cpp"),
		TEXT("GolemUI/Private/Dream/GolemDreamViews.cpp"),
		TEXT("GolemUI/Private/Screens/GolemScreenModel.cpp"),
		TEXT("GolemUI/Private/Rooms/GolemRoomModel.cpp"),
		TEXT("GolemUI/Private/Widgets/GolemScreenWidget.cpp"),
		TEXT("GolemUI/Private/Widgets/GolemDreamHudWidget.cpp"),
		TEXT("GolemUI/Private/Widgets/GolemVoidIndicatorWidget.cpp"),
		TEXT("GolemQuest/Private/Day/GolemDayActions.cpp"),
		TEXT("GolemAI/Private/Princess/GolemLittlePrincess.cpp"),
		TEXT("GolemWorld/Private/Sites/GolemWorldPoint.cpp"),
		TEXT("GolemWorld/Private/Sites/GolemArenaVolume.cpp"),
		TEXT("GolemOnline/Private/Session/GolemSessionSubsystem.cpp"),
		TEXT("GolemOnline/Private/Session/GolemLanSessionBackend.cpp"),
		TEXT("GolemSave/Private/Saves/GolemSaveSubsystem.cpp") };
	for (const TCHAR* File : TableOnly)
	{
		TArray<FCodeText> Texts;
		if (!TestTrue(*FString::Printf(TEXT("%s can be read"), File), Collect(File, Texts)))
		{
			continue;
		}
		// The save subsystem keeps two messages about files from a newer game; they have rows like any refusal.
		for (const FCodeText& Text : Texts)
		{
			const FName Row(*FString::Printf(TEXT("Msg.%s.%s"), *Text.Namespace, *Text.Key));
			TestTrue(*FString::Printf(TEXT("%s: the text %s.%s has its row in the table"), File, *Text.Namespace, *Text.Key), GolemText::Has(Row));
		}
	}

	// 2. Rules a player's command can run into answer with a message written where the rule is. Each of
	//    those messages has a row "Msg.<namespace>.<key>", which is what the player's machine shows.
	const TCHAR* Refusals[] = {
		TEXT("GolemItems/Private/Components/GolemDreamKitComponent.cpp"),
		TEXT("GolemItems/Private/Economy/GolemEconomyTypes.cpp"),
		TEXT("GolemCombat/Private/Books/GolemBookEffects.cpp"),
		TEXT("GolemCombat/Private/Components/GolemCombatComponent.cpp"),
		TEXT("GolemCombat/Private/Abilities/GolemDodgeAbility.cpp"),
		TEXT("GolemCombat/Private/Abilities/GolemAttackAbility.cpp"),
		TEXT("GolemAbilitySystem/Private/Components/GolemLifeComponent.cpp"),
		TEXT("GolemAbilitySystem/Private/Abilities/GolemReviveAbility.cpp"),
		TEXT("GolemAbilitySystem/Private/Components/GolemAbilitySystemComponent.cpp"),
		TEXT("ThreeDreamGolems/Private/PartyArena/GolemArenaPlayerController.cpp") };
	int32 Checked = 0;
	for (const TCHAR* File : Refusals)
	{
		TArray<FCodeText> Texts;
		if (!TestTrue(*FString::Printf(TEXT("%s can be read"), File), Collect(File, Texts)))
		{
			continue;
		}
		TestTrue(*FString::Printf(TEXT("%s has messages to check"), File), Texts.Num() > 0);
		for (const FCodeText& Text : Texts)
		{
			++Checked;
			const FName Row(*FString::Printf(TEXT("Msg.%s.%s"), *Text.Namespace, *Text.Key));
			TestTrue(*FString::Printf(TEXT("%s: the message %s.%s has its row in the table"), File, *Text.Namespace, *Text.Key), GolemText::Has(Row));
		}
	}
	TestTrue(TEXT("The refusals of kit, wallet, books, combat, rescue and signal were checked"), Checked >= 50);

	// 3. A refusal reaches the player in the player's language through the row of its message.
	const FString Before = GolemText::GetLanguage();
	const FGolemResult Refused = FGolemResult::Failure(EGolemError::InsufficientResources, TEXT("NoRowForThisContext"),
		NSLOCTEXT("GolemEconomy", "NotEnoughCoin", "Not enough DreamCoin."));
	TestEqual(TEXT("A message written in code has a row name"), GolemText::MessageKey(Refused.Message), FName(TEXT("Msg.GolemEconomy.NotEnoughCoin")));
	GolemText::SetLanguage(TEXT("vi"));
	TestEqual(TEXT("And is shown as the table has it, in Vietnamese"), GolemText::ForResult(Refused).ToString(),
		GolemText::GetString(TEXT("Msg.GolemEconomy.NotEnoughCoin")));
	TestNotEqual(TEXT("Which is not the English written in code"), GolemText::ForResult(Refused).ToString(), FString(TEXT("Not enough DreamCoin.")));
	GolemText::SetLanguage(Before);
	TestTrue(TEXT("A text without an identity has no row name"), GolemText::MessageKey(FText::FromString(TEXT("plain"))).IsNone());
	return true;
}

#endif
