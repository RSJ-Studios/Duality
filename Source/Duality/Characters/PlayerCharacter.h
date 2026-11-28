#pragma once

#include "CoreMinimal.h"
#include "Characters/CombatCharacter.h"
#include "Combat/CombatTypes.h"
#include "Core/DualityInputSetup.h"
#include "PlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class ULockOnComponent;
struct FInputActionValue;

/**
 * The player-controlled character. Adds the camera and lock-on, and turns
 * button presses into combat actions. All combat rules live in the CombatComponent.
 */
UCLASS()
class DUALITY_API APlayerCharacter : public ACombatCharacter
{
	GENERATED_BODY()

public:
	APlayerCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual ACombatCharacter* GetCombatTarget() const override;
	virtual FVector GetInputDirection() const override { return InputDirection; }

	ULockOnComponent* GetLockOn() const { return LockOn; }
	bool IsInCombat() const { return bInCombat; }

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void HandleDeath(AActor* Killer) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<ULockOnComponent> LockOn;

	/** Hold an attack button this long (from neutral) to start charging instead of comboing. */
	UPROPERTY(EditAnywhere, Category = "Player")
	float HoldToChargeTime = 0.4f;

	/** Without lock-on, attacks still steer toward enemies this close in front of you. */
	UPROPERTY(EditAnywhere, Category = "Player")
	float SoftTargetRange = 350.f;

	/** Enemies chasing you within this distance keep you "in combat". */
	UPROPERTY(EditAnywhere, Category = "Player")
	float CombatEngageRadius = 1200.f;

	/** Seconds after the last hit before combat ends (if no enemies are engaged). */
	UPROPERTY(EditAnywhere, Category = "Player")
	float CombatExitDelay = 4.f;

private:
	// Input handlers
	void Move(const FInputActionValue& Value);
	void MoveReleased();
	void Look(const FInputActionValue& Value);
	void JumpPressed();
	void JumpReleased();
	void LightPressed()  { AttackPressed(EAttackButton::Light); }
	void LightReleased() { AttackReleased(EAttackButton::Light); }
	void HeavyPressed()  { AttackPressed(EAttackButton::Heavy); }
	void HeavyReleased() { AttackReleased(EAttackButton::Heavy); }
	void MagicPressed()  { AttackPressed(EAttackButton::Magic); }
	void MagicReleased() { AttackReleased(EAttackButton::Magic); }
	void DodgePressed();
	void BlockHeld();
	void BlockReleased();
	void LockOnPressed();
	void MenuPressed();

	/** Tap = combo, hold = charge. From neutral we wait to see which it is. */
	void AttackPressed(EAttackButton Button);
	void AttackReleased(EAttackButton Button);

	void UpdateCombatStatus();

	UPROPERTY(Transient)
	FDualityInputActions InputActions;

	FVector InputDirection = FVector::ZeroVector;
	EAttackButton HeldButton = EAttackButton::None;
	float HeldSince = 0.f;
	bool bInCombat = false;
};
