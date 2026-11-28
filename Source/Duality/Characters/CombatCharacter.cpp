#include "Characters/CombatCharacter.h"
#include "Combat/StatsComponent.h"
#include "Combat/CombatComponent.h"
#include "Data/CharacterData.h"
#include "UI/DualityHUD.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "UObject/ConstructorHelpers.h"

ACombatCharacter::ACombatCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	// Placeholder animation from the Third Person template. Blueprint children can swap it.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimClass(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	if (AnimClass.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(AnimClass.Class);
	}

	// Face the direction of movement, not the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 720.f, 0.f);
	Movement->JumpZVelocity = 700.f;
	Movement->AirControl = 0.35f;
	Movement->BrakingDecelerationWalking = 2000.f;
	Movement->BrakingDecelerationFalling = 1500.f;

	Stats = CreateDefaultSubobject<UStatsComponent>(TEXT("Stats"));
	Combat = CreateDefaultSubobject<UCombatComponent>(TEXT("Combat"));

	ChargeGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("ChargeGlow"));
	ChargeGlow->SetupAttachment(GetMesh(), TEXT("hand_r"));
	ChargeGlow->SetIntensityUnits(ELightUnits::Unitless);
	ChargeGlow->SetIntensity(8000.f);
	ChargeGlow->SetAttenuationRadius(250.f);
	ChargeGlow->SetLightColor(FLinearColor(0.3f, 0.7f, 1.f));
	ChargeGlow->SetCastShadows(false);
	ChargeGlow->SetVisibility(false);
}

void ACombatCharacter::BeginPlay()
{
	Super::BeginPlay();

	Stats->Init(GetCharacterData(), StartingLevel);
	Stats->OnDeath.AddDynamic(this, &ACombatCharacter::HandleDeath);
	Stats->OnLevelUp.AddDynamic(this, &ACombatCharacter::HandleLevelUp);
	UpdateMovementSpeed();
}

const UCharacterData* ACombatCharacter::GetCharacterData() const
{
	return CharacterData ? CharacterData.Get() : GetDefault<UCharacterData>();
}

bool ACombatCharacter::IsDead() const
{
	return Stats && Stats->IsDead();
}

void ACombatCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	Combat->NotifyLanded();
}

void ACombatCharacter::PlayAttackAnimation(UAnimSequenceBase* Animation)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (!Animation || !AnimInstance)
	{
		return;
	}

	if (UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
	{
		AnimInstance->Montage_Play(Montage);
	}
	else
	{
		// Plain sequences play through the animation Blueprint's "DefaultSlot".
		AnimInstance->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), 0.05f, 0.15f);
	}
}

void ACombatCharacter::SetChargeGlow(bool bVisible, bool bFullyCharged)
{
	ChargeGlow->SetVisibility(bVisible);
	ChargeGlow->SetIntensity(bFullyCharged ? 30000.f : 8000.f);
}

void ACombatCharacter::UpdateMovementSpeed()
{
	float Speed = Stats->GetStats().Speed * WalkSpeedPerSpeedPoint;
	if (Combat->GetState() == ECombatState::Blocking)
	{
		Speed *= Combat->BlockMoveSpeedMultiplier;
	}
	GetCharacterMovement()->MaxWalkSpeed = Speed;
}

void ACombatCharacter::MarkCombatActivity()
{
	LastCombatActivityTime = GetWorld()->GetTimeSeconds();
}

void ACombatCharacter::HandleDeath(AActor* Killer)
{
	Combat->SetDead();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Ragdoll as a placeholder death animation.
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
}

void ACombatCharacter::HandleLevelUp(int32 NewLevel)
{
	UpdateMovementSpeed();
	ADualityHUD::AddPopup(this, GetActorLocation() + FVector(0.f, 0.f, 120.f),
		FString::Printf(TEXT("LEVEL UP!  Lv %d"), NewLevel), FColor(255, 215, 0));
}
