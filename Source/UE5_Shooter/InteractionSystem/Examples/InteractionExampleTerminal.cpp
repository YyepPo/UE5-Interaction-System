#include "InteractionExampleTerminal.h"

#include "Components/StaticMeshComponent.h"
#include "UE5_Shooter/InteractionSystem/Components/InteractableComponent.h"
#include "UE5_Shooter/InteractionSystem/Triggers/HoldInteractionTrigger.h"
#include "UE5_Shooter/InteractionSystem/Triggers/MashInteractionTrigger.h"

AInteractionExampleTerminal::AInteractionExampleTerminal()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	SetRootComponent(MeshComponent);

	InteractableComponent = CreateDefaultSubobject<UInteractableComponent>(TEXT("InteractableComponent"));
	InteractableComponent->InteractablePriority = 50;

	HoldHackTag = FGameplayTag::RequestGameplayTag(TEXT("Interaction.Terminal.Hack"), false);
	MashOverrideTag = FGameplayTag::RequestGameplayTag(TEXT("Interaction.Terminal.Override"), false);

	UHoldInteractionTrigger* HoldTrigger = CreateDefaultSubobject<UHoldInteractionTrigger>(TEXT("TerminalHoldTrigger"));
	HoldTrigger->HoldTime = 2.5f;

	FInteractionOption HoldOption;
	HoldOption.InteractionTag = HoldHackTag;
	HoldOption.Priority = 20;
	HoldOption.Trigger = HoldTrigger;

	UMashTrigger* MashTrigger = CreateDefaultSubobject<UMashTrigger>(TEXT("TerminalMashTrigger"));

	FInteractionOption MashOption;
	MashOption.InteractionTag = MashOverrideTag;
	MashOption.Priority = 10;
	MashOption.Trigger = MashTrigger;

	InteractableComponent->InteractionOptions.Add(HoldOption);
	InteractableComponent->InteractionOptions.Add(MashOption);
}

void AInteractionExampleTerminal::HandleInteraction_Implementation(AActor* Interactor, const FInteractionOption& InteractionOption)
{
	if (HasAuthority() == false)
	{
		return;
	}

	if (InteractionOption.InteractionTag == HoldHackTag || InteractionOption.InteractionTag == MashOverrideTag)
	{
		bActivated = true;
	}
}
