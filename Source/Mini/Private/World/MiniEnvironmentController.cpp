#include "World/MiniEnvironmentController.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Data/World/MiniWorldTypes.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "Particles/ParticleSystemComponent.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

void AMiniEnvironmentController::BeginPlay()
{
	Super::BeginPlay();

	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->RegisterEnvironmentController(this);
	}
}

void AMiniEnvironmentController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->UnregisterEnvironmentController(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AMiniEnvironmentController::ApplyEnvironmentState(const FMiniEnvironmentResolvedState& EnvState,
	const FMiniEnvironmentPresetParams& PresetParams)
{
	if (IsValid(SunLight))
	{
		UDirectionalLightComponent* Light = SunLight->GetComponent();
		Light->SetWorldRotation(PresetParams.SunRotation);
		Light->SetIntensity(PresetParams.SunIntensity);
		Light->SetLightColor(PresetParams.SunLightColor);
	}

	if (IsValid(SkyLight))
	{
		USkyLightComponent* Light = SkyLight->GetLightComponent();
		Light->SetIntensity(PresetParams.SkyLightIntensity);
		Light->SetLightColor(PresetParams.SkyLightColor);
	}

	if (IsValid(HeightFog))
	{
		UExponentialHeightFogComponent* Fog = HeightFog->GetComponent();
		Fog->SetFogDensity(PresetParams.FogDensity);
		Fog->SetFogInscatteringColor(PresetParams.FogInscatteringColor);
	}

	if (IsValid(PostProcessVolume))
	{
		PostProcessVolume->Settings.bOverride_AutoExposureBias = true;
		PostProcessVolume->Settings.AutoExposureBias = PresetParams.ExposureBias;
	}

	if (UFXSystemComponent* RainFx = Cast<UFXSystemComponent>(RainFxComponent.GetComponent(this)))
	{
		RainFx->SetActive(EnvState.bEnableRainFx);
	}

	if (UFXSystemComponent* FestivalFx = Cast<UFXSystemComponent>(FestivalFxComponent.GetComponent(this)))
	{
		FestivalFx->SetActive(EnvState.bEnableFestivalFx);
	}
}
