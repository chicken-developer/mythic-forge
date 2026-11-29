#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EnhancedActionKeyMapping.h"
#include "Input/GolemInputConfig.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Settings/GolemGameUserSettings.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemSettingsInputTest, "Golem.UI.LocalPreferencesAndSemanticRemap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FGolemSettingsInputTest::RunTest(const FString& Parameters)
{
	UGolemGameUserSettings* Settings = NewObject<UGolemGameUserSettings>();
	Settings->EnsureBindings();
	TestTrue(TEXT("Native preferences validate"), Settings->ValidatePreferences().IsSuccess());
	TestEqual(TEXT("Default controls and all four specialization slots"), Settings->KeyBindings.Num(), 21);
	Settings->KeyBindings[1].Key = Settings->KeyBindings[0].Key;
	TestFalse(TEXT("Conflicting keys rejected before application"), Settings->ValidatePreferences().IsSuccess());
	Settings->KeyBindings.Reset();
	Settings->EnsureBindings();
	Settings->TextScale = 1.5f;
	Settings->SubtitleScale = 2.0f;
	TestTrue(TEXT("Largest supported readable settings validate"), Settings->ValidatePreferences().IsSuccess());
	Settings->Sensitivity = -1.0f;
	TestFalse(TEXT("Invalid sensitivity rejected"), Settings->ValidatePreferences().IsSuccess());
	UGolemInputConfig* Input = NewObject<UGolemInputConfig>();
	Input->InitializeDefaultMapping();
	const int32 Original = Input->GetMappingContext()->GetMappings().Num();
	TMap<FKey, FKey> Remapping;
	Remapping.Add(EKeys::W, EKeys::Up);
	TestTrue(TEXT("Remap uses existing semantic action"), Input->ApplyDesktopRemapping(Remapping).IsSuccess());
	TestTrue(TEXT("Forward axis modifiers retained"), Input->GetMappingContext()->GetMappings().ContainsByPredicate(
		[](const FEnhancedActionKeyMapping& Mapping)
		{
			return Mapping.Key == EKeys::Up && !Mapping.Modifiers.IsEmpty();
		}));
	TestTrue(TEXT("Repeated rebuild starts from original bindings"), Input->ApplyDesktopRemapping(Remapping).IsSuccess());
	TestEqual(TEXT("Remapping never duplicates contexts/actions"), Input->GetMappingContext()->GetMappings().Num(), Original);
	return true;
}

#endif
