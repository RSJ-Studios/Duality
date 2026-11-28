#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LockOnComponent.generated.h"

class ACombatCharacter;

/**
 * Lock-on targeting for the player.
 * While locked on, the camera follows the target and attacks steer toward it.
 * Flicking the camera stick (or mouse) left/right switches targets.
 */
UCLASS(ClassGroup = (Duality), meta = (BlueprintSpawnableComponent))
class DUALITY_API ULockOnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULockOnComponent();

	void ToggleLockOn();
	void ClearTarget();

	/** Feed horizontal camera input here while locked on. A strong flick switches targets. */
	void HandleSwitchInput(float HorizontalInput);

	ACombatCharacter* GetTarget() const { return Target.Get(); }
	bool IsLockedOn() const { return Target.IsValid(); }

	/** Best enemy within range, preferring close ones in the given direction. Dot of 1 = straight ahead. */
	ACombatCharacter* FindBestTarget(float MaxRange, const FVector& Direction, float MinDot) const;

	UPROPERTY(EditAnywhere, Category = "Lock On")
	float LockOnRange = 1500.f;

	/** Lock breaks if the target gets this far away. */
	UPROPERTY(EditAnywhere, Category = "Lock On")
	float BreakRange = 2200.f;

	UPROPERTY(EditAnywhere, Category = "Lock On")
	float CameraTurnSpeed = 8.f;

	/** Camera tilt while locked on (negative = looking slightly down). */
	UPROPERTY(EditAnywhere, Category = "Lock On")
	float CameraPitch = -15.f;

	/** How strong a camera flick must be to switch targets. */
	UPROPERTY(EditAnywhere, Category = "Lock On")
	float SwitchThreshold = 5.f;

	UPROPERTY(EditAnywhere, Category = "Lock On")
	float SwitchCooldown = 0.4f;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void SwitchTarget(float Side);

	TWeakObjectPtr<ACombatCharacter> Target;
	float SwitchInput = 0.f;
	float NextSwitchTime = 0.f;
};
