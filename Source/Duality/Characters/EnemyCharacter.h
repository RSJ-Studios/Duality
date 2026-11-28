#pragma once

#include "CoreMinimal.h"
#include "Characters/CombatCharacter.h"
#include "EnemyCharacter.generated.h"

/**
 * A basic enemy. Chases the player, telegraphs its attacks (red warning sphere + "!"),
 * and can be stunned, launched and juggled.
 * Tick "Is Training Dummy" to turn off its AI and make it refill instead of dying.
 */
UCLASS()
class DUALITY_API AEnemyCharacter : public ACombatCharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

	virtual ACombatCharacter* GetCombatTarget() const override { return Target.Get(); }
	void SetTarget(ACombatCharacter* NewTarget) { Target = NewTarget; }

	/** Picks a random attack from this enemy's light and heavy combo lists. */
	void PerformRandomAttack();

	/** No AI, never dies (HP refills). Good for testing combos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	bool bIsTrainingDummy = false;

	/** Minimum wind-up for this enemy's attacks, so players can react. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	float TelegraphTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	int32 ExpReward = 60;

	/** Notices the player within this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	float AggroRange = 1500.f;

	/** Stops chasing and attacks within this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	float AttackRange = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	float AttackCooldownMin = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	float AttackCooldownMax = 2.5f;

protected:
	virtual void HandleDeath(AActor* Killer) override;

private:
	TWeakObjectPtr<ACombatCharacter> Target;
};
