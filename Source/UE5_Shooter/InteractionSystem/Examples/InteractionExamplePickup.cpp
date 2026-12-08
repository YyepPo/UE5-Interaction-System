#include "InteractionExamplePickup.h"

#include "Components/StaticMeshComponent.h"
#include "UE5_Shooter/InteractionSystem/Components/InteractableComponent.h"
#include "UE5_Shooter/InteractionSystem/Triggers/PressInteractionTrigger.h"

AInteractionExamplePickup::AInteractionExamplePickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	SetRootComponent(MeshComponent);

	InteractableComponent = CreateDefaultSubobject<UInteractableComponent>(TEXT("InteractableComponent"));
	InteractableComponent->InteractablePriority = 15;

	PickupTag = FGameplayTag::RequestGameplayTag(TEXT("Interaction.Item.Pickup"), false);

	FInteractionOption PickupOption;
	PickupOption.InteractionTag = PickupTag;
	PickupOption.Priority = 5;
	PickupOption.Trigger = CreateDefaultSubobject<UPressInteractionTrigger>(TEXT("PickupPressTrigger"));

	InteractableComponent->InteractionOptions.Add(PickupOption);
}

void AInteractionExamplePickup::HandleInteraction_Implementation(AActor* Interactor, const FInteractionOption& InteractionOption)
{
	if (HasAuthority() == false || InteractionOption.InteractionTag != PickupTag)
	{
		return;
	}

	// Inventory ownership is game-specific. This example only proves the interface dispatch point.
	Destroy();
}
