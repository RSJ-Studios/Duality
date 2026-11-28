#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DualityGameMode.generated.h"

class APlayerCharacter;

/**
 * Sets up the player, controller and HUD, and restarts the level when the player dies.
 * (Phase 2: switch to the reserve party instead of restarting.)
 */
UCLASS()
class DUALITY_API ADualityGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADualityGameMode();

	void PlayerDied(APlayerCharacter* Player);

	UPROPERTY(EditAnywhere, Category = "Duality")
	float RestartDelay = 3.f;

private:
	void RestartCurrentLevel();

	FTimerHandle RestartTimer;
};
