// In-game HUD drawn with the canvas: health, focus, combo, Spider-Sense warning, mission tracker,
// clock and weather. It reads the gameplay subsystems; it owns no state.
// A UMG version with the same information is added when the widget art exists.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"

#include "NPHUD.generated.h"

class UFont;

UCLASS()
class NIGHTPATROLUI_API ANPHUD : public AHUD
{
	GENERATED_BODY()

public:
	ANPHUD();

	virtual void DrawHUD() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|HUD")
	FLinearColor HealthColor = FLinearColor(0.85f, 0.12f, 0.12f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|HUD")
	FLinearColor FocusColor = FLinearColor(0.20f, 0.55f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|HUD")
	FLinearColor BackgroundColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.55f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|HUD")
	FLinearColor TextColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NightPatrol|HUD")
	FLinearColor WarningColor = FLinearColor(1.0f, 0.15f, 0.1f, 0.8f);

private:
	void DrawBar(float X, float Y, float Width, float Height, double Fraction, const FLinearColor& Color);
	void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale = 1.0f);
	void DrawHeroStatus();
	void DrawMissionTracker();
	void DrawWorldStatus();
	void DrawSpiderSense();
	void DrawCrosshair();
	void DrawGameOver();

	UPROPERTY(Transient)
	TObjectPtr<UFont> HudFont;
};
