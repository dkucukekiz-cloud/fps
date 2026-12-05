// Settings subsystem: graphics presets, display, input and audio settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/NPTypes.h"
#include "NPSettingsSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNPOnSettingsChanged, const FNPSettings&, NewSettings);

/**
 * Loads, stores and applies user settings.
 *  - Graphics presets map to the engine scalability levels plus a small set of console variables.
 *    Features the hardware cannot run are never forced on (see IsHardwareCapableOfAdvancedRendering).
 *  - Audio volumes are broadcast through OnSettingsChanged; the audio module owns the sound mix.
 */
UCLASS()
class NIGHTPATROL_API UNPSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "NightPatrol|Settings")
	FNPSettings GetSettings() const { return Settings; }

	const FNPSettings& GetSettingsRef() const { return Settings; }

	/** Replaces the whole settings block, applies it and saves it. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Settings")
	void UpdateSettings(const FNPSettings& NewSettings);

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Settings")
	void SetGraphicsPreset(ENPGraphicsPreset Preset);

	/** Applies the current settings to the engine. Does not write to disk. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Settings")
	void ApplySettings();

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Settings")
	bool SaveSettings();

	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Settings")
	bool LoadSettings();

	/** Loads the stored settings (or defaults) and applies them. Called once at start-up. */
	UFUNCTION(BlueprintCallable, Category = "NightPatrol|Settings")
	void LoadAndApplySettings();

	/**
	 * True when the rendering device supports Shader Model 6, which Lumen, Nanite and Virtual Shadow
	 * Maps need. False means the game must fall back to the Low preset.
	 */
	UFUNCTION(BlueprintPure, Category = "NightPatrol|Settings")
	bool IsHardwareCapableOfAdvancedRendering() const;

	UPROPERTY(BlueprintAssignable, Category = "NightPatrol|Settings")
	FNPOnSettingsChanged OnSettingsChanged;

private:
	void CaptureDefaultsFromEngine();
	void ApplyDisplaySettings();
	void ApplyGraphicsSettings();
	void SetCVarInt(const TCHAR* Name, int32 Value);
	void SetCVarFloat(const TCHAR* Name, float Value);

	UPROPERTY(Transient)
	FNPSettings Settings;
};
