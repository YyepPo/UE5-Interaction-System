#pragma once

#include "CoreMinimal.h"
#include "InteractionTrigger.h"
#include "TapInteractionTrigger.generated.h"

/**
 * Completes when the input is released after a short press.
 *
 * Unlike the press trigger, which completes the moment the input goes down, a tap waits for the release.
 * That lets it share one key with a hold option: release early and the tap completes, keep holding and
 * the hold completes instead.
 */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced, meta = (DisplayName = "Tap Interaction Trigger"))
class UE5_SHOOTER_API UTapInteractionTrigger : public UInteractionTrigger
{
	GENERATED_BODY()

public:

	UTapInteractionTrigger();

	/**
	 * Longest press that still counts as a tap. A longer press is cancelled on release.
	 * Keep it below the HoldTime of a hold option on the same object. 0 accepts a press of any length.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0.0", Units = "s"))
	float MaxTapTime = 0.25f;

	virtual EInteractionTriggerState StartTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) override;

	virtual EInteractionTriggerState StopTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) const override;

	virtual EActionTriggerType GetTriggerType_Implementation() const override { return EActionTriggerType::ETP_Tap; }

private:

	static double GetWorldTime(const FInteractionTriggerContext& Context);
};
