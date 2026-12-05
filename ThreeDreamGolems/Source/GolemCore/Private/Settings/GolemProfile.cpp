#include "Settings/GolemProfile.h"

#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

FString GolemProfile::Sanitize(const FString& Name, const FString& Fallback)
{
	FString Clean;
	for (const TCHAR Character : Name)
	{
		if (FChar::IsAlnum(Character) || Character == TEXT('_') || Character == TEXT('-'))
		{
			Clean.AppendChar(Character);
		}
	}
	return Clean.IsEmpty() ? Fallback : Clean;
}

FString GolemProfile::GetName()
{
	FString Name;
	FParse::Value(FCommandLine::Get(), TEXT("GolemProfile="), Name);
	return Sanitize(Name, TEXT("Golem"));
}

FString GolemProfile::GetLocalId()
{
	const FString File = FPaths::ProjectSavedDir() / TEXT("SaveGames") / (GetName() + TEXT("_Identity.txt"));
	FString Id;
	if (FFileHelper::LoadFileToString(Id, *File))
	{
		Id = Sanitize(Id.TrimStartAndEnd(), FString());
	}
	if (Id.Len() < 16)
	{
		Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		FFileHelper::SaveStringToFile(Id, *File);
	}
	return Id;
}

FString GolemProfile::GetDisplayName()
{
	FString Name;
	if (FParse::Value(FCommandLine::Get(), TEXT("GolemName="), Name) && !Name.TrimStartAndEnd().IsEmpty())
	{
		return Name.TrimStartAndEnd().Left(24);
	}
	return FString(TEXT("Player-")) + GetLocalId().Left(4).ToUpper();
}
