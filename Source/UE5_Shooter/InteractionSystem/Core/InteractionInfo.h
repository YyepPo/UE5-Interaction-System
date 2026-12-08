#pragma once

#include "CoreMinimal.h"
#include "InteractionTypes.h"

#include "InteractionInfo.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class EActionTriggerType : uint8
{
	ETP_None UMETA(DisplayName = "None"),
	ETP_Press UMETA(DisplayName = "Press"),
	ETP_Hold UMETA(DisplayName = "Hold"),
	ETP_Mash UMETA(DisplayName = "Mash"),
	ETP_Tap UMETA(DisplayName = "Tap")
};

USTRUCT(BlueprintType)
struct FInteractionUI
{
	GENERATED_BODY()
	
public:

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "UI")
	FText DisplayName;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "UI")
	FText DisplayDescription;

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "UI")
	TObjectPtr<UTexture2D> Icon;
};

USTRUCT(BlueprintType)
struct FInteractionDisplayData
{
	GENERATED_BODY();
	
public:
	
	UPROPERTY(BlueprintReadOnly,Category = "UI")
	FInteractionUI InteractionUIProperties;

	UPROPERTY(BlueprintReadWrite,Category = "UI")
	FText InteractionOptionDisplayText;

	UPROPERTY(BlueprintReadOnly,Category = "UI")
	FVector InteractableWorldLocation = FVector::Zero();

	UPROPERTY(BlueprintReadOnly,Category = "UI")
	EActionTriggerType InteractionTriggerType = EActionTriggerType::ETP_None;
	
	UPROPERTY(BlueprintReadOnly,Category = "UI")
	FInteractionTriggerRuntimeState InteractionTriggerRuntimeState;

	UPROPERTY(BlueprintReadOnly,Category = "UI")
	FGameplayTag InteractionTag;
};

/** Defines how the interactor scores and selects the best interactable candidate
when multiple interactables are detected in the interaction range.
Each mode represents a different strategy for balancing distance and priority,
allowing designers to tune the interaction feel per game type without touching code. */
UENUM(BlueprintType)
enum class EInteractableScoringMode : uint8
{
	/** Focuses the closest interactable regardless of priority.
	* Best used for simple games or debugging distance behavior.*/
	DistanceOnly                UMETA(DisplayName = "Distance Only"),
	
	/** Distance is the primary factor, priority acts as a tiebreaker.
	* Best used when proximity should feel natural but important items
	* can still win when two actors are roughly the same distance away
	* (within the interactor's SameDistanceTolerance).*/
	Distance_And_Priority       UMETA(DisplayName = "Distance and Priority "),
	
	/** Focuses the highest priority interactable regardless of distance.
	* Best used for quest-critical items or scripted interaction sequences
	* where designers need full control over what gets focused. */
	PriorityOnly				UMETA(DisplayName = "Priority Only"),
	
	/** Priority is the primary factor, distance acts as a tiebreaker.
    * Best used for RPGs or story-driven games where important items
    * should always win focus over nearby clutter. */
	Priority_And_Distance		UMETA(DisplayName = "Priority And Distance"),
	
	/** Uses a distance threshold to determine scoring behavior.
	* Inside the threshold: priority wins. Outside the threshold: distance wins.
	* Best used for open world survival games where nearby items compete
	* by priority but distant items are judged purely by proximity. */
	HybridThreshold				UMETA(DisplayName = "Hybrid Threshold"),

	ScreenCenterProximity
};

