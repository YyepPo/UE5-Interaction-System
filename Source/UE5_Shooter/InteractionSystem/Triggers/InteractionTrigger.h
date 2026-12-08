#pragma once

#include "CoreMinimal.h"
#include "UE5_Shooter/InteractionSystem/Core/InteractionInfo.h"
#include "UObject/Object.h"
#include "UE5_Shooter/InteractionSystem/Core/InteractionTypes.h"
#include "InteractionTrigger.generated.h"

/**
 * Static trigger behavior used by interaction options.
 *
 * Never store hold progress, mash counts, timers, or per-player input state in
 * subclasses. All mutable data is passed in through FInteractionTriggerRuntimeState
 * and is owned by UInteractorComponent.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class UE5_SHOOTER_API UInteractionTrigger : public UObject
{
	GENERATED_BODY()

public:
		
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction|Trigger")
	EInteractionTriggerState StartTrigger(
		const FInteractionTriggerContext& Context,
		UPARAM(ref) FInteractionTriggerRuntimeState& RuntimeState);
	virtual EInteractionTriggerState StartTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction|Trigger")
	EInteractionTriggerState StopTrigger(
		const FInteractionTriggerContext& Context,
		UPARAM(ref) FInteractionTriggerRuntimeState& RuntimeState) const;
	virtual EInteractionTriggerState StopTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction|Trigger")
	EInteractionTriggerState UpdateTrigger(
		const FInteractionTriggerContext& Context,
		UPARAM(ref) FInteractionTriggerRuntimeState& RuntimeState) const;
	virtual EInteractionTriggerState UpdateTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) const;

	UFUNCTION(BlueprintNativeEvent)
	EInteractionTriggerState TickTrigger(
		FInteractionTriggerRuntimeState& RuntimeState,
		float DeltaTime);
	virtual EInteractionTriggerState TickTrigger_Implementation(FInteractionTriggerRuntimeState& RuntimeState,
		float DeltaTime);
	
	UFUNCTION(BlueprintCallable,BlueprintPure, Category = "UI")
	virtual FText GetPromptText();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "UI")
	EActionTriggerType GetTriggerType() const;
	virtual EActionTriggerType GetTriggerType_Implementation() const { return EActionTriggerType::ETP_None; }
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ResetTrigger(UPARAM(ref) FInteractionTriggerRuntimeState& RuntimeState) const;
	virtual void ResetTrigger_Implementation(FInteractionTriggerRuntimeState& RuntimeState) const;
	
	/** Compatibility helper for older call sites. New code should use Start/Update/StopTrigger. */
	UE_DEPRECATED(5.4, "Use StartTrigger/UpdateTrigger/StopTrigger with interactor-owned runtime state.")
	virtual bool IsTriggered(AActor* Interactor, AActor* Item, float DeltaTime);
	
protected:

	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category = "UI")
	FText PromptText = FText::FromString(TEXT("Prompt Text"));

	
};
