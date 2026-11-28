#include "Combat/MagicProjectile.h"
#include "Combat/CombatComponent.h"
#include "Characters/CombatCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AMagicProjectile::AMagicProjectile()
{
	// Collision: blocked by walls, passes through (overlaps) characters.
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(25.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;

	// Placeholder visual: engine sphere + a light.
	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Collision);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Visual->SetStaticMesh(SphereMesh.Object);
	}

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Collision);
	Glow->SetIntensityUnits(ELightUnits::Unitless);
	Glow->SetIntensity(15000.f);
	Glow->SetAttenuationRadius(350.f);
	Glow->SetLightColor(FLinearColor(0.4f, 0.6f, 1.f));
	Glow->SetCastShadows(false);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 2200.f;
	Movement->MaxSpeed = 2200.f;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;

	InitialLifeSpan = 3.f;
}

void AMagicProjectile::BeginPlay()
{
	Super::BeginPlay();
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AMagicProjectile::OnOverlap);
	Collision->OnComponentHit.AddDynamic(this, &AMagicProjectile::OnHitWall);
}

void AMagicProjectile::Launch(ACombatCharacter* InAttacker, const FAttackData& InAttack)
{
	Attacker = InAttacker;
	Attack = InAttack;

	// Projectile size comes from the attack's Radius (the engine sphere is 100 cm wide).
	Collision->SetSphereRadius(Attack.Radius);
	Visual->SetRelativeScale3D(FVector(Attack.Radius / 50.f));
	Collision->IgnoreActorWhenMoving(InAttacker, true);
}

void AMagicProjectile::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ACombatCharacter* Shooter = Attacker.Get();
	ACombatCharacter* Target = Cast<ACombatCharacter>(OtherActor);
	if (!Shooter || !Target || Target->IsDead() || Target->IsPlayerTeam() == Shooter->IsPlayerTeam())
	{
		return;
	}

	Target->GetCombat()->ReceiveAttack(Shooter, Attack);
	Destroy();
}

void AMagicProjectile::OnHitWall(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	Destroy();
}
