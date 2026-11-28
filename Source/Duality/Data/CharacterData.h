#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Combat/CombatTypes.h"
#include "CharacterData.generated.h"

/**
 * Everything that makes one character unique: name, stats, stat growth and moveset.
 *
 * Create one per character in the editor:
 *   Content Browser > right-click > Miscellaneous > Data Asset > CharacterData
 * New assets start filled with a playable default moveset, so you only change what's different.
 *
 * Combo length = number of entries in a combo list.
 */
UCLASS(BlueprintType)
class DUALITY_API UCharacterData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UCharacterData();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FText DisplayName;

	// ---------- Stats ----------

	/** Stats at level 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	FCharacterStats BaseStats;

	/** Added to every stat for each level after 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	FCharacterStats StatGrowthPerLevel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
	bool bCanUseMagic = true;

	// ---------- Combos ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Combos")
	TArray<FAttackData> LightCombo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Combos")
	TArray<FAttackData> HeavyCombo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Combos")
	TArray<FAttackData> AerialLightCombo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Combos")
	TArray<FAttackData> AerialHeavyCombo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Combos")
	TArray<FAttackData> MagicCombo;

	// ---------- Counters (after a perfect dodge or parry) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Counters")
	FAttackData LightCounter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Counters")
	FAttackData HeavyCounter;

	// ---------- Specials ----------

	/** Heavy attack right after jumping. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Specials")
	FAttackData Launcher;

	/** Light + heavy together in the air. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Specials")
	FAttackData GroundSlam;

	// ---------- Charged (hold the button) ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Charged")
	FAttackData ChargedLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Charged")
	FAttackData ChargedHeavy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Moveset|Charged")
	FAttackData ChargedMagic;
};
