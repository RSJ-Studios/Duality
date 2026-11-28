#include "Characters/EnemyCharacter.h"
#include "Characters/EnemyAIController.h"
#include "Combat/StatsComponent.h"
#include "Combat/CombatComponent.h"
#include "Data/CharacterData.h"
#include "UI/DualityHUD.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AEnemyCharacter::AEnemyCharacter()
{
	bIsPlayerTeam = false;

	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Placeholder mesh (Quinn, so enemies look different from the player).
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	if (MeshAsset.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MeshAsset.Object);
	}
}

void AEnemyCharacter::PerformRandomAttack()
{
	const UCharacterData* Data = GetCharacterData();
	const TArray<FAttackData>& Attacks = FMath::RandBool() ? Data->LightCombo : Data->HeavyCombo;
	if (Attacks.Num() == 0)
	{
		return;
	}

	const FAttackData& Attack = Attacks[FMath::RandRange(0, Attacks.Num() - 1)];
	Combat->PerformAttack(Attack, FMath::Max(Attack.WindUp, TelegraphTime));
}

void AEnemyCharacter::HandleDeath(AActor* Killer)
{
	// Training dummies refill instead of dying.
	if (bIsTrainingDummy)
	{
		Stats->RefillAll();
		ADualityHUD::AddPopup(this, GetActorLocation() + FVector(0.f, 0.f, 120.f), TEXT("RESET"), FColor::Silver);
		return;
	}

	Super::HandleDeath(Killer);

	if (ACombatCharacter* KillerCharacter = Cast<ACombatCharacter>(Killer))
	{
		KillerCharacter->GetStats()->AddExp(ExpReward);
		ADualityHUD::AddPopup(this, KillerCharacter->GetActorLocation() + FVector(0.f, 0.f, 100.f),
			FString::Printf(TEXT("+%d EXP"), ExpReward), FColor(180, 120, 255));
	}

	Target = nullptr;
	DetachFromControllerPendingDestroy();
	SetLifeSpan(5.f);
}
