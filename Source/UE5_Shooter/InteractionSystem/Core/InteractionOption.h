#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InteractionInfo.h"
#include "InteractionTypes.h"
#include "InteractionOption.generated.h"

class UInteractionCondition;
class UInteractionTrigger;
class UTexture2D;

/**
 * Static definition for one interaction choice on an interactable.
 *
 * This struct is intentionally configuration-only: no timers, no hold progress,
 * no mash counts, and no gameplay execution. UInteractorComponent owns runtime
 * state, trigger subclasses own behavior, and IInteractableReceiver owns the
 * gameplay reaction.
 */
USTRUCT(BlueprintType)
struct UE5_SHOOTER_API FInteractionOption
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FGameplayTag InteractionTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Interaction|Trigger")
	TObjectPtr<UInteractionTrigger> Trigger = nullptr;

	/** The option is offered only while the interactable has all of these state tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|State")
	FGameplayTagContainer RequiredStateTags;

	/** The option is hidden while the interactable has any of these state tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|State")
	FGameplayTagContainer BlockedStateTags;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Interaction|Conditions")
	TArray<TObjectPtr<UInteractionCondition>> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0"))
	int32 Priority = 0;
	
	/** Legacy UI bundle kept so existing Blueprint assets do not lose data immediately. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|UI|Legacy")
	FInteractionUI UIProperties;

	FInteractionResult CanInteract(AActor* Interactor, AActor* InteractableActor) const;

	FInteractionQuery MakeQuery(AActor* Interactor, AActor* InteractableActor) const;

	/** Builds a complete, multi-line debug dump of every property on this option. */
	FString ToDebugString() const;

	/** Prints every property to the Unreal log. */
	void PrintToLog() const;

	/** Prints every property on screen using GEngine->AddOnScreenDebugMessage. */
	void PrintToScreen(float DisplayTime = 5.f, FColor TextColor = FColor::Cyan) const;

	/** Convenience helper that prints every property to both log and screen. */
	void PrintDebug(float DisplayTime = 5.f, FColor TextColor = FColor::Cyan) const;
};


UENUM(BlueprintType)
enum class EInteractionState : uint8
{
	EIS_Available UMETA(DisplayName = "Available"),
	EIS_InProgress UMETA(DisplayName = "InProgress"),
	EIS_Locked UMETA(DisplayName = "Locked"),
	EIS_Completed UMETA(DisplayName = "Completed"),
	EIS_NONE UMETA(DisplayName = "None")
};