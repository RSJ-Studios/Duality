#pragma once

#include "CoreMinimal.h"
#include "CombatTypes.generated.h"

class AMagicProjectile;
class UAnimSequenceBase;

/** The three attack buttons. Decides which combo list an attack comes from. */
UENUM(BlueprintType)
enum class EAttackButton : uint8
{
	None,
	Light,
	Heavy,
	Magic
};

/** Physical attacks use Attack vs Defense. Magic attacks use Magic Attack vs Magic Defense. */
UENUM(BlueprintType)
enum class EAttackKind : uint8
{
	Physical,
	Magic
};

/** What a character is doing right now. A character is only ever in one state. */
UENUM(BlueprintType)
enum class ECombatState : uint8
{
	Idle,
	Attacking,
	Charging,
	Dodging,
	Blocking,
	Stunned,
	Dead
};

/**
 * One set of character stats.
 * The same struct is used for base stats, growth per level, and current (leveled) stats.
 */
USTRUCT(BlueprintType)
struct FCharacterStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHP = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxMP = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Attack = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Defense = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MagicAttack = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MagicDefense = 0.f;

	/** Currently drives movement speed only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Speed = 0.f;

	/** Raises critical hit chance (and loot quality later). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Luck = 0.f;

	/** Stats at a given level: Base + Growth x (Level - 1). */
	static FCharacterStats ForLevel(const FCharacterStats& Base, const FCharacterStats& Growth, int32 Level);
};

/**
 * One attack. A combo is simply a list of these, played in order.
 * Timing works without animations, so combat is playable before art exists.
 */
USTRUCT(BlueprintType)
struct FAttackData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	EAttackKind Kind = EAttackKind::Physical;

	/** Damage = attacker's Attack (or Magic Attack) x this, reduced by the target's defense. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float DamageMultiplier = 1.f;

	// ---------- Timing (seconds) ----------

	/** Time from pressing the button until the hit lands. Enemies use this as their telegraph. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Timing")
	float WindUp = 0.15f;

	/** Time after the hit before the character is free. The next combo hit can cut in halfway through. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Timing")
	float Recovery = 0.35f;

	/** After recovery ends, how long you still have to press for the next combo hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Timing")
	float ComboWindow = 0.4f;

	// ---------- Hit area and impact ----------

	/** How far in front of the attacker the hit sphere is centered (cm). 0 = centered on the attacker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Hit")
	float Range = 120.f;

	/** Size of the hit sphere (cm). For projectiles, this is the projectile's size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Hit")
	float Radius = 80.f;

	/** How hard the target is pushed away. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Hit")
	float Knockback = 200.f;

	/** Upward force on the target. Above 0 launches them into the air. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Hit")
	float Launch = 0.f;

	/** Speed the attacker steps forward during the wind-up (stops when close to the target). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Hit")
	float LungeSpeed = 500.f;

	// ---------- Special behavior ----------

	/** Vertical push on the attacker when the hit lands. Positive = follow a launch up, negative = slam down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Special")
	float SelfLaunch = 0.f;

	/** If true, the hit happens when the attacker lands (ground slam). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Special")
	bool bHitOnLanding = false;

	/** If set, this attack fires a projectile instead of a melee hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Special")
	TSubclassOf<AMagicProjectile> Projectile;

	// ---------- Costs and rewards ----------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Cost")
	float MPCost = 0.f;

	/** Limit gauge gained when this attack hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Cost")
	float LimitGain = 2.f;

	// ---------- Visuals ----------

	/** Optional. An animation sequence (played in DefaultSlot) or montage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Visuals")
	TObjectPtr<UAnimSequenceBase> Animation;
};
