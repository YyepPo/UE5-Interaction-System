#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UE5_Shooter/InteractionSystem/Interfaces/InteractableReceiver.h"
#include "InteractionExamplePickup.generated.h"

class UInteractableComponent;
class UPressInteractionTrigger;
class UStaticMeshComponent;

/** Example receiver: item pickup reacts through IInteractableReceiver, then removes itself on authority. */
UCLASS()
class UE5_SHOOTER_API AInteractionExamplePickup : public AActor, public IInteractableReceiver
{
	GENERATED_BODY()

public:
	AInteractionExamplePickup();

	virtual void HandleInteraction_Implementation(AActor* Interactor, const FInteractionOption& InteractionOption) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInteractableComponent> InteractableComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FGameplayTag PickupTag;
};
