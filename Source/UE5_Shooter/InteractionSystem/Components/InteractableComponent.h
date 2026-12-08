#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Fonts/UnicodeBlockRange.h"
#include "UE5_Shooter/InteractionSystem/Core/InteractionOption.h"
#include "InteractableComponent.generated.h"

class UInteractorComponent;
class UPrimitiveComponent;
class USceneComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractionOptionsChanged, UInteractableComponent*, InteractableComponent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStateTagsChanged);

/**
 * @class UInteractableComponent
 * @brief Core component of the Interaction Framework that defines an Actor as an interactable entity.
 * 
 * OVERVIEW:
 * The Interactable Component is attached to Actors that can be interacted with in the game world (e.g., doors, 
 * loot, switches, NPCs). It holds the necessary data and state to be detected, focused, and ultimately activated 
 * by a player's or AI's `UInteractorComponent`.
 * 
 * ARCHITECTURE & PIPELINE:
 * This component works in tandem with the `UInteractorComponent`. It acts as the receiver in the interaction 
 * pipeline. The Interactor sweeps the environment, finds this component, evaluates its priority, and marks it 
 * as "focused". The actual interaction logic (e.g., opening a door) should be implemented by the owning Actor 
 * listening to interaction events, keeping the framework decoupled from specific gameplay behavior.
 * 
 * 1. Detection Flow:
 *    - The Interactor detects the Actor owning this component via Sphere/Capsule traces.
 *    - This component provides data (like Priority) to help the Interactor score it against other nearby interactables.
 * 
 * 2. Focus Flow:
 *    - When the Interactor selects this component as the best candidate, it calls focus-related events (`OnFocused`, `OnUnfocused`).
 *    - These events can be hooked up to highlight the object, display a UI prompt, or trigger sound effects.
 * 
 * 3. Interaction Flow:
 *    - When the player presses the interaction key, the Interactor notifies the currently focused InteractableComponent.
 *    - The owning Actor or this component then executes the gameplay result (server RPCs if multiplayer, unlocking, picking up, etc.).
 * 
 * MULTIPLAYER & PERFORMANCE:
 * - This component is primarily passive until focused or interacted with. It should generally have Tick disabled unless 
 *   required for specific dynamic behaviors.
 * - Server replication should be handled at the execution phase (when interaction actually happens) rather than replicating 
 *   focus states, which are usually client-side visual feedback.
 */
UCLASS(ClassGroup=(Interaction), meta=(BlueprintSpawnableComponent))
class UE5_SHOOTER_API UInteractableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** 
	 * @brief Default constructor. Sets up default component properties and disables tick by default for performance.
	 */
	UInteractableComponent();

protected:
	/**
	 * @brief Called when the game starts or when spawned.
	 * Initializes internal state and registers with relevant subsystems if necessary.
	 */
	virtual void BeginPlay() override;

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(Blueprintcallable, BlueprintAuthorityOnly,Category = "Interaction|State")
	void AddStateTag(FGameplayTag Tag);

	UFUNCTION(Blueprintcallable, BlueprintAuthorityOnly,Category = "Interaction|State")
	void RemoveStateTag(FGameplayTag Tag);

	/**
	 * Swaps one state tag for another in a single change, e.g. Door.State.Closed for Door.State.Open,
	 * so listeners never see the state in between. Does nothing when NewTag is already set.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction|State")
	void ReplaceStateTag(FGameplayTag OldTag, FGameplayTag NewTag);

	/**
	 * Sets one state of a group in a single change: removes every state tag under NewTag's parent, then adds
	 * NewTag. E.g. State.Door.Peek removes State.Door.Open or State.Door.Close, whichever is set, so the caller
	 * does not need to know the current state. Tags outside the group are kept. Does nothing when the tags
	 * would not change. A tag without a parent is simply added.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction|State")
	void SetStateTag(FGameplayTag NewTag);

	UFUNCTION(Blueprintcallable, BlueprintPure,Category = "Interaction|State")
	bool HasStateTag(FGameplayTag Tag) const {return StateTags.HasTag(Tag);};

	/**
	 * Broadcast once each time the state tags change: on the server when they are added or removed, and on
	 * clients when the change replicates. Use it for the actor's visuals, e.g. opening a door. A client can
	 * receive the current tags before BeginPlay, so also read them once after binding.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|State")
	FOnStateTagsChanged OnStateTagsChanged;

	/**
	 * Broadcast whenever this interactable's options or their prompt may have changed, e.g. a light switch
	 * flipping from Turn On to Turn Off. Every interactor focused on it refreshes its prompt at once.
	 * Fires on the server right after an interaction executes and on clients when that change replicates.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Options")
	FOnInteractionOptionsChanged OnInteractionOptionsChanged;

	/**
	 * Call when something outside an interaction changes which option is offered or what it says,
	 * e.g. from a RepNotify, a timer or a quest update. Interactions themselves already notify.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Options")
	void NotifyInteractionOptionsChanged();

	/**
	 * @brief Frame-by-frame tick function.
	 * Typically disabled for Interactables to save performance, but can be enabled if the interactable needs to 
	 * dynamically update its priority or UI state every frame.
	 */
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	/**
	 * @brief Defines the base priority of this interactable compared to others in the vicinity.
	 * 
	 * Designer Configurable: Used by the InteractorComponent's scoring algorithm.
	 * Higher values mean this item is more likely to be focused when clustered with other interactables.
	 * e.g., A critical quest item might have Priority 100, while ambient lore text has Priority 10.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Priority", meta = (ClampMin = 0, ClampMax = 100))
	int32 InteractablePriority = 10;

	/**
	 * Static interaction definitions exposed by this actor.
	 *
	 * Each entry is a designer-authored option such as "Open", "Pick Up", or
	 * "Force Door". Runtime trigger/input state is kept by the interactor.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Options")
	TArray<FInteractionOption> InteractionOptions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Debug")
	bool bEnableDebug = false;

	/**
	 * @brief Tracks whether this interactable is currently the primary focus of an Interactor.
	 * 
	 * Runtime State: If true, this item is the designated target for an interaction input.
	 * Often read by Animation Blueprints, UI Widgets, or visual effects systems.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	bool bIsFocused;

	/**
	 * @brief Triggered when an InteractorComponent selects this interactable as its best candidate.
	 * 
	 * Use this to trigger visual highlights, pop up interaction UI, or play audio cues.
	 */
	void OnFocused();

	/**
	 * @brief Triggered when an InteractorComponent loses focus on this interactable (e.g., player looks away).
	 * 
	 * Use this to clean up visual highlights or hide UI prompts.
	 */
	void OnUnfocused();

	UFUNCTION(BlueprintPure, Category = "Interaction|Options")
	TArray<FInteractionOption> GetInteractionOptions() const { return InteractionOptions; }

	/**
	 * Picks the option the interactor should see and use.
	 *
	 * The owner actor decides when it implements IUInteractableOptionInterface. Otherwise an option whose
	 * conditions pass beats one whose conditions fail, then the higher Priority wins, then the earlier entry.
	 * When no option passes, the best failing one is still returned so the UI can show why it is unavailable.
	 * Options whose required or blocked state tags do not match are skipped. Returns false when no option is offered.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool FindBestInteractionOption(AActor* Interactor, FInteractionOption& OutOption, int32& OutOptionIndex);

	/**
	 * Every option the interactor is offered right now, best first (same order as FindBestInteractionOption).
	 * Options whose state tags do not match are left out, and only the best option of each trigger type is kept,
	 * so a door can offer "tap to open" and "hold to peek" on one key. Options whose conditions fail are included
	 * so the UI can show why they are unavailable. An owner implementing IUInteractableOptionInterface offers only
	 * its own best option. Returns false when nothing is offered.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool GetOfferedOptions(AActor* Interactor, TArray<FInteractionOption>& OutOptions);

	bool FindInteractionOption(FGameplayTag InteractionTag, int32 OptionIndex, FInteractionOption& OutOption) const;

	bool ExecuteInteraction(AActor* Interactor, const FInteractionOption& InteractionOption);
	
	UFUNCTION(BlueprintCallable,BlueprintPure)
	FORCEINLINE EInteractionState GetInteractionState() const
	{
		return InteractionState;
	}
	
	///
	// Setters
	/// 
	 
	/**
	 * @brief Updates the focused state of this interactable.
	 * 
	 * @param InFocused True if the item is gaining focus, false if losing it.
	 * Typically called by the InteractorComponent during its scoring and reconciliation phase.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	FORCEINLINE void SetIsFocused(bool InFocused) { bIsFocused = InFocused; }


	/**
 * @brief Debug helper function to print the current priority text to the screen/log.
 * 
 * Programmer Debugging: Useful for verifying scoring logic in clustered environments.
 */
	void PrintPriorityText();

	/**
	 * Debug helper that prints the current state tags to the screen and log, or "is empty" when there are none.
	 * In a multiplayer play session the line is prefixed with the machine it came from.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Debug")
	void PrintStateTags() const;

	UFUNCTION(BlueprintPure, Category = "Interaction|UIAnchorPoint")
	USceneComponent* GetUIWorldAnchor() const;

	UFUNCTION(BlueprintPure, Category = "Interaction|UIAnchorPoint")
	FVector GetInteractionUIWorldLocation() const;
	
	UFUNCTION(BlueprintCallable)
	void SetInteractionState(EInteractionState InInteractionState)
	{
		InteractionState = InInteractionState;
	}
	
	/**
	 * Server side: accepts the request only when one of the options this interactable offers the interactor right
	 * now has the tag the client asked for, and returns the server's own copy. The client's copy is never used.
	 */
	bool FindServerInteractionOption(AActor* Interactor, FGameplayTag RequestedTag, FInteractionOption& OutOption);
	
private:

	/** Current state of the interactable, e.g. Door.State.Open. Changed at runtime only through Add/RemoveStateTag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_StateTags, Category = "Interaction|State", meta = (AllowPrivateAccess = "true"))
	FGameplayTagContainer StateTags;

	UFUNCTION()
	void OnRep_StateTags();

	/** Tells the owner that the state changed, then refreshes the prompt of focused interactors. */
	void HandleStateTagsChanged();

	/** Indices of the offered options, best first, one per trigger type. Ignores IUInteractableOptionInterface. */
	TArray<int32> CollectOfferedOptionIndices(AActor* Interactor) const;

	/**
	 * Bumped by the server after each executed interaction. Replicates in the same update as the owner's own
	 * state change, so its RepNotify tells clients' interactors to refresh their prompt once the new state is in.
	 */
	UPROPERTY(ReplicatedUsing = OnRep_InteractionRevision)
	uint8 InteractionRevision = 0;

	UFUNCTION()
	void OnRep_InteractionRevision();

	UPROPERTY(EditAnywhere, Category = "Interaction|State")
	EInteractionState InteractionState;
	
	UPROPERTY(EditAnywhere, Category = "Interaction|UIAnchorPoint")
	FComponentReference UIWorldAnchorReference;

	UPROPERTY(EditAnywhere, Category = "Interaction|UIAnchorPoint")
	FName UIWorldAnchorName = TEXT("UIWorldAnchor");

	UPROPERTY(EditAnywhere, Category = "Interaction|UIAnchorPoint")
	FVector FallbackUIOffset = FVector(0.f, 0.f, 100.f);
	
};