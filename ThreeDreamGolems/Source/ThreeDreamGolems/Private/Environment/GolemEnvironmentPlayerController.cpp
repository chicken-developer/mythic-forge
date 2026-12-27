#include "Environment/GolemEnvironmentPlayerController.h"

#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Environment/GolemEnvironmentCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

const UInputMappingContext* AGolemEnvironmentPlayerController::GetMappingContext() const
{
	return MappingContext;
}

void AGolemEnvironmentPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	SetInputMode(FInputModeGameOnly());
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(MappingContext, 0);
	}
}

void AGolemEnvironmentPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	CreateMapping();
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::HandleLook);
	Input->BindAction(UpAction, ETriggerEvent::Started, this, &ThisClass::HandleUpStarted);
	Input->BindAction(UpAction, ETriggerEvent::Triggered, this, &ThisClass::HandleUp);
	Input->BindAction(UpAction, ETriggerEvent::Completed, this, &ThisClass::HandleUpEnded);
	Input->BindAction(DownAction, ETriggerEvent::Triggered, this, &ThisClass::HandleDown);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ThisClass::HandleSprintStarted);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ThisClass::HandleSprintEnded);
	Input->BindAction(FlyAction, ETriggerEvent::Started, this, &ThisClass::HandleFly);
	Input->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &ThisClass::HandleZoom);
	Input->BindAction(ReturnAction, ETriggerEvent::Started, this, &ThisClass::HandleReturnToStart);
}

void AGolemEnvironmentPlayerController::CreateMapping()
{
	if (MappingContext != nullptr)
	{
		return;
	}
	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Golem_Environment"));
	const auto MapAxis = [this](UInputAction* Action, const FKey& Key, const bool bIsVertical, const bool bIsNegative)
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(Action, Key);
		if (bIsNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
		}
		if (bIsVertical)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(MappingContext);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
	};
	const auto MapStick = [this](UInputAction* Action, const FKey& Key) -> FEnhancedActionKeyMapping&
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(Action, Key);
		UInputModifierDeadZone* DeadZone = NewObject<UInputModifierDeadZone>(MappingContext);
		DeadZone->LowerThreshold = GamepadDeadZone;
		Mapping.Modifiers.Add(DeadZone);
		return Mapping;
	};

	MoveAction = CreateAction(TEXT("IA_Golem_EnvironmentMove"), EInputActionValueType::Axis2D);
	MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
	MapAxis(MoveAction, EKeys::W, true, false);
	MapAxis(MoveAction, EKeys::S, true, true);
	MapAxis(MoveAction, EKeys::D, false, false);
	MapAxis(MoveAction, EKeys::A, false, true);
	MapStick(MoveAction, EKeys::Gamepad_Left2D);

	LookAction = CreateAction(TEXT("IA_Golem_EnvironmentLook"), EInputActionValueType::Axis2D);
	LookAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
	MapAxis(LookAction, EKeys::MouseX, false, false);
	MapAxis(LookAction, EKeys::MouseY, true, true);
	FEnhancedActionKeyMapping& StickLook = MapStick(LookAction, EKeys::Gamepad_Right2D);
	UInputModifierScalar* LookRate = NewObject<UInputModifierScalar>(MappingContext);
	LookRate->Scalar = FVector(GamepadLookRate, -GamepadLookRate, 1.0f);
	StickLook.Modifiers.Add(LookRate);
	StickLook.Modifiers.Add(NewObject<UInputModifierScaleByDeltaTime>(MappingContext));

	UpAction = CreateAction(TEXT("IA_Golem_EnvironmentUp"), EInputActionValueType::Boolean);
	MappingContext->MapKey(UpAction, EKeys::SpaceBar);
	MappingContext->MapKey(UpAction, EKeys::Gamepad_FaceButton_Bottom);
	DownAction = CreateAction(TEXT("IA_Golem_EnvironmentDown"), EInputActionValueType::Boolean);
	MappingContext->MapKey(DownAction, EKeys::LeftControl);
	MappingContext->MapKey(DownAction, EKeys::Gamepad_FaceButton_Left);
	SprintAction = CreateAction(TEXT("IA_Golem_EnvironmentSprint"), EInputActionValueType::Boolean);
	MappingContext->MapKey(SprintAction, EKeys::LeftShift);
	MappingContext->MapKey(SprintAction, EKeys::Gamepad_FaceButton_Right);
	FlyAction = CreateAction(TEXT("IA_Golem_EnvironmentFly"), EInputActionValueType::Boolean);
	MappingContext->MapKey(FlyAction, EKeys::F);
	MappingContext->MapKey(FlyAction, EKeys::Gamepad_FaceButton_Top);
	ZoomAction = CreateAction(TEXT("IA_Golem_EnvironmentZoom"), EInputActionValueType::Axis1D);
	MappingContext->MapKey(ZoomAction, EKeys::MouseWheelAxis);
	ReturnAction = CreateAction(TEXT("IA_Golem_EnvironmentReturn"), EInputActionValueType::Boolean);
	MappingContext->MapKey(ReturnAction, EKeys::R);
	MappingContext->MapKey(ReturnAction, EKeys::Gamepad_Special_Left);
}

UInputAction* AGolemEnvironmentPlayerController::CreateAction(
	const FName ActionName, const EInputActionValueType ValueType)
{
	UInputAction* Action = NewObject<UInputAction>(this, ActionName);
	Action->ValueType = ValueType;
	return Action;
}

AGolemEnvironmentCharacter* AGolemEnvironmentPlayerController::GetEnvironmentCharacter() const
{
	return GetPawn<AGolemEnvironmentCharacter>();
}

void AGolemEnvironmentPlayerController::HandleMove(const FInputActionValue& Value)
{
	if (AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter())
	{
		Walker->ApplyMoveInput(Value.Get<FVector2D>());
	}
}

void AGolemEnvironmentPlayerController::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Look = Value.Get<FVector2D>();
	AddYawInput(Look.X);
	AddPitchInput(Look.Y);
}

void AGolemEnvironmentPlayerController::HandleUpStarted()
{
	AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter();
	if (Walker != nullptr && !Walker->IsFlying())
	{
		Walker->Jump();
	}
}

void AGolemEnvironmentPlayerController::HandleUp()
{
	if (AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter())
	{
		Walker->ApplyVerticalInput(1.0f);
	}
}

void AGolemEnvironmentPlayerController::HandleUpEnded()
{
	if (AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter())
	{
		Walker->StopJumping();
	}
}

void AGolemEnvironmentPlayerController::HandleDown()
{
	if (AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter())
	{
		Walker->ApplyVerticalInput(-1.0f);
	}
}

void AGolemEnvironmentPlayerController::HandleSprintStarted()
{
	if (AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter())
	{
		Walker->SetSprinting(true);
	}
}

void AGolemEnvironmentPlayerController::HandleSprintEnded()
{
	if (AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter())
	{
		Walker->SetSprinting(false);
	}
}

void AGolemEnvironmentPlayerController::HandleFly()
{
	if (AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter())
	{
		Walker->ToggleFlying();
	}
}

void AGolemEnvironmentPlayerController::HandleZoom(const FInputActionValue& Value)
{
	if (AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter())
	{
		Walker->ApplyZoomInput(Value.Get<float>());
	}
}

void AGolemEnvironmentPlayerController::HandleReturnToStart()
{
	AGolemEnvironmentCharacter* Walker = GetEnvironmentCharacter();
	AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	const AActor* Start = GameMode != nullptr ? GameMode->FindPlayerStart(this) : nullptr;
	if (Walker == nullptr || Start == nullptr)
	{
		return;
	}
	Walker->GetCharacterMovement()->StopMovementImmediately();
	Walker->SetActorLocationAndRotation(Start->GetActorLocation(), Start->GetActorRotation(),
		false, nullptr, ETeleportType::TeleportPhysics);
	SetControlRotation(Start->GetActorRotation());
}
