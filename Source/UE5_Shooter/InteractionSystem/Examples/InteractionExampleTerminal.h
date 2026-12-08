#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UE5_Shooter/InteractionSystem/Interfaces/InteractableReceiver.h"
#include "InteractionExampleTerminal.generated.h"

class UInteractableComponent;
class UStaticMeshComponent;

/** Example receiver exposing hold and mash options on the same actor. */
UCLASS()
class UE5_SHOOTER_API AInteractionExampleTerminal : public AActor, public IInteractableReceiver
{
	GENERATED_BODY()

public:
	AInteractionExampleTerminal();

	virtual void HandleInteraction_Implementation(AActor* Interactor, const FInteractionOption& InteractionOption) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInteractableComponent> InteractableComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FGameplayTag HoldHackTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FGameplayTag MashOverrideTag;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terminal")
	bool bActivated = false;
};
