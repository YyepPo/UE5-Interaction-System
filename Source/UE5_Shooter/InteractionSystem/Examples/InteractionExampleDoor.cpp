#include "InteractionExampleDoor.h"

#include "Components/StaticMeshComponent.h"
#include "UE5_Shooter/InteractionSystem/Components/InteractableComponent.h"
#include "UE5_Shooter/InteractionSystem/Triggers/PressInteractionTrigger.h"

AInteractionExampleDoor::AInteractionExampleDoor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	SetRootComponent(DoorMesh);

	InteractableComponent = CreateDefaultSubobject<UInteractableComponent>(TEXT("InteractableComponent"));
	InteractableComponent->InteractablePriority = 25;

	ToggleDoorTag = FGameplayTag::RequestGameplayTag(TEXT("Interaction.Door.Toggle"), false);

	FInteractionOption ToggleOption;
	ToggleOption.InteractionTag = ToggleDoorTag;
	ToggleOption.Priority = 10;
	ToggleOption.Trigger = CreateDefaultSubobject<UPressInteractionTrigger>(TEXT("DoorPressTrigger"));

	InteractableComponent->InteractionOptions.Add(ToggleOption);
}

void AInteractionExampleDoor::HandleInteraction_Implementation(AActor* Interactor, const FInteractionOption& InteractionOption)
{
	if (HasAuthority() == false || InteractionOption.InteractionTag != ToggleDoorTag)
	{
		return;
	}

	bIsOpen = !bIsOpen;

	const FRotator NewRotation = bIsOpen
		? FRotator(0.f, OpenYaw, 0.f)
		: FRotator::ZeroRotator;

	DoorMesh->SetRelativeRotation(NewRotation);
}
