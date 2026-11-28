#include "UI/DualityHUD.h"
#include "Characters/PlayerCharacter.h"
#include "Characters/EnemyCharacter.h"
#include "Combat/StatsComponent.h"
#include "Combat/CombatComponent.h"
#include "Combat/LockOnComponent.h"
#include "Data/CharacterData.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"

void ADualityHUD::AddPopup(const UObject* WorldContext, const FVector& WorldLocation, const FString& Text, FColor Color)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	ADualityHUD* HUD = PC ? Cast<ADualityHUD>(PC->GetHUD()) : nullptr;
	if (HUD)
	{
		HUD->Popups.Add({ Text, WorldLocation, Color, static_cast<float>(World->GetTimeSeconds()) });
	}
}

void ADualityHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}

	const APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPawn());
	if (Player)
	{
		DrawEnemyBars(Player);
		DrawPlayerPanel(Player);
	}

	DrawPopups();

	if (bShowControls)
	{
		DrawControls();
	}

	if (Player && Player->IsDead())
	{
		DrawCenteredText(TEXT("DEFEATED"), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.4f, FLinearColor::Red, GEngine->GetLargeFont(), 3.f);
	}
}

void ADualityHUD::DrawPlayerPanel(const APlayerCharacter* Player)
{
	const UStatsComponent* Stats = Player->GetStats();
	const UCombatComponent* Combat = Player->GetCombat();
	const FCharacterStats& S = Stats->GetStats();
	UFont* Font = GEngine->GetMediumFont();

	float X = 40.f;
	float Y = 40.f;

	DrawText(FString::Printf(TEXT("%s   Lv %d"), *Player->GetCharacterData()->DisplayName.ToString(), Stats->GetLevel()),
		FLinearColor::White, X, Y, Font);
	Y += 26.f;

	DrawBar(X, Y, 300.f, 18.f, Stats->GetHP() / FMath::Max(S.MaxHP, 1.f), FLinearColor(0.2f, 0.85f, 0.3f),
		FString::Printf(TEXT("HP %.0f / %.0f"), Stats->GetHP(), S.MaxHP));
	Y += 22.f;
	DrawBar(X, Y, 300.f, 14.f, Stats->GetMP() / FMath::Max(S.MaxMP, 1.f), FLinearColor(0.25f, 0.5f, 1.f),
		FString::Printf(TEXT("MP %.0f / %.0f"), Stats->GetMP(), S.MaxMP));
	Y += 18.f;
	DrawBar(X, Y, 300.f, 10.f, Stats->GetLimit() / FMath::Max(Stats->GetMaxLimit(), 1.f), FLinearColor(1.f, 0.75f, 0.1f),
		Stats->GetLimit() >= Stats->GetMaxLimit() ? TEXT("LIMIT READY") : TEXT("Limit"));
	Y += 26.f;

	// Status lines
	if (Player->IsInCombat())
	{
		DrawText(TEXT("IN COMBAT"), FLinearColor(1.f, 0.3f, 0.3f), X, Y, Font);
		Y += 22.f;
	}
	if (Player->GetLockOn()->IsLockedOn())
	{
		DrawText(TEXT("LOCKED ON"), FLinearColor(1.f, 0.85f, 0.3f), X, Y, Font);
		Y += 22.f;
	}
	if (Combat->IsCounterWindowOpen())
	{
		DrawText(TEXT("COUNTER NOW!  (Light / Heavy)"), FLinearColor(0.3f, 1.f, 1.f), X, Y, Font);
		Y += 22.f;
	}
	if (Combat->GetState() == ECombatState::Charging)
	{
		DrawText(Combat->IsFullyCharged() ? TEXT("CHARGED - release!") : TEXT("Charging..."), FLinearColor(0.4f, 0.8f, 1.f), X, Y, Font);
		Y += 22.f;
	}

	// Hit counter on the right side
	if (const int32 Hits = Combat->GetHitCount(); Hits > 1)
	{
		DrawCenteredText(FString::Printf(TEXT("%d HITS"), Hits), Canvas->ClipX - 140.f, Canvas->ClipY * 0.3f,
			FLinearColor(1.f, 0.85f, 0.2f), GEngine->GetLargeFont(), 1.5f);
	}
}

void ADualityHUD::DrawEnemyBars(const APlayerCharacter* Player)
{
	const ACombatCharacter* LockTarget = Player->GetLockOn()->GetTarget();

	for (TActorIterator<AEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const AEnemyCharacter* Enemy = *It;
		if (Enemy->IsDead() || FVector::Dist(Enemy->GetActorLocation(), Player->GetActorLocation()) > 3000.f)
		{
			continue;
		}

		const FVector Screen = Project(Enemy->GetActorLocation() + FVector(0.f, 0.f, 120.f), true);
		if (Screen.Z <= 0.f)
		{
			continue; // Behind the camera.
		}

		const UStatsComponent* Stats = Enemy->GetStats();
		const float Fraction = Stats->GetHP() / FMath::Max(Stats->GetStats().MaxHP, 1.f);
		DrawBar(Screen.X - 40.f, Screen.Y, 80.f, 7.f, Fraction, FLinearColor(0.9f, 0.2f, 0.2f), TEXT(""));

		if (Enemy->bIsTrainingDummy)
		{
			DrawCenteredText(TEXT("Dummy"), Screen.X, Screen.Y - 16.f, FLinearColor::Gray, GEngine->GetSmallFont(), 1.f);
		}
		if (Enemy->GetCombat()->GetState() == ECombatState::Stunned)
		{
			DrawCenteredText(TEXT("STUNNED"), Screen.X, Screen.Y + 10.f, FLinearColor::Yellow, GEngine->GetSmallFont(), 1.f);
		}

		// Lock-on marker
		if (Enemy == LockTarget)
		{
			const FVector Center = Project(Enemy->GetActorLocation(), true);
			DrawCenteredText(TEXT("[  +  ]"), Center.X, Center.Y - 10.f, FLinearColor(1.f, 0.85f, 0.3f), GEngine->GetMediumFont(), 1.2f);
		}
	}
}

void ADualityHUD::DrawPopups()
{
	const float Now = GetWorld()->GetTimeSeconds();
	Popups.RemoveAll([this, Now](const FPopup& Popup) { return Now - Popup.StartTime > PopupDuration; });

	for (const FPopup& Popup : Popups)
	{
		const float Age = (Now - Popup.StartTime) / PopupDuration;
		const FVector Screen = Project(Popup.Location + FVector(0.f, 0.f, Age * 60.f), true);
		if (Screen.Z <= 0.f)
		{
			continue;
		}

		FLinearColor Color = FLinearColor(Popup.Color);
		Color.A = 1.f - Age;
		DrawCenteredText(Popup.Text, Screen.X, Screen.Y, Color, GEngine->GetMediumFont(), 1.3f);
	}
}

void ADualityHUD::DrawControls()
{
	static const TCHAR* Lines[] =
	{
		TEXT("CONTROLS            PlayStation    /  Keyboard + Mouse"),
		TEXT("Light attack        Square         /  Left mouse      (hold = charge)"),
		TEXT("Heavy attack        Triangle       /  Right mouse     (hold = charge)"),
		TEXT("Magic               Circle         /  E               (hold = charge)"),
		TEXT("Jump                X              /  Space"),
		TEXT("Dodge               R1             /  Left Shift"),
		TEXT("Block / parry       L1             /  Q"),
		TEXT("Lock on             R3             /  Middle mouse"),
		TEXT("Character menu      Options        /  C"),
		TEXT("Jump then Heavy = launcher.   In air: Light + Heavy = ground slam."),
	};

	UFont* Font = GEngine->GetSmallFont();
	const int32 Count = UE_ARRAY_COUNT(Lines);
	float Y = Canvas->ClipY - 20.f - Count * 15.f;
	for (const TCHAR* Line : Lines)
	{
		DrawText(Line, FLinearColor(1.f, 1.f, 1.f, 0.6f), 40.f, Y, Font);
		Y += 15.f;
	}
}

void ADualityHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color, const FString& Label)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 1.f, Y - 1.f, Width + 2.f, Height + 2.f);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.f, 1.f), Height);
	if (!Label.IsEmpty())
	{
		DrawText(Label, FLinearColor::White, X + 4.f, Y + Height * 0.5f - 7.f, GEngine->GetSmallFont());
	}
}

void ADualityHUD::DrawCenteredText(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale)
{
	float Width = 0.f;
	float Height = 0.f;
	GetTextSize(Text, Width, Height, Font, Scale);
	DrawText(Text, Color, X - Width * 0.5f, Y - Height * 0.5f, Font, Scale);
}
