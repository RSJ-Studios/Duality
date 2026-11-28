#include "Combat/CombatComponent.h"
#include "Combat/StatsComponent.h"
#include "Combat/MagicProjectile.h"
#include "Characters/CombatCharacter.h"
#include "Data/CharacterData.h"
#include "UI/DualityHUD.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"

UCombatComponent::UCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ACombatCharacter>(GetOwner());

	// Our tick sets dodge and lunge velocity, so it must run before the movement component.
	if (OwnerCharacter)
	{
		OwnerCharacter->GetCharacterMovement()->AddTickPrerequisiteComponent(this);
	}
}

void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerCharacter)
	{
		return;
	}

	UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement();

	if (State == ECombatState::Dodging)
	{
		// Keep a constant speed for the whole dodge.
		Movement->Velocity.X = DodgeDirection.X * DodgeSpeed;
		Movement->Velocity.Y = DodgeDirection.Y * DodgeSpeed;
	}
	else if (State == ECombatState::Attacking && Now() < LungeEndTime)
	{
		// Step forward during the wind-up, but stop once the target is within reach.
		const ACombatCharacter* Target = OwnerCharacter->GetCombatTarget();
		const bool bCloseEnough = Target &&
			FVector::Dist2D(Target->GetActorLocation(), OwnerCharacter->GetActorLocation()) <= CurrentAttack.Range;

		if (!bCloseEnough && !IsInAir() && CurrentAttack.LungeSpeed > 0.f)
		{
			const FVector Forward = OwnerCharacter->GetActorForwardVector();
			Movement->Velocity.X = Forward.X * CurrentAttack.LungeSpeed;
			Movement->Velocity.Y = Forward.Y * CurrentAttack.LungeSpeed;
		}

		// Enemies show a red warning sphere where their hit will land.
		if (bShowDebugShapes && !OwnerCharacter->IsPlayerTeam() && !CurrentAttack.Projectile)
		{
			DrawDebugSphere(GetWorld(), GetHitCenter(), CurrentAttack.Radius, 12, FColor::Red, false, -1.f);
		}
	}
	else if (State == ECombatState::Charging && !bAnnouncedFullCharge && IsFullyCharged())
	{
		bAnnouncedFullCharge = true;
		OwnerCharacter->SetChargeGlow(true, true);
		ADualityHUD::AddPopup(this, OwnerCharacter->GetActorLocation(), TEXT("CHARGED!"), FColor::Cyan);
	}
}

// ============================================================================
// Attacking
// ============================================================================

void UCombatComponent::PressAttack(EAttackButton Button)
{
	if (!OwnerCharacter || Button == EAttackButton::None)
	{
		return;
	}
	if (State == ECombatState::Dead || State == ECombatState::Stunned ||
		State == ECombatState::Dodging || State == ECombatState::Charging)
	{
		return;
	}

	// Ground slam: light + heavy pressed together while in the air.
	if (Button == EAttackButton::Light) { LastLightPressTime = Now(); }
	if (Button == EAttackButton::Heavy) { LastHeavyPressTime = Now(); }
	if (Button != EAttackButton::Magic && IsInAir() &&
		FMath::Abs(LastLightPressTime - LastHeavyPressTime) <= ChordWindow)
	{
		LastLightPressTime = -100.f;
		LastHeavyPressTime = -200.f;
		ComboStep = 0;
		BeginAttack(GetData()->GroundSlam, GetData()->GroundSlam.WindUp);
		return;
	}

	// While blocking, you can only attack to counter after a parry.
	if (State == ECombatState::Blocking)
	{
		if (!IsCounterWindowOpen())
		{
			return;
		}
		StopBlock();
	}

	// Mid-attack: remember the press and chain it as soon as the current attack allows.
	if (State == ECombatState::Attacking && !bCanChain)
	{
		bHasQueuedInput = true;
		QueuedButton = Button;
		return;
	}

	const FAttackData* Attack = ChooseAttack(Button);
	if (Attack && TrySpendMP(*Attack))
	{
		BeginAttack(*Attack, Attack->WindUp);
	}
}

void UCombatComponent::PerformAttack(const FAttackData& Attack, float WindUpOverride)
{
	if (IsBusy() || !TrySpendMP(Attack))
	{
		return;
	}
	BeginAttack(Attack, WindUpOverride >= 0.f ? WindUpOverride : Attack.WindUp);
}

const FAttackData* UCombatComponent::ChooseAttack(EAttackButton Button)
{
	const UCharacterData* Data = GetData();
	if (Button == EAttackButton::Magic && !Data->bCanUseMagic)
	{
		return nullptr;
	}

	// 1. Counter: light/heavy right after a perfect dodge or parry.
	if (Button != EAttackButton::Magic && IsCounterWindowOpen())
	{
		CounterWindowEndTime = 0.f;
		ComboStep = 0;
		return Button == EAttackButton::Light ? &Data->LightCounter : &Data->HeavyCounter;
	}

	// 2. Launcher: heavy right after jumping.
	if (Button == EAttackButton::Heavy && Now() - LastJumpTime <= LauncherWindow)
	{
		LastJumpTime = -100.f;
		ComboStep = 0;
		return &Data->Launcher;
	}

	// 3. Normal combo: magic, aerial or ground.
	const TArray<FAttackData>* Combo = nullptr;
	if (Button == EAttackButton::Magic)
	{
		Combo = &Data->MagicCombo;
	}
	else if (IsInAir())
	{
		Combo = Button == EAttackButton::Light ? &Data->AerialLightCombo : &Data->AerialHeavyCombo;
	}
	else
	{
		Combo = Button == EAttackButton::Light ? &Data->LightCombo : &Data->HeavyCombo;
	}

	if (Combo->Num() == 0)
	{
		return nullptr;
	}

	// One shared step counter lets players mix light and heavy into strings.
	// It resets if you waited too long, or when you've reached the end of this list.
	const bool bContinuingCombo = State == ECombatState::Attacking || Now() <= ComboResetTime;
	if (!bContinuingCombo || ComboStep >= Combo->Num())
	{
		ComboStep = 0;
	}
	return &(*Combo)[ComboStep++];
}

void UCombatComponent::BeginAttack(const FAttackData& Attack, float WindUp)
{
	ClearActionTimer();
	SetState(ECombatState::Attacking);
	CurrentAttack = Attack;
	AttackCounter++;
	bCanChain = false;
	bHasQueuedInput = false;
	bWaitingForLanding = false;
	LungeEndTime = Now() + WindUp;

	FaceTarget();

	// Aerial attacks briefly hold the character up so air combos can connect.
	if (IsInAir() && Attack.SelfLaunch == 0.f)
	{
		OwnerCharacter->GetCharacterMovement()->Velocity = FVector(0.f, 0.f, AerialHoverSpeed);
	}

	OwnerCharacter->PlayAttackAnimation(Attack.Animation);

	if (!OwnerCharacter->IsPlayerTeam())
	{
		ADualityHUD::AddPopup(this, OwnerCharacter->GetActorLocation() + FVector(0.f, 0.f, 110.f), TEXT("!"), FColor::Red);
	}

	SetActionTimer(&UCombatComponent::OnWindUpFinished, WindUp);
}

void UCombatComponent::OnWindUpFinished()
{
	if (CurrentAttack.SelfLaunch != 0.f)
	{
		OwnerCharacter->LaunchCharacter(FVector(0.f, 0.f, CurrentAttack.SelfLaunch), false, true);
	}

	// Ground slam: wait until we hit the floor (NotifyLanded continues from here).
	if (CurrentAttack.bHitOnLanding && IsInAir())
	{
		bWaitingForLanding = true;
		return;
	}

	ExecuteHit();
}

void UCombatComponent::ExecuteHit()
{
	if (CurrentAttack.Projectile)
	{
		SpawnProjectile();
	}
	else
	{
		DoMeleeHitCheck();
	}

	SetActionTimer(&UCombatComponent::OnChainPoint, CurrentAttack.Recovery * 0.5f);
}

void UCombatComponent::OnChainPoint()
{
	bCanChain = true;

	if (bHasQueuedInput)
	{
		bHasQueuedInput = false;
		const int32 AttackBefore = AttackCounter;
		PressAttack(QueuedButton);
		if (AttackCounter != AttackBefore)
		{
			return; // A new attack started.
		}
	}

	SetActionTimer(&UCombatComponent::OnRecoveryFinished, CurrentAttack.Recovery * 0.5f);
}

void UCombatComponent::OnRecoveryFinished()
{
	bCanChain = false;
	ComboResetTime = Now() + CurrentAttack.ComboWindow;
	SetState(ECombatState::Idle);
}

void UCombatComponent::DoMeleeHitCheck()
{
	const FVector Center = GetHitCenter();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwnerCharacter);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(CurrentAttack.Radius), Params);

	TArray<ACombatCharacter*> AlreadyHit;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ACombatCharacter* Target = Cast<ACombatCharacter>(Overlap.GetActor());
		if (!Target || Target->IsDead() || Target->IsPlayerTeam() == OwnerCharacter->IsPlayerTeam() || AlreadyHit.Contains(Target))
		{
			continue;
		}
		AlreadyHit.Add(Target);
		Target->GetCombat()->ReceiveAttack(OwnerCharacter, CurrentAttack);
	}

	if (bShowDebugShapes)
	{
		const FColor Color = AlreadyHit.Num() > 0 ? FColor::Green : FColor::White;
		DrawDebugSphere(GetWorld(), Center, CurrentAttack.Radius, 12, Color, false, 0.25f);
	}
}

void UCombatComponent::SpawnProjectile()
{
	const FVector Forward = OwnerCharacter->GetActorForwardVector();
	const FVector SpawnLocation = OwnerCharacter->GetActorLocation() + Forward * 80.f + FVector(0.f, 0.f, 30.f);

	FRotator Aim = Forward.Rotation();
	if (const ACombatCharacter* Target = OwnerCharacter->GetCombatTarget())
	{
		Aim = (Target->GetActorLocation() - SpawnLocation).Rotation();
	}

	FActorSpawnParameters Params;
	Params.Owner = OwnerCharacter;
	Params.Instigator = OwnerCharacter;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AMagicProjectile* Projectile = GetWorld()->SpawnActor<AMagicProjectile>(CurrentAttack.Projectile, SpawnLocation, Aim, Params))
	{
		Projectile->Launch(OwnerCharacter, CurrentAttack);
	}
}

void UCombatComponent::OnHitLanded(const FAttackData& Attack)
{
	if (Now() - LastHitTime > HitCountResetTime)
	{
		HitCount = 0;
	}
	HitCount++;
	LastHitTime = Now();
	OwnerCharacter->GetStats()->AddLimit(Attack.LimitGain);
}

// ============================================================================
// Charging
// ============================================================================

bool UCombatComponent::CanStartCharge() const
{
	// Only from neutral on the ground. Mid-combo taps, counters and launchers take priority.
	return State == ECombatState::Idle && !IsInAir() && !IsCounterWindowOpen() &&
		Now() - LastJumpTime > LauncherWindow && Now() > ComboResetTime;
}

void UCombatComponent::StartCharge(EAttackButton Button)
{
	if (!CanStartCharge() || (Button == EAttackButton::Magic && !GetData()->bCanUseMagic))
	{
		return;
	}
	ChargeButton = Button;
	bAnnouncedFullCharge = false;
	SetState(ECombatState::Charging);
	OwnerCharacter->SetChargeGlow(true, false);
}

void UCombatComponent::ReleaseCharge()
{
	if (State != ECombatState::Charging)
	{
		return;
	}

	const bool bFullyCharged = IsFullyCharged();
	const EAttackButton Button = ChargeButton;
	EndCharge();
	SetState(ECombatState::Idle);

	// Let go too early: just do a normal first hit.
	if (!bFullyCharged)
	{
		PressAttack(Button);
		return;
	}

	const UCharacterData* Data = GetData();
	const FAttackData& Attack =
		Button == EAttackButton::Light ? Data->ChargedLight :
		Button == EAttackButton::Heavy ? Data->ChargedHeavy :
		Data->ChargedMagic;

	if (TrySpendMP(Attack))
	{
		BeginAttack(Attack, Attack.WindUp);
	}
}

bool UCombatComponent::IsFullyCharged() const
{
	return State == ECombatState::Charging && Now() - StateStartTime >= ChargeTime;
}

void UCombatComponent::EndCharge()
{
	ChargeButton = EAttackButton::None;
	bAnnouncedFullCharge = false;
	if (OwnerCharacter)
	{
		OwnerCharacter->SetChargeGlow(false, false);
	}
}

// ============================================================================
// Dodge and block
// ============================================================================

void UCombatComponent::Dodge(const FVector& Direction)
{
	if (State == ECombatState::Dead || State == ECombatState::Stunned || State == ECombatState::Dodging || Now() < NextDodgeTime)
	{
		return;
	}

	// Dodging cancels attacks, charges and blocks.
	ClearActionTimer();
	EndCharge();
	bHasQueuedInput = false;
	bWaitingForLanding = false;

	// No direction held = dodge backwards.
	DodgeDirection = Direction.IsNearlyZero() ? -OwnerCharacter->GetActorForwardVector() : Direction.GetSafeNormal2D();
	SetState(ECombatState::Dodging);
	NextDodgeTime = Now() + DodgeDuration + DodgeCooldown;
	SetActionTimer(&UCombatComponent::ReturnToIdle, DodgeDuration);
}

void UCombatComponent::StartBlock()
{
	if (State == ECombatState::Idle)
	{
		SetState(ECombatState::Blocking);
	}
}

void UCombatComponent::StopBlock()
{
	if (State == ECombatState::Blocking)
	{
		SetState(ECombatState::Idle);
	}
}

void UCombatComponent::NotifyJumped()
{
	LastJumpTime = Now();
}

void UCombatComponent::NotifyLanded()
{
	if (bWaitingForLanding)
	{
		bWaitingForLanding = false;
		ExecuteHit();
	}
}

// ============================================================================
// Getting hit
// ============================================================================

void UCombatComponent::ReceiveAttack(ACombatCharacter* Attacker, const FAttackData& Attack)
{
	if (!OwnerCharacter || !Attacker || State == ECombatState::Dead)
	{
		return;
	}

	OwnerCharacter->MarkCombatActivity();
	Attacker->MarkCombatActivity();

	const float TimeInState = Now() - StateStartTime;

	// Perfect dodge: the hit arrived just after we started dodging.
	if (State == ECombatState::Dodging && TimeInState <= PerfectDodgeWindow)
	{
		OnPerfectDodge();
		return;
	}

	// Parry: the hit arrived just after we raised our guard.
	if (State == ECombatState::Blocking && TimeInState <= ParryWindow)
	{
		OnParry(Attacker);
		return;
	}

	const bool bBlocked = State == ECombatState::Blocking;

	FDamageResult Result = UStatsComponent::CalculateDamage(Attacker->GetStats(), OwnerCharacter->GetStats(), Attack);
	if (bBlocked)
	{
		Result.Damage = FMath::Max(1.f, FMath::RoundToFloat(Result.Damage * BlockDamageMultiplier));
	}

	Attacker->GetCombat()->OnHitLanded(Attack);

	// Damage number: orange = crit, grey = blocked, red = player hurt, white = normal.
	FColor Color = FColor::White;
	if (Result.bCritical) { Color = FColor::Orange; }
	else if (bBlocked) { Color = FColor(160, 160, 160); }
	else if (OwnerCharacter->IsPlayerTeam()) { Color = FColor::Red; }
	const FString Text = FString::Printf(TEXT("%d%s"), FMath::RoundToInt(Result.Damage), Result.bCritical ? TEXT("!") : TEXT(""));
	ADualityHUD::AddPopup(this, OwnerCharacter->GetActorLocation() + FVector(0.f, 0.f, 60.f), Text, Color);

	OwnerCharacter->GetStats()->ApplyDamage(Result.Damage, Attacker);
	if (OwnerCharacter->IsDead())
	{
		return;
	}

	// Push the target away from the attacker. Launch attacks pop them into the air.
	const FVector Away = (OwnerCharacter->GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D();
	FVector Velocity = Away * (bBlocked ? Attack.Knockback * 0.3f : Attack.Knockback);

	if (!bBlocked)
	{
		if (Attack.Launch > 0.f)
		{
			Velocity.Z = Attack.Launch;
		}
		else if (IsInAir())
		{
			Velocity.Z = JuggleLift;
		}
		Stun(HitStunDuration);
	}

	OwnerCharacter->LaunchCharacter(Velocity, true, Velocity.Z > 0.f);
}

void UCombatComponent::OnPerfectDodge()
{
	CounterWindowEndTime = Now() + CounterWindow;
	OwnerCharacter->GetStats()->AddLimit(PerfectDodgeLimitGain);
	ADualityHUD::AddPopup(this, OwnerCharacter->GetActorLocation() + FVector(0.f, 0.f, 80.f), TEXT("PERFECT DODGE"), FColor::Cyan);
}

void UCombatComponent::OnParry(ACombatCharacter* Attacker)
{
	CounterWindowEndTime = Now() + CounterWindow;
	OwnerCharacter->GetStats()->AddLimit(ParryLimitGain);
	Attacker->GetCombat()->Stun(ParryStunDuration);
	ADualityHUD::AddPopup(this, OwnerCharacter->GetActorLocation() + FVector(0.f, 0.f, 80.f), TEXT("PARRY"), FColor::Yellow);
	ADualityHUD::AddPopup(this, Attacker->GetActorLocation() + FVector(0.f, 0.f, 100.f), TEXT("STUNNED"), FColor::Yellow);
}

void UCombatComponent::Stun(float Duration)
{
	if (State == ECombatState::Dead)
	{
		return;
	}

	// A new hit never shortens an existing stun (e.g. hitting a parried enemy).
	if (State == ECombatState::Stunned)
	{
		Duration = FMath::Max(Duration, GetWorld()->GetTimerManager().GetTimerRemaining(ActionTimer));
	}

	ClearActionTimer();
	EndCharge();
	bHasQueuedInput = false;
	bWaitingForLanding = false;
	ComboStep = 0;
	SetState(ECombatState::Stunned);
	SetActionTimer(&UCombatComponent::ReturnToIdle, Duration);
}

void UCombatComponent::SetDead()
{
	ClearActionTimer();
	EndCharge();
	SetState(ECombatState::Dead);
}

// ============================================================================
// Helpers
// ============================================================================

bool UCombatComponent::TrySpendMP(const FAttackData& Attack)
{
	if (Attack.MPCost <= 0.f || OwnerCharacter->GetStats()->SpendMP(Attack.MPCost))
	{
		return true;
	}
	ADualityHUD::AddPopup(this, OwnerCharacter->GetActorLocation() + FVector(0.f, 0.f, 80.f), TEXT("Not enough MP"), FColor(100, 150, 255));
	return false;
}

void UCombatComponent::FaceTarget()
{
	FVector Direction = FVector::ZeroVector;

	if (const ACombatCharacter* Target = OwnerCharacter->GetCombatTarget())
	{
		const FVector ToTarget = Target->GetActorLocation() - OwnerCharacter->GetActorLocation();
		if (ToTarget.Size2D() <= AttackTrackingRange)
		{
			Direction = ToTarget;
		}
	}

	// No target: face the direction the player is pushing.
	if (Direction.IsNearlyZero())
	{
		Direction = OwnerCharacter->GetInputDirection();
	}

	Direction.Z = 0.f;
	if (!Direction.IsNearlyZero())
	{
		OwnerCharacter->SetActorRotation(Direction.Rotation());
	}
}

void UCombatComponent::SetState(ECombatState NewState)
{
	State = NewState;
	StateStartTime = Now();
	if (OwnerCharacter)
	{
		OwnerCharacter->UpdateMovementSpeed();
	}
}

void UCombatComponent::ReturnToIdle()
{
	SetState(ECombatState::Idle);
}

void UCombatComponent::SetActionTimer(void (UCombatComponent::*Callback)(), float Delay)
{
	GetWorld()->GetTimerManager().SetTimer(ActionTimer, this, Callback, FMath::Max(Delay, 0.01f), false);
}

void UCombatComponent::ClearActionTimer()
{
	GetWorld()->GetTimerManager().ClearTimer(ActionTimer);
}

bool UCombatComponent::IsCounterWindowOpen() const
{
	return Now() < CounterWindowEndTime;
}

int32 UCombatComponent::GetHitCount() const
{
	return Now() - LastHitTime <= HitCountResetTime ? HitCount : 0;
}

bool UCombatComponent::IsInAir() const
{
	return OwnerCharacter && OwnerCharacter->GetCharacterMovement()->IsFalling();
}

float UCombatComponent::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.f;
}

FVector UCombatComponent::GetHitCenter() const
{
	return OwnerCharacter->GetActorLocation() + OwnerCharacter->GetActorForwardVector() * CurrentAttack.Range;
}

const UCharacterData* UCombatComponent::GetData() const
{
	return OwnerCharacter->GetCharacterData();
}
