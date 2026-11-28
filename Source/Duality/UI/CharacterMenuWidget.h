#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterMenuWidget.generated.h"

class UTextBlock;
class ACombatCharacter;

/**
 * Character stat sheet: name, level, EXP, HP/MP/limit and all stats.
 *
 * Works on its own with a simple built-in layout. To restyle it, make a Widget Blueprint
 * child of this class and add a Text Block named "StatsText" (or build your own layout and
 * read the Character property). Then set it as CharacterMenuClass on the player controller.
 */
UCLASS()
class DUALITY_API UCharacterMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Character Menu")
	void ShowCharacter(ACombatCharacter* InCharacter);

	UFUNCTION(BlueprintCallable, Category = "Character Menu")
	void Refresh();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Character Menu", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatsText;

	UPROPERTY(BlueprintReadOnly, Category = "Character Menu")
	TObjectPtr<ACombatCharacter> Character;
};
