#include "Session/GolemSessionTypes.h"

#include "Session/GolemSessionBackend.h"

const FName GolemSessionKeys::Day(TEXT("Day"));
const FName GolemSessionKeys::Phase(TEXT("Phase"));
const FName GolemSessionKeys::District(TEXT("District"));
const FName GolemSessionKeys::Difficulty(TEXT("Difficulty"));
const FName GolemSessionKeys::FreeGolems(TEXT("FreeGolems"));
const FName GolemSessionKeys::Joinable(TEXT("Joinable"));

FGolemResult FGolemSessionSettings::Validate() const
{
	// The game has three Golems; a room is the host and at most two guests.
	if (MaxPlayers < 1 || MaxPlayers > 3)
	{
		return FGolemResult::Failure(EGolemError::InvalidData, TEXT("SessionMaxPlayers"), FText::GetEmpty());
	}
	for (const TPair<FName, FString>& Attribute : Attributes)
	{
		if (Attribute.Key.IsNone() || Attribute.Value.Len() > 128)
		{
			return FGolemResult::Failure(EGolemError::InvalidData, TEXT("SessionAttribute"), FText::GetEmpty());
		}
	}
	return FGolemResult::Success();
}

FString FGolemSessionInfo::GetAttribute(const FName Key) const
{
	const FString* Value = Attributes.Find(Key);
	return Value != nullptr ? *Value : FString();
}

namespace
{
	TMap<FName, GolemSessionBackends::FFactory>& GolemBackendFactories()
	{
		static TMap<FName, GolemSessionBackends::FFactory> Factories;
		return Factories;
	}
}

void GolemSessionBackends::Register(const FName Name, FFactory Factory)
{
	if (!Name.IsNone() && Factory)
	{
		GolemBackendFactories().Add(Name, MoveTemp(Factory));
	}
}

void GolemSessionBackends::Unregister(const FName Name)
{
	GolemBackendFactories().Remove(Name);
}

TSharedPtr<IGolemSessionBackend> GolemSessionBackends::Create(const FName Name, UGameInstance* GameInstance)
{
	const FFactory* Factory = GolemBackendFactories().Find(Name);
	return Factory != nullptr ? (*Factory)(GameInstance) : nullptr;
}

TArray<FName> GolemSessionBackends::GetNames()
{
	TArray<FName> Names;
	GolemBackendFactories().GetKeys(Names);
	Names.Sort(FNameLexicalLess());
	return Names;
}
