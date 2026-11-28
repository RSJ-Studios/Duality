#include "Combat/LockOnComponent.h"
#include "Characters/CombatCharacter.h"
#include "GameFramework/Controller.h"
#include "EngineUtils.h"

ULockOnComponent::ULockOnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void ULockOnComponent::ToggleLockOn()
{
	if (IsLockedOn())
	{
		ClearTarget();
		return;
	}

	const APawn* Owner = Cast<APawn>(GetOwner());
	if (!Owner)
	{
		return;
	}

	// Lock onto whatever is closest to where the camera is looking.
	Target = FindBestTarget(LockOnRange, Owner->GetControlRotation().Vector(), -0.2f);
}

void ULockOnComponent::ClearTarget()
{
	Target = nullptr;
}

ACombatCharacter* ULockOnComponent::FindBestTarget(float MaxRange, const FVector& Direction, float MinDot) const
{
	const ACombatCharacter* Me = Cast<ACombatCharacter>(GetOwner());
	if (!Me)
	{
		return nullptr;
	}

	FVector Facing = Direction.GetSafeNormal2D();
	if (Facing.IsNearlyZero())
	{
		Facing = Me->GetActorForwardVector();
	}

	ACombatCharacter* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();

	for (TActorIterator<ACombatCharacter> It(GetWorld()); It; ++It)
	{
		ACombatCharacter* Candidate = *It;
		if (Candidate == Me || Candidate->IsDead() || Candidate->IsPlayerTeam() == Me->IsPlayerTeam())
		{
			continue;
		}

		const FVector ToCandidate = Candidate->GetActorLocation() - Me->GetActorLocation();
		const float Distance = ToCandidate.Size();
		const float Dot = FVector::DotProduct(ToCandidate.GetSafeNormal2D(), Facing);
		if (Distance > MaxRange || Dot < MinDot)
		{
			continue;
		}

		// Lower is better: close targets in front win.
		const float Score = Distance * (2.f - Dot);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	return Best;
}

void ULockOnComponent::HandleSwitchInput(float HorizontalInput)
{
	SwitchInput += HorizontalInput;

	const float Now = GetWorld()->GetTimeSeconds();
	if (FMath::Abs(SwitchInput) >= SwitchThreshold && Now >= NextSwitchTime)
	{
		SwitchTarget(FMath::Sign(SwitchInput));
		SwitchInput = 0.f;
		NextSwitchTime = Now + SwitchCooldown;
	}
}

void ULockOnComponent::SwitchTarget(float Side)
{
	const APawn* Me = Cast<APawn>(GetOwner());
	ACombatCharacter* Current = Target.Get();
	if (!Me || !Current)
	{
		return;
	}

	const FVector CameraRight = FRotationMatrix(Me->GetControlRotation()).GetUnitAxis(EAxis::Y);
	const FVector ToCurrent = (Current->GetActorLocation() - Me->GetActorLocation()).GetSafeNormal2D();

	ACombatCharacter* Best = nullptr;
	float BestAngle = TNumericLimits<float>::Max();

	for (TActorIterator<ACombatCharacter> It(GetWorld()); It; ++It)
	{
		ACombatCharacter* Candidate = *It;
		if (Candidate == Current || Candidate == Me || Candidate->IsDead() || Candidate->IsPlayerTeam() == Cast<ACombatCharacter>(Me)->IsPlayerTeam())
		{
			continue;
		}

		const FVector ToCandidate = Candidate->GetActorLocation() - Me->GetActorLocation();
		if (ToCandidate.Size() > LockOnRange)
		{
			continue;
		}

		// Must be on the side the player flicked toward, relative to the current target.
		const FVector Offset = ToCandidate.GetSafeNormal2D() - ToCurrent;
		if (FVector::DotProduct(Offset, CameraRight) * Side <= 0.f)
		{
			continue;
		}

		const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(ToCandidate.GetSafeNormal2D(), ToCurrent), -1.f, 1.f));
		if (Angle < BestAngle)
		{
			BestAngle = Angle;
			Best = Candidate;
		}
	}

	if (Best)
	{
		Target = Best;
	}
}

void ULockOnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Let small camera movements fade out so only real flicks switch targets.
	SwitchInput *= 0.85f;

	const APawn* Me = Cast<APawn>(GetOwner());
	ACombatCharacter* Current = Target.Get();
	if (!Me || !Current)
	{
		return;
	}

	// Break the lock if the target died or got too far away.
	if (Current->IsDead() || FVector::Dist(Current->GetActorLocation(), Me->GetActorLocation()) > BreakRange)
	{
		ClearTarget();
		return;
	}

	// Turn the camera toward the target.
	if (AController* Controller = Me->GetController())
	{
		FRotator Desired = (Current->GetActorLocation() - Me->GetActorLocation()).Rotation();
		Desired.Pitch = CameraPitch;
		Desired.Roll = 0.f;
		Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Desired, DeltaTime, CameraTurnSpeed));
	}
}
