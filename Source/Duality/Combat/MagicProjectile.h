#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/CombatTypes.h"
#include "MagicProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UProjectileMovementComponent;
class ACombatCharacter;

/**
 * Basic magic shot: a glowing sphere that flies straight and hits the first enemy it touches.
 * Make Blueprint children for different elements / visuals and assign them in the attack data.
 */
UCLASS()
class DUALITY_API AMagicProjectile : public AActor
{
	GENERATED_BODY()

public:
	AMagicProjectile();

	/** Called right after spawning. Sets who fired it and what attack it carries. */
	void Launch(ACombatCharacter* InAttacker, const FAttackData& InAttack);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnHitWall(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	TWeakObjectPtr<ACombatCharacter> Attacker;
	FAttackData Attack;
};
