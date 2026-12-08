#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "UE5_Shooter/InteractionSystem/Core/InteractionOption.h"
#include "InteractableReceiver.generated.h"

UINTERFACE(Blueprintable)
class UE5_SHOOTER_API UInteractableReceiver : public UInterface
{
	GENERATED_BODY()
};

/**
 * Gameplay reaction endpoint for interactions.
 *
 * The framework never casts to doors, pickups, NPCs, or other actor types.
 * Actors opt in by implementing this interface and react to the selected
 * FInteractionOption however their gameplay requires.
 */
class UE5_SHOOTER_API IInteractableReceiver
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void HandleInteraction(AActor* Interactor,const FInteractionOption& InteractionOption);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FInteractionUI GetInfo() const;
};
