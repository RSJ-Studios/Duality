#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CombatCharacter.generated.h"

class UStatsComponent;
class UCombatComponent;
class UCharacterData;
class UPointLightComponent;
class UAnimSequenceBase;

/**
 * Shared base for every character that fights: the player, companions and enemies.
 * They all have the same stats and combat components. The only difference is who
 * controls them (player input, companion AI, or enemy AI).
 *
 * To make a new character: create a Blueprint child of PlayerCharacter or EnemyCharacter,
 * set its mesh / animation Blueprint, and assign a CharacterData asset.
 */
UCLASS(Abstract)
class DUALITY_API ACombatCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACombatCharacter();

	UStatsComponent* GetStats() const { return Stats; }
	UCombatComponent* GetCombat() const { return Combat; }

	/** This character's data asset, or the default moveset if none is assigned. Never null. */
	const UCharacterData* GetCharacterData() const;

	bool IsPlayerTeam() const { return bIsPlayerTeam; }
	bool IsDead() const;

	/** Who this character is fighting. Attacks steer toward it. */
	virtual ACombatCharacter* GetCombatTarget() const { return nullptr; }

	/** World direction the controller wants to move (used for dodge direction and attack facing). */
	virtual FVector GetInputDirection() const { return FVector::ZeroVector; }

	void PlayAttackAnimation(UAnimSequenceBase* Animation);
	void SetChargeGlow(bool bVisible, bool bFullyCharged);
	void UpdateMovementSpeed();

	/** Records that this character just hit or was hit (used for "in combat" checks and enemy aggro). */
	void MarkCombatActivity();
	float GetLastCombatActivityTime() const { return LastCombatActivityTime; }

protected:
	virtual void BeginPlay() override;
	virtual void Landed(const FHitResult& Hit) override;

	UFUNCTION()
	virtual void HandleDeath(AActor* Killer);

	UFUNCTION()
	virtual void HandleLevelUp(int32 NewLevel);

	/** Stats and moveset. Leave empty to use the default moveset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
	TObjectPtr<UCharacterData> CharacterData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character", meta = (ClampMin = 1))
	int32 StartingLevel = 1;

	/** Walk speed = Speed stat x this. */
	UPROPERTY(EditAnywhere, Category = "Character")
	float WalkSpeedPerSpeedPoint = 5.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStatsComponent> Stats;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCombatComponent> Combat;

	/** Placeholder "weapon glow" while charging. Replace with a VFX later. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> ChargeGlow;

	bool bIsPlayerTeam = true;
	float LastCombatActivityTime = -100.f;
};
