#include "Data/CharacterData.h"
#include "Combat/MagicProjectile.h"
#include "Animation/AnimSequenceBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Builds one attack with the most commonly changed values. Everything else keeps its default. */
	FAttackData MakeAttack(FName Name, float DamageMultiplier, float WindUp, float Recovery, float Knockback = 200.f)
	{
		FAttackData Attack;
		Attack.Name = Name;
		Attack.DamageMultiplier = DamageMultiplier;
		Attack.WindUp = WindUp;
		Attack.Recovery = Recovery;
		Attack.Knockback = Knockback;
		return Attack;
	}

	/** Builds one magic projectile attack. */
	FAttackData MakeMagic(FName Name, float DamageMultiplier, float MPCost, float ProjectileRadius)
	{
		FAttackData Attack = MakeAttack(Name, DamageMultiplier, 0.2f, 0.4f, 150.f);
		Attack.Kind = EAttackKind::Magic;
		Attack.Projectile = AMagicProjectile::StaticClass();
		Attack.MPCost = MPCost;
		Attack.Radius = ProjectileRadius;
		Attack.LungeSpeed = 0.f;
		return Attack;
	}

	/** Placeholder animations from the Third Person template. Replace per character later. */
	UAnimSequenceBase* FindAnimation(const TCHAR* Path)
	{
		ConstructorHelpers::FObjectFinder<UAnimSequenceBase> Finder(Path);
		return Finder.Succeeded() ? Finder.Object : nullptr;
	}
}

UCharacterData::UCharacterData()
{
	DisplayName = NSLOCTEXT("Duality", "DefaultCharacterName", "Hero");

	// ---------- Stats ----------
	BaseStats.MaxHP = 1000.f;
	BaseStats.MaxMP = 100.f;
	BaseStats.Attack = 50.f;
	BaseStats.Defense = 30.f;
	BaseStats.MagicAttack = 45.f;
	BaseStats.MagicDefense = 25.f;
	BaseStats.Speed = 100.f;
	BaseStats.Luck = 10.f;

	StatGrowthPerLevel.MaxHP = 80.f;
	StatGrowthPerLevel.MaxMP = 6.f;
	StatGrowthPerLevel.Attack = 4.f;
	StatGrowthPerLevel.Defense = 3.f;
	StatGrowthPerLevel.MagicAttack = 4.f;
	StatGrowthPerLevel.MagicDefense = 3.f;
	StatGrowthPerLevel.Speed = 0.5f;
	StatGrowthPerLevel.Luck = 0.5f;

	UAnimSequenceBase* Swing1 = FindAnimation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	UAnimSequenceBase* Swing2 = FindAnimation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02"));
	UAnimSequenceBase* Swing3 = FindAnimation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_03.MM_Attack_03"));
	UAnimSequenceBase* BigSwing = FindAnimation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack.MM_ChargedAttack"));

	// ---------- Light combo: fast, 3 hits ----------
	LightCombo.Add(MakeAttack("Light 1", 0.8f, 0.12f, 0.30f));
	LightCombo.Add(MakeAttack("Light 2", 0.9f, 0.12f, 0.30f));
	LightCombo.Add(MakeAttack("Light 3", 1.3f, 0.15f, 0.45f, 500.f));
	LightCombo[0].Animation = Swing1;
	LightCombo[1].Animation = Swing2;
	LightCombo[2].Animation = Swing3;

	// ---------- Heavy combo: slow and strong, 3 hits ----------
	HeavyCombo.Add(MakeAttack("Heavy 1", 1.6f, 0.30f, 0.50f, 400.f));
	HeavyCombo.Add(MakeAttack("Heavy 2", 1.8f, 0.30f, 0.50f, 400.f));
	HeavyCombo.Add(MakeAttack("Heavy 3", 2.5f, 0.40f, 0.65f, 800.f));
	for (FAttackData& Attack : HeavyCombo)
	{
		Attack.Radius = 100.f;
		Attack.LimitGain = 4.f;
		Attack.Animation = BigSwing;
	}

	// ---------- Aerial combos ----------
	AerialLightCombo.Add(MakeAttack("Air Light 1", 0.7f, 0.10f, 0.25f, 100.f));
	AerialLightCombo.Add(MakeAttack("Air Light 2", 0.7f, 0.10f, 0.25f, 100.f));
	AerialLightCombo.Add(MakeAttack("Air Light 3", 1.0f, 0.12f, 0.35f, 400.f));
	AerialHeavyCombo.Add(MakeAttack("Air Heavy 1", 1.4f, 0.20f, 0.40f, 300.f));
	AerialHeavyCombo.Add(MakeAttack("Air Heavy 2", 1.8f, 0.25f, 0.50f, 700.f));
	for (FAttackData& Attack : AerialLightCombo) { Attack.LungeSpeed = 0.f; Attack.Animation = Swing1; }
	for (FAttackData& Attack : AerialHeavyCombo) { Attack.LungeSpeed = 0.f; Attack.Animation = Swing3; }

	// ---------- Magic combo: ranged, costs MP ----------
	MagicCombo.Add(MakeMagic("Magic 1", 1.0f, 8.f, 25.f));
	MagicCombo.Add(MakeMagic("Magic 2", 1.3f, 8.f, 30.f));

	// ---------- Counters ----------
	LightCounter = MakeAttack("Light Counter", 2.5f, 0.05f, 0.40f, 600.f);
	LightCounter.Radius = 120.f;
	LightCounter.LimitGain = 8.f;
	LightCounter.LungeSpeed = 1200.f;
	LightCounter.Animation = Swing3;

	HeavyCounter = MakeAttack("Heavy Counter", 3.5f, 0.10f, 0.55f, 900.f);
	HeavyCounter.Radius = 140.f;
	HeavyCounter.LimitGain = 10.f;
	HeavyCounter.LungeSpeed = 1200.f;
	HeavyCounter.Animation = BigSwing;

	// ---------- Specials ----------
	Launcher = MakeAttack("Launcher", 1.2f, 0.10f, 0.35f, 50.f);
	Launcher.Launch = 900.f;
	Launcher.SelfLaunch = 950.f;
	Launcher.Animation = Swing3;

	GroundSlam = MakeAttack("Ground Slam", 2.0f, 0.10f, 0.50f, 600.f);
	GroundSlam.Range = 0.f;
	GroundSlam.Radius = 300.f;
	GroundSlam.SelfLaunch = -2500.f;
	GroundSlam.bHitOnLanding = true;
	GroundSlam.LungeSpeed = 0.f;
	GroundSlam.LimitGain = 6.f;
	GroundSlam.Animation = BigSwing;

	// ---------- Charged ----------
	ChargedLight = MakeAttack("Charged Light", 3.0f, 0.10f, 0.60f, 700.f);
	ChargedLight.Range = 160.f;
	ChargedLight.Radius = 130.f;
	ChargedLight.LimitGain = 8.f;
	ChargedLight.Animation = Swing3;

	ChargedHeavy = MakeAttack("Charged Heavy", 4.5f, 0.15f, 0.80f, 1000.f);
	ChargedHeavy.Range = 140.f;
	ChargedHeavy.Radius = 170.f;
	ChargedHeavy.Launch = 400.f;
	ChargedHeavy.LimitGain = 10.f;
	ChargedHeavy.Animation = BigSwing;

	ChargedMagic = MakeMagic("Charged Magic", 4.0f, 25.f, 80.f);
	ChargedMagic.Knockback = 800.f;
	ChargedMagic.LimitGain = 8.f;
}
