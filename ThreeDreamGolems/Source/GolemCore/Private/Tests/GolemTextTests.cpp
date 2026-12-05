#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Text/GolemText.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemTextTableRulesTest, "Golem.Text.TableRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemTextTableRulesTest::RunTest(const FString& Parameters)
{
	FGolemTextTable Table;
	FString Error;
	TestFalse(TEXT("A file without the Key header is refused"), Table.ParseCsv(TEXT("Name,en\nA,b\n"), Error));
	TestTrue(TEXT("A table with two languages and a note column is read"), Table.ParseCsv(
		TEXT("Key,en,vi,Note\n")
		TEXT("Greeting,\"Hello, {0}\",\"Chào {0}\",shown at wake\n")
		TEXT("# a comment line\n")
		TEXT("OnlyEnglish,Only here,,\n")
		TEXT("Mixed,{0} of {1},{0} trên {2},\n")
		TEXT("TwoLines,one\\ntwo,một\\nhai,\n")
		TEXT("Greeting,Again,Lại,\n"), Error));
	TestEqual(TEXT("The note column is not a language"), Table.GetLanguages().Num(), 2);
	TestEqual(TEXT("Comment lines and duplicates are not rows"), Table.GetKeys().Num(), 4);
	TestTrue(TEXT("A quoted cell keeps its comma"), Table.Find(TEXT("Greeting"), TEXT("en")) != nullptr
		&& *Table.Find(TEXT("Greeting"), TEXT("en")) == TEXT("Hello, {0}"));
	TestTrue(TEXT("An empty cell is a missing text"), Table.Find(TEXT("OnlyEnglish"), TEXT("vi")) == nullptr);
	TestTrue(TEXT("A row of an unknown language is missing"), Table.Find(TEXT("Greeting"), TEXT("fr")) == nullptr);
	TestTrue(TEXT("\\n in a cell is a line break"), Table.Find(TEXT("TwoLines"), TEXT("en")) != nullptr
		&& Table.Find(TEXT("TwoLines"), TEXT("en"))->Contains(TEXT("\n")));
	TestTrue(TEXT("Placeholders are read in order"), FGolemTextTable::Placeholders(TEXT("{1} then {0} then {1}")) == TArray<int32>({ 0, 1 }));

	const TArray<FString> Languages{ TEXT("en"), TEXT("vi") };
	const TArray<FString> Problems = Table.Validate(Languages);
	TestEqual(TEXT("Three problems: the duplicate, the missing translation, the differing placeholders"), Problems.Num(), 3);
	TestTrue(TEXT("The duplicate is named"), Problems.ContainsByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("Greeting")); }));
	TestTrue(TEXT("The missing translation is named"), Problems.ContainsByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("OnlyEnglish")); }));
	TestTrue(TEXT("The differing placeholders are named"), Problems.ContainsByPredicate([](const FString& Line) { return Line.StartsWith(TEXT("Mixed")); }));
	const TArray<FString> WithChinese{ TEXT("en"), TEXT("zh-Hans") };
	TestTrue(TEXT("A required language without a column is a problem"), Table.Validate(WithChinese).ContainsByPredicate(
		[](const FString& Line) { return Line.Contains(TEXT("zh-Hans")); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemTextGameTableTest, "Golem.Text.GameTableIsComplete",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemTextGameTableTest::RunTest(const FString& Parameters)
{
	FString Error;
	if (!TestTrue(TEXT("The game's text table can be read"), GolemText::Reload(&Error)))
	{
		AddError(Error);
		return false;
	}
	const TArray<FString> Problems = GolemText::Table().Validate(GolemText::RequiredLanguages());
	for (const FString& Problem : Problems)
	{
		AddError(Problem);
	}
	TestTrue(TEXT("The table has rows"), GolemText::Table().GetKeys().Num() > 0);

	const FString Before = GolemText::GetLanguage();
	GolemText::SetLanguage(TEXT("en"));
	const FString English = GolemText::GetString(TEXT("Error.Generic"));
	GolemText::SetLanguage(TEXT("vi"));
	const FString Vietnamese = GolemText::GetString(TEXT("Error.Generic"));
	TestTrue(TEXT("The same row reads differently in the two languages"), !English.IsEmpty() && English != Vietnamese);
	GolemText::SetLanguage(TEXT("xx"));
	TestEqual(TEXT("An unknown language falls back to the first one"), GolemText::GetLanguage(), FString(TEXT("en")));
	TestEqual(TEXT("A missing row shows its key"), GolemText::GetString(TEXT("No.Such.Row")), FString(TEXT("[No.Such.Row]")));

	// A line as the host sends it: key and arguments, turned into words on the receiving machine.
	const FGolemLine Line(TEXT("Test.Line"), { FGolemLine::Number(3), FGolemLine::Ref(TEXT("Test.Word")) });
	GolemText::SetLanguage(TEXT("en"));
	TestEqual(TEXT("Arguments fill the placeholders; '@' names another row"), Line.ToText().ToString(), FString(TEXT("3 of word")));
	GolemText::SetLanguage(TEXT("vi"));
	TestEqual(TEXT("The same line in Vietnamese"), Line.ToText().ToString(), FString(TEXT("3 trên từ")));

	// A refused command is explained by the row of its context, whatever message the host attached.
	FGolemResult Refused = FGolemResult::Failure(EGolemError::InvalidState, TEXT("Test"), FText::FromString(TEXT("host words")));
	GolemText::SetLanguage(TEXT("en"));
	TestEqual(TEXT("The context row wins"), GolemText::ForResult(Refused).ToString(), FString(TEXT("test refusal")));
	Refused.Context = TEXT("NoRowForThis");
	TestEqual(TEXT("Without a row the attached message is shown"), GolemText::ForResult(Refused).ToString(), FString(TEXT("host words")));
	Refused.Message = FText::GetEmpty();
	TestEqual(TEXT("Without either, the row of the error kind"), GolemText::ForResult(Refused).ToString(),
		GolemText::GetString(TEXT("Error.InvalidState")));
	GolemText::SetLanguage(Before);
	return true;
}

#endif
