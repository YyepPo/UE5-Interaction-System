#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "UE5_Shooter/InteractionSystem/Core/InteractionInfo.h"
#include "UE5_Shooter/InteractionSystem/Core/InteractionOption.h"
#include "UE5_Shooter/InteractionSystem/Core/InteractionTypes.h"
#include "InteractorComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractableDetected,FInteractionDisplayData, InteractionDisplayData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractionLost);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCanInteractChanged,FInteractionResult, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteractionButtonHold,const FInteractionTriggerRuntimeState&, TriggerRuntimeState,bool, bFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInteractionExecuted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractionOptionsDetected, const TArray<FInteractionDisplayData>&, Options);

class AController;
class APawn;
class APlayerController;
class UInteractableComponent;

/** One offered option whose trigger is running for the current input, with its own progress. */
USTRUCT()
struct FInteractionAttempt
{
	GENERATED_BODY()

	/** The interactor's copy of the option. A UPROPERTY so its trigger stays referenced while the attempt runs. */
	UPROPERTY()
	FInteractionOption Option;

	UPROPERTY()
	FInteractionTriggerRuntimeState State;
};

/**
 * @class UInteractorComponent
 * @brief Core component of the Interaction Framework responsible for detecting, filtering, and focusing interactables.
 * 
 * OVERVIEW:
 * The Interactor Component acts as the "eyes and hands" of a player or AI character. It periodically scans the 
 * environment for valid UInteractableComponents, evaluates their relevance based on scoring criteria (distance, priority), 
 * and determines which interactable should currently have the player's focus. 
 * 
 * ARCHITECTURE & PIPELINE:
 * This component is designed as a standalone, modular framework component. It does not execute gameplay interactions 
 * itself; instead, it delegates interaction logic to the detected UInteractableComponents. This enforces a clean separation 
 * of concerns: the Interactor finds targets, and the Interactables define what happens when activated.
 * 
 * 1. Detection Flow:
 *    - Instead of ticking every frame (which is costly), this component uses optimized timer-based scanning.
 *    - Sphere Detection: Periodically sweeps a sphere around the player to find all nearby interactables.
  * 
 * 2. Focus Flow:
 *    - Interactables found by the detection sweeps are scored using `EInteractableScoringMode`. 
 *    - The best candidate (by distance, priority or screen position, depending on the mode) is selected as the Focused Interactable.
 *    - The Interactor component highlights the current focus and unhighlights previous ones to provide immediate visual feedback.
 * 
 * 3. Selection Flow:
 *    - The currently focused interactable is cached. When the player presses an "Interact" key, the owning Actor 
 *      can retrieve this focused component and call its specific interaction routines.
 * 
 * 4. Interaction Flow:
 *    - Governed by external input. Once the input is received, the actual interaction logic executes on the 
 *      Interactable Component's side, possibly triggering server RPCs for multiplayer replication.
 * 
 * PERFORMANCE & MULTIPLAYER:
 * - Detection runs on a timer. Tick is only enabled while a mash interaction is decaying.
 * - Detection runs only where the owner is locally controlled: a client's own pawn, a listen-server host,
 *   a standalone player, or an AI pawn on the server. It restarts when the pawn's controller changes.
 * - Completing an interaction sends only the interactable and the option tag to the server. The server picks
 *   its own copy of the option, checks reach and conditions, and executes it.
 */
UCLASS(ClassGroup=(Interaction), meta=(BlueprintSpawnableComponent))
class UE5_SHOOTER_API UInteractorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** 
	 * @brief Default constructor. Initializes default values for traces, collision channels, and scoring weights. 
	 */
	UInteractorComponent();

protected:
	/**
	 * @brief Called when the game starts or when spawned.
	 * Initializes detection timers if bAutoStartDetection is enabled.
	 */
	virtual void BeginPlay() override;

	/**
	 * @brief Frame-by-frame tick function.
	 * Generally disabled or unused in favor of optimized timer-based detection loops.
	 */
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * @brief Called when the component is being destroyed or removed.
	 * Cleans up timer handles and active detection states to prevent memory leaks and dangling pointers.
	 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	/**
	 * @brief Initiates the recurring timer for Sphere Detection.
	 * 
	 * Gameplay Programmers / Designers: Call this to enable proximity-based interaction detection.
	 * Useful to toggle off during cutscenes or specific gameplay states where interaction is forbidden.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Detection")
	void StartSphereDetection();

	/**
	 * @brief Stops the recurring timer for Sphere Detection and clears current highlights.
	 * 
	 * Use this when the player dies, enters a vehicle, or when interaction should be paused to save performance.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Detection")
	void StopSphereDetection();
	
	/**
	 * @brief Executes a single iteration of the Sphere Detection logic immediately.
	 * 
	 * Scans the immediate area around the player for UInteractableComponents. 
	 * Can be called manually if timer-based detection is disabled and precise, event-driven checks are preferred.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Detection")
	void PerformSphereDetection();

	/**
	 * @brief Visually highlights a specific actor, indicating it is currently focused.
	 * 
	 * @param HitActor The actor to highlight. Routes to an Interface called IHighlightable.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Highlight")
	void HighlightActor(AActor* HitActor);

	/**
	 * @brief Removes the visual highlight from a specific actor.
	 * 
	 * @param HitActor The actor to unhighlight when focus is lost or out of range.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Highlight")
	void UnHighlightActor(AActor* HitActor);

	UFUNCTION(BlueprintPure, Category = "Interaction")
	FVector GetFocusedInteractableWorldLocation() const;
	
	/** 
	 * @brief Triggered when the player initiates an interaction input.
	 * 
	 * Evaluates the currently focused interactable. If the interaction type is instant (press trigger), 
	 * it executes immediately. If it requires holding or a specific duration, it begins tracking 
	 * the interaction state and starts the interaction process.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Input")
	void InteractStarted();

	/**
	 * @brief Called every frame while an interaction is actively occurring (e.g., holding a button).
	 * 
	 * Updates the progress of continuous or hold-based interactions.
	 * 
	 * @param DeltaTime The time elapsed since the last frame.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Input")
	void UpdateInteraction(float DeltaTime);

	/**
	 * @brief Triggered when an interaction successfully completes its required duration or conditions.
	 * 
	 * Finalizes the interaction state and executes the core interaction logic on the targeted interactable.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Input")
	void InteractionCompleted();

	/**
	 * @brief Triggered when an ongoing interaction is interrupted or the input is released prematurely.
	 * 
	 * Resets the active interaction state and notifies the interactable that the action was aborted.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Input")
	void InteractionCancelled();

	UFUNCTION(Blueprintcallable, Category = "Interaction|Input")
	void RefreshFocusForUI();
	
	/**
	 * @brief The single, best-scoring interactable that is currently targeted by the player.
	 * This is the component that will receive the interaction event if the player presses the interact key.
	 */
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UInteractableComponent> FocusedInteractable;

	/** The best offered option of the focused interactable. Sent with OnInteractionOptionsDetected. */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Delegate")
	FOnInteractableDetected OnInteractableDetected;

	/**
	 * The options the focused interactable offers on the interact input, best first, e.g. "Open" (tap) and
	 * "Peek" (hold). Sent right after OnInteractableDetected, whenever the prompt is sent. With
	 * bSendOnlyUsableOptions it holds only options whose conditions pass, and is empty while none do.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Delegate")
	FOnInteractionOptionsDetected OnInteractionOptionsDetected;

	UPROPERTY(BlueprintAssignable, Category = "Interaction|Delegate")
	FOnInteractionLost OnInteractionLost;

	UPROPERTY(BlueprintAssignable, Category = "Interaction|Delegate")
	FOnCanInteractChanged OnCanInteractChanged;

	/** Progress of the running input. With several options on one key it reports the one furthest along. */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Delegate")
	FOnInteractionButtonHold OnInteractionButtonHold;

	UPROPERTY(BlueprintAssignable)
	FOnInteractionExecuted OnInteractionExecuted;
	
	/**
	 * Asks the server to run an interaction. Only the target and the option tag the player saw are sent;
	 * the server picks its own copy of the option, so a client cannot send fabricated triggers or conditions.
	 * The server refuses the request when the target is out of reach, the target no longer offers an option
	 * with that tag, or the option's conditions fail.
	 */
	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "Interaction|Network")
	void Server_TryToInteract(UInteractableComponent* InteractableComponent, FGameplayTag InteractionTag);

protected:
	
	/**
	 * @brief Automatically starts the configured detection timers on BeginPlay.
	 * 
	 * Designer Configurable: Set to false if you want to manually enable interaction via Blueprints 
	 * (e.g., after an intro cinematic completes).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Detection")
	bool bAutoStartDetection = true;

	/**
	 * @brief Defines how interactables are prioritized when multiple are detected simultaneously.
	 * 
	 * Designer Configurable: Modifies the underlying math used in SelectBestCandidate.
	 * Example: Distance-based vs Line-of-sight precision vs predefined Priority settings.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Scoring")
	EInteractableScoringMode InteractableScoringMode = EInteractableScoringMode::HybridThreshold;
	
	/**
	 * @brief Range inside which priority decides instead of distance.
	 *
	 * Designer Configurable: Only used when scoring mode is HybridThreshold. Any object inside this range
	 * beats any object outside it. Outside the range the closest object wins and priority is ignored.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Scoring",meta = (EditCondition = "InteractableScoringMode == EInteractableScoringMode::HybridThreshold",
			EditConditionHides, ClampMin = "0.0", Units = "cm"))
	float CloseRangeThreshold = 150.0f;

	/**
	 * @brief How much farther than the nearest object another one may be and still count as the same distance.
	 *
	 * Designer Configurable: Only used when scoring mode is Distance_And_Priority. Objects within this margin
	 * of the nearest one are decided by priority, then distance. At 0, priority only breaks exact ties.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Scoring",meta = (EditCondition = "InteractableScoringMode == EInteractableScoringMode::Distance_And_Priority",
			EditConditionHides, ClampMin = "0.0", Units = "cm"))
	float SameDistanceTolerance = 50.f;

	/**
	 * @brief How frequently (in seconds) the Sphere Detection routine is executed.
	 * 
	 * Performance implication: Lower values are more responsive but cost more CPU. Default (0.1s) is usually optimal.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Sphere Detection", meta = (ClampMin = "0.02"))
	float SphereDetectionInterval = 0.1f;

	/**
	 * @brief The radius of the collision sphere used to find nearby interactables.
	 * 
	 * Represents the maximum range a player can realistically notice an interactable.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Sphere Detection", meta = (ClampMin = "1.0"))
	float SphereRadius = 450.f;

	/**
	 * @brief The minimum required dot product (-1.0 to 1.0) for an object to be considered "in front".
	 * 
	 * 1.0 = exactly forward, 0.0 = 90 degrees peripheral, -1.0 = behind. 
	 * Used to filter out interactables that are close but completely out of the player's view.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Sphere Detection", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float MinimumFrontDot = 0.5f;

	/**
	 * @brief Screen space padding to restrict interactable detection near the edge of the screen.
	 * 
	 * Designer Configurable: Helps prevent objects on the extreme edges of the UI from stealing focus.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Sphere Detection", meta = (ClampMin = "0.0"))
	float ScreenEdgePadding = 0.f;
	
	/**
	 * @brief The physics object types that the Sphere Detection sweep will look for.
	 * 
	 * Optimization: Restricting this to specific channels (e.g., "Interactable" custom object type) drastically improves performance.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Sphere Detection")
	TArray<TEnumAsByte<EObjectTypeQuery>> SphereObjectTypes;

	/**
	 * @brief Collision channel used for the line of sight check from the view point to each candidate.
	 * A blocking hit on the candidate itself counts as visible.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Sphere Detection")
	TEnumAsByte<ECollisionChannel> LineOfSightChannel = ECC_Visibility;

	/**
	 * @brief Extra distance the server allows beyond SphereRadius when it validates an interaction request.
	 * Measured from the interactor to the closest point of the interactable's bounds, so large actors such as
	 * doors are not refused because their pivot is far away. Covers movement between detection and the request.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Network", meta = (ClampMin = "0.0", Units = "cm"))
	float ServerReachTolerance = 100.f;

	/**
	 * @brief When true, OnInteractionOptionsDetected lists only options the player can use right now, e.g. in range.
	 * When false it also lists options whose conditions fail, so the UI can show them greyed out with a reason.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|UI")
	bool bSendOnlyUsableOptions = true;

	/**
	 * @brief Toggles debug visualization for traces and detection volumes.
	 * 
	 * Programmer/Designer Debugging: Extremely useful for visualizing interaction ranges and trace hits.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Debug")
	bool bDrawDebug = false;

	/**
	 * @brief How long the debug shapes should remain visible on screen.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Debug", meta = (EditCondition = "bDrawDebug", ClampMin = "0.0"))
	float DebugDrawDuration = 0.12f;

private:

	/**
	 * @brief The player controller of the owning pawn, or null for AI and non-pawn owners.
	 * Screen checks and screen-center scoring only apply when there is one.
	 */
	const APlayerController* GetOwningPlayerController() const;

	/**
	 * @brief True when this component should run detection and drive UI here: the owner is a locally controlled
	 * pawn (client player, listen-server host, standalone player, server AI), a local controller, or an actor
	 * owned by one.
	 */
	bool IsLocallyControlledInteractor() const;

	/** @brief Starts or stops detection when the owning pawn is possessed, unpossessed or its controller replicates. */
	UFUNCTION()
	void HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	/** @brief Builds the prompt data for an option of an interactable. */
	FInteractionDisplayData MakeDisplayData(const UInteractableComponent* InteractableComponent, const FInteractionOption& Option) const;

	/** @brief Sends the completed option to the server, clears the active trigger and refreshes the prompt. */
	void CompleteInteraction(FGameplayTag InteractionTag);

	/** @brief Drops every running attempt and stops ticking. */
	void ResetActiveInteraction();

	/**
	 * @brief Acts on the attempts after their triggers ran: the first completed one (best option first) is sent
	 * to the server and the rest are dropped; cancelled ones are removed; progress is reported to the UI.
	 */
	void ResolveAttempts();

	/** @brief Builds the trigger context for an attempt on the focused interactable. */
	FInteractionTriggerContext MakeTriggerContext(const FInteractionAttempt& Attempt, float DeltaTime,
	                                              bool bInputPressed, bool bInputHeld, bool bInputReleased) const;

	/** @brief Logs a warning when the options sharing the key cannot all be reached, e.g. a press beside a hold. */
	void WarnAboutConflictingAttempts() const;

	static bool IsMashAttempt(const FInteractionAttempt& Attempt);

	/**
	 * @brief Updates the currently focused interactable component and handles highlight state transitions.
	 * 
	 * Dispatches focus gained/lost events to the relevant interactable components.
	 * @param NewFocusedInteractable The newly selected best candidate.
	 */
	void SetFocusedInteractable(UInteractableComponent* NewFocusedInteractable);
	
	/**
	 * Re-evaluates the focused interactable's best option and whether it can be used, and tells the UI
	 * only when the result differs from what it last sent (option, prompt text, trigger type, UI properties,
	 * anchor location, usable or not and why). Broadcasts OnInteractableDetected, then OnCanInteractChanged.
	 * Broadcasts OnInteractionLost once when a prompt was shown and the target or its option is gone.
	 *
	 * @param bForceBroadcast Send even when nothing changed, e.g. on new focus or after an interaction,
	 *                        when the UI may have hidden the prompt.
	 */
	void RefreshPrompt(bool bForceBroadcast);

	/** @brief True when the prompt data matches what was last sent to the UI. */
	bool IsSameAsLastSentPrompt(const FInteractionDisplayData& DisplayData, const FInteractionResult& Result) const;

	/** @brief Forgets the last sent prompt so the next refresh broadcasts. */
	void ClearLastSentPrompt();

	/** @brief Bound to the focused interactable's OnInteractionOptionsChanged; refreshes the prompt at once. */
	UFUNCTION()
	void HandleFocusedOptionsChanged(UInteractableComponent* InteractableComponent);

	/**
	 * @brief Cleans up old highlights.
	 * 
	 * Compares the set of currently detected interactables against previously highlighted ones,
	 * unhighlighting any that have fallen out of range or been obscured.
	 * @param CurrentInteractables The interactables found in the latest detection pass.
	 */
	void ReconcileHighlightedInteractables(const TSet<TWeakObjectPtr<UInteractableComponent>>& CurrentInteractables);

	/**
	 * @brief Resets all current focus and detection states.
	 * 
	 * Called when stopping detection or ending play. Ensures no UI elements or states get stuck.
	 */
	void ClearDetectionState();

	/**
	 * @brief Internal helper to trigger the highlight visual logic on a specific interactable component.
	 * 
	 * @param InteractableComponent The component to highlight.
	 */
	void HighlightInteractable(UInteractableComponent* InteractableComponent);

	/**
	 * @brief Internal helper to remove the highlight visual logic from a specific interactable component.
	 * 
	 * @param InteractableComponent The component to unhighlight.
	 */
	void UnHighlightInteractable(UInteractableComponent* InteractableComponent);

	/**
	 * @brief Checks if a weak pointer to an interactable component is valid and safe to use.
	 * 
	 * @param InteractableComponent The weak pointer to evaluate.
	 * @return True if the component exists and is not pending kill.
	 */
	bool IsValidInteractableComponent(const TWeakObjectPtr<UInteractableComponent>& InteractableComponent) const;


	void ClearActiveInteraction(UInteractableComponent* PreviousFocusedInteractable);

	UFUNCTION(BlueprintCallable, Category = "InteractionSystem")
	UInteractableComponent* GetInteractableComponent() const
	{
		return FocusedInteractable.Get();
	};
	
	/**
	 * @brief Iterates through all DetectedInteractables, evaluates their scores, and returns the highest scoring one.
	 * 
	 * This is the final step in the detection pipeline before assigning focus.
	 * @return The best candidate for interaction, or nullptr if none are suitable.
	 */
	UInteractableComponent* SelectBestCandidate();
	
	/**
	 * @brief Constructs the object query parameters based on SphereObjectTypes.
	 * 
	 * Used internally for physics queries.
	 * @return The formatted query params.
	 */
	FCollisionObjectQueryParams BuildSphereObjectQueryParams() const;

	/**
	 * @brief Handle for the recurring Sphere Detection timer.
	 * Stored to allow pausing/stopping the timer without ticking.
	 */
	FTimerHandle SphereDetectionTimerHandle;

	/**
	 * @brief The Actor that currently holds the player's interaction focus.
	 * Kept as a WeakPtr to prevent memory leaks if the actor is suddenly destroyed.
	 */
	TWeakObjectPtr<AActor> CurrentlyFocusedActor;

	/**
	 * @brief The Actor that previously held focus. Used for tracking state changes.
	 */
	TWeakObjectPtr<AActor> LastFocusActor;

	/**
	 * @brief The active set of all interactables currently within detection range.
	 * Used as the pool of candidates for scoring.
	 */
	TSet<TWeakObjectPtr<UInteractableComponent>> DetectedInteractables;

	/**
	 * @brief The set of interactables that are currently visually highlighted.
	 * Kept synchronized to ensure no objects stay highlighted indefinitely.
	 */
	TSet<TWeakObjectPtr<UInteractableComponent>> HighlightedInteractables;

	/**
	 * The offered options whose triggers are running for the current input, best option first.
	 * Several run at once when one key has several options, e.g. a tap to open and a hold to peek.
	 */
	UPROPERTY(Transient)
	TArray<FInteractionAttempt> ActiveAttempts;

	void NotifyInteractionExecuted();

	/** The interactable whose OnInteractionOptionsChanged this component is bound to. */
	TWeakObjectPtr<UInteractableComponent> BoundOptionsInteractable;

	/** What the UI was last told. Compared on every refresh so unchanged prompts are not re-sent. */
	bool bHasSentPrompt = false;
	FInteractionDisplayData LastSentDisplayData;
	FInteractionResult LastSentResult;
	TArray<FGameplayTag> LastSentOptionTags;

	/** A prompt anchor that moved less than this is treated as unchanged. */
	static constexpr float PromptMoveTolerance = 1.f;

};