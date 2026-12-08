#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ViewQueryLibrary.generated.h"

class APlayerController;

/**
 * Stateless view and visibility queries: where an actor looks from, and whether another actor is in front of it,
 * on screen or visible from a point. Used by the interaction system and meant for any other system that needs them
 * (aim assist, AI perception helpers, UI markers, ...).
 *
 * Every function that takes a target actor aims at the center of the target's bounds (see GetActorBoundsCenter),
 * falling back to its pivot when it has no bounds, so large actors whose pivot is far from their body work.
 *
 * Screen functions use the player controller's full viewport.
 */
UCLASS()
class UE5_SHOOTER_API UViewQueryLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Where an actor looks from. A pawn possessed by a player controller uses the controller's view (the active
	 * camera); anything else (AI, controllers, other actors) uses its eyes view point.
	 *
	 * @return False only when Viewer is null; the outputs are then zero location and world forward.
	 */
	UFUNCTION(BlueprintPure, Category = "View")
	static bool GetViewPoint(const AActor* Viewer, FVector& OutViewLocation, FVector& OutViewForward);

	/**
	 * Center of the actor's bounds, or its location when it has no bounds. Zero vector when Actor is null.
	 *
	 * @param bOnlyCollidingComponents Only count components with collision enabled.
	 */
	UFUNCTION(BlueprintPure, Category = "View")
	static FVector GetActorBoundsCenter(const AActor* Actor, bool bOnlyCollidingComponents = false);

	/**
	 * True when the target's bounds center lies inside the view cone.
	 *
	 * @param MinimumDot Cosine of the cone's half angle: 1 = straight ahead only, 0 = 90 degrees to either side,
	 *                   -1 = everything.
	 */
	UFUNCTION(BlueprintPure, Category = "View")
	static bool IsActorInFrontOfView(const AActor* Target, const FVector& ViewLocation, const FVector& ViewForward,
	                                 float MinimumDot = 0.5f);

	/** IsActorInFrontOfView using the viewer's GetViewPoint. False when either actor is null. */
	UFUNCTION(BlueprintPure, Category = "View")
	static bool IsActorInFrontOfCamera(const AActor* Viewer, const AActor* Target, float MinimumDot = 0.5f);

	/**
	 * True when the screen area covered by the target's bounding box overlaps the viewport shrunk by
	 * ScreenEdgePadding on every side. A box that is partly behind the camera (the viewer standing at or inside it)
	 * counts as on screen. False when either argument is null or the viewport has no size.
	 *
	 * @param ScreenEdgePadding Pixels ignored at each screen edge.
	 */
	UFUNCTION(BlueprintPure, Category = "View")
	static bool IsActorOnScreen(const APlayerController* PlayerController, const AActor* Target,
	                            float ScreenEdgePadding = 0.f);

	/**
	 * True when nothing blocks TraceChannel between ViewLocation and the target's bounds center.
	 * A blocking hit on the target itself counts as visible.
	 *
	 * @param ActorsToIgnore Usually the viewer itself, so its own body does not block the trace.
	 */
	UFUNCTION(BlueprintCallable, Category = "View", meta = (AutoCreateRefTerm = "ActorsToIgnore"))
	static bool HasClearLineOfSight(const AActor* Target, const FVector& ViewLocation,
	                                const TArray<AActor*>& ActorsToIgnore,
	                                ECollisionChannel TraceChannel = ECC_Visibility,
	                                bool bDrawDebug = false, float DebugDrawDuration = 0.f);

	/**
	 * How close the target's bounds center is to the screen center: 1 at the center, 0 at a corner, off screen,
	 * behind the camera, or when either argument is null.
	 */
	UFUNCTION(BlueprintPure, Category = "View")
	static float GetScreenCenterProximity(const APlayerController* PlayerController, const AActor* Target);

	/**
	 * World ray through the center of the player's screen, e.g. for a use or aim trace.
	 * Falls back to the controller's view point when the viewport has no size.
	 *
	 * @return False only when PlayerController is null.
	 */
	UFUNCTION(BlueprintPure, Category = "View")
	static bool GetScreenCenterWorldRay(const APlayerController* PlayerController, FVector& OutWorldLocation,
	                                    FVector& OutWorldDirection);
};
