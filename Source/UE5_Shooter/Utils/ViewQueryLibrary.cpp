#include "ViewQueryLibrary.h"

#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

bool UViewQueryLibrary::GetViewPoint(const AActor* Viewer, FVector& OutViewLocation, FVector& OutViewForward)
{
	OutViewLocation = FVector::ZeroVector;
	OutViewForward = FVector::ForwardVector;

	if (Viewer == nullptr)
	{
		return false;
	}

	const APawn* ViewerPawn = Cast<APawn>(Viewer);
	const APlayerController* PlayerController = ViewerPawn != nullptr
		? Cast<APlayerController>(ViewerPawn->GetController())
		: nullptr;

	FRotator ViewRotation = FRotator::ZeroRotator;

	if (PlayerController != nullptr)
	{
		PlayerController->GetPlayerViewPoint(OutViewLocation, ViewRotation);
	}
	else
	{
		Viewer->GetActorEyesViewPoint(OutViewLocation, ViewRotation);
	}

	OutViewForward = ViewRotation.Vector();
	return true;
}

FVector UViewQueryLibrary::GetActorBoundsCenter(const AActor* Actor, bool bOnlyCollidingComponents)
{
	if (Actor == nullptr)
	{
		return FVector::ZeroVector;
	}

	FVector BoundsCenter = FVector::ZeroVector;
	FVector BoundsExtent = FVector::ZeroVector;
	Actor->GetActorBounds(bOnlyCollidingComponents, BoundsCenter, BoundsExtent);

	return BoundsExtent.IsNearlyZero() ? Actor->GetActorLocation() : BoundsCenter;
}

bool UViewQueryLibrary::IsActorInFrontOfView(const AActor* Target, const FVector& ViewLocation,
                                             const FVector& ViewForward, float MinimumDot)
{
	if (Target == nullptr)
	{
		return false;
	}

	const FVector DirectionToTarget = (GetActorBoundsCenter(Target) - ViewLocation).GetSafeNormal();

	return FVector::DotProduct(ViewForward.GetSafeNormal(), DirectionToTarget) >= MinimumDot;
}

bool UViewQueryLibrary::IsActorInFrontOfCamera(const AActor* Viewer, const AActor* Target, float MinimumDot)
{
	FVector ViewLocation;
	FVector ViewForward;
	if (GetViewPoint(Viewer, ViewLocation, ViewForward) == false)
	{
		return false;
	}

	return IsActorInFrontOfView(Target, ViewLocation, ViewForward, MinimumDot);
}

bool UViewQueryLibrary::IsActorOnScreen(const APlayerController* PlayerController, const AActor* Target,
                                        float ScreenEdgePadding)
{
	if (PlayerController == nullptr || Target == nullptr)
	{
		return false;
	}

	int32 ViewportSizeX = 0;
	int32 ViewportSizeY = 0;
	PlayerController->GetViewportSize(ViewportSizeX, ViewportSizeY);

	if (ViewportSizeX <= 0 || ViewportSizeY <= 0)
	{
		return false;
	}

	FVector BoundsCenter = FVector::ZeroVector;
	FVector BoundsExtent = FVector::ZeroVector;
	Target->GetActorBounds(false, BoundsCenter, BoundsExtent);

	if (BoundsExtent.IsNearlyZero())
	{
		BoundsCenter = Target->GetActorLocation();
	}

	// Project the eight corners of the bounding box and collect the screen rectangle they cover.
	FBox2D ScreenBounds(ForceInit);
	bool bAnyCornerInFront = false;
	bool bAnyCornerBehind = false;

	for (int32 CornerIndex = 0; CornerIndex < 8; ++CornerIndex)
	{
		const FVector CornerSigns(
			(CornerIndex & 1) != 0 ? 1.0 : -1.0,
			(CornerIndex & 2) != 0 ? 1.0 : -1.0,
			(CornerIndex & 4) != 0 ? 1.0 : -1.0);

		const FVector Corner = BoundsCenter + BoundsExtent * CornerSigns;

		FVector2D ScreenPosition = FVector2D::ZeroVector;
		if (PlayerController->ProjectWorldLocationToScreen(Corner, ScreenPosition, false))
		{
			ScreenBounds += ScreenPosition;
			bAnyCornerInFront = true;
		}
		else
		{
			bAnyCornerBehind = true;
		}
	}

	if (bAnyCornerInFront == false)
	{
		return false;
	}

	// The box crosses the camera plane: the viewer is at or inside it.
	if (bAnyCornerBehind)
	{
		return true;
	}

	const double MaxPadding = FMath::Min(ViewportSizeX, ViewportSizeY) * 0.5;
	const double Padding = FMath::Clamp(static_cast<double>(ScreenEdgePadding), 0.0, MaxPadding);

	const FBox2D PaddedViewport(
		FVector2D(Padding, Padding),
		FVector2D(ViewportSizeX - Padding, ViewportSizeY - Padding));

	return ScreenBounds.Intersect(PaddedViewport);
}

bool UViewQueryLibrary::HasClearLineOfSight(const AActor* Target, const FVector& ViewLocation,
                                            const TArray<AActor*>& ActorsToIgnore, ECollisionChannel TraceChannel,
                                            bool bDrawDebug, float DebugDrawDuration)
{
	UWorld* World = Target != nullptr ? Target->GetWorld() : nullptr;
	if (World == nullptr)
	{
		return false;
	}

	const FVector TargetCenter = GetActorBoundsCenter(Target);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ViewQueryLineOfSight), false);
	QueryParams.AddIgnoredActors(ActorsToIgnore);

	FHitResult HitResult;
	const bool bBlocked = World->LineTraceSingleByChannel(
		HitResult,
		ViewLocation,
		TargetCenter,
		TraceChannel,
		QueryParams);

	// Hitting the target itself means nothing is in the way.
	const bool bVisible = bBlocked == false || HitResult.GetActor() == Target;

#if ENABLE_DRAW_DEBUG
	if (bDrawDebug)
	{
		const FVector LineEnd = bBlocked ? FVector(HitResult.ImpactPoint) : TargetCenter;
		DrawDebugLine(World, ViewLocation, LineEnd, bVisible ? FColor::Green : FColor::Red, false, DebugDrawDuration);
	}
#endif

	return bVisible;
}

float UViewQueryLibrary::GetScreenCenterProximity(const APlayerController* PlayerController, const AActor* Target)
{
	if (PlayerController == nullptr || Target == nullptr)
	{
		return 0.f;
	}

	int32 ViewportSizeX = 0;
	int32 ViewportSizeY = 0;
	PlayerController->GetViewportSize(ViewportSizeX, ViewportSizeY);

	if (ViewportSizeX <= 0 || ViewportSizeY <= 0)
	{
		return 0.f;
	}

	FVector2D ScreenPosition = FVector2D::ZeroVector;
	if (PlayerController->ProjectWorldLocationToScreen(GetActorBoundsCenter(Target), ScreenPosition, false) == false)
	{
		// Behind the camera.
		return 0.f;
	}

	const FVector2D ScreenCenter(ViewportSizeX * 0.5, ViewportSizeY * 0.5);
	const double CenterToCorner = FMath::Max(ScreenCenter.Size(), 1.0);
	const double PixelDistance = FVector2D::Distance(ScreenPosition, ScreenCenter);

	return static_cast<float>(1.0 - FMath::Clamp(PixelDistance / CenterToCorner, 0.0, 1.0));
}

bool UViewQueryLibrary::GetScreenCenterWorldRay(const APlayerController* PlayerController, FVector& OutWorldLocation,
                                                FVector& OutWorldDirection)
{
	OutWorldLocation = FVector::ZeroVector;
	OutWorldDirection = FVector::ForwardVector;

	if (PlayerController == nullptr)
	{
		return false;
	}

	int32 ViewportSizeX = 0;
	int32 ViewportSizeY = 0;
	PlayerController->GetViewportSize(ViewportSizeX, ViewportSizeY);

	if (ViewportSizeX > 0 && ViewportSizeY > 0)
	{
		const bool bDeprojected = PlayerController->DeprojectScreenPositionToWorld(
			ViewportSizeX * 0.5f,
			ViewportSizeY * 0.5f,
			OutWorldLocation,
			OutWorldDirection);

		if (bDeprojected)
		{
			return true;
		}
	}

	FRotator ViewRotation = FRotator::ZeroRotator;
	PlayerController->GetPlayerViewPoint(OutWorldLocation, ViewRotation);
	OutWorldDirection = ViewRotation.Vector();
	return true;
}
