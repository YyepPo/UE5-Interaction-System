#include "PressInteractionTrigger.h"

UPressInteractionTrigger::UPressInteractionTrigger()
{
	PromptText = FText::FromString("Press");
}

EInteractionTriggerState UPressInteractionTrigger::StartTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState)
{
	RuntimeState.InputPressCount = 1;
	RuntimeState.Progress = 1.f;
	RuntimeState.bInputHeld = Context.bInputHeld;
	RuntimeState.State = EInteractionTriggerState::Completed;
	return RuntimeState.State;
}
