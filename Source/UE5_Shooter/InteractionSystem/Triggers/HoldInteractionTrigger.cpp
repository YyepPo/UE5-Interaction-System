#include "HoldInteractionTrigger.h"

UHoldInteractionTrigger::UHoldInteractionTrigger()
{
	PromptText = FText::FromString("Hold");
}

EInteractionTriggerState UHoldInteractionTrigger::StartTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState)
{
	if (RuntimeState.State == EInteractionTriggerState::None
		|| RuntimeState.State == EInteractionTriggerState::Cancelled
		|| RuntimeState.State == EInteractionTriggerState::Completed)
	{
		RuntimeState.Reset();
		RuntimeState.State = EInteractionTriggerState::Started;
	}

	RuntimeState.bInputHeld = true;
	return RuntimeState.State;
}

EInteractionTriggerState UHoldInteractionTrigger::StopTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState) const
{
	// Releasing before the hold time is reached cancels. A completed hold is handled in UpdateTrigger
	// and never reaches here with progress left.
	RuntimeState.Reset();
	RuntimeState.State = EInteractionTriggerState::Cancelled;

	return RuntimeState.State;
}

EInteractionTriggerState UHoldInteractionTrigger::UpdateTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState) const
{
	if (RuntimeState.bInputHeld == false)
	{
		RuntimeState.State = EInteractionTriggerState::Cancelled;
		return RuntimeState.State;
	}

	RuntimeState.ElapsedTime += FMath::Max(0.f, Context.DeltaTime);
	RuntimeState.Progress = HoldTime <= KINDA_SMALL_NUMBER
		? 1.f
		: FMath::Clamp(RuntimeState.ElapsedTime / HoldTime, 0.f, 1.f);

	RuntimeState.State = RuntimeState.Progress >= 1.f
		? EInteractionTriggerState::Completed
		: EInteractionTriggerState::InProgress;

	return RuntimeState.State;
}
