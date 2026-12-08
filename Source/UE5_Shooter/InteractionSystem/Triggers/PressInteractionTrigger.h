#pragma once

#include "CoreMinimal.h"
#include "InteractionTrigger.h"
#include "PressInteractionTrigger.generated.h"

/** Completes immediately on the first interaction press. */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class UE5_SHOOTER_API UPressInteractionTrigger : public UInteractionTrigger
{
	GENERATED_BODY()

public:
	
	UPressInteractionTrigger();
	
	virtual EInteractionTriggerState StartTrigger_Implementation(
		const FInteractionTriggerContext& Context,
		FInteractionTriggerRuntimeState& RuntimeState) override;

	virtual EActionTriggerType GetTriggerType_Implementation() const override {return EActionTriggerType::ETP_Press;}
};
