#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "InteractionOption.h"
#include "InteractionOptionBlueprintLibrary.generated.h"

/** Blueprint helpers for static interaction option definitions. */
UCLASS()
class UE5_SHOOTER_API UInteractionOptionBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Interaction|Option")
	static bool CanInteractionOptionInteract(
		const FInteractionOption& InteractionOption,
		AActor* Interactor,
		AActor* InteractableActor);
};
