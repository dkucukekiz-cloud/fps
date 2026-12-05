// Settings subsystem implementation.

#include "Core/NPSettingsSubsystem.h"
#include "Core/NPSaveGame.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "NightPatrol.h"
#include "RHI.h"

namespace NPSettingsPrivate
{
	static const FString SettingsSlotName = TEXT("NP_Settings");
	static constexpr int32 UserIndex = 0;
}

void UNPSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNPSettingsSubsystem::LoadAndApplySettings()
{
	if (!LoadSettings())
	{
		CaptureDefaultsFromEngine();
	}
	ApplySettings();
}

void UNPSettingsSubsystem::UpdateSettings(const FNPSettings& NewSettings)
{
	Settings = NewSettings;
	ApplySettings();
	SaveSettings();
}

void UNPSettingsSubsystem::SetGraphicsPreset(ENPGraphicsPreset Preset)
{
	Settings.GraphicsPreset = Preset;
	ApplySettings();
	SaveSettings();
}

bool UNPSettingsSubsystem::LoadSettings()
{
	if (!UGameplayStatics::DoesSaveGameExist(NPSettingsPrivate::SettingsSlotName, NPSettingsPrivate::UserIndex))
	{
		return false;
	}

	const UNPSettingsSaveGame* Loaded = Cast<UNPSettingsSaveGame>(
		UGameplayStatics::LoadGameFromSlot(NPSettingsPrivate::SettingsSlotName, NPSettingsPrivate::UserIndex));
	if (Loaded == nullptr)
	{
		UE_LOG(LogNightPatrol, Warning, TEXT("Settings slot exists but could not be read; using defaults."));
		return false;
	}

	Settings = Loaded->Settings;
	return true;
}

bool UNPSettingsSubsystem::SaveSettings()
{
	UNPSettingsSaveGame* SaveObject = Cast<UNPSettingsSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UNPSettingsSaveGame::StaticClass()));
	if (SaveObject == nullptr)
	{
		return false;
	}

	SaveObject->Settings = Settings;
	const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveObject, NPSettingsPrivate::SettingsSlotName, NPSettingsPrivate::UserIndex);

	if (UGameUserSettings* GameUserSettings = UGameUserSettings::GetGameUserSettings())
	{
		GameUserSettings->SaveSettings();
	}
	return bSaved;
}

void UNPSettingsSubsystem::CaptureDefaultsFromEngine()
{
	if (const UGameUserSettings* GameUserSettings = UGameUserSettings::GetGameUserSettings())
	{
		const FIntPoint Resolution = GameUserSettings->GetScreenResolution();
		if (Resolution.X > 0 && Resolution.Y > 0)
		{
			Settings.ResolutionX = Resolution.X;
			Settings.ResolutionY = Resolution.Y;
		}
		Settings.bFullscreen = GameUserSettings->GetFullscreenMode() != EWindowMode::Windowed;
		Settings.bVSync = GameUserSettings->GetVSyncEnabled();
		Settings.FrameRateLimit = GameUserSettings->GetFrameRateLimit();
	}
}

void UNPSettingsSubsystem::ApplySettings()
{
	ApplyDisplaySettings();
	ApplyGraphicsSettings();

	if (UGameUserSettings* GameUserSettings = UGameUserSettings::GetGameUserSettings())
	{
		GameUserSettings->ApplySettings(false);
	}

	OnSettingsChanged.Broadcast(Settings);
}

void UNPSettingsSubsystem::ApplyDisplaySettings()
{
	UGameUserSettings* GameUserSettings = UGameUserSettings::GetGameUserSettings();
	if (GameUserSettings == nullptr)
	{
		return;
	}

	GameUserSettings->SetFullscreenMode(Settings.bFullscreen ? EWindowMode::Fullscreen : EWindowMode::Windowed);
	GameUserSettings->SetScreenResolution(FIntPoint(FMath::Max(Settings.ResolutionX, 640), FMath::Max(Settings.ResolutionY, 360)));
	GameUserSettings->SetVSyncEnabled(Settings.bVSync);
	GameUserSettings->SetFrameRateLimit(FMath::Max(Settings.FrameRateLimit, 0.0f));
}

void UNPSettingsSubsystem::ApplyGraphicsSettings()
{
	UGameUserSettings* GameUserSettings = UGameUserSettings::GetGameUserSettings();
	if (GameUserSettings == nullptr)
	{
		return;
	}

	if (Settings.GraphicsPreset == ENPGraphicsPreset::Custom)
	{
		// Custom: the player picks every scalability category; renderer switches stay as they are.
		UE_LOG(LogNightPatrol, Log, TEXT("Graphics preset Custom: scalability categories are left to the player."));
		return;
	}

	const bool bAdvancedHardware = IsHardwareCapableOfAdvancedRendering();

	int32 ScalabilityLevel = 2; // High
	switch (Settings.GraphicsPreset)
	{
	case ENPGraphicsPreset::Low:
		ScalabilityLevel = 0;
		break;
	case ENPGraphicsPreset::Medium:
		ScalabilityLevel = 1;
		break;
	case ENPGraphicsPreset::High:
		ScalabilityLevel = 2;
		break;
	case ENPGraphicsPreset::Ultra:
		ScalabilityLevel = 3;
		break;
	default:
		break;
	}

	if (!bAdvancedHardware)
	{
		// Lumen, Nanite and Virtual Shadow Maps need Shader Model 6. Never force them on.
		ScalabilityLevel = 0;
	}

	// Engine scalability groups: textures, shadows, post process, effects, foliage, view distance.
	GameUserSettings->SetOverallScalabilityLevel(ScalabilityLevel);

	// Renderer switches owned by this subsystem. They are applied with ECVF_SetByCode so that the
	// preset wins over the project settings and the scalability groups (both use a lower priority).
	// A console command typed by the user still overrides them.
	const bool bAdvancedFeatures = bAdvancedHardware && ScalabilityLevel >= 1;
	SetCVarInt(TEXT("r.DynamicGlobalIllumination.Method"), bAdvancedFeatures ? 1 : 0);            // 1 = Lumen
	SetCVarInt(TEXT("r.ReflectionMethod"), bAdvancedFeatures ? 1 : (ScalabilityLevel >= 1 ? 2 : 0)); // 1 = Lumen, 2 = SSR
	SetCVarInt(TEXT("r.Shadow.Virtual.Enable"), bAdvancedFeatures ? 1 : 0);
	SetCVarInt(TEXT("r.Nanite"), bAdvancedFeatures ? 1 : 0);
	SetCVarInt(TEXT("r.AntiAliasingMethod"), ScalabilityLevel >= 2 ? 4 : (ScalabilityLevel == 1 ? 2 : 1)); // 4 = TSR, 2 = TAA, 1 = FXAA
	SetCVarInt(TEXT("r.VolumetricFog"), ScalabilityLevel >= 2 ? 1 : 0);
	SetCVarInt(TEXT("r.MotionBlurQuality"), Settings.bMotionBlur ? (ScalabilityLevel >= 2 ? 4 : 2) : 0);
	SetCVarFloat(TEXT("r.ScreenPercentage"), FMath::Clamp(Settings.RenderScale, 25.0f, 200.0f));

	if (ScalabilityLevel >= 3)
	{
		SetCVarInt(TEXT("r.Lumen.Reflections.Quality"), 2);
		SetCVarFloat(TEXT("r.Shadow.Virtual.ResolutionScale"), 2.0f);
	}

	UE_LOG(LogNightPatrol, Log, TEXT("Applied graphics preset %d (scalability %d, advanced hardware %s)."),
		static_cast<int32>(Settings.GraphicsPreset), ScalabilityLevel, bAdvancedHardware ? TEXT("yes") : TEXT("no"));
}

bool UNPSettingsSubsystem::IsHardwareCapableOfAdvancedRendering() const
{
	// GMaxRHIFeatureLevel is SM6 only on DirectX 12 / Vulkan devices with Shader Model 6 support.
	return GMaxRHIFeatureLevel >= ERHIFeatureLevel::SM6;
}

void UNPSettingsSubsystem::SetCVarInt(const TCHAR* Name, int32 Value)
{
	if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		Variable->Set(Value, ECVF_SetByCode);
	}
}

void UNPSettingsSubsystem::SetCVarFloat(const TCHAR* Name, float Value)
{
	if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		Variable->Set(Value, ECVF_SetByCode);
	}
}
