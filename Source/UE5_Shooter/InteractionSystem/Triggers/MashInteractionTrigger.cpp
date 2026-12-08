#include "MashInteractionTrigger.h"

UMashTrigger::UMashTrigger()
{
	PromptText = FText::FromString("Mash");
}

EInteractionTriggerState UMashTrigger::StartTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState)
{
	if (RuntimeState.State == EInteractionTriggerState::None
		  || RuntimeState.State == EInteractionTriggerState::Cancelled
		  || RuntimeState.State == EInteractionTriggerState::Completed)
	{
		RuntimeState.Reset();
		RuntimeState.State = EInteractionTriggerState::InProgress;
	}

	RuntimeState.bInputHeld = false;	
	if (Context.bInputPressed)
	{
		++RuntimeState.InputPressCount;
		//GEngine->AddOnScreenDebugMessage(-1,5,FColor::Green,FString::Printf(TEXT("MeshInteractionTrigger: Start Trigger: Input press count: %d"),RuntimeState.InputPressCount));
		RuntimeState.Progress = FMath::Clamp(RuntimeState.Progress + ProgressPerPress, 0.f, 1.f);
	}

	if (RuntimeState.Progress >= 1.f - KINDA_SMALL_NUMBER)
	{
		RuntimeState.State = EInteractionTriggerState::Completed;
	}

	return RuntimeState.State;
}

EInteractionTriggerState UMashTrigger::StopTrigger_Implementation(
	const FInteractionTriggerContext& Context,
	FInteractionTriggerRuntimeState& RuntimeState) const
{
	RuntimeState.bInputHeld = false;
	return RuntimeState.State;
}

EInteractionTriggerState UMashTrigger::TickTrigger_Implementation(FInteractionTriggerRuntimeState& RuntimeState,
	float DeltaTime)
{
	if (RuntimeState.State == EInteractionTriggerState::None
		|| RuntimeState.State == EInteractionTriggerState::Cancelled
		|| RuntimeState.State == EInteractionTriggerState::Completed)
	{
		return RuntimeState.State;
	}
	
	RuntimeState.Progress = FMath::Clamp(RuntimeState.Progress - (DecayRate * DeltaTime), 0.f, 1.f);
	
	if (FMath::IsNearlyEqual(RuntimeState.Progress, 1.f,.01f))
	{
		RuntimeState.State = EInteractionTriggerState::Completed;
	}
	else
	{
		RuntimeState.State = EInteractionTriggerState::InProgress;
	}
	
	return RuntimeState.State;
}
