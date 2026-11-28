#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/CombatTypes.h"
#include "CombatComponent.generated.h"

class ACombatCharacter;
class UCharacterData;

/**
 * Runs all of a character's combat actions: combos, aerial attacks, launcher, ground slam,
 * charged attacks, magic, dodge / perfect dodge, block / parry, counters, and getting hit.
 *
 * The same component is used by the player, companions and enemies.
 * Player input or AI simply calls the public action functions below.
 */
UCLASS(ClassGroup = (Duality), meta = (BlueprintSpawnableComponent))
class DUALITY_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatComponent();

	// ---------- Actions ----------

	/** Light / heavy / magic pressed. Picks the right attack: counter, launcher, slam, aerial or combo. */
	void PressAttack(EAttackButton Button);

	/** Performs one specific attack (used by AI). WindUpOverride lets enemies telegraph for longer. */
	void PerformAttack(const FAttackData& Attack, float WindUpOverride = -1.f);

	bool CanStartCharge() const;
	void StartCharge(EAttackButton Button);
	void ReleaseCharge();

	void Dodge(const FVector& Direction);
	void StartBlock();
	void StopBlock();

	void NotifyJumped();
	void NotifyLanded();

	// ---------- Getting hit ----------

	/** Called on the DEFENDER when an attack reaches it. Handles perfect dodge, parry, block and damage. */
	void ReceiveAttack(ACombatCharacter* Attacker, const FAttackData& Attack);
	void Stun(float Duration);
	void SetDead();

	// ---------- Queries ----------

	ECombatState GetState() const { return State; }
	EAttackButton GetChargeButton() const { return ChargeButton; }
	bool CanMove() const { return State == ECombatState::Idle || State == ECombatState::Blocking; }
	bool IsBusy() const { return State != ECombatState::Idle && State != ECombatState::Blocking; }
	bool IsFullyCharged() const;
	bool IsCounterWindowOpen() const;
	int32 GetHitCount() const;

	// ---------- Timing windows (seconds) ----------

	/** A hit landing this soon after starting a dodge is a perfect dodge. */
	UPROPERTY(EditAnywhere, Category = "Combat|Timing")
	float PerfectDodgeWindow = 0.2f;

	/** A hit landing this soon after raising your guard is a parry. */
	UPROPERTY(EditAnywhere, Category = "Combat|Timing")
	float ParryWindow = 0.15f;

	/** Time after a perfect dodge or parry to press light/heavy for a counter. */
	UPROPERTY(EditAnywhere, Category = "Combat|Timing")
	float CounterWindow = 0.6f;

	/** Pressing heavy this soon after jumping does the launcher. */
	UPROPERTY(EditAnywhere, Category = "Combat|Timing")
	float LauncherWindow = 0.3f;

	/** Light and heavy pressed within this time of each other count as "together" (ground slam). */
	UPROPERTY(EditAnywhere, Category = "Combat|Timing")
	float ChordWindow = 0.12f;

	/** How long to hold before a charged attack is ready. */
	UPROPERTY(EditAnywhere, Category = "Combat|Timing")
	float ChargeTime = 0.8f;

	/** The hit counter on the HUD resets if you stop landing hits for this long. */
	UPROPERTY(EditAnywhere, Category = "Combat|Timing")
	float HitCountResetTime = 2.f;

	// ---------- Dodge ----------

	UPROPERTY(EditAnywhere, Category = "Combat|Dodge")
	float DodgeSpeed = 1300.f;

	UPROPERTY(EditAnywhere, Category = "Combat|Dodge")
	float DodgeDuration = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Combat|Dodge")
	float DodgeCooldown = 0.15f;

	// ---------- Block / hit reactions ----------

	/** Damage taken while blocking (0.3 = 30%). */
	UPROPERTY(EditAnywhere, Category = "Combat|Defense")
	float BlockDamageMultiplier = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Combat|Defense")
	float BlockMoveSpeedMultiplier = 0.4f;

	/** How long an attacker is stunned after being parried. */
	UPROPERTY(EditAnywhere, Category = "Combat|Defense")
	float ParryStunDuration = 1.5f;

	/** How long a normal hit interrupts you. */
	UPROPERTY(EditAnywhere, Category = "Combat|Defense")
	float HitStunDuration = 0.35f;

	// ---------- Limit gauge ----------

	UPROPERTY(EditAnywhere, Category = "Combat|Limit")
	float PerfectDodgeLimitGain = 10.f;

	UPROPERTY(EditAnywhere, Category = "Combat|Limit")
	float ParryLimitGain = 10.f;

	// ---------- Air ----------

	/** Upward speed set at the start of each aerial attack, so air combos keep you airborne. */
	UPROPERTY(EditAnywhere, Category = "Combat|Air")
	float AerialHoverSpeed = 150.f;

	/** Upward pop given to targets hit while already in the air (keeps juggles going). */
	UPROPERTY(EditAnywhere, Category = "Combat|Air")
	float JuggleLift = 350.f;

	// ---------- Targeting / debug ----------

	/** Attacks turn toward the target if it's within this distance. */
	UPROPERTY(EditAnywhere, Category = "Combat|Targeting")
	float AttackTrackingRange = 800.f;

	/** Draws hit spheres and enemy warning spheres. Turn off once real animations and VFX exist. */
	UPROPERTY(EditAnywhere, Category = "Combat|Debug")
	bool bShowDebugShapes = true;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	// Attack flow: BeginAttack -> (wind-up) -> ExecuteHit -> (half recovery) -> OnChainPoint -> (half recovery) -> OnRecoveryFinished
	const FAttackData* ChooseAttack(EAttackButton Button);
	void BeginAttack(const FAttackData& Attack, float WindUp);
	void OnWindUpFinished();
	void ExecuteHit();
	void OnChainPoint();
	void OnRecoveryFinished();

	void DoMeleeHitCheck();
	void SpawnProjectile();
	void OnHitLanded(const FAttackData& Attack);
	void OnPerfectDodge();
	void OnParry(ACombatCharacter* Attacker);

	bool TrySpendMP(const FAttackData& Attack);
	void FaceTarget();
	void EndCharge();
	void SetState(ECombatState NewState);
	void ReturnToIdle();

	void SetActionTimer(void (UCombatComponent::*Callback)(), float Delay);
	void ClearActionTimer();

	bool IsInAir() const;
	float Now() const;
	FVector GetHitCenter() const;
	const UCharacterData* GetData() const;

	UPROPERTY()
	TObjectPtr<ACombatCharacter> OwnerCharacter;

	ECombatState State = ECombatState::Idle;
	float StateStartTime = 0.f;
	FTimerHandle ActionTimer;

	// Current attack
	FAttackData CurrentAttack;
	int32 AttackCounter = 0;
	bool bCanChain = false;
	bool bHasQueuedInput = false;
	EAttackButton QueuedButton = EAttackButton::None;
	bool bWaitingForLanding = false;
	float LungeEndTime = 0.f;

	// Combo
	int32 ComboStep = 0;
	float ComboResetTime = 0.f;

	// Input timing (different starting values so they never count as "pressed together")
	float LastLightPressTime = -100.f;
	float LastHeavyPressTime = -200.f;
	float LastJumpTime = -100.f;
	float CounterWindowEndTime = 0.f;

	// Charge
	EAttackButton ChargeButton = EAttackButton::None;
	bool bAnnouncedFullCharge = false;

	// Dodge
	FVector DodgeDirection = FVector::ForwardVector;
	float NextDodgeTime = 0.f;

	// Hit counter for the HUD
	int32 HitCount = 0;
	float LastHitTime = -100.f;
};
