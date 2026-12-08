#pragma once

#include "CoreMinimal.h"
#include "InteractionTrigger.h"
#include "HoldInteractionTrigger.generated.h"

/** Completes after the input is held for HoldTime seconds. */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class UE5_SHOOTER_API UHoldInteractionTrigger : public UInteractionTrigger
{
	GENERATED_BODY()

public:
	
	UHoldInteractionTrigger();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0.0", Units = "s"))
	float HoldTime = 1.f;

	virtual EInteractionTriggerState StartTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) override;

	virtual EInteractionTriggerState StopTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) const override;

	virtual EInteractionTriggerState UpdateTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) const override;

	virtual EActionTriggerType GetTriggerType_Implementation() const override {return EActionTriggerType::ETP_Hold;}
};
