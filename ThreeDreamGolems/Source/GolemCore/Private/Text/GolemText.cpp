#include "Text/GolemText.h"

#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Logging/GolemLog.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

namespace
{
	struct FGolemTextState
	{
		FGolemTextTable Table;
		FString Language;
		FOnGolemLanguageChanged OnLanguageChanged;
		bool bLoaded = false;
	};

	FGolemTextState& GolemTextState()
	{
		static FGolemTextState State;
		return State;
	}

	FString GolemApplyArgs(const FString& Pattern, const TConstArrayView<FString> Args)
	{
		FString Out = Pattern;
		for (int32 Index = 0; Index < Args.Num(); ++Index)
		{
			Out.ReplaceInline(*FString::Printf(TEXT("{%d}"), Index), *GolemText::ResolveArg(Args[Index]), ESearchCase::CaseSensitive);
		}
		return Out;
	}
}

FText FGolemLine::ToText() const
{
	return IsEmpty() ? FText::GetEmpty() : GolemText::Format(Key, Args);
}

FString FGolemLine::Ref(const FName InKey)
{
	return FString(TEXT("@")) + InKey.ToString();
}

FString FGolemLine::Number(const int32 Value)
{
	return FString::FromInt(Value);
}

bool FGolemTextTable::ParseCsv(const FString& Csv, FString& OutError)
{
	Languages.Reset();
	Keys.Reset();
	Rows.Reset();
	Duplicates.Reset();
	const FCsvParser Parser(Csv);
	const FCsvParser::FRows& Lines = Parser.GetRows();
	if (Lines.IsEmpty() || Lines[0].Num() < 2 || !FString(Lines[0][0]).TrimStartAndEnd().Equals(TEXT("Key"), ESearchCase::IgnoreCase))
	{
		OutError = TEXT("The first line must be: Key,<language>,<language>,...");
		return false;
	}
	TArray<int32> Columns;
	for (int32 Column = 1; Column < Lines[0].Num(); ++Column)
	{
		const FString Name = FString(Lines[0][Column]).TrimStartAndEnd();
		if (!Name.IsEmpty() && !Name.Equals(TEXT("Note"), ESearchCase::IgnoreCase))
		{
			Languages.Add(Name);
			Columns.Add(Column);
		}
	}
	if (Languages.IsEmpty())
	{
		OutError = TEXT("The table has no language column.");
		return false;
	}
	for (int32 Line = 1; Line < Lines.Num(); ++Line)
	{
		const FString KeyText = FString(Lines[Line][0]).TrimStartAndEnd();
		if (KeyText.IsEmpty() || KeyText.StartsWith(TEXT("#")))
		{
			continue;
		}
		const FName Key(*KeyText);
		if (Rows.Contains(Key))
		{
			Duplicates.Add(KeyText);
			continue;
		}
		TArray<FString> Cells;
		for (const int32 Column : Columns)
		{
			// A line break is written as \n in a cell, so that every row stays on one line of the file.
			Cells.Add(Lines[Line].IsValidIndex(Column) ? FString(Lines[Line][Column]).Replace(TEXT("\\n"), TEXT("\n")) : FString());
		}
		Keys.Add(Key);
		Rows.Add(Key, MoveTemp(Cells));
	}
	return true;
}

const FString* FGolemTextTable::Find(const FName Key, const FString& Language) const
{
	const TArray<FString>* Cells = Rows.Find(Key);
	const int32 Column = Languages.IndexOfByKey(Language);
	return Cells != nullptr && Cells->IsValidIndex(Column) && !(*Cells)[Column].IsEmpty() ? &(*Cells)[Column] : nullptr;
}

TArray<int32> FGolemTextTable::Placeholders(const FString& Text)
{
	TArray<int32> Found;
	for (int32 Index = 0; Index + 2 < Text.Len(); ++Index)
	{
		if (Text[Index] != TEXT('{'))
		{
			continue;
		}
		int32 End = Index + 1;
		while (End < Text.Len() && FChar::IsDigit(Text[End]))
		{
			++End;
		}
		if (End > Index + 1 && End < Text.Len() && Text[End] == TEXT('}'))
		{
			Found.AddUnique(FCString::Atoi(*Text.Mid(Index + 1, End - Index - 1)));
		}
	}
	Found.Sort();
	return Found;
}

TArray<FString> FGolemTextTable::Validate(const TConstArrayView<FString> RequiredLanguages) const
{
	TArray<FString> Problems;
	for (const FString& Duplicate : Duplicates)
	{
		Problems.Add(FString::Printf(TEXT("%s: the key is in the table more than once."), *Duplicate));
	}
	for (const FString& Language : RequiredLanguages)
	{
		if (!Languages.Contains(Language))
		{
			Problems.Add(FString::Printf(TEXT("The table has no column for the language %s."), *Language));
		}
	}
	for (const FName Key : Keys)
	{
		TArray<int32> Expected;
		bool bFirst = true;
		for (const FString& Language : RequiredLanguages)
		{
			if (!Languages.Contains(Language))
			{
				continue;
			}
			const FString* Cell = Find(Key, Language);
			if (Cell == nullptr)
			{
				Problems.Add(FString::Printf(TEXT("%s: no text in %s."), *Key.ToString(), *Language));
				continue;
			}
			const TArray<int32> Used = Placeholders(*Cell);
			if (bFirst)
			{
				Expected = Used;
				bFirst = false;
			}
			else if (Used != Expected)
			{
				Problems.Add(FString::Printf(TEXT("%s: the placeholders of %s differ from the other languages."), *Key.ToString(), *Language));
			}
		}
	}
	return Problems;
}

const TArray<FString>& GolemText::RequiredLanguages()
{
	// English and Vietnamese are written with the features; Simplified Chinese arrives with the release milestone.
	static const TArray<FString> Languages{ TEXT("en"), TEXT("vi") };
	return Languages;
}

FString GolemText::TablePath()
{
	return FPaths::ProjectContentDir() / TEXT("Golem/Text/GolemText.csv");
}

bool GolemText::Reload(FString* OutError)
{
	FGolemTextState& State = GolemTextState();
	State.bLoaded = true;
	FString Csv;
	FString Error;
	bool bRead = FFileHelper::LoadFileToString(Csv, *TablePath());
	if (!bRead)
	{
		Error = FString::Printf(TEXT("The text table %s cannot be read."), *TablePath());
	}
	else
	{
		bRead = State.Table.ParseCsv(Csv, Error);
	}
	if (!bRead)
	{
		UE_LOG(LogGolemCore, Error, TEXT("%s"), *Error);
	}
	if (OutError != nullptr)
	{
		*OutError = Error;
	}
	if (State.Language.IsEmpty() || !State.Table.GetLanguages().Contains(State.Language))
	{
		State.Language = DefaultLanguage();
	}
	return bRead;
}

const FGolemTextTable& GolemText::Table()
{
	FGolemTextState& State = GolemTextState();
	if (!State.bLoaded)
	{
		Reload();
	}
	return State.Table;
}

bool GolemText::Has(const FName Key)
{
	return Table().HasKey(Key);
}

FString GolemText::GetString(const FName Key)
{
	const FGolemTextTable& Texts = Table();
	if (const FString* Cell = Texts.Find(Key, GetLanguage()))
	{
		return *Cell;
	}
	// A row that is not translated yet is better read in the first language than not at all.
	for (const FString& Language : RequiredLanguages())
	{
		if (const FString* Cell = Texts.Find(Key, Language))
		{
			return *Cell;
		}
	}
	return FString::Printf(TEXT("[%s]"), *Key.ToString());
}

FText GolemText::Get(const FName Key)
{
	return Key.IsNone() ? FText::GetEmpty() : FText::FromString(GetString(Key));
}

FText GolemText::Format(const FName Key, const TConstArrayView<FString> Args)
{
	return Key.IsNone() ? FText::GetEmpty() : FText::FromString(GolemApplyArgs(GetString(Key), Args));
}

FString GolemText::ResolveArg(const FString& Arg)
{
	if (!Arg.Contains(TEXT("@")))
	{
		return Arg;
	}
	TArray<FString> Parts;
	Arg.ParseIntoArray(Parts, TEXT("|"), false);
	FString Out;
	for (const FString& Part : Parts)
	{
		Out += Part.StartsWith(TEXT("@")) ? GetString(FName(*Part.RightChop(1))) : Part;
	}
	return Out;
}

FText GolemText::GetOr(const FName Key, const FString& Fallback)
{
	return Has(Key) ? Get(Key) : FText::FromString(Fallback);
}

FName GolemText::MessageKey(const FText& Message)
{
	const TOptional<FString> Namespace = FTextInspector::GetNamespace(Message);
	const TOptional<FString> Key = FTextInspector::GetKey(Message);
	return Namespace.IsSet() && Key.IsSet() && !Namespace.GetValue().IsEmpty() && !Key.GetValue().IsEmpty()
		? FName(*FString::Printf(TEXT("Msg.%s.%s"), *Namespace.GetValue(), *Key.GetValue())) : FName();
}

FText GolemText::ForResult(const FGolemResult& Result)
{
	if (Result.IsSuccess())
	{
		return FText::GetEmpty();
	}
	const FName ContextKey(*(FString(TEXT("Result.")) + Result.Context.ToString()));
	if (!Result.Context.IsNone() && Has(ContextKey))
	{
		return Get(ContextKey);
	}
	if (!Result.Message.IsEmpty())
	{
		const FName Row = MessageKey(Result.Message);
		return !Row.IsNone() && Has(Row) ? Get(Row) : Result.Message;
	}
	const FName ErrorKey(*(FString(TEXT("Error.")) + StaticEnum<EGolemError>()->GetNameStringByValue(static_cast<int64>(Result.Error))));
	return Has(ErrorKey) ? Get(ErrorKey) : Get(TEXT("Error.Generic"));
}

const FString& GolemText::GetLanguage()
{
	FGolemTextState& State = GolemTextState();
	if (State.Language.IsEmpty())
	{
		State.Language = DefaultLanguage();
	}
	return State.Language;
}

void GolemText::SetLanguage(const FString& Language)
{
	FGolemTextState& State = GolemTextState();
	const FString Next = Table().GetLanguages().Contains(Language) ? Language : RequiredLanguages()[0];
	if (State.Language != Next)
	{
		State.Language = Next;
		State.OnLanguageChanged.Broadcast();
	}
}

FString GolemText::DefaultLanguage()
{
	const FString System = FInternationalization::Get().GetDefaultCulture()->GetTwoLetterISOLanguageName();
	return RequiredLanguages().Contains(System) ? System : RequiredLanguages()[0];
}

FOnGolemLanguageChanged& GolemText::OnLanguageChanged()
{
	return GolemTextState().OnLanguageChanged;
}
