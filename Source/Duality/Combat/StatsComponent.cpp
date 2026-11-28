#include "Combat/StatsComponent.h"
#include "Data/CharacterData.h"

FCharacterStats FCharacterStats::ForLevel(const FCharacterStats& Base, const FCharacterStats& Growth, int32 Level)
{
	const float Levels = static_cast<float>(FMath::Max(Level - 1, 0));

	FCharacterStats Result;
	Result.MaxHP = Base.MaxHP + Growth.MaxHP * Levels;
	Result.MaxMP = Base.MaxMP + Growth.MaxMP * Levels;
	Result.Attack = Base.Attack + Growth.Attack * Levels;
	Result.Defense = Base.Defense + Growth.Defense * Levels;
	Result.MagicAttack = Base.MagicAttack + Growth.MagicAttack * Levels;
	Result.MagicDefense = Base.MagicDefense + Growth.MagicDefense * Levels;
	Result.Speed = Base.Speed + Growth.Speed * Levels;
	Result.Luck = Base.Luck + Growth.Luck * Levels;
	return Result;
}

UStatsComponent::UStatsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UStatsComponent::Init(const UCharacterData* Data, int32 StartLevel)
{
	if (Data)
	{
		BaseStats = Data->BaseStats;
		StatGrowth = Data->StatGrowthPerLevel;
	}
	Level = FMath::Clamp(StartLevel, 1, MaxLevel);
	Exp = 0;
	Limit = 0.f;
	RecalculateStats();
	RefillAll();
}

void UStatsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsDead)
	{
		MP = FMath::Min(MP + MPRegenPerSecond * DeltaTime, CurrentStats.MaxMP);
	}
}

// ---------- Combat ----------

void UStatsComponent::ApplyDamage(float Amount, AActor* DamageCauser)
{
	if (bIsDead || Amount <= 0.f)
	{
		return;
	}

	HP = FMath::Max(HP - Amount, 0.f);
	if (HP <= 0.f)
	{
		bIsDead = true;
		OnDeath.Broadcast(DamageCauser);
	}
}

bool UStatsComponent::SpendMP(float Amount)
{
	if (MP < Amount)
	{
		return false;
	}
	MP -= Amount;
	return true;
}

void UStatsComponent::AddLimit(float Amount)
{
	Limit = FMath::Clamp(Limit + Amount, 0.f, MaxLimit);
}

void UStatsComponent::RefillAll()
{
	HP = CurrentStats.MaxHP;
	MP = CurrentStats.MaxMP;
	bIsDead = false;
}

// ---------- Leveling ----------

int32 UStatsComponent::GetExpToNextLevel() const
{
	// Level 1 -> 100, level 5 -> 1118, level 10 -> 3162. Change this one line to retune leveling.
	return FMath::RoundToInt(100.f * FMath::Pow(static_cast<float>(Level), 1.5f));
}

void UStatsComponent::AddExp(int32 Amount)
{
	if (Amount <= 0 || Level >= MaxLevel)
	{
		return;
	}

	Exp += Amount;
	while (Level < MaxLevel && Exp >= GetExpToNextLevel())
	{
		Exp -= GetExpToNextLevel();
		Level++;
		RecalculateStats();
		HP = CurrentStats.MaxHP;
		MP = CurrentStats.MaxMP;
		OnLevelUp.Broadcast(Level);
	}
}

void UStatsComponent::SetLevel(int32 NewLevel)
{
	Level = FMath::Clamp(NewLevel, 1, MaxLevel);
	Exp = 0;
	RecalculateStats();
	RefillAll();
	OnLevelUp.Broadcast(Level);
}

void UStatsComponent::RecalculateStats()
{
	CurrentStats = FCharacterStats::ForLevel(BaseStats, StatGrowth, Level);
	HP = FMath::Min(HP, CurrentStats.MaxHP);
	MP = FMath::Min(MP, CurrentStats.MaxMP);
}

// ---------- Damage ----------

float UStatsComponent::GetCritChance() const
{
	return FMath::Clamp(CurrentStats.Luck * CritChancePerLuck, 0.f, 0.75f);
}

FDamageResult UStatsComponent::CalculateDamage(const UStatsComponent* Attacker, const UStatsComponent* Defender, const FAttackData& Attack)
{
	FDamageResult Result;
	if (!Attacker || !Defender)
	{
		return Result;
	}

	const FCharacterStats& A = Attacker->GetStats();
	const FCharacterStats& D = Defender->GetStats();
	const bool bMagic = Attack.Kind == EAttackKind::Magic;

	const float Power = bMagic ? A.MagicAttack : A.Attack;
	const float Defense = FMath::Max(bMagic ? D.MagicDefense : D.Defense, 0.f);

	float Damage = Power * Attack.DamageMultiplier * (100.f / (100.f + Defense));

	Result.bCritical = FMath::FRand() < Attacker->GetCritChance();
	if (Result.bCritical)
	{
		Damage *= Attacker->CritDamageMultiplier;
	}

	// Small random spread so numbers don't look robotic.
	Result.Damage = FMath::Max(1.f, FMath::RoundToFloat(Damage * FMath::FRandRange(0.95f, 1.05f)));
	return Result;
}
