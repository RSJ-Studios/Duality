#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DualityHUD.generated.h"

class APlayerCharacter;

/**
 * Placeholder debug HUD drawn with simple shapes and text (no art needed):
 * HP / MP / limit bars, level, combat status, hit counter, enemy health bars,
 * a lock-on marker, floating popups (damage numbers, PARRY, etc.) and a controls list.
 *
 * Replace with real UMG widgets when the UI art is ready.
 */
UCLASS()
class DUALITY_API ADualityHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Shows floating text at a world location. Safe to call from any gameplay code. */
	static void AddPopup(const UObject* WorldContext, const FVector& WorldLocation, const FString& Text, FColor Color);

	UPROPERTY(EditAnywhere, Category = "HUD")
	bool bShowControls = true;

	UPROPERTY(EditAnywhere, Category = "HUD")
	float PopupDuration = 1.f;

private:
	struct FPopup
	{
		FString Text;
		FVector Location;
		FColor Color;
		float StartTime;
	};

	void DrawPlayerPanel(const APlayerCharacter* Player);
	void DrawEnemyBars(const APlayerCharacter* Player);
	void DrawPopups();
	void DrawControls();
	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color, const FString& Label);
	void DrawCenteredText(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale);

	TArray<FPopup> Popups;
};
