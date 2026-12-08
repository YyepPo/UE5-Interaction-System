#include "InteractionOptionBlueprintLibrary.h"

bool UInteractionOptionBlueprintLibrary::CanInteractionOptionInteract(
	const FInteractionOption& InteractionOption,
	AActor* Interactor,
	AActor* InteractableActor)
{
	return InteractionOption.CanInteract(Interactor, InteractableActor).bCanInteract;
}
