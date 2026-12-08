#include "InteractorComponent.h"

#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InteractableComponent.h"
#include "Templates/Tuple.h"
#include "TimerManager.h"
#include "UE5_Shooter/InteractionSystem/Interfaces/HighlightableInterface.h"
#include "UE5_Shooter/InteractionSystem/Triggers/InteractionTrigger.h"
#include "UE5_Shooter/Logger.h"
#include "UE5_Shooter/Utils/ViewQueryLibrary.h"

UInteractorComponent::UInteractorComponent()
{
	// Tick only runs while a mash interaction is active (see InteractStarted / ResetActiveInteraction).
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	SetIsReplicatedByDefault(true);

	SphereObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	SphereObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_PhysicsBody));
	SphereObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
}

void UInteractorComponent::BeginPlay()
{
	Super::BeginPlay();

	if (APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		OwnerPawn->ReceiveControllerChangedDelegate.AddDynamic(this, &UInteractorComponent::HandleControllerChanged);
	}

	if (bAutoStartDetection)
	{
		StartSphereDetection();
	}
}

void UInteractorComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
                                         FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Tick is only enabled while a mash trigger decays.
	if (FocusedInteractable.IsValid() == false)
	{
		ResetActiveInteraction();
		OnInteractionButtonHold.Broadcast(FInteractionTriggerRuntimeState(), true);
		return;
	}

	if (ActiveAttempts.ContainsByPredicate(&UInteractorComponent::IsMashAttempt) == false)
	{
		SetComponentTickEnabled(false);
		return;
	}

	for (FInteractionAttempt& Attempt : ActiveAttempts)
	{
		if (IsMashAttempt(Attempt))
		{
			Attempt.Option.Trigger->TickTrigger(Attempt.State, DeltaTime);
		}
	}

	ResolveAttempts();
}

void UInteractorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		OwnerPawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UInteractorComponent::HandleControllerChanged);
	}

	StopSphereDetection();
	ResetActiveInteraction();

	Super::EndPlay(EndPlayReason);
}

void UInteractorComponent::HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	if (IsLocallyControlledInteractor() == false)
	{
		StopSphereDetection();
		ResetActiveInteraction();
		return;
	}

	if (bAutoStartDetection)
	{
		StartSphereDetection();
	}
}

bool UInteractorComponent::IsLocallyControlledInteractor() const
{
	const AActor* Owner = GetOwner();

	if (const APawn* OwnerPawn = Cast<APawn>(Owner))
	{
		return OwnerPawn->IsLocallyControlled();
	}

	if (const AController* OwnerController = Cast<AController>(Owner))
	{
		return OwnerController->IsLocalController();
	}

	return Owner != nullptr && Owner->HasLocalNetOwner();
}

void UInteractorComponent::StartSphereDetection()
{
	UWorld* World = GetWorld();
	if (World == nullptr || World->GetTimerManager().IsTimerActive(SphereDetectionTimerHandle))
	{
		return;
	}

	// Remote players' pawns on the server and other players' pawns on a client never detect.
	// HandleControllerChanged calls this again once the pawn is possessed locally.
	if (IsLocallyControlledInteractor() == false)
	{
		return;
	}

	PerformSphereDetection();

	World->GetTimerManager().SetTimer(
		SphereDetectionTimerHandle,
		this,
		&UInteractorComponent::PerformSphereDetection,
		SphereDetectionInterval,
		true);
}

void UInteractorComponent::StopSphereDetection()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SphereDetectionTimerHandle);
	}

	ClearDetectionState();
}

void UInteractorComponent::PerformSphereDetection()
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();

	if (World == nullptr || Owner == nullptr || IsLocallyControlledInteractor() == false)
	{
		return;
	}

	const FCollisionObjectQueryParams ObjectQueryParams = BuildSphereObjectQueryParams();
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(InteractorSphereDetection), false, Owner);
	const FVector SphereCenter = Owner->GetActorLocation();

	TArray<FOverlapResult> OverlapResults;
	World->OverlapMultiByObjectType(
		OverlapResults,
		SphereCenter,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(SphereRadius),
		QueryParams);

	if (bDrawDebug)
	{
		DrawDebugSphere(World, SphereCenter, SphereRadius, 24, FColor::Green, false, DebugDrawDuration, 0, 1.5f);
	}

	FVector ViewLocation;
	FVector ViewForward;
	UViewQueryLibrary::GetViewPoint(Owner, ViewLocation, ViewForward);

	// AI has no screen; for it the front-of-view check is the only view test.
	const APlayerController* PlayerController = GetOwningPlayerController();
	const TArray<AActor*> LineOfSightIgnoredActors = { Owner };

	// Keep interactables that are in range, in front of the view, on screen and not hidden behind walls.
	TSet<TWeakObjectPtr<UInteractableComponent>> CurrentInteractables;

	for (const FOverlapResult& OverlapResult : OverlapResults)
	{
		AActor* HitActor = OverlapResult.GetActor();
		if (IsValid(HitActor) == false)
		{
			continue;
		}

		UInteractableComponent* Interactable = HitActor->FindComponentByClass<UInteractableComponent>();
		if (Interactable == nullptr)
		{
			continue;
		}

		if (UViewQueryLibrary::IsActorInFrontOfView(HitActor, ViewLocation, ViewForward, MinimumFrontDot) == false)
		{
			continue;
		}

		if (PlayerController != nullptr
			&& UViewQueryLibrary::IsActorOnScreen(PlayerController, HitActor, ScreenEdgePadding) == false)
		{
			continue;
		}

		const bool bVisible = UViewQueryLibrary::HasClearLineOfSight(
			HitActor,
			ViewLocation,
			LineOfSightIgnoredActors,
			LineOfSightChannel,
			bDrawDebug,
			DebugDrawDuration);

		if (bVisible == false)
		{
			continue;
		}

		CurrentInteractables.Add(Interactable);
	}

	ReconcileHighlightedInteractables(CurrentInteractables);
	DetectedInteractables = MoveTemp(CurrentInteractables);

	SetFocusedInteractable(SelectBestCandidate());

	// Distance, tags and line of sight can change without any event, so re-check them each scan.
	// The UI only hears about it when something actually changed.
	RefreshPrompt(false);
}

UInteractableComponent* UInteractorComponent::SelectBestCandidate()
{
	const FVector OwnerLocation = GetOwner()->GetActorLocation();
	const APlayerController* PlayerController = GetOwningPlayerController();

	const auto GetDistance = [&OwnerLocation](const UInteractableComponent& Interactable)
	{
		return static_cast<float>(FVector::Dist(OwnerLocation, Interactable.GetOwner()->GetActorLocation()));
	};

	// Candidates within PriorityRange compete by priority; farther ones are ranked by distance alone.
	float PriorityRange = CloseRangeThreshold;

	if (InteractableScoringMode == EInteractableScoringMode::Distance_And_Priority)
	{
		// Here the range follows the nearest candidate, so priority only decides between similar distances.
		float NearestDistance = TNumericLimits<float>::Max();

		for (const TWeakObjectPtr<UInteractableComponent>& InteractableComponent : DetectedInteractables)
		{
			if (IsValidInteractableComponent(InteractableComponent))
			{
				NearestDistance = FMath::Min(NearestDistance, GetDistance(*InteractableComponent));
			}
		}

		PriorityRange = NearestDistance + SameDistanceTolerance;
	}

	// Scores are compared left to right: a later value only matters when all earlier ones are equal.
	// Distance is negated so that closer scores higher.
	TTuple<float, float, float> BestScore(0.f, 0.f, 0.f);
	UInteractableComponent* BestInteractableComponent = nullptr;

	for (const TWeakObjectPtr<UInteractableComponent>& InteractableComponent : DetectedInteractables)
	{
		if (IsValidInteractableComponent(InteractableComponent) == false)
		{
			continue;
		}

		const float Distance = GetDistance(*InteractableComponent);
		const float Priority = static_cast<float>(InteractableComponent->InteractablePriority);

		TTuple<float, float, float> CandidateScore(0.f, 0.f, 0.f);

		switch (InteractableScoringMode)
		{
		case EInteractableScoringMode::DistanceOnly:
			CandidateScore = MakeTuple(-Distance, 0.f, 0.f);
			break;

		case EInteractableScoringMode::PriorityOnly:
			CandidateScore = MakeTuple(Priority, 0.f, 0.f);
			break;

		case EInteractableScoringMode::Priority_And_Distance:
			CandidateScore = MakeTuple(Priority, -Distance, 0.f);
			break;

		case EInteractableScoringMode::Distance_And_Priority:
		case EInteractableScoringMode::HybridThreshold:
			CandidateScore = Distance <= PriorityRange
				? MakeTuple(1.f, Priority, -Distance)
				: MakeTuple(0.f, -Distance, 0.f);
			break;

		case EInteractableScoringMode::ScreenCenterProximity:
			CandidateScore = MakeTuple(
				UViewQueryLibrary::GetScreenCenterProximity(PlayerController, InteractableComponent->GetOwner()),
				0.f,
				0.f);
			break;
		}

		if (BestInteractableComponent == nullptr || CandidateScore > BestScore)
		{
			BestScore = CandidateScore;
			BestInteractableComponent = InteractableComponent.Get();
		}
	}

	return BestInteractableComponent;
}

void UInteractorComponent::SetFocusedInteractable(UInteractableComponent* NewFocusedInteractable)
{
	UInteractableComponent* PreviousFocusedInteractable = FocusedInteractable.Get();

	if (PreviousFocusedInteractable == NewFocusedInteractable)
	{
		return;
	}

	ClearActiveInteraction(PreviousFocusedInteractable);

	if (PreviousFocusedInteractable != nullptr)
	{
		OnInteractionLost.Broadcast();
		PreviousFocusedInteractable->OnUnfocused();
	}

	ClearLastSentPrompt();

	if (UInteractableComponent* BoundInteractable = BoundOptionsInteractable.Get())
	{
		BoundInteractable->OnInteractionOptionsChanged.RemoveDynamic(this, &UInteractorComponent::HandleFocusedOptionsChanged);
	}

	BoundOptionsInteractable.Reset();

	FocusedInteractable = NewFocusedInteractable;

	if (NewFocusedInteractable != nullptr)
	{
		NewFocusedInteractable->OnFocused();

		// The interactable tells us when its options change (e.g. a light switch toggled), so the
		// prompt updates at once instead of waiting for the next scan.
		NewFocusedInteractable->OnInteractionOptionsChanged.AddUniqueDynamic(this, &UInteractorComponent::HandleFocusedOptionsChanged);
		BoundOptionsInteractable = NewFocusedInteractable;

		RefreshPrompt(true);
	}
}

FInteractionDisplayData UInteractorComponent::MakeDisplayData(const UInteractableComponent* InteractableComponent,
                                                              const FInteractionOption& Option) const
{
	FInteractionDisplayData InteractionDisplayData;
	InteractionDisplayData.InteractionUIProperties = Option.UIProperties;
	InteractionDisplayData.InteractionTag = Option.InteractionTag;

	if (Option.Trigger != nullptr)
	{
		InteractionDisplayData.InteractionOptionDisplayText = Option.Trigger->GetPromptText();
		InteractionDisplayData.InteractionTriggerType = Option.Trigger->GetTriggerType();
	}

	if (InteractableComponent != nullptr)
	{
		InteractionDisplayData.InteractableWorldLocation = InteractableComponent->GetInteractionUIWorldLocation();
	}

	return InteractionDisplayData;
}

void UInteractorComponent::RefreshPrompt(bool bForceBroadcast)
{
	UInteractableComponent* Interactable = FocusedInteractable.Get();

	TArray<FInteractionOption> OfferedOptions;
	const bool bHasOption = Interactable != nullptr && Interactable->GetOfferedOptions(GetOwner(), OfferedOptions);

	if (bHasOption == false)
	{
		// The target was destroyed or has no option left: hide the prompt once.
		if (bHasSentPrompt)
		{
			ClearLastSentPrompt();
			OnInteractionLost.Broadcast();
		}

		return;
	}

	// The best option drives the single prompt. Its conditions (range, tags, line of sight) decide whether
	// the prompt shows as usable and why not.
	const FInteractionOption& Option = OfferedOptions[0];
	const FInteractionDisplayData DisplayData = MakeDisplayData(Interactable, Option);
	const FInteractionResult Result = Option.CanInteract(GetOwner(), Interactable->GetOwner());

	// The option list for the UI: every offered option, or only the usable ones (see bSendOnlyUsableOptions).
	// Range and other conditions change as the player moves, so the list is compared on each refresh.
	TArray<const FInteractionOption*> ListedOptions;
	TArray<FGameplayTag> OptionTags;

	for (const FInteractionOption& OfferedOption : OfferedOptions)
	{
		if (bSendOnlyUsableOptions && OfferedOption.CanInteract(GetOwner(), Interactable->GetOwner()).bCanInteract == false)
		{
			continue;
		}

		ListedOptions.Add(&OfferedOption);
		OptionTags.Add(OfferedOption.InteractionTag);
	}

	const bool bSameOptions = OptionTags == LastSentOptionTags;

	if (bForceBroadcast == false && bHasSentPrompt && bSameOptions && IsSameAsLastSentPrompt(DisplayData, Result))
	{
		return;
	}

	bHasSentPrompt = true;
	LastSentDisplayData = DisplayData;
	LastSentResult = Result;
	LastSentOptionTags = MoveTemp(OptionTags);

	// Empty when nothing is usable, so a widget that rebuilds its rows from this list clears them.
	TArray<FInteractionDisplayData> AllDisplayData;
	for (const FInteractionOption* ListedOption : ListedOptions)
	{
		AllDisplayData.Add(MakeDisplayData(Interactable, *ListedOption));
	}

	// Display data first, so a prompt widget exists before it is told whether it is usable.
	OnInteractableDetected.Broadcast(DisplayData);
	OnInteractionOptionsDetected.Broadcast(AllDisplayData);
	OnCanInteractChanged.Broadcast(Result);
}

bool UInteractorComponent::IsSameAsLastSentPrompt(const FInteractionDisplayData& DisplayData,
                                                  const FInteractionResult& Result) const
{
	const FInteractionDisplayData& Last = LastSentDisplayData;
	const FInteractionUI& UI = DisplayData.InteractionUIProperties;
	const FInteractionUI& LastUI = Last.InteractionUIProperties;

	const bool bSameDisplay = DisplayData.InteractionTag == Last.InteractionTag
		&& DisplayData.InteractionTriggerType == Last.InteractionTriggerType
		&& DisplayData.InteractionOptionDisplayText.EqualTo(Last.InteractionOptionDisplayText)
		&& UI.DisplayName.EqualTo(LastUI.DisplayName)
		&& UI.DisplayDescription.EqualTo(LastUI.DisplayDescription)
		&& UI.Icon == LastUI.Icon
		&& DisplayData.InteractableWorldLocation.Equals(Last.InteractableWorldLocation, PromptMoveTolerance);

	const bool bSameResult = Result.bCanInteract == LastSentResult.bCanInteract
		&& Result.FailureType == LastSentResult.FailureType
		&& Result.FailureReason.EqualTo(LastSentResult.FailureReason);

	return bSameDisplay && bSameResult;
}

void UInteractorComponent::ClearLastSentPrompt()
{
	bHasSentPrompt = false;
	LastSentDisplayData = FInteractionDisplayData();
	LastSentResult = FInteractionResult();
	LastSentOptionTags.Reset();
}

void UInteractorComponent::HandleFocusedOptionsChanged(UInteractableComponent* InteractableComponent)
{
	if (InteractableComponent != nullptr && InteractableComponent == FocusedInteractable.Get())
	{
		RefreshPrompt(false);
	}
}

void UInteractorComponent::ClearActiveInteraction(UInteractableComponent* PreviousFocusedInteractable)
{
	if (ActiveAttempts.IsEmpty())
	{
		return;
	}

	// Focus moved away: stop every trigger and drop the attempts, whatever the triggers return.
	for (FInteractionAttempt& Attempt : ActiveAttempts)
	{
		FInteractionTriggerContext Context = MakeTriggerContext(Attempt, 0.f, false, false, true);
		Context.InteractableActor = PreviousFocusedInteractable != nullptr ? PreviousFocusedInteractable->GetOwner() : nullptr;

		Attempt.Option.Trigger->StopTrigger(Context, Attempt.State);
	}

	ResetActiveInteraction();
	OnInteractionButtonHold.Broadcast(FInteractionTriggerRuntimeState(), true);
}

void UInteractorComponent::ResetActiveInteraction()
{
	ActiveAttempts.Reset();
	SetComponentTickEnabled(false);
}

void UInteractorComponent::ResolveAttempts()
{
	// The first completed attempt wins. Attempts are ordered best option first.
	for (const FInteractionAttempt& Attempt : ActiveAttempts)
	{
		if (Attempt.State.State == EInteractionTriggerState::Completed)
		{
			// Copies, because CompleteInteraction clears the attempts.
			const FInteractionTriggerRuntimeState CompletedState = Attempt.State;
			const FGameplayTag CompletedTag = Attempt.Option.InteractionTag;

			// Broadcast before completing so the UI sees the final progress.
			OnInteractionButtonHold.Broadcast(CompletedState, true);
			CompleteInteraction(CompletedTag);
			return;
		}
	}

	if (ActiveAttempts.IsEmpty())
	{
		return;
	}

	const FInteractionTriggerRuntimeState LastState = ActiveAttempts[0].State;

	ActiveAttempts.RemoveAll([](const FInteractionAttempt& Attempt)
	{
		return Attempt.State.State == EInteractionTriggerState::Cancelled;
	});

	if (ActiveAttempts.IsEmpty())
	{
		ResetActiveInteraction();
		OnInteractionButtonHold.Broadcast(LastState, true);
		return;
	}

	// Report the attempt furthest along, e.g. a hold filling up while a tap waits for the release.
	const FInteractionAttempt* LeadingAttempt = &ActiveAttempts[0];

	for (const FInteractionAttempt& Attempt : ActiveAttempts)
	{
		if (Attempt.State.Progress > LeadingAttempt->State.Progress)
		{
			LeadingAttempt = &Attempt;
		}
	}

	OnInteractionButtonHold.Broadcast(LeadingAttempt->State, false);

	// A mash trigger decays between presses, so it needs a tick while one is running.
	SetComponentTickEnabled(ActiveAttempts.ContainsByPredicate(&UInteractorComponent::IsMashAttempt));
}

FInteractionTriggerContext UInteractorComponent::MakeTriggerContext(const FInteractionAttempt& Attempt, float DeltaTime,
                                                                    bool bInputPressed, bool bInputHeld,
                                                                    bool bInputReleased) const
{
	FInteractionTriggerContext Context;
	Context.Interactor = GetOwner();
	Context.InteractableActor = FocusedInteractable.IsValid() ? FocusedInteractable->GetOwner() : nullptr;
	Context.InteractionTag = Attempt.Option.InteractionTag;
	Context.DeltaTime = DeltaTime;
	Context.bInputPressed = bInputPressed;
	Context.bInputHeld = bInputHeld;
	Context.bInputReleased = bInputReleased;

	return Context;
}

void UInteractorComponent::WarnAboutConflictingAttempts() const
{
	if (ActiveAttempts.Num() < 2)
	{
		return;
	}

	const bool bHasTap = ActiveAttempts.ContainsByPredicate([](const FInteractionAttempt& Attempt)
	{
		return Attempt.Option.Trigger->GetTriggerType() == EActionTriggerType::ETP_Tap;
	});

	for (const FInteractionAttempt& Attempt : ActiveAttempts)
	{
		const EActionTriggerType TriggerType = Attempt.Option.Trigger->GetTriggerType();

		if (TriggerType == EActionTriggerType::ETP_Press)
		{
			UE_LOG(LogInteraction, Warning,
				TEXT("%s: option %s uses a press trigger, which completes on key down, so the other options on the same key never run. Use a tap trigger instead."),
				*GetNameSafe(FocusedInteractable.IsValid() ? FocusedInteractable->GetOwner() : nullptr),
				*Attempt.Option.InteractionTag.ToString());
		}
		else if (TriggerType == EActionTriggerType::ETP_Mash && bHasTap)
		{
			UE_LOG(LogInteraction, Warning,
				TEXT("%s: option %s is a mash next to a tap on the same key, so the first release runs the tap."),
				*GetNameSafe(FocusedInteractable.IsValid() ? FocusedInteractable->GetOwner() : nullptr),
				*Attempt.Option.InteractionTag.ToString());
		}
	}
}

bool UInteractorComponent::IsMashAttempt(const FInteractionAttempt& Attempt)
{
	return Attempt.Option.Trigger != nullptr
		&& Attempt.Option.Trigger->GetTriggerType() == EActionTriggerType::ETP_Mash;
}

void UInteractorComponent::CompleteInteraction(FGameplayTag InteractionTag)
{
	Server_TryToInteract(FocusedInteractable.Get(), InteractionTag);
	ResetActiveInteraction();
	NotifyInteractionExecuted();
}

void UInteractorComponent::ReconcileHighlightedInteractables(
	const TSet<TWeakObjectPtr<UInteractableComponent>>& CurrentInteractables)
{
	for (auto HighlightedIterator = HighlightedInteractables.CreateIterator(); HighlightedIterator; ++HighlightedIterator)
	{
		const TWeakObjectPtr<UInteractableComponent> HighlightedInteractable = *HighlightedIterator;

		if (IsValidInteractableComponent(HighlightedInteractable) == false)
		{
			HighlightedIterator.RemoveCurrent();
			continue;
		}

		if (CurrentInteractables.Contains(HighlightedInteractable) == false)
		{
			UnHighlightInteractable(HighlightedInteractable.Get());
			HighlightedIterator.RemoveCurrent();
		}
	}

	for (const TWeakObjectPtr<UInteractableComponent>& CurrentInteractable : CurrentInteractables)
	{
		if (IsValidInteractableComponent(CurrentInteractable) == false)
		{
			continue;
		}

		if (HighlightedInteractables.Contains(CurrentInteractable) == false)
		{
			HighlightInteractable(CurrentInteractable.Get());
			HighlightedInteractables.Add(CurrentInteractable);
		}
	}
}

void UInteractorComponent::ClearDetectionState()
{
	SetFocusedInteractable(nullptr);
	ClearLastSentPrompt();

	for (const TWeakObjectPtr<UInteractableComponent>& HighlightedInteractable : HighlightedInteractables)
	{
		if (IsValidInteractableComponent(HighlightedInteractable))
		{
			UnHighlightInteractable(HighlightedInteractable.Get());
		}
	}

	DetectedInteractables.Reset();
	HighlightedInteractables.Reset();
}

void UInteractorComponent::HighlightInteractable(UInteractableComponent* InteractableComponent)
{
	AActor* InteractableOwner = InteractableComponent != nullptr ? InteractableComponent->GetOwner() : nullptr;
	HighlightActor(InteractableOwner);
}

void UInteractorComponent::UnHighlightInteractable(UInteractableComponent* InteractableComponent)
{
	AActor* InteractableOwner = InteractableComponent != nullptr ? InteractableComponent->GetOwner() : nullptr;
	UnHighlightActor(InteractableOwner);
}

bool UInteractorComponent::IsValidInteractableComponent(
	const TWeakObjectPtr<UInteractableComponent>& InteractableComponent) const
{
	const UInteractableComponent* Interactable = InteractableComponent.Get();
	const AActor* InteractableOwner = Interactable != nullptr ? Interactable->GetOwner() : nullptr;

	return IsValid(Interactable) && IsValid(InteractableOwner) && InteractableOwner->IsActorBeingDestroyed() == false;
}

const APlayerController* UInteractorComponent::GetOwningPlayerController() const
{
	const APawn* OwnerPawn = GetOwner<APawn>();

	return OwnerPawn != nullptr ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
}

FCollisionObjectQueryParams UInteractorComponent::BuildSphereObjectQueryParams() const
{
	FCollisionObjectQueryParams ObjectQueryParams;

	for (const TEnumAsByte<EObjectTypeQuery>& ObjectType : SphereObjectTypes)
	{
		const ECollisionChannel CollisionChannel = UEngineTypes::ConvertToCollisionChannel(ObjectType.GetValue());
		if (CollisionChannel != ECC_OverlapAll_Deprecated)
		{
			ObjectQueryParams.AddObjectTypesToQuery(CollisionChannel);
		}
	}

	return ObjectQueryParams;
}

///
/// Highlight & Unhighlight
///

void UInteractorComponent::HighlightActor(AActor* HitActor)
{
	if (HitActor == nullptr || HitActor->Implements<UHighlightableInterface>() == false)
	{
		return;
	}

	if (IHighlightableInterface::Execute_IsHighlightable(HitActor))
	{
		IHighlightableInterface::Execute_OnHighlightStarted(HitActor);
	}
}

void UInteractorComponent::UnHighlightActor(AActor* HitActor)
{
	if (HitActor == nullptr || HitActor->Implements<UHighlightableInterface>() == false)
	{
		return;
	}

	if (IHighlightableInterface::Execute_IsHighlightable(HitActor))
	{
		IHighlightableInterface::Execute_OnHighlightEnded(HitActor);
	}
}

FVector UInteractorComponent::GetFocusedInteractableWorldLocation() const
{
	if (FocusedInteractable.IsValid() == false)
	{
		return FVector::ZeroVector;
	}

	// The interactable defines its own anchor point, e.g. a scene component marked as the UI attach point.
	return FocusedInteractable->GetInteractionUIWorldLocation();
}

///
/// Interaction
///

void UInteractorComponent::InteractStarted()
{
	UInteractableComponent* Interactable = FocusedInteractable.Get();
	AActor* OwnerActor = GetOwner();
	AActor* InteractableActor = Interactable != nullptr ? Interactable->GetOwner() : nullptr;

	if (OwnerActor == nullptr || InteractableActor == nullptr || GetWorld() == nullptr)
	{
		return;
	}

	// Attempts still running (a mash between presses) take the new press. Otherwise every usable offered
	// option starts, so one key can serve several options, e.g. a tap to open and a hold to peek.
	if (ActiveAttempts.IsEmpty())
	{
		TArray<FInteractionOption> OfferedOptions;
		Interactable->GetOfferedOptions(OwnerActor, OfferedOptions);

		for (const FInteractionOption& Option : OfferedOptions)
		{
			if (Option.CanInteract(OwnerActor, InteractableActor).bCanInteract == false)
			{
				continue;
			}

			// No trigger means an instant interaction. It only runs when it is the best usable option.
			if (Option.Trigger == nullptr)
			{
				if (ActiveAttempts.IsEmpty())
				{
					CompleteInteraction(Option.InteractionTag);
					return;
				}

				continue;
			}

			FInteractionAttempt& Attempt = ActiveAttempts.AddDefaulted_GetRef();
			Attempt.Option = Option;
		}

		WarnAboutConflictingAttempts();
	}

	const float DeltaTime = GetWorld()->GetDeltaSeconds();

	for (FInteractionAttempt& Attempt : ActiveAttempts)
	{
		Attempt.Option.Trigger->StartTrigger(MakeTriggerContext(Attempt, DeltaTime, true, false, false), Attempt.State);
	}

	ResolveAttempts();
}

void UInteractorComponent::Server_TryToInteract_Implementation(UInteractableComponent* InteractableComponent,
                                                               FGameplayTag InteractionTag)
{
	AActor* OwnerActor = GetOwner();

	if (OwnerActor == nullptr || IsValidInteractableComponent(InteractableComponent) == false)
	{
		UE_LOG(LogInteraction, Verbose, TEXT("Server_TryToInteract: refused, invalid interactor or interactable"));
		return;
	}

	AActor* InteractableActor = InteractableComponent->GetOwner();

	// Reach is measured to the closest point of the interactable's bounds, matching the overlap detection.
	FVector BoundsCenter = FVector::ZeroVector;
	FVector BoundsExtent = FVector::ZeroVector;
	InteractableActor->GetActorBounds(false, BoundsCenter, BoundsExtent);

	const FBox InteractableBounds = FBox::BuildAABB(BoundsCenter, BoundsExtent);
	const double DistanceSquared = InteractableBounds.ComputeSquaredDistanceToPoint(OwnerActor->GetActorLocation());
	const double MaxReach = SphereRadius + ServerReachTolerance;

	if (DistanceSquared > FMath::Square(MaxReach))
	{
		UE_LOG(LogInteraction, Verbose, TEXT("Server_TryToInteract: refused, %s is out of reach of %s"),
			*GetNameSafe(InteractableActor), *GetNameSafe(OwnerActor));
		return;
	}

	// The server uses its own option, never one sent by the client.
	FInteractionOption ServerOption;
	if (InteractableComponent->FindServerInteractionOption(OwnerActor, InteractionTag, ServerOption) == false)
	{
		UE_LOG(LogInteraction, Verbose, TEXT("Server_TryToInteract: refused, %s has no option %s for %s"),
			*GetNameSafe(InteractableActor), *InteractionTag.ToString(), *GetNameSafe(OwnerActor));
		return;
	}

	// ExecuteInteraction runs the option's conditions again on the server before the actor reacts.
	InteractableComponent->ExecuteInteraction(OwnerActor, ServerOption);
}

void UInteractorComponent::UpdateInteraction(float DeltaTime)
{
	if (FocusedInteractable.IsValid() == false || ActiveAttempts.IsEmpty() || GetOwner() == nullptr)
	{
		return;
	}

	for (FInteractionAttempt& Attempt : ActiveAttempts)
	{
		Attempt.Option.Trigger->UpdateTrigger(MakeTriggerContext(Attempt, DeltaTime, false, true, false), Attempt.State);
	}

	ResolveAttempts();
}

void UInteractorComponent::InteractionCompleted()
{
	if (FocusedInteractable.IsValid() == false || ActiveAttempts.IsEmpty() || GetOwner() == nullptr)
	{
		return;
	}

	// The key went up: a tap completes here, a hold that has not filled up cancels, a mash keeps going.
	for (FInteractionAttempt& Attempt : ActiveAttempts)
	{
		Attempt.Option.Trigger->StopTrigger(MakeTriggerContext(Attempt, 0.f, false, false, true), Attempt.State);
	}

	ResolveAttempts();
}

void UInteractorComponent::InteractionCancelled()
{
	if (ActiveAttempts.IsEmpty())
	{
		return;
	}

	for (FInteractionAttempt& Attempt : ActiveAttempts)
	{
		Attempt.Option.Trigger->StopTrigger(MakeTriggerContext(Attempt, 0.f, false, false, true), Attempt.State);

		// A cancelled input never runs an option, even one whose trigger would complete on release.
		if (Attempt.State.State == EInteractionTriggerState::Completed)
		{
			Attempt.State.State = EInteractionTriggerState::Cancelled;
		}
	}

	ResolveAttempts();
}

void UInteractorComponent::RefreshFocusForUI()
{
	RefreshPrompt(true);
}

void UInteractorComponent::NotifyInteractionExecuted()
{
	OnInteractionExecuted.Broadcast();

	// Forced, because the UI may hide the prompt on OnInteractionExecuted. On a remote client the server's
	// change has not arrived yet; the interactable's OnInteractionOptionsChanged refreshes the prompt
	// again the moment it does (e.g. a light switch flipping Turn On to Turn Off).
	RefreshPrompt(true);
}
