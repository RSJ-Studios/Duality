#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

/**
 * Simple enemy brain: notice the player -> chase -> attack when in range -> wait -> repeat.
 * Moves straight at the player (no navmesh needed). Swap for a Behavior Tree or
 * StateTree later for smarter enemies.
 */
UCLASS()
class DUALITY_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

	virtual void Tick(float DeltaSeconds) override;

private:
	float NextAttackTime = 0.f;
};
