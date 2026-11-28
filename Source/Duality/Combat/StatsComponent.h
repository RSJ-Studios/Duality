#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/CombatTypes.h"
#include "StatsComponent.generated.h"

class UCharacterData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeathSignature, AActor*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLevelUpSignature, int32, NewLevel);

/** Result of one damage calculation. */
struct FDamageResult
{
	float Damage = 0.f;
	bool bCritical = false;
};

/**
 * Holds a character's HP, MP, limit gauge, level, EXP and stats.
 * Stats are never assigned by hand: they come from the CharacterData and grow with level.
 */
UCLASS(ClassGroup = (Duality), meta = (BlueprintSpawnableComponent))
class DUALITY_API UStatsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStatsComponent();

	/** Sets up stats from a character's data at a starting level, with full HP and MP. */
	void Init(const UCharacterData* Data, int32 StartLevel);

	// ---------- Combat ----------
	void ApplyDamage(float Amount, AActor* DamageCauser);
	bool SpendMP(float Amount);
	void AddLimit(float Amount);
	void RefillAll();

	// ---------- Leveling ----------
	void AddExp(int32 Amount);
	void SetLevel(int32 NewLevel);
	int32 GetExpToNextLevel() const;

	// ---------- Queries ----------
	const FCharacterStats& GetStats() const { return CurrentStats; }
	float GetHP() const { return HP; }
	float GetMP() const { return MP; }
	float GetLimit() const { return Limit; }
	float GetMaxLimit() const { return MaxLimit; }
	int32 GetLevel() const { return Level; }
	int32 GetExp() const { return Exp; }
	bool IsDead() const { return bIsDead; }
	float GetCritChance() const;

	/** Damage formula. Defense reduces damage smoothly: 100 defense = half damage. */
	static FDamageResult CalculateDamage(const UStatsComponent* Attacker, const UStatsComponent* Defender, const FAttackData& Attack);

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnDeathSignature OnDeath;

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnLevelUpSignature OnLevelUp;

	// ---------- Tuning ----------

	UPROPERTY(EditAnywhere, Category = "Stats|Tuning")
	float MaxLimit = 100.f;

	/** Slow MP refill so the sandbox stays playable. Items will be the main MP source later. */
	UPROPERTY(EditAnywhere, Category = "Stats|Tuning")
	float MPRegenPerSecond = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Stats|Tuning")
	int32 MaxLevel = 99;

	/** Crit chance per point of Luck (0.005 = 0.5%). */
	UPROPERTY(EditAnywhere, Category = "Stats|Tuning")
	float CritChancePerLuck = 0.005f;

	UPROPERTY(EditAnywhere, Category = "Stats|Tuning")
	float CritDamageMultiplier = 1.5f;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void RecalculateStats();

	FCharacterStats BaseStats;
	FCharacterStats StatGrowth;

	UPROPERTY(VisibleInstanceOnly, Category = "Stats|Current")
	FCharacterStats CurrentStats;

	UPROPERTY(VisibleInstanceOnly, Category = "Stats|Current")
	float HP = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Stats|Current")
	float MP = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Stats|Current")
	float Limit = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Stats|Current")
	int32 Level = 1;

	UPROPERTY(VisibleInstanceOnly, Category = "Stats|Current")
	int32 Exp = 0;

	bool bIsDead = false;
};
