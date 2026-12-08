#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UE5_Shooter/InteractionSystem/Interfaces/InteractableReceiver.h"
#include "InteractionExampleDoor.generated.h"

class UInteractableComponent;
class UPressInteractionTrigger;
class UStaticMeshComponent;

/** Example receiver: a press interaction toggles a door without framework-side actor casts. */
UCLASS()
class UE5_SHOOTER_API AInteractionExampleDoor : public AActor, public IInteractableReceiver
{
	GENERATED_BODY()

public:
	AInteractionExampleDoor();

	virtual void HandleInteraction_Implementation(AActor* Interactor, const FInteractionOption& InteractionOption) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInteractableComponent> InteractableComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FGameplayTag ToggleDoorTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	float OpenYaw = 90.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	bool bIsOpen = false;
};
