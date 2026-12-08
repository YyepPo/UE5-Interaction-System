#pragma once

#include "CoreMinimal.h"
#include "InteractionTrigger.h"
#include "MashInteractionTrigger.generated.h"

/** Completes when repeated presses fill progress before MashWindowTime expires. */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced, meta = (DisplayName = "Mash Interaction Trigger"))
class UE5_SHOOTER_API UMashTrigger : public UInteractionTrigger
{
	GENERATED_BODY()

public:
	
	UMashTrigger();
	
	virtual EInteractionTriggerState StartTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) override;

	virtual EInteractionTriggerState StopTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) const override;

	virtual EInteractionTriggerState TickTrigger_Implementation(
		FInteractionTriggerRuntimeState& RuntimeState,
		float DeltaTime) override;

	virtual EActionTriggerType GetTriggerType_Implementation() const override {return EActionTriggerType::ETP_Mash;}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mash", meta = (ClampMax = .9, ClampMin = .1f))
	float ProgressPerPress = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mash", meta = (ClampMax = .5f, ClampMin = .1f))
	float DecayRate = 0.4f;

	bool bInteractionStarted = false;
};
