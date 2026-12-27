#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GolemEnvironmentCharacter.generated.h"

class UAnimInstance;
class UCameraComponent;
class USkeletalMesh;
class USpringArmComponent;

/** A 1.8 m mannequin seen from behind, used to judge scale, routes and collision of an environment map. */
UCLASS()
class THREEDREAMGOLEMS_API AGolemEnvironmentCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AGolemEnvironmentCharacter();

	/** Moves on the ground along the camera's yaw; while flying, along the camera's full direction. */
	void ApplyMoveInput(const FVector2D& Input);
	void ApplyVerticalInput(float Input);
	void ApplyZoomInput(float Steps);
	void SetSprinting(bool bInSprinting);
	void ToggleFlying();
	bool IsFlying() const;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateSpeed();

	UPROPERTY(VisibleAnywhere, Category = "Golem|Environment|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Golem|Environment|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Loaded when the character enters play, so the game itself never pays for the test mannequin. */
	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Body")
	TSoftObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Body")
	TSoftClassPtr<UAnimInstance> BodyAnimation;

	/** Ground and flying speeds in cm/s. */
	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Movement", meta = (ClampMin = "0"))
	float WalkSpeed = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Movement", meta = (ClampMin = "0"))
	float SprintSpeed = 900.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Movement", meta = (ClampMin = "0"))
	float FlySpeed = 2000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Movement", meta = (ClampMin = "0"))
	float FastFlySpeed = 6000.0f;

	/** Camera distance in cm: nearest, farthest and the change per wheel step. */
	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Camera", meta = (ClampMin = "0"))
	float MinCameraDistance = 150.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Camera", meta = (ClampMin = "0"))
	float MaxCameraDistance = 1500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Camera", meta = (ClampMin = "0"))
	float CameraDistanceStep = 60.0f;

	bool bIsSprinting = false;
};
