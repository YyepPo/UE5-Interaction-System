#include "InteractableComponent.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "InteractorComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"
#include "UE5_Shooter/InteractionSystem/Interfaces/InteractableReceiver.h"
#include "UE5_Shooter/InteractionSystem/Interfaces/UInteractableOptionInterface.h"
#include "UE5_Shooter/InteractionSystem/Triggers/InteractionTrigger.h"
#include "UE5_Shooter/Logger.h"

UInteractableComponent::UInteractableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	InteractionState = EInteractionState::EIS_NONE;
}

void UInteractableComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UInteractableComponent, InteractionRevision);
	DOREPLIFETIME(UInteractableComponent, StateTags);
}

void UInteractableComponent::BeginPlay()
{
	Super::BeginPlay();

	GetUIWorldAnchor();
}

void UInteractableComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UInteractableComponent::OnFocused()
{
	bIsFocused = true;
}

void UInteractableComponent::OnUnfocused()
{
	bIsFocused = false;
}

void UInteractableComponent::PrintPriorityText()
{
	AActor* Actor = GetOwner();
	if (Actor == nullptr)
	{
		return;
	}
	const FVector DisplayLocation = Actor->GetActorLocation() + FVector(0,0,100.f);
	const FString DisplayText = FString::Printf(TEXT("Item Priority %d"), InteractablePriority);
	DrawDebugString(GetWorld(),DisplayLocation,DisplayText,nullptr,FColor::Yellow);
}

void UInteractableComponent::PrintStateTags() const
{
	const FString TagsText = StateTags.IsEmpty() ? FString(TEXT("is empty")) : StateTags.ToStringSimple();
	const FString Message = FString::Printf(TEXT("%s state tags: %s"), *GetNameSafe(GetOwner()), *TagsText);

	GEngine->AddOnScreenDebugMessage(-1,0.f,FColor::Blue,Message);
}

USceneComponent* UInteractableComponent::GetUIWorldAnchor() const
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	if (UIWorldAnchorReference.ComponentProperty != NAME_None)
	{
		return Cast<USceneComponent>(UIWorldAnchorReference.GetComponent(OwnerActor));
	}

	TArray<USceneComponent*> SceneComponents;
	OwnerActor->GetComponents(SceneComponents);

	for (USceneComponent* SceneComponent : SceneComponents)
	{
		if (SceneComponent && SceneComponent->GetFName() == UIWorldAnchorName)
		{
			return SceneComponent;
		}
	}

	return OwnerActor->GetRootComponent();
}

FVector UInteractableComponent::GetInteractionUIWorldLocation() const
{
		if (const USceneComponent* Anchor = GetUIWorldAnchor())
		{
			return Anchor->GetComponentLocation();
		}

		const AActor* OwnerActor = GetOwner();
		return OwnerActor
			? OwnerActor->GetActorLocation() + FallbackUIOffset
			: FVector::ZeroVector;
}

bool UInteractableComponent::FindServerInteractionOption(AActor* Interactor, FGameplayTag RequestedTag,
                                                         FInteractionOption& OutOption)
{
	if (IsValid(Interactor) == false || IsValid(GetOwner()) == false)
	{
		return false;
	}

	// The player must be asking for an option the server would offer right now.
	TArray<FInteractionOption> OfferedOptions;
	GetOfferedOptions(Interactor, OfferedOptions);

	for (const FInteractionOption& Option : OfferedOptions)
	{
		if (Option.InteractionTag == RequestedTag)
		{
			OutOption = Option;
			return true;
		}
	}

	return false;
}

bool UInteractableComponent::GetOfferedOptions(AActor* Interactor, TArray<FInteractionOption>& OutOptions)
{
	OutOptions.Reset();

	AActor* OwnerActor = GetOwner();
	if (IsValid(Interactor) == false || IsValid(OwnerActor) == false)
	{
		return false;
	}

	// An owner that picks its own option offers only that one.
	if (OwnerActor->Implements<UUInteractableOptionInterface>())
	{
		FInteractionOption BestOption;
		int32 BestIndex = INDEX_NONE;

		if (FindBestInteractionOption(Interactor, BestOption, BestIndex))
		{
			OutOptions.Add(BestOption);
		}

		return OutOptions.IsEmpty() == false;
	}

	for (const int32 Index : CollectOfferedOptionIndices(Interactor))
	{
		OutOptions.Add(InteractionOptions[Index]);
	}

	return OutOptions.IsEmpty() == false;
}

TArray<int32> UInteractableComponent::CollectOfferedOptionIndices(AActor* Interactor) const
{
	AActor* OwnerActor = GetOwner();

	struct FCandidate
	{
		int32 Index = INDEX_NONE;
		bool bCanInteract = false;
	};

	TArray<FCandidate> Candidates;

	// Debug: explains every option's fate. Runs on each detection scan, so only switch it on while looking.
	const auto LogOption = [this, OwnerActor](int32 Index, const TCHAR* Verdict)
	{
		if (bEnableDebug == false)
		{
			return;
		}

		const FInteractionOption& Option = InteractionOptions[Index];
		const UInteractionTrigger* Trigger = Option.Trigger;

		UE_LOG(LogInteraction, Log, TEXT("%s option [%d] %s (%s, trigger %s): %s. State tags: [%s], required: [%s], blocked: [%s]"),
			*GetNameSafe(OwnerActor),
			Index,
			*Option.InteractionTag.ToString(),
			*Option.UIProperties.DisplayName.ToString(),
			Trigger != nullptr ? *Trigger->GetClass()->GetName() : TEXT("none"),
			Verdict,
			*StateTags.ToStringSimple(),
			*Option.RequiredStateTags.ToStringSimple(),
			*Option.BlockedStateTags.ToStringSimple());
	};

	for (int32 Index = 0; Index < InteractionOptions.Num(); ++Index)
	{
		const FInteractionOption& Option = InteractionOptions[Index];

		if (StateTags.HasAll(Option.RequiredStateTags) == false)
		{
			LogOption(Index, TEXT("hidden, a required state tag is missing"));
			continue;
		}

		if (StateTags.HasAny(Option.BlockedStateTags))
		{
			LogOption(Index, TEXT("hidden, a blocked state tag is set"));
			continue;
		}

		Candidates.Add({ Index, Option.CanInteract(Interactor, OwnerActor).bCanInteract });
	}

	// A usable option beats an unusable one; then higher Priority; an earlier entry wins ties.
	Candidates.StableSort([this](const FCandidate& A, const FCandidate& B)
	{
		if (A.bCanInteract != B.bCanInteract)
		{
			return A.bCanInteract;
		}

		return InteractionOptions[A.Index].Priority > InteractionOptions[B.Index].Priority;
	});

	// One option per input pattern: two taps on the same key cannot both be meant, so only the best one stays.
	TArray<int32> OfferedIndices;
	TArray<EActionTriggerType, TInlineAllocator<4>> UsedTriggerTypes;

	for (const FCandidate& Candidate : Candidates)
	{
		const UInteractionTrigger* Trigger = InteractionOptions[Candidate.Index].Trigger;
		const EActionTriggerType TriggerType = Trigger != nullptr ? Trigger->GetTriggerType() : EActionTriggerType::ETP_None;

		if (UsedTriggerTypes.Contains(TriggerType))
		{
			LogOption(Candidate.Index, TEXT("hidden, a better option already uses the same trigger type"));
			continue;
		}

		LogOption(Candidate.Index, Candidate.bCanInteract ? TEXT("offered") : TEXT("offered, but its conditions fail"));

		UsedTriggerTypes.Add(TriggerType);
		OfferedIndices.Add(Candidate.Index);
	}

	return OfferedIndices;
}

bool UInteractableComponent::FindBestInteractionOption_Implementation(AActor* Interactor, FInteractionOption& OutOption, int32& OutOptionIndex)
{
	AActor* OwnerActor = GetOwner();
	if (IsValid(Interactor) == false || IsValid(OwnerActor) == false)
	{
		return false;
	}

	// Ask the owner actor first; if it handles it, we're done.
	if (OwnerActor->Implements<UUInteractableOptionInterface>())
	{
		return IUInteractableOptionInterface::Execute_FindBestInteractionOption(
			OwnerActor, Interactor, OutOption, OutOptionIndex);
	}

	const TArray<int32> OfferedIndices = CollectOfferedOptionIndices(Interactor);

	if (OfferedIndices.IsEmpty())
	{
		return false;
	}

	OutOptionIndex = OfferedIndices[0];
	OutOption = InteractionOptions[OutOptionIndex];
	return true;
}

bool UInteractableComponent::FindInteractionOption(FGameplayTag InteractionTag, int32 OptionIndex, FInteractionOption& OutOption) const
{
	if (InteractionOptions.IsValidIndex(OptionIndex))
	{
		const FInteractionOption& Option = InteractionOptions[OptionIndex];
		if (InteractionTag.IsValid() == false || Option.InteractionTag == InteractionTag)
		{
			OutOption = Option;
			return true;
		}
	}

	if (InteractionTag.IsValid())
	{
		for (const FInteractionOption& Option : InteractionOptions)
		{
			if (Option.InteractionTag == InteractionTag)
			{
				OutOption = Option;
				return true;
			}
		}
	}

	return false;
}

bool UInteractableComponent::ExecuteInteraction(AActor* Interactor,const FInteractionOption& InteractionOption)
{
	AActor* OwnerActor = GetOwner();
	if (IsValid(Interactor) == false || IsValid(OwnerActor) == false)
	{
		return false;
	}

	if (OwnerActor->Implements<UInteractableReceiver>() == false)
	{
		UE_LOG(LogInteraction, Warning, TEXT("ExecuteInteraction: %s has an InteractableComponent but does not implement InteractableReceiver"),
			*OwnerActor->GetActorNameOrLabel());
		return false;
	}

	const FInteractionResult Result = InteractionOption.CanInteract(Interactor, OwnerActor);
	if (Result.bCanInteract == false)
	{
		UE_LOG(LogInteraction, Verbose, TEXT("ExecuteInteraction: %s refused %s: %s"),
			*OwnerActor->GetActorNameOrLabel(), *GetNameSafe(Interactor), *Result.FailureReason.ToString());
		return false;
	}

	IInteractableReceiver::Execute_HandleInteraction(OwnerActor, Interactor, InteractionOption);

	// The reaction may have changed which option is offered. Clients hear about it through the
	// replicated revision, in the same update as the owner's new state.
	if (OwnerActor->HasAuthority())
	{
		++InteractionRevision;
	}

	NotifyInteractionOptionsChanged();
	return true;
}

void UInteractableComponent::NotifyInteractionOptionsChanged()
{
	OnInteractionOptionsChanged.Broadcast(this);
}

void UInteractableComponent::OnRep_InteractionRevision()
{
	NotifyInteractionOptionsChanged();
}

void UInteractableComponent::AddStateTag(FGameplayTag Tag)
{
	if (GetOwner()->HasAuthority() == false || StateTags.HasTagExact(Tag))
	{
		return;
	}

	StateTags.AddTag(Tag);
	HandleStateTagsChanged();
}

void UInteractableComponent::RemoveStateTag(FGameplayTag Tag)
{
	if (GetOwner()->HasAuthority() == false || StateTags.HasTagExact(Tag) == false)
	{
		return;
	}

	StateTags.RemoveTag(Tag);
	HandleStateTagsChanged();
}

void UInteractableComponent::ReplaceStateTag(FGameplayTag OldTag, FGameplayTag NewTag)
{
	if (GetOwner()->HasAuthority() == false || StateTags.HasTagExact(NewTag))
	{
		return;
	}

	StateTags.RemoveTag(OldTag);
	StateTags.AddTag(NewTag);
	HandleStateTagsChanged();
}

void UInteractableComponent::SetStateTag(FGameplayTag NewTag)
{
	if (GetOwner()->HasAuthority() == false || NewTag.IsValid() == false)
	{
		return;
	}

	const FGameplayTag Group = NewTag.RequestDirectParent();

	// Keep every tag outside NewTag's group, then add NewTag.
	FGameplayTagContainer NewStateTags;

	for (const FGameplayTag& Tag : StateTags)
	{
		const bool bInGroup = Group.IsValid() && Tag.MatchesTag(Group);

		if (bInGroup == false)
		{
			NewStateTags.AddTag(Tag);
		}
	}

	NewStateTags.AddTag(NewTag);

	if (NewStateTags == StateTags)
	{
		return;
	}

	StateTags = MoveTemp(NewStateTags);
	HandleStateTagsChanged();
}

void UInteractableComponent::OnRep_StateTags()
{
	HandleStateTagsChanged();
}

void UInteractableComponent::HandleStateTagsChanged()
{
	OnStateTagsChanged.Broadcast();
	NotifyInteractionOptionsChanged();
}
