#include "InteractionTrigger.h"

EInteractionTriggerState UInteractionTrigger::StartTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState)
{
	RuntimeState.State = EInteractionTriggerState::Started;
	RuntimeState.bInputHeld = Context.bInputHeld;
	return RuntimeState.State;
}

EInteractionTriggerState UInteractionTrigger::StopTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState) const
{
	RuntimeState.bInputHeld = false;

	if (RuntimeState.State != EInteractionTriggerState::Completed)
	{
		RuntimeState.State = EInteractionTriggerState::Cancelled;
	}

	return RuntimeState.State;
}

EInteractionTriggerState UInteractionTrigger::UpdateTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState) const
{
	RuntimeState.ElapsedTime += FMath::Max(0.f, Context.DeltaTime);

	if (RuntimeState.State == EInteractionTriggerState::Started)
	{
		RuntimeState.State = EInteractionTriggerState::InProgress;
	}

	return RuntimeState.State;
}

EInteractionTriggerState UInteractionTrigger::TickTrigger_Implementation(FInteractionTriggerRuntimeState& RuntimeState,
	float DeltaTime)
{
	return EInteractionTriggerState::None;
}

FText UInteractionTrigger::GetPromptText()
{
	return PromptText;
}

void UInteractionTrigger::ResetTrigger_Implementation(FInteractionTriggerRuntimeState& RuntimeState) const
{
	RuntimeState.Reset();
}

bool UInteractionTrigger::IsTriggered(AActor* Interactor, AActor* Item, float DeltaTime)
{
	return true;
}
