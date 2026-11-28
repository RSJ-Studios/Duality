#include "Characters/EnemyAIController.h"
#include "Characters/EnemyCharacter.h"
#include "Combat/CombatComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AEnemyAIController::AEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetPawn());
	if (!Enemy || Enemy->IsDead() || Enemy->bIsTrainingDummy)
	{
		return;
	}

	ACombatCharacter* Player = Cast<ACombatCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player || Player->IsDead())
	{
		Enemy->SetTarget(nullptr);
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	const float Distance = FVector::Dist2D(Enemy->GetActorLocation(), Player->GetActorLocation());

	// 1. Notice the player (when close, or when hit from far away).
	if (!Enemy->GetCombatTarget())
	{
		const bool bWasJustHit = Now - Enemy->GetLastCombatActivityTime() < 1.f;
		if (Distance > Enemy->AggroRange && !bWasJustHit)
		{
			return;
		}
		Enemy->SetTarget(Player);
		NextAttackTime = Now + 0.5f;
	}

	// 2. Give up if the player got far away.
	if (Distance > Enemy->AggroRange * 1.5f)
	{
		Enemy->SetTarget(nullptr);
		return;
	}

	// 3. Wait while attacking, stunned, dodging, or flying through the air.
	if (Enemy->GetCombat()->IsBusy() || Enemy->GetCharacterMovement()->IsFalling())
	{
		return;
	}

	// 4. Chase.
	const FVector ToPlayer = (Player->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
	if (Distance > Enemy->AttackRange)
	{
		Enemy->AddMovementInput(ToPlayer);
		return;
	}

	// 5. In range: face the player and attack when the cooldown is ready.
	Enemy->SetActorRotation(FMath::RInterpTo(Enemy->GetActorRotation(), ToPlayer.Rotation(), DeltaSeconds, 10.f));
	if (Now >= NextAttackTime)
	{
		Enemy->PerformRandomAttack();
		NextAttackTime = Now + FMath::FRandRange(Enemy->AttackCooldownMin, Enemy->AttackCooldownMax);
	}
}
