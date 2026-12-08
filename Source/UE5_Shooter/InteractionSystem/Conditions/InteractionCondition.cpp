#include "InteractionCondition.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayTagAssetInterface.h"

#define LOCTEXT_NAMESPACE "InteractionSystem"

///
/// Base condition
///

bool UInteractionCondition::HasValidActors(const FInteractionQuery& Query)
{
	return IsValid(Query.Interactor) && IsValid(Query.InteractableActor);
}

bool UInteractionCondition::CanInteract_Implementation(const FInteractionQuery& Query) const
{
	return HasValidActors(Query);
}

FInteractionResult UInteractionCondition::CheckInteraction(const FInteractionQuery& Query) const
{
	// Routes through the native event so C++ and Blueprint overrides of CanInteract both apply.
	if (CanInteract(Query))
	{
		return FInteractionResult::Success();
	}

	return FInteractionResult::Fail(FailureReason, FailureType);
}

///
/// Distance
///

bool UInteractionDistanceCondition::CanInteract_Implementation(const FInteractionQuery& Query) const
{
	return CheckInteraction(Query).bCanInteract;
}

FInteractionResult UInteractionDistanceCondition::CheckInteraction(const FInteractionQuery& Query) const
{
	if (HasValidActors(Query) == false)
	{
		return FInteractionResult::Fail(LOCTEXT("InvalidActors", "Invalid actors"));
	}

	const double DistanceSquared = FVector::DistSquared(
		Query.Interactor->GetActorLocation(),
		Query.InteractableActor->GetActorLocation());

	if (DistanceSquared > FMath::Square(MaxDistance))
	{
		return FInteractionResult::Fail(LOCTEXT("TooFar", "Too far away"), EInteractionFailureType::OutOfRange);
	}

	return FInteractionResult::Success();
}

///
/// Gameplay tags
///

namespace InteractionConditionTags
{
	static FGameplayTagContainer GetOwnedTags(const AActor* Actor)
	{
		FGameplayTagContainer OwnedTags;

		if (const IGameplayTagAssetInterface* TagAsset = Cast<IGameplayTagAssetInterface>(Actor))
		{
			TagAsset->GetOwnedGameplayTags(OwnedTags);
		}

		return OwnedTags;
	}

	/** Returns success, or a failure naming the missing or blocking tags. */
	static FInteractionResult CheckTagRules(
		const AActor* Actor,
		const FGameplayTagContainer& RequiredTags,
		const FGameplayTagContainer& BlockedTags)
	{
		if (RequiredTags.IsEmpty() && BlockedTags.IsEmpty())
		{
			return FInteractionResult::Success();
		}

		const FGameplayTagContainer OwnedTags = GetOwnedTags(Actor);

		if (OwnedTags.HasAll(RequiredTags) == false)
		{
			return FInteractionResult::Fail(
				FText::Format(LOCTEXT("MissingTags", "Requires: {0}"), FText::FromString(RequiredTags.ToStringSimple())),
				EInteractionFailureType::TagGated);
		}

		if (OwnedTags.HasAny(BlockedTags))
		{
			return FInteractionResult::Fail(
				FText::Format(LOCTEXT("BlockedTags", "Blocked by: {0}"), FText::FromString(BlockedTags.ToStringSimple())),
				EInteractionFailureType::TagGated);
		}

		return FInteractionResult::Success();
	}
}

bool UInteractionGameplayTagCondition::CanInteract_Implementation(const FInteractionQuery& Query) const
{
	return CheckInteraction(Query).bCanInteract;
}

FInteractionResult UInteractionGameplayTagCondition::CheckInteraction(const FInteractionQuery& Query) const
{
	if (HasValidActors(Query) == false)
	{
		return FInteractionResult::Fail(LOCTEXT("InvalidActors", "Invalid actors"));
	}

	const FInteractionResult InteractorResult = InteractionConditionTags::CheckTagRules(
		Query.Interactor,
		RequiredInteractorTags,
		BlockedInteractorTags);

	if (InteractorResult.bCanInteract == false)
	{
		return InteractorResult;
	}

	return InteractionConditionTags::CheckTagRules(
		Query.InteractableActor,
		RequiredInteractableTags,
		BlockedInteractableTags);
}

///
/// Line of sight
///

bool UInteractionLineOfSightCondition::CanInteract_Implementation(const FInteractionQuery& Query) const
{
	if (HasValidActors(Query) == false)
	{
		return false;
	}

	UWorld* World = Query.Interactor->GetWorld();
	if (World == nullptr)
	{
		return false;
	}

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	Query.Interactor->GetActorEyesViewPoint(ViewLocation, ViewRotation);

	const FVector TargetLocation = Query.InteractableActor->GetActorLocation() + FVector(0.f, 0.f, TargetHeightOffset);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(InteractionLineOfSightCondition), false, Query.Interactor);

	FHitResult HitResult;
	const bool bBlocked = World->LineTraceSingleByChannel(
		HitResult,
		ViewLocation,
		TargetLocation,
		TraceChannel,
		QueryParams);

	// Hitting the target itself means nothing is in the way.
	return bBlocked == false || HitResult.GetActor() == Query.InteractableActor;
}

#undef LOCTEXT_NAMESPACE
