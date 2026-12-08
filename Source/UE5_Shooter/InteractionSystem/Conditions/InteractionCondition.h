#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "UObject/Object.h"
#include "UE5_Shooter/InteractionSystem/Core/InteractionTypes.h"
#include "InteractionCondition.generated.h"

/**
 * Base class for composable interaction validation.
 *
 * Conditions answer one question: "is this option currently allowed?" They do
 * not read input, advance hold/mash progress, or execute gameplay behavior.
 *
 * FInteractionOption::CanInteract calls CheckInteraction. The base CheckInteraction
 * calls CanInteract, so a condition (C++ or Blueprint) only has to override CanInteract
 * and set FailureReason. Conditions that build their own reason text override
 * CheckInteraction and make CanInteract return its result.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class UE5_SHOOTER_API UInteractionCondition : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction|Condition")
	bool CanInteract(const FInteractionQuery& Query) const;
	virtual bool CanInteract_Implementation(const FInteractionQuery& Query) const;

	/** Full result with a reason the UI can show. */
	virtual FInteractionResult CheckInteraction(const FInteractionQuery& Query) const;

protected:
	/** Shown to the player when CanInteract fails and the condition does not build its own reason. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition")
	FText FailureReason = NSLOCTEXT("InteractionSystem", "ConditionFailed", "Unavailable");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition")
	EInteractionFailureType FailureType = EInteractionFailureType::Generic;

	/** True when both actors in the query are valid. */
	static bool HasValidActors(const FInteractionQuery& Query);
};

/** Allows interaction only while the interactor is close enough to the target actor. */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class UE5_SHOOTER_API UInteractionDistanceCondition : public UInteractionCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition", meta = (ClampMin = "0.1", Units = "cm"))
	float MaxDistance = 250.f;

	virtual bool CanInteract_Implementation(const FInteractionQuery& Query) const override;
	virtual FInteractionResult CheckInteraction(const FInteractionQuery& Query) const override;
};

/**
 * Allows interaction based on gameplay tags exposed through IGameplayTagAssetInterface.
 * An actor without the interface has no tags: it fails any Required set and passes any Blocked set.
 */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class UE5_SHOOTER_API UInteractionGameplayTagCondition : public UInteractionCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition")
	FGameplayTagContainer RequiredInteractorTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition")
	FGameplayTagContainer BlockedInteractorTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition")
	FGameplayTagContainer RequiredInteractableTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition")
	FGameplayTagContainer BlockedInteractableTags;

	virtual bool CanInteract_Implementation(const FInteractionQuery& Query) const override;
	virtual FInteractionResult CheckInteraction(const FInteractionQuery& Query) const override;
};

/**
 * Allows interaction only when a trace from the interactor's eyes to the target is unobstructed.
 * A blocking hit on the target itself counts as unobstructed. Uses FailureReason when blocked.
 */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class UE5_SHOOTER_API UInteractionLineOfSightCondition : public UInteractionCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Condition", meta = (ClampMin = "0.0", Units = "cm"))
	float TargetHeightOffset = 50.f;

	virtual bool CanInteract_Implementation(const FInteractionQuery& Query) const override;
};
