#include "Core/DualityGameMode.h"
#include "Core/DualityPlayerController.h"
#include "Characters/PlayerCharacter.h"
#include "UI/DualityHUD.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ADualityGameMode::ADualityGameMode()
{
	DefaultPawnClass = APlayerCharacter::StaticClass();
	PlayerControllerClass = ADualityPlayerController::StaticClass();
	HUDClass = ADualityHUD::StaticClass();
}

void ADualityGameMode::PlayerDied(APlayerCharacter* Player)
{
	GetWorldTimerManager().SetTimer(RestartTimer, this, &ADualityGameMode::RestartCurrentLevel, RestartDelay, false);
}

void ADualityGameMode::RestartCurrentLevel()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}
