#include "TapInteractionTrigger.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

UTapInteractionTrigger::UTapInteractionTrigger()
{
	PromptText = NSLOCTEXT("InteractionSystem", "TapPrompt", "Press");
}

EInteractionTriggerState UTapInteractionTrigger::StartTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState)
{
	RuntimeState.Reset();
	RuntimeState.State = EInteractionTriggerState::Started;
	RuntimeState.bInputHeld = true;
	RuntimeState.StartTime = GetWorldTime(Context);

	return RuntimeState.State;
}

EInteractionTriggerState UTapInteractionTrigger::StopTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState) const
{
	const bool bWasPressed = RuntimeState.State == EInteractionTriggerState::Started
		|| RuntimeState.State == EInteractionTriggerState::InProgress;

	RuntimeState.bInputHeld = false;

	if (bWasPressed == false)
	{
		return RuntimeState.State;
	}

	const double PressLength = GetWorldTime(Context) - RuntimeState.StartTime;
	const bool bIsTap = MaxTapTime <= 0.f || PressLength <= MaxTapTime;

	RuntimeState.Progress = bIsTap ? 1.f : 0.f;
	RuntimeState.State = bIsTap ? EInteractionTriggerState::Completed : EInteractionTriggerState::Cancelled;

	return RuntimeState.State;
}

double UTapInteractionTrigger::GetWorldTime(const FInteractionTriggerContext& Context)
{
	const UWorld* World = Context.Interactor != nullptr ? Context.Interactor->GetWorld() : nullptr;

	return World != nullptr ? World->GetTimeSeconds() : 0.0;
}
