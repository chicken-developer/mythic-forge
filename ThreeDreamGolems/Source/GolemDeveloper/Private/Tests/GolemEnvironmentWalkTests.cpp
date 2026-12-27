#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SkeletalMeshComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Environment/GolemEnvironmentCharacter.h"
#include "Environment/GolemEnvironmentPlayerController.h"
#include "FileHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Tests/AutomationEditorCommon.h"

namespace GolemEnvironmentWalk
{
	const FString MapPath = TEXT("/Game/Kingdom/Maps/L_Kingdom_Main");
	constexpr double StepTimeoutSeconds = 90.0;
	constexpr double WalkSeconds = 2.0;
	constexpr double FlySeconds = 1.5;
	constexpr double MinimumWalkCm = 300.0;
	constexpr double MinimumClimbCm = 300.0;

	enum class EGolemWalkPhase : uint8
	{
		WaitGrounded,
		Walk,
		Fly,
		Complete
	};

	/** Presses the real keys of the environment controller on the real city map. */
	class FGolemEnvironmentWalkCommand final : public IAutomationLatentCommand
	{
	public:
		explicit FGolemEnvironmentWalkCommand(FAutomationTestBase* InTest)
			: Test(InTest), PhaseStarted(FPlatformTime::Seconds())
		{
		}

		virtual bool Update() override
		{
			UWorld* World = GEditor->PlayWorld;
			AGolemEnvironmentPlayerController* Controller = World != nullptr
				? Cast<AGolemEnvironmentPlayerController>(World->GetFirstPlayerController()) : nullptr;
			AGolemEnvironmentCharacter* Walker = Controller != nullptr
				? Controller->GetPawn<AGolemEnvironmentCharacter>() : nullptr;
			const double Elapsed = FPlatformTime::Seconds() - PhaseStarted;
			if (Elapsed > StepTimeoutSeconds)
			{
				Test->AddError(FString::Printf(TEXT("Environment walk stopped in phase %d (controller %s, character %s)."),
					static_cast<int32>(Phase), Controller != nullptr ? TEXT("yes") : TEXT("no"),
					Walker != nullptr ? *Walker->GetActorLocation().ToString() : TEXT("none")));
				return true;
			}
			if (Walker == nullptr)
			{
				return false;
			}
			switch (Phase)
			{
			case EGolemWalkPhase::WaitGrounded:
				if (Walker->GetCharacterMovement()->IsMovingOnGround())
				{
					Test->TestNotNull(TEXT("The character has a body mesh"), Walker->GetMesh()->GetSkeletalMeshAsset());
					Test->TestNotNull(TEXT("The character is animated"), Walker->GetMesh()->GetAnimInstance());
					PhaseLocation = Walker->GetActorLocation();
					SendKey(Controller, EKeys::W, true);
					Enter(EGolemWalkPhase::Walk);
				}
				break;
			case EGolemWalkPhase::Walk:
				if (Elapsed > WalkSeconds)
				{
					SendKey(Controller, EKeys::W, false);
					const double Walked = FVector::Dist2D(Walker->GetActorLocation(), PhaseLocation);
					Test->AddInfo(FString::Printf(TEXT("Walked %.0f cm from %s to %s"), Walked,
						*PhaseLocation.ToString(), *Walker->GetActorLocation().ToString()));
					Test->TestTrue(TEXT("W walks along the street"), Walked > MinimumWalkCm);
					Test->TestTrue(TEXT("The character stays on the ground"),
						Walker->GetCharacterMovement()->IsMovingOnGround());
					PhaseLocation = Walker->GetActorLocation();
					SendKey(Controller, EKeys::F, true);
					SendKey(Controller, EKeys::F, false);
					SendKey(Controller, EKeys::SpaceBar, true);
					Enter(EGolemWalkPhase::Fly);
				}
				break;
			case EGolemWalkPhase::Fly:
				if (Elapsed > FlySeconds)
				{
					SendKey(Controller, EKeys::SpaceBar, false);
					Test->TestTrue(TEXT("F turns flying on"), Walker->IsFlying());
					Test->TestTrue(TEXT("Space climbs while flying"),
						Walker->GetActorLocation().Z - PhaseLocation.Z > MinimumClimbCm);
					return true;
				}
				break;
			default:
				return true;
			}
			return false;
		}

	private:
		void Enter(const EGolemWalkPhase NewPhase)
		{
			Phase = NewPhase;
			PhaseStarted = FPlatformTime::Seconds();
		}

		static void SendKey(APlayerController* Controller, const FKey& Key, const bool bIsDown)
		{
			Controller->InputKey(FInputKeyEventArgs::CreateSimulated(Key,
				bIsDown ? IE_Pressed : IE_Released, bIsDown ? 1.0f : 0.0f));
		}

		FAutomationTestBase* Test = nullptr;
		EGolemWalkPhase Phase = EGolemWalkPhase::WaitGrounded;
		double PhaseStarted = 0.0;
		FVector PhaseLocation = FVector::ZeroVector;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGolemEnvironmentWalkTest, "Golem.Environment.CityWalk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGolemEnvironmentWalkTest::RunTest(const FString& Parameters)
{
	if (GEditor == nullptr || GEditor->PlayWorld != nullptr)
	{
		AddError(TEXT("The environment walk requires an Editor with no existing PIE session."));
		return false;
	}
	if (!FEditorFileUtils::LoadMap(*GolemEnvironmentWalk::MapPath, false, false))
	{
		AddError(TEXT("The city map could not be opened."));
		return false;
	}
	AddCommand(new FStartPIECommand(false));
	AddCommand(new GolemEnvironmentWalk::FGolemEnvironmentWalkCommand(this));
	AddCommand(new FEndPlayMapCommand());
	return true;
}

#endif
