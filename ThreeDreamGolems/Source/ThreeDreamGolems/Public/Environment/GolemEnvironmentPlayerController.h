#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "GolemEnvironmentPlayerController.generated.h"

class AGolemEnvironmentCharacter;
class UInputAction;
class UInputMappingContext;

/**
 * Input of the environment walk. WASD / left stick move, mouse / right stick look, Space / A jump (up while flying),
 * Shift / B sprint, F / Y fly on and off, Ctrl / X down while flying, wheel camera distance, R back to the start.
 */
UCLASS()
class THREEDREAMGOLEMS_API AGolemEnvironmentPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	const UInputMappingContext* GetMappingContext() const;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void CreateMapping();
	UInputAction* CreateAction(FName ActionName, EInputActionValueType ValueType);
	AGolemEnvironmentCharacter* GetEnvironmentCharacter() const;
	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleUpStarted();
	void HandleUp();
	void HandleUpEnded();
	void HandleDown();
	void HandleSprintStarted();
	void HandleSprintEnded();
	void HandleFly();
	void HandleZoom(const FInputActionValue& Value);
	void HandleReturnToStart();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> UpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DownAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FlyAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZoomAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ReturnAction;

	/** Turn rate of the right stick in input units per second. */
	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Input", meta = (ClampMin = "0"))
	float GamepadLookRate = 60.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Golem|Environment|Input", meta = (ClampMin = "0", ClampMax = "1"))
	float GamepadDeadZone = 0.2f;
};
