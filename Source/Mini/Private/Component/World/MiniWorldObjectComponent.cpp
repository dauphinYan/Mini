#include "Component/World/MiniWorldObjectComponent.h"
#include "Components/LightComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Particles/ParticleSystemComponent.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"

void UMiniWorldObjectComponent::BeginPlay()
{
	Super::BeginPlay();

	bInitialCollisionEnabled = GetOwner()->GetActorEnableCollision();
	CacheManagedSubComponents();

	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->RegisterWorldObjectComponent(this);
	}
}

void UMiniWorldObjectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UMiniWorldDirectorSubsystem* Director = GetWorld()->GetSubsystem<UMiniWorldDirectorSubsystem>())
	{
		Director->UnregisterWorldObjectComponent(this);
	}

	Super::EndPlay(EndPlayReason);
}

void UMiniWorldObjectComponent::CacheManagedSubComponents()
{
	const AActor& Owner = *GetOwner();
	for (ULightComponent* Light : TInlineComponentArray<ULightComponent*>(&Owner))
	{
		ManagedLights.Add(Light);
	}

	for (UFXSystemComponent* Fx : TInlineComponentArray<UFXSystemComponent*>(&Owner))
	{
		ManagedFxComponents.Add(Fx);
	}

	if (EmissiveMaterialSlotIndex == INDEX_NONE)
	{
		return;
	}

	for (UMeshComponent* Mesh : TInlineComponentArray<UMeshComponent*>(&Owner))
	{
		if (EmissiveMaterialSlotIndex >= 0 && EmissiveMaterialSlotIndex < Mesh->GetNumMaterials())
		{
			if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(EmissiveMaterialSlotIndex))
			{
				EmissiveDynamicMaterials.Add(Material);
			}
		}
	}
}

void UMiniWorldObjectComponent::ApplyResolvedState(const FMiniWorldObjectResolvedState& State)
{
	AActor& Owner = *GetOwner();
	Owner.SetActorHiddenInGame(!State.bVisible);
	if (bDisableCollisionWhenHidden)
	{
		Owner.SetActorEnableCollision(State.bVisible && bInitialCollisionEnabled);
	}

	const bool bLit = State.bVisible && State.bLit;
	for (const TWeakObjectPtr<ULightComponent>& Light : ManagedLights)
	{
		if (Light.IsValid())
		{
			Light->SetVisibility(bLit);
		}
	}

	const bool bFxActive = State.bVisible && State.bFxActive;
	for (const TWeakObjectPtr<UFXSystemComponent>& Fx : ManagedFxComponents)
	{
		if (Fx.IsValid())
		{
			Fx->SetActive(bFxActive);
		}
	}

	const float EmissiveIntensity = bLit ? LitEmissiveIntensity : UnlitEmissiveIntensity;
	for (UMaterialInstanceDynamic* Material : EmissiveDynamicMaterials)
	{
		Material->SetScalarParameterValue(EmissiveParameterName, EmissiveIntensity);
	}
}
