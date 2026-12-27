#include "Environment/GolemEnvironmentCharacter.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogGolemEnvironment, Log, All);

AGolemEnvironmentCharacter::AGolemEnvironmentCharacter()
	: BodyMesh(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")))
	, BodyAnimation(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")))
{
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -96.0f), FRotator(0.0f, -90.0f, 0.0f));

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	Movement->JumpZVelocity = 500.0f;
	Movement->AirControl = 0.35f;
	Movement->BrakingDecelerationFlying = 6000.0f;
	Movement->MaxAcceleration = 4000.0f;
	Movement->GetNavAgentPropertiesRef().bCanFly = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 60.0f);
	CameraBoom->bUsePawnControlRotation = true;
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
}

void AGolemEnvironmentCharacter::BeginPlay()
{
	Super::BeginPlay();
	USkeletalMesh* LoadedMesh = BodyMesh.LoadSynchronous();
	UClass* LoadedAnimation = BodyAnimation.LoadSynchronous();
	if (LoadedMesh == nullptr || LoadedAnimation == nullptr)
	{
		UE_LOG(LogGolemEnvironment, Warning, TEXT("Environment character has no body: mesh '%s', animation '%s'"),
			*BodyMesh.ToString(), *BodyAnimation.ToString());
	}
	GetMesh()->SetSkeletalMeshAsset(LoadedMesh);
	GetMesh()->SetAnimInstanceClass(LoadedAnimation);
	UpdateSpeed();
}

void AGolemEnvironmentCharacter::ApplyMoveInput(const FVector2D& Input)
{
	const FRotator Facing = GetControlRotation();
	const FRotator Frame = IsFlying() ? Facing : FRotator(0.0f, Facing.Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(Frame).GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(FRotationMatrix(Frame).GetUnitAxis(EAxis::Y), Input.X);
}

void AGolemEnvironmentCharacter::ApplyVerticalInput(const float Input)
{
	if (IsFlying())
	{
		AddMovementInput(FVector::UpVector, Input);
	}
}

void AGolemEnvironmentCharacter::ApplyZoomInput(const float Steps)
{
	CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength - Steps * CameraDistanceStep,
		MinCameraDistance, MaxCameraDistance);
}

void AGolemEnvironmentCharacter::SetSprinting(const bool bInSprinting)
{
	bIsSprinting = bInSprinting;
	UpdateSpeed();
}

void AGolemEnvironmentCharacter::ToggleFlying()
{
	GetCharacterMovement()->SetMovementMode(IsFlying() ? MOVE_Falling : MOVE_Flying);
	UpdateSpeed();
}

bool AGolemEnvironmentCharacter::IsFlying() const
{
	return GetCharacterMovement()->MovementMode == MOVE_Flying;
}

void AGolemEnvironmentCharacter::UpdateSpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
	GetCharacterMovement()->MaxFlySpeed = bIsSprinting ? FastFlySpeed : FlySpeed;
}
