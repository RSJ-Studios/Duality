#include "UI/CharacterMenuWidget.h"
#include "Characters/CombatCharacter.h"
#include "Combat/StatsComponent.h"
#include "Data/CharacterData.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

TSharedRef<SWidget> UCharacterMenuWidget::RebuildWidget()
{
	// No Blueprint layout? Build a simple one: dimmed screen with a centered panel of text.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
		Background->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
		Background->SetHorizontalAlignment(HAlign_Center);
		Background->SetVerticalAlignment(VAlign_Center);
		WidgetTree->RootWidget = Background;

		UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
		Panel->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.08f, 0.95f));
		Panel->SetPadding(FMargin(48.f, 32.f));
		Background->SetContent(Panel);

		StatsText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StatsText"));
		FSlateFontInfo Font = StatsText->GetFont();
		Font.Size = 20;
		StatsText->SetFont(Font);
		Panel->SetContent(StatsText);
	}

	return Super::RebuildWidget();
}

void UCharacterMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	Refresh();
}

void UCharacterMenuWidget::ShowCharacter(ACombatCharacter* InCharacter)
{
	Character = InCharacter;
	Refresh();
}

void UCharacterMenuWidget::Refresh()
{
	if (!StatsText || !Character)
	{
		return;
	}

	const UStatsComponent* Stats = Character->GetStats();
	const FCharacterStats& S = Stats->GetStats();

	const FString Text = FString::Printf(
		TEXT("%s\n")
		TEXT("Level %d        EXP %d / %d\n")
		TEXT("\n")
		TEXT("HP              %.0f / %.0f\n")
		TEXT("MP              %.0f / %.0f\n")
		TEXT("Limit           %.0f / %.0f\n")
		TEXT("\n")
		TEXT("Attack          %.0f\n")
		TEXT("Defense         %.0f\n")
		TEXT("Magic Attack    %.0f\n")
		TEXT("Magic Defense   %.0f\n")
		TEXT("Speed           %.0f\n")
		TEXT("Luck            %.0f    (Crit %.1f%%)\n")
		TEXT("\n")
		TEXT("[ C / Options ]  Close"),
		*Character->GetCharacterData()->DisplayName.ToString(),
		Stats->GetLevel(), Stats->GetExp(), Stats->GetExpToNextLevel(),
		Stats->GetHP(), S.MaxHP,
		Stats->GetMP(), S.MaxMP,
		Stats->GetLimit(), Stats->GetMaxLimit(),
		S.Attack, S.Defense, S.MagicAttack, S.MagicDefense, S.Speed,
		S.Luck, Stats->GetCritChance() * 100.f);

	StatsText->SetText(FText::FromString(Text));
}
