#include "Core/DualityPlayerController.h"
#include "Characters/CombatCharacter.h"
#include "Combat/StatsComponent.h"
#include "UI/CharacterMenuWidget.h"

ADualityPlayerController::ADualityPlayerController()
{
	CharacterMenuClass = UCharacterMenuWidget::StaticClass();
}

void ADualityPlayerController::ToggleCharacterMenu()
{
	if (IsCharacterMenuOpen())
	{
		CharacterMenu->RemoveFromParent();
		CharacterMenu = nullptr;
		SetPause(false);
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
		return;
	}

	ACombatCharacter* PlayerCharacter = Cast<ACombatCharacter>(GetPawn());
	if (!PlayerCharacter || !CharacterMenuClass)
	{
		return;
	}

	CharacterMenu = CreateWidget<UCharacterMenuWidget>(this, CharacterMenuClass);
	CharacterMenu->AddToViewport(10);
	CharacterMenu->ShowCharacter(PlayerCharacter);

	SetPause(true);
	SetInputMode(FInputModeGameAndUI());
	SetShowMouseCursor(true);
}

UStatsComponent* ADualityPlayerController::GetPawnStats() const
{
	const ACombatCharacter* PlayerCharacter = Cast<ACombatCharacter>(GetPawn());
	return PlayerCharacter ? PlayerCharacter->GetStats() : nullptr;
}

void ADualityPlayerController::DualityGiveExp(int32 Amount)
{
	if (UStatsComponent* Stats = GetPawnStats())
	{
		Stats->AddExp(Amount);
	}
}

void ADualityPlayerController::DualitySetLevel(int32 Level)
{
	if (UStatsComponent* Stats = GetPawnStats())
	{
		Stats->SetLevel(Level);
	}
}

void ADualityPlayerController::DualityHeal()
{
	if (UStatsComponent* Stats = GetPawnStats())
	{
		Stats->RefillAll();
	}
}
