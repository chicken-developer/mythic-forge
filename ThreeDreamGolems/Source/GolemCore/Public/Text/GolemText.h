#pragma once

#include "CoreMinimal.h"
#include "Types/GolemResult.h"
#include "GolemText.generated.h"

/**
 * A line of text as the host sends it: the key of a row in the text table plus what fills its
 * placeholders. Every machine turns it into words of its own language, so a guest reads the host's
 * notices in the language the guest chose.
 */
USTRUCT(BlueprintType)
struct GOLEMCORE_API FGolemLine
{
	GENERATED_BODY()

	/** Row of the text table. None is an empty line. */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Core|Text")
	FName Key;

	/**
	 * Values for {0}, {1}, ... An argument is made of parts separated by '|'; a part that starts with
	 * '@' is the key of another row, any other part is taken as it is: "@Color.Red|, |@Color.Blue".
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Golem|Core|Text")
	TArray<FString> Args;

	FGolemLine() = default;
	explicit FGolemLine(const FName InKey) : Key(InKey) {}
	FGolemLine(const FName InKey, std::initializer_list<FString> InArgs) : Key(InKey), Args(InArgs) {}

	bool IsEmpty() const { return Key.IsNone(); }

	/** The line in this machine's language. */
	FText ToText() const;

	/** An argument that names another row: "@Key". */
	static FString Ref(FName InKey);
	static FString Number(int32 Value);

	bool operator==(const FGolemLine& Other) const { return Key == Other.Key && Args == Other.Args; }
	bool operator!=(const FGolemLine& Other) const { return !(*this == Other); }
};

/** The parsed text table: one row per key, one column per language. No file access, so tests can build one from a string. */
class GOLEMCORE_API FGolemTextTable
{
public:
	/** Header "Key,<language>,<language>,..."; a column named Note is ignored. Replaces the current content. */
	bool ParseCsv(const FString& Csv, FString& OutError);

	/** The cell of a row in a language, or nullptr when the row or the column is missing or the cell is empty. */
	const FString* Find(FName Key, const FString& Language) const;

	bool HasKey(FName Key) const { return Rows.Contains(Key); }
	const TArray<FName>& GetKeys() const { return Keys; }
	const TArray<FString>& GetLanguages() const { return Languages; }

	/**
	 * What a person has to fix before the table is complete: duplicate keys, a cell missing in a
	 * required language, placeholders that differ between the languages of one row.
	 */
	TArray<FString> Validate(TConstArrayView<FString> RequiredLanguages) const;

	/** The placeholder numbers a text uses, sorted: "{0} of {1}" gives 0, 1. */
	static TArray<int32> Placeholders(const FString& Text);

private:
	TArray<FString> Languages;
	TArray<FName> Keys;
	TMap<FName, TArray<FString>> Rows;
	TArray<FString> Duplicates;
};

DECLARE_MULTICAST_DELEGATE(FOnGolemLanguageChanged);

/**
 * Every word a player reads comes from the text table Content/Golem/Text/GolemText.csv (DEV_SPEC
 * section 15). Code names a row by its key; changing a sentence or adding a language is an edit of
 * that file.
 */
namespace GolemText
{
	/** The languages the game is written in so far; a row is complete when it has all of them. */
	GOLEMCORE_API const TArray<FString>& RequiredLanguages();

	/** File the table is read from. */
	GOLEMCORE_API FString TablePath();

	/** The table of the game, read from TablePath on first use. */
	GOLEMCORE_API const FGolemTextTable& Table();

	/** Reads the file again; false when it cannot be read or parsed. */
	GOLEMCORE_API bool Reload(FString* OutError = nullptr);

	GOLEMCORE_API bool Has(FName Key);

	/** The row in the current language. A missing row shows as "[Key]" so that it is noticed. */
	GOLEMCORE_API FText Get(FName Key);
	GOLEMCORE_API FString GetString(FName Key);

	/** The row with {0}, {1}, ... replaced. */
	GOLEMCORE_API FText Format(FName Key, TConstArrayView<FString> Args);

	/** An argument of a line in the current language: its '@' parts replaced by their rows. */
	GOLEMCORE_API FString ResolveArg(const FString& Arg);

	/** Key if the table has it, otherwise Fallback as plain text: for ids that may or may not have a display name. */
	GOLEMCORE_API FText GetOr(FName Key, const FString& Fallback);

	/**
	 * What to tell a player whose command was refused, in this machine's language: the row
	 * "Result.<Context>" when the table has one; else the row of the message the host attached, found
	 * by that message's own identity ("Msg.<namespace>.<key>"); else that message as the host wrote
	 * it; else the row of the error kind.
	 */
	GOLEMCORE_API FText ForResult(const FGolemResult& Result);

	/** The row of a text written in code with a namespace and a key, or None when it has neither. */
	GOLEMCORE_API FName MessageKey(const FText& Message);

	GOLEMCORE_API const FString& GetLanguage();

	/** Falls back to the first required language when the table does not have the one asked for. */
	GOLEMCORE_API void SetLanguage(const FString& Language);

	/** The language of the operating system when the table has it, else the first required language. */
	GOLEMCORE_API FString DefaultLanguage();

	GOLEMCORE_API FOnGolemLanguageChanged& OnLanguageChanged();
}
