// Canvas HUD. See NPHUD.h.

#include "NPHUD.h"
#include "NPCombatComponent.h"
#include "NPHeroCharacter.h"
#include "NPMissionSubsystem.h"
#include "NPProgressionSubsystem.h"
#include "NPWorldSubsystem.h"
#include "Core/NPGameInstance.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

ANPHUD::ANPHUD()
{
}

void ANPHUD::DrawHUD()
{
	Super::DrawHUD();

	if (Canvas == nullptr)
	{
		return;
	}
	if (HudFont == nullptr && GEngine != nullptr)
	{
		HudFont = GEngine->GetMediumFont();
	}

	DrawHeroStatus();
	DrawMissionTracker();
	DrawWorldStatus();
	DrawSpiderSense();
	DrawCrosshair();
	DrawGameOver();
}

void ANPHUD::DrawBar(float X, float Y, float Width, float Height, double Fraction, const FLinearColor& Color)
{
	const float Clamped = FMath::Clamp(static_cast<float>(Fraction), 0.0f, 1.0f);
	DrawRect(BackgroundColor, X, Y, Width, Height);
	DrawRect(Color, X + 2.0f, Y + 2.0f, (Width - 4.0f) * Clamped, Height - 4.0f);
}

void ANPHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale)
{
	DrawText(Text, Color, X, Y, HudFont, Scale, false);
}

void ANPHUD::DrawHeroStatus()
{
	const ACharacter* HeroCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	const ANPHeroCharacter* Hero = Cast<ANPHeroCharacter>(HeroCharacter);
	const UNPCombatComponent* Combat = (Hero != nullptr) ? Hero->GetCombatComponent() : nullptr;
	if (Combat == nullptr)
	{
		return;
	}

	const float BarWidth = 320.0f;
	const float Left = 40.0f;
	const float Bottom = Canvas->ClipY - 90.0f;

	DrawBar(Left, Bottom, BarWidth, 22.0f, Combat->GetHealth() / FMath::Max(1.0, Combat->GetMaxHealth()), HealthColor);
	DrawLabel(FString::Printf(TEXT("CAN  %d / %d"), FMath::RoundToInt(Combat->GetHealth()), FMath::RoundToInt(Combat->GetMaxHealth())), Left + 8.0f, Bottom + 2.0f, TextColor, 0.9f);

	DrawBar(Left, Bottom + 30.0f, BarWidth, 14.0f, Combat->GetFocus() / FMath::Max(1.0, Combat->GetMaxFocus()), FocusColor);
	const bool bFinisherReady = Combat->GetFocus() >= Combat->GetMaxFocus();
	DrawLabel(bFinisherReady ? TEXT("ODAK  hazır (F)") : TEXT("ODAK"), Left + 8.0f, Bottom + 30.0f, bFinisherReady ? FLinearColor::Yellow : TextColor, 0.8f);

	if (Combat->GetComboCount() > 1)
	{
		DrawLabel(FString::Printf(TEXT("%d x KOMBO"), Combat->GetComboCount()), Canvas->ClipX - 220.0f, Canvas->ClipY * 0.45f, FLinearColor::Yellow, 1.4f);
	}
	if (Combat->IsSlowMotionActive())
	{
		DrawLabel(TEXT("KUSURSUZ KAÇIŞ"), Canvas->ClipX * 0.5f - 90.0f, Canvas->ClipY * 0.7f, FLinearColor(0.4f, 0.8f, 1.0f, 1.0f), 1.2f);
	}

	// Level and XP.
	if (const UNPGameInstance* GameInstance = UNPGameInstance::Get(this))
	{
		if (const UNPProgressionSubsystem* Progression = GameInstance->GetSubsystem<UNPProgressionSubsystem>())
		{
			const int32 ToNext = FMath::Max(1, Progression->GetXPToNextLevel());
			DrawLabel(FString::Printf(TEXT("Seviye %d"), Progression->GetLevel()), Left, Bottom - 28.0f, TextColor, 0.9f);
			DrawBar(Left + 90.0f, Bottom - 24.0f, BarWidth - 90.0f, 10.0f, static_cast<double>(Progression->GetXP()) / ToNext, FLinearColor(0.6f, 0.9f, 0.3f, 1.0f));
		}
	}
}

void ANPHUD::DrawMissionTracker()
{
	const UNPGameInstance* GameInstance = UNPGameInstance::Get(this);
	const UNPMissionSubsystem* Missions = (GameInstance != nullptr) ? GameInstance->GetSubsystem<UNPMissionSubsystem>() : nullptr;
	if (Missions == nullptr || Missions->GetActiveMissionId() == 0)
	{
		return;
	}

	float Y = 40.0f;
	DrawLabel(Missions->GetActiveMissionTitle(), 40.0f, Y, FLinearColor::Yellow, 1.1f);
	Y += 28.0f;

	for (int32 ObjectiveId : Missions->GetActiveObjectiveIds())
	{
		const int32 Progress = Missions->GetObjectiveProgress(ObjectiveId);
		const int32 Required = FMath::Max(1, Missions->GetObjectiveRequiredCount(ObjectiveId));
		const bool bDone = Missions->IsObjectiveComplete(ObjectiveId);
		const FString Line = (Required > 1)
			? FString::Printf(TEXT("%s %s (%d/%d)"), bDone ? TEXT("[x]") : TEXT("[ ]"), *Missions->GetObjectiveTitle(ObjectiveId), Progress, Required)
			: FString::Printf(TEXT("%s %s"), bDone ? TEXT("[x]") : TEXT("[ ]"), *Missions->GetObjectiveTitle(ObjectiveId));
		DrawLabel(Line, 48.0f, Y, bDone ? FLinearColor(0.5f, 1.0f, 0.5f, 1.0f) : TextColor, 0.95f);
		Y += 22.0f;
	}

	if (Missions->IsActiveMissionReadyToComplete())
	{
		DrawLabel(TEXT("Görev tamamlanmaya hazır"), 48.0f, Y + 4.0f, FLinearColor(0.5f, 1.0f, 0.5f, 1.0f), 0.95f);
	}
}

void ANPHUD::DrawWorldStatus()
{
	const UNPWorldSubsystem* World = UNPWorldSubsystem::Get(this);
	if (World == nullptr)
	{
		return;
	}
	const int32 Hour = FMath::FloorToInt(World->GetHour());
	const int32 Minute = FMath::FloorToInt((World->GetHour() - Hour) * 60.0);
	const FString ClockText = FString::Printf(TEXT("%02d:%02d  Gün %d"), Hour, Minute, World->GetDay());
	DrawLabel(ClockText, Canvas->ClipX - 200.0f, 40.0f, TextColor, 1.0f);
}

void ANPHUD::DrawSpiderSense()
{
	const ACharacter* HeroCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	const ANPHeroCharacter* Hero = Cast<ANPHeroCharacter>(HeroCharacter);
	const UNPCombatComponent* Combat = (Hero != nullptr) ? Hero->GetCombatComponent() : nullptr;
	if (Combat == nullptr || !Combat->GetSpiderSense().bHasThreat)
	{
		return;
	}

	// Warning bands at the top and bottom of the screen, stronger as the threat gets closer.
	const float Intensity = FMath::Clamp(Combat->GetSpiderSenseIntensity(), 0.0f, 1.0f);
	const float BandHeight = 10.0f + 26.0f * Intensity;
	FLinearColor Color = WarningColor;
	Color.A = 0.25f + 0.55f * Intensity;
	DrawRect(Color, 0.0f, 0.0f, Canvas->ClipX, BandHeight);
	DrawRect(Color, 0.0f, Canvas->ClipY - BandHeight, Canvas->ClipX, BandHeight);

	if (Combat->IsPerfectDodgeWindow())
	{
		DrawLabel(TEXT("KAÇIN!"), Canvas->ClipX * 0.5f - 45.0f, Canvas->ClipY * 0.3f, FLinearColor::Yellow, 1.6f);
	}
}

void ANPHUD::DrawCrosshair()
{
	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;
	const FLinearColor Color(1.0f, 1.0f, 1.0f, 0.7f);
	DrawLine(CenterX - 8.0f, CenterY, CenterX - 3.0f, CenterY, Color, 1.5f);
	DrawLine(CenterX + 3.0f, CenterY, CenterX + 8.0f, CenterY, Color, 1.5f);
	DrawLine(CenterX, CenterY - 8.0f, CenterX, CenterY - 3.0f, Color, 1.5f);
	DrawLine(CenterX, CenterY + 3.0f, CenterX, CenterY + 8.0f, Color, 1.5f);
}

void ANPHUD::DrawGameOver()
{
	const ACharacter* HeroCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	const ANPHeroCharacter* Hero = Cast<ANPHeroCharacter>(HeroCharacter);
	const UNPCombatComponent* Combat = (Hero != nullptr) ? Hero->GetCombatComponent() : nullptr;
	if (Combat == nullptr || !Combat->IsDefeated())
	{
		return;
	}
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);
	DrawLabel(TEXT("YENİLDİN"), Canvas->ClipX * 0.5f - 90.0f, Canvas->ClipY * 0.45f, FLinearColor::Red, 2.0f);
}
