#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InteractionTypes.generated.h"

/**
 * Trigger lifecycle used by the interactor-owned runtime state.
 *
 * Trigger UObject instances are static behavior/configuration objects. They may
 * read and write FInteractionTriggerRuntimeState, but they must not keep player
 * progress in member variables because the same option can be evaluated by many
 * players at once.
 */
UENUM(BlueprintType)
enum class EInteractionTriggerState : uint8
{
	None UMETA(DisplayName = "None"),
	Started UMETA(DisplayName = "Started"),
	InProgress UMETA(DisplayName = "In Progress"),
	Completed UMETA(DisplayName = "Completed"),
	Cancelled UMETA(DisplayName = "Cancelled")
};

/** Per-interactor mutable trigger data. Owned by UInteractorComponent. */
USTRUCT(BlueprintType)
struct UE5_SHOOTER_API FInteractionTriggerRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction|Runtime")
	EInteractionTriggerState State = EInteractionTriggerState::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction|Runtime")
	float ElapsedTime = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction|Runtime")
	float Progress = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction|Runtime")
	int32 InputPressCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction|Runtime")
	bool bInputHeld = false;

	/** World time in seconds when the input went down, for triggers that measure the press length. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction|Runtime")
	double StartTime = 0.0;

	void Reset()
	{
		State = EInteractionTriggerState::None;
		ElapsedTime = 0.f;
		Progress = 0.f;
		InputPressCount = 0;
		bInputHeld = false;
		StartTime = 0.0;
	}
};

/** Immutable query data passed into interaction conditions. */
USTRUCT(BlueprintType)
struct UE5_SHOOTER_API FInteractionQuery
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AActor> Interactor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AActor> InteractableActor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	FGameplayTag InteractionTag;
};

/** Runtime input/context passed into trigger behavior. */
USTRUCT(BlueprintType)
struct UE5_SHOOTER_API FInteractionTriggerContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AActor> Interactor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AActor> InteractableActor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	FGameplayTag InteractionTag;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	float DeltaTime = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	bool bInputPressed = false;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	bool bInputReleased = false;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction")
	bool bInputHeld = false;
};

UENUM(BlueprintType)
enum class EInteractionFailureType : uint8
{
	None            UMETA(DisplayName = "None"),
	Generic         UMETA(DisplayName = "Generic"),
	TagGated        UMETA(DisplayName = "Tag Gated"),        // Missing required gameplay tag
	ItemRequired    UMETA(DisplayName = "Item Required"),    // Missing item in inventory
	QuestGated      UMETA(DisplayName = "Quest Gated"),      // Quest not started/completed
	LevelGated      UMETA(DisplayName = "Level Gated"),      // Player level too low
	FactionGated    UMETA(DisplayName = "Faction Gated"),    // Insufficient faction rep
	Locked          UMETA(DisplayName = "Locked"),           // Needs a key or tool (lockpick etc.)
	OutOfRange      UMETA(DisplayName = "Out Of Range"),     // Distance condition failed
};

USTRUCT(BlueprintType)
struct FInteractionResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	bool bCanInteract = true;

	// Localized reason shown to the player, e.g. "Requires a Lockpick"
	UPROPERTY(BlueprintReadOnly)
	FText FailureReason;

	// Optional: drives which icon to show (locked, level-gated, faction, etc.)
	UPROPERTY(BlueprintReadOnly)
	EInteractionFailureType FailureType = EInteractionFailureType::None;

	static FInteractionResult Success()          { return {}; }
	static FInteractionResult Fail(FText Reason, EInteractionFailureType Type = EInteractionFailureType::Generic)
	{
		FInteractionResult R;
		R.bCanInteract   = false;
		R.FailureReason  = Reason;
		R.FailureType    = Type;
		return R;
	}
};