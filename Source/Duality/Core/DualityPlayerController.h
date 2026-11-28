#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DualityPlayerController.generated.h"

class UCharacterMenuWidget;
class UStatsComponent;

/**
 * Opens and closes the character menu, and holds debug console commands.
 *
 * Console commands (press ` in game):
 *   DualityGiveExp 500
 *   DualitySetLevel 10
 *   DualityHeal
 */
UCLASS()
class DUALITY_API ADualityPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADualityPlayerController();

	void ToggleCharacterMenu();
	bool IsCharacterMenuOpen() const { return CharacterMenu != nullptr; }

	UFUNCTION(Exec)
	void DualityGiveExp(int32 Amount);

	UFUNCTION(Exec)
	void DualitySetLevel(int32 Level);

	UFUNCTION(Exec)
	void DualityHeal();

protected:
	/** The stat sheet widget. Swap for a Blueprint child of CharacterMenuWidget to restyle it. */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UCharacterMenuWidget> CharacterMenuClass;

private:
	UStatsComponent* GetPawnStats() const;

	UPROPERTY()
	TObjectPtr<UCharacterMenuWidget> CharacterMenu;
};
