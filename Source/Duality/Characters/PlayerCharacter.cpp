#include "Characters/PlayerCharacter.h"
#include "Characters/EnemyCharacter.h"
#include "Combat/CombatComponent.h"
#include "Combat/LockOnComponent.h"
#include "Core/DualityGameMode.h"
#include "Core/DualityPlayerController.h"
#include "Duality.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

APlayerCharacter::APlayerCharacter()
{
	bIsPlayerTeam = true;

	// Placeholder mesh from the Third Person template. Swap it in a Blueprint child.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (MeshAsset.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MeshAsset.Object);
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 60.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	LockOn = CreateDefaultSubobject<ULockOnComponent>(TEXT("LockOn"));
}

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	InputActions.Create(this);

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			Subsystem->AddMappingContext(InputActions.Context, 0);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogDuality, Error, TEXT("PlayerCharacter needs an EnhancedInputComponent. Check Project Settings > Input."));
		return;
	}

	Input->BindAction(InputActions.Move, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
	Input->BindAction(InputActions.Move, ETriggerEvent::Completed, this, &APlayerCharacter::MoveReleased);
	Input->BindAction(InputActions.Look, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
	Input->BindAction(InputActions.Jump, ETriggerEvent::Started, this, &APlayerCharacter::JumpPressed);
	Input->BindAction(InputActions.Jump, ETriggerEvent::Completed, this, &APlayerCharacter::JumpReleased);

	Input->BindAction(InputActions.LightAttack, ETriggerEvent::Started, this, &APlayerCharacter::LightPressed);
	Input->BindAction(InputActions.LightAttack, ETriggerEvent::Completed, this, &APlayerCharacter::LightReleased);
	Input->BindAction(InputActions.HeavyAttack, ETriggerEvent::Started, this, &APlayerCharacter::HeavyPressed);
	Input->BindAction(InputActions.HeavyAttack, ETriggerEvent::Completed, this, &APlayerCharacter::HeavyReleased);
	Input->BindAction(InputActions.Magic, ETriggerEvent::Started, this, &APlayerCharacter::MagicPressed);
	Input->BindAction(InputActions.Magic, ETriggerEvent::Completed, this, &APlayerCharacter::MagicReleased);

	Input->BindAction(InputActions.Dodge, ETriggerEvent::Started, this, &APlayerCharacter::DodgePressed);
	Input->BindAction(InputActions.Block, ETriggerEvent::Triggered, this, &APlayerCharacter::BlockHeld);
	Input->BindAction(InputActions.Block, ETriggerEvent::Completed, this, &APlayerCharacter::BlockReleased);
	Input->BindAction(InputActions.LockOn, ETriggerEvent::Started, this, &APlayerCharacter::LockOnPressed);
	Input->BindAction(InputActions.CharacterMenu, ETriggerEvent::Started, this, &APlayerCharacter::MenuPressed);
}

void APlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Held long enough: it's a charge, not a tap.
	if (HeldButton != EAttackButton::None && GetWorld()->GetTimeSeconds() - HeldSince >= HoldToChargeTime)
	{
		Combat->StartCharge(HeldButton);
		HeldButton = EAttackButton::None;
	}

	UpdateCombatStatus();
}

ACombatCharacter* APlayerCharacter::GetCombatTarget() const
{
	if (LockOn->IsLockedOn())
	{
		return LockOn->GetTarget();
	}

	// Soft targeting: a nearby enemy in the direction you're pushing (or facing).
	const FVector Direction = InputDirection.IsNearlyZero() ? GetActorForwardVector() : InputDirection;
	return LockOn->FindBestTarget(SoftTargetRange, Direction, 0.3f);
}

void APlayerCharacter::HandleDeath(AActor* Killer)
{
	Super::HandleDeath(Killer);

	HeldButton = EAttackButton::None;
	LockOn->ClearTarget();

	if (ADualityGameMode* GameMode = GetWorld()->GetAuthGameMode<ADualityGameMode>())
	{
		GameMode->PlayerDied(this);
	}
}

void APlayerCharacter::UpdateCombatStatus()
{
	bool bEnemyEngaged = false;
	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetCombatTarget() == this &&
			FVector::Dist(It->GetActorLocation(), GetActorLocation()) <= CombatEngageRadius)
		{
			bEnemyEngaged = true;
			break;
		}
	}

	const bool bRecentlyFought = GetWorld()->GetTimeSeconds() - LastCombatActivityTime <= CombatExitDelay;
	bInCombat = bEnemyEngaged || LockOn->IsLockedOn() || bRecentlyFought;
}

// ============================================================================
// Input
// ============================================================================

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotator YawRotation(0.f, GetControlRotation().Yaw, 0.f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	// Always remember the direction (for dodges and attack facing), even if we can't move right now.
	InputDirection = Forward * Axis.Y + Right * Axis.X;

	if (Combat->CanMove())
	{
		AddMovementInput(Forward, Axis.Y);
		AddMovementInput(Right, Axis.X);
	}
}

void APlayerCharacter::MoveReleased()
{
	InputDirection = FVector::ZeroVector;
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();

	// While locked on, the camera follows the target and sideways flicks switch targets.
	if (LockOn->IsLockedOn())
	{
		LockOn->HandleSwitchInput(Axis.X);
		return;
	}

	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void APlayerCharacter::JumpPressed()
{
	if (!Combat->CanMove())
	{
		return;
	}
	if (!GetCharacterMovement()->IsFalling())
	{
		Combat->NotifyJumped(); // Opens the launcher window.
	}
	Jump();
}

void APlayerCharacter::JumpReleased()
{
	StopJumping();
}

void APlayerCharacter::AttackPressed(EAttackButton Button)
{
	// A second button while the first is still undecided: treat the first as a tap.
	if (HeldButton != EAttackButton::None && HeldButton != Button)
	{
		Combat->PressAttack(HeldButton);
		HeldButton = EAttackButton::None;
	}

	if (Combat->CanStartCharge())
	{
		HeldButton = Button;
		HeldSince = GetWorld()->GetTimeSeconds();
		return;
	}

	Combat->PressAttack(Button);
}

void APlayerCharacter::AttackReleased(EAttackButton Button)
{
	// Released before the hold time: it was a tap.
	if (HeldButton == Button)
	{
		HeldButton = EAttackButton::None;
		Combat->PressAttack(Button);
		return;
	}

	if (Combat->GetState() == ECombatState::Charging && Combat->GetChargeButton() == Button)
	{
		Combat->ReleaseCharge();
	}
}

void APlayerCharacter::DodgePressed()
{
	HeldButton = EAttackButton::None;
	Combat->Dodge(InputDirection);
}

void APlayerCharacter::BlockHeld()
{
	Combat->StartBlock();
}

void APlayerCharacter::BlockReleased()
{
	Combat->StopBlock();
}

void APlayerCharacter::LockOnPressed()
{
	LockOn->ToggleLockOn();
}

void APlayerCharacter::MenuPressed()
{
	if (ADualityPlayerController* PC = Cast<ADualityPlayerController>(GetController()))
	{
		PC->ToggleCharacterMenu();
	}
}
