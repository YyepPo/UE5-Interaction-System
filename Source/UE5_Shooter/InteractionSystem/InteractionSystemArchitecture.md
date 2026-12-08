# Interaction System Architecture

This document is the long-form technical and design documentation for the UE5_Shooter interaction framework. It is intended for gameplay programmers, technical designers, UI programmers, and future maintainers who need to understand not only what the system does, but why it is structured this way.

The interaction system is built around a simple rule:

```text
Interaction definitions are static.
Interaction runtime state belongs to the interactor.
Gameplay reaction belongs to the interactable actor.
```

This rule is the foundation of the entire architecture. It keeps the system scalable, multiplayer-friendly, designer-friendly, and extensible without forcing actor-specific logic into the interaction framework.

---

# Interaction System Overview

## Purpose

The interaction system provides a reusable gameplay framework for letting players and AI interact with world objects such as doors, pickups, terminals, switches, NPCs, loot containers, puzzle objects, and scripted gameplay actors.

In a small prototype, interaction logic is often implemented directly inside a character class:

```text
If player presses E:
    Cast hit actor to Door
    If Door: OpenDoor()
    Cast hit actor to Pickup
    If Pickup: AddToInventory()
    Cast hit actor to NPC
    If NPC: StartDialogue()
```

That approach is fast at first, but it creates serious production problems:

- The player class becomes a giant switchboard for every interactable type.
- Every new gameplay object requires new casting logic.
- UI, input, detection, validation, and gameplay execution become tangled.
- Multiplayer authority rules become inconsistent per actor.
- Designers cannot author different interaction behaviors without programmer changes.
- Hold, press, mash, locked, distance-gated, and line-of-sight-gated interactions become duplicated.
- Testing individual interaction rules becomes difficult.

This framework solves those problems by separating the interaction pipeline into independent, composable systems.

## High-Level Gameplay Flow

At runtime, the intended flow is:

```text
Player or AI
    |
    v
UInteractorComponent detects nearby/focused interactables
    |
    v
UInteractableComponent exposes static FInteractionOption entries
    |
    v
FInteractionOption validates UInteractionCondition objects
    |
    v
UInteractionTrigger evaluates input requirement using interactor-owned runtime state
    |
    v
UInteractableComponent executes the completed option
    |
    v
Owning actor receives IInteractableReceiver::HandleInteraction(...)
```

Each step has one responsibility. Detection does not execute gameplay. Conditions do not read input. Triggers do not open doors. Interaction options do not store progress. Actors do not need to be cast to specific classes by the interactor.

## Static vs Runtime Interaction Architecture

The system deliberately separates two categories of data.

Static data:

- Display text.
- Description text.
- Gameplay tag identifying the interaction.
- Trigger type.
- Condition list.
- Priority.
- Optional icon.

Runtime data:

- Whether the interaction has started.
- Whether input is held.
- Hold elapsed time.
- Hold progress.
- Mash count.
- Whether the trigger is completed or cancelled.

Static data is stored in `FInteractionOption`. Runtime data is stored in `FInteractionTriggerRuntimeState`, which is owned by `UInteractorComponent`.

This separation prevents a common multiplayer bug: if trigger objects store mutable state, two players interacting with the same object can overwrite each other's progress. For example, if a hold trigger stores `ElapsedTime` on itself, Player A holding a terminal and Player B holding the same terminal would share the same timer. That is incorrect. Each interactor needs its own hold timer, mash count, and trigger state.

## Scalability Goals

The system is designed to scale across a large gameplay project:

- Add new interactable actors without editing the player class.
- Add new trigger types without changing interaction option code.
- Add new conditions without changing triggers.
- Add new UI without changing gameplay execution.
- Support multiple options on one interactable.
- Support designer-authored interaction data.
- Keep player input generic and gameplay interpretation data-driven.
- Avoid monolithic managers and hardcoded actor-specific logic.

## Multiplayer Considerations

The system is designed so local interaction focus and UI feedback can be client-side, while final interaction execution can be validated and executed on the authoritative side.

Important multiplayer principles:

- Focus is usually local and cosmetic.
- Trigger progress is owned per interactor.
- Static options can be shared safely.
- Final gameplay effects should be authority-validated.
- Actors react through an interface instead of direct casts.
- Conditions should be re-checkable at execution time.

The framework does not force one replication strategy. It gives the correct ownership boundaries so a project can add prediction, server RPCs, rollback, or authoritative validation later without rewriting the interaction model.

## Designer Workflow

Designers configure interactions on an actor's `UInteractableComponent` by adding entries to `InteractionOptions`.

An option can describe interactions such as:

```text
Open Door
    Tag: Interaction.Door.Open
    Trigger: Press
    Conditions:
        Distance <= 250 cm
        Line of sight required

Hack Terminal
    Tag: Interaction.Terminal.Hack
    Trigger: Hold, 2.5 seconds
    Conditions:
        Distance <= 200 cm
        Player has required gameplay tag

Force Override
    Tag: Interaction.Terminal.Override
    Trigger: Mash, 5 presses in 3 seconds
    Conditions:
        Distance <= 175 cm
```

The owning actor implements `IInteractableReceiver` and decides what each option actually does when completed.

## Gameplay Flexibility Goals

The framework supports different interaction shapes without hardcoding interaction types:

- Press to pick up.
- Hold to revive.
- Mash to break free.
- Multiple options on one actor.
- Locked interactions with conditions.
- Contextual interactions based on gameplay tags.
- UI progress bars and radial hold indicators.
- Priority-based option selection.
- Interface-based gameplay execution.

No giant enum is required for every possible interaction type. Gameplay tags identify interaction intent, while triggers and conditions define interaction behavior.

---

# Core Architecture

## Main Components

The interaction system is composed of the following core pieces:

```text
UInteractorComponent
    Owns detection, focus, input flow, active trigger runtime state.

UInteractableComponent
    Exposes static interaction options on world actors.

FInteractionOption
    Defines one static interaction option.

UInteractionCondition
    Validates whether an option is currently allowed.

UInteractionTrigger
    Defines how input completes an option.

FInteractionTriggerRuntimeState
    Stores mutable trigger progress for one interactor.

FInteractionTriggerContext
    Passes input and actor context into trigger logic.

IInteractableReceiver
    Lets the owning actor react to completed interactions.
```

## Relationship Diagram

```text
Player / AI Actor
    |
    | owns
    v
UInteractorComponent
    |
    | detects and focuses
    v
UInteractableComponent
    |
    | owns static option data
    v
TArray<FInteractionOption>
    |
    | each option references
    +--> UInteractionTrigger
    |
    +--> TArray<UInteractionCondition>
    |
    | on completion executes through
    v
IInteractableReceiver on owning actor
```

## Full Execution Pipeline

The complete runtime pipeline is:

```text
1. Detection
   UInteractorComponent performs sphere and/or capsule detection.

2. Focus
   Candidate interactables are scored and the best UInteractableComponent is focused.

3. Option Selection
   The focused UInteractableComponent chooses the best valid FInteractionOption.

4. Condition Evaluation
   FInteractionOption::CanInteract(...) evaluates every condition.

5. Trigger Activation
   Input press calls UInteractionTrigger::StartTrigger(...).

6. Trigger Updating
   Held input or per-frame input updates call UInteractionTrigger::UpdateTrigger(...).

7. Trigger Completion
   The trigger returns EInteractionTriggerState::Completed.

8. Interaction Execution
   UInteractableComponent::ExecuteInteraction(...) validates and calls IInteractableReceiver.

9. Trigger Reset
   UInteractorComponent clears or preserves runtime state depending on trigger result.
```

## Why This Pipeline Matters

Each step is isolated so changes in one area do not require rewrites elsewhere.

Detection can be improved without changing interaction execution.

Conditions can be added without changing input binding.

Triggers can be authored as reusable behavior modules.

Gameplay actors can react through an interface without the framework knowing what type of actor they are.

UI can read trigger state without owning interaction logic.

This is the core reason the system remains maintainable as the number of interactable actors grows.

---

# FInteractionOption

## Purpose

`FInteractionOption` represents one static interaction definition.

An interactable actor may expose one option:

```text
Pick Up
```

Or several options:

```text
Open Door
Lock Door
Kick Door
Peek Through Door
```

Each option describes what the interaction is, how it is presented, which trigger completes it, and what conditions must pass before it can be used.

## Why This Struct Exists

Without `FInteractionOption`, each interactable actor would need custom functions and custom UI data. That leads to rigid actor-specific logic:

```text
Door has OpenText.
Pickup has PickupText.
Terminal has HackText.
NPC has TalkText.
```

`FInteractionOption` replaces this with a generic data model:

```text
Any interactable can expose any number of options.
Every option has consistent UI, validation, trigger, and priority data.
```

This makes it possible to build generic UI prompts, generic option selection logic, generic debug tools, and reusable trigger/condition systems.

## Static Definition Rule

`FInteractionOption` must remain static. It should not store:

- Hold elapsed time.
- Hold progress.
- Mash counts.
- Input held state.
- Runtime timers.
- Per-player state.
- Gameplay execution state.

Those values belong to `FInteractionTriggerRuntimeState` on `UInteractorComponent`.

The reason is simple: one interaction option can be observed or used by many interactors. If runtime data lived in the option, the option would stop being a definition and would become shared mutable gameplay state. That is unsafe for multiplayer and unsafe for split-screen or AI/player simultaneous interaction.

## Variables

### `FText DisplayText`

Designer-facing text shown in UI prompts.

Examples:

```text
Open Door
Pick Up
Hack Terminal
Revive
```

This is localized text, not a gameplay identifier. Code should not branch on display text. Gameplay identification should use `InteractionTag`.

### `FText Description`

Optional secondary UI text describing the interaction.

Examples:

```text
Hold to hack the terminal.
Requires the security keycard.
Mash to force open.
```

This is useful for tooltips, contextual prompts, radial menus, or accessibility UI.

### `FGameplayTag InteractionTag`

Gameplay identifier for the interaction option.

Examples:

```text
Interaction.Door.Open
Interaction.Item.Pickup
Interaction.Terminal.Hack
Interaction.NPC.Talk
```

The tag is the stable gameplay identity of the option. Actors implementing `IInteractableReceiver` can use this tag to decide which behavior to run.

Gameplay tags are preferred over large enums because they are data-driven, hierarchical, designer-friendly, and extensible without recompiling every user of the enum.

### `TObjectPtr<UInteractionTrigger> Trigger`

The trigger behavior required to complete the interaction.

Examples:

- Press trigger.
- Hold trigger.
- Mash trigger.

The trigger object defines behavior and configuration. It must not store player-specific progress. For example, a hold trigger owns `HoldTime` configuration, but the elapsed hold time is stored in `FInteractionTriggerRuntimeState`.

The property is `Instanced` so each option can own its configured trigger object.

### `TArray<TObjectPtr<UInteractionCondition>> Conditions`

A list of validation objects that must all pass before the option is considered usable.

Examples:

- Distance condition.
- Gameplay tag condition.
- Line-of-sight condition.
- Inventory/key condition in the future.
- Quest-state condition in the future.

Conditions are chained. The option can interact only if every condition returns true.

### `int32 Priority`

Priority for selecting between multiple valid options.

Higher priority options can be preferred by `UInteractableComponent::FindBestInteractionOption(...)`.

Example:

```text
Open Door: Priority 10
Unlock Door: Priority 50
```

If the door is locked and the unlock condition passes, the unlock option can win over open.

### `TObjectPtr<UTexture2D> Icon`

Optional UI icon for prompts, radial menus, or accessibility displays.

Examples:

- Hand icon.
- Door icon.
- Pickup icon.
- Talk icon.

### `FInteractionUI UIProperties`

Legacy UI bundle kept to avoid losing data from existing Blueprint assets.

This is useful during migration. New systems should generally prefer the direct `DisplayText`, `Description`, and `Icon` fields on `FInteractionOption`.

## Functions

### `bool CanInteract(AActor* Interactor, AActor* InteractableActor) const`

Checks whether this option is currently valid for a specific interactor and interactable actor.

Parameters:

```text
Interactor
    The actor attempting the interaction. Usually the player pawn, character, or AI actor.

InteractableActor
    The actor that owns the UInteractableComponent.
```

Return value:

```text
true
    The option is currently valid.

false
    The option is not valid. One or more conditions failed, or required actors were invalid.
```

Internal flow:

```text
CanInteract(...)
    |
    | validate actors
    v
MakeQuery(...)
    |
    | build FInteractionQuery
    v
for each condition:
    condition->CanInteract(Query)
        false -> return false
return true
```

Why it exists:

`CanInteract(...)` centralizes option validation. Without it, every caller would need to know how to evaluate conditions. This keeps validation consistent for UI prompts, input execution, server revalidation, and debug tools.

### `FInteractionQuery MakeQuery(AActor* Interactor, AActor* InteractableActor) const`

Builds the immutable condition query passed into interaction conditions.

Parameters:

```text
Interactor
    The actor attempting to interact.

InteractableActor
    The actor being interacted with.
```

Return value:

```text
FInteractionQuery containing Interactor, InteractableActor, and InteractionTag.
```

Why it exists:

Conditions should not need to know about the entire `FInteractionOption`. They only need the context required to answer "is this allowed?" `MakeQuery(...)` creates that narrow context.

This is important because narrow data contracts reduce coupling. A condition can be reused across many option types without being tied to option internals.

### `FString ToDebugString() const`

Builds a complete multi-line text dump of every property on the option.

It includes:

- Display text.
- Description.
- Gameplay tag.
- Trigger object name and class.
- Every condition object name and class.
- Priority.
- Icon object.
- Legacy UI properties.

Why it exists:

Interaction bugs often come from data configuration. Designers may assign the wrong trigger, forget a condition, use the wrong gameplay tag, or leave text empty. `ToDebugString()` gives programmers and designers a single readable snapshot of the option's configured state.

### `void PrintToLog() const`

Writes `ToDebugString()` to the Unreal log.

Use this when debugging configuration from C++ or when screen messages are too noisy.

### `void PrintToScreen(float DisplayTime = 5.f, FColor TextColor = FColor::Cyan) const`

Writes `ToDebugString()` using `GEngine->AddOnScreenDebugMessage`.

Parameters:

```text
DisplayTime
    Number of seconds the message remains on screen.

TextColor
    Color of the screen debug text.
```

Use this when inspecting interactions quickly during PIE.

### `void PrintDebug(float DisplayTime = 5.f, FColor TextColor = FColor::Cyan) const`

Convenience function that prints to both the log and screen.

Use this when diagnosing designer-authored data and you want immediate screen feedback plus persistent log output.

## Reuse and Scalability

Because `FInteractionOption` is static data, it can be reused safely:

- The same press trigger type can be used by doors, pickups, and NPCs.
- The same distance condition can be used by every interaction option.
- UI can display any option without knowing actor type.
- Server validation can re-run the same option validation logic.
- Designers can add new options without modifying interactor code.

This is the primary reason the framework avoids hardcoded actor-specific interaction logic.

---

# Trigger Architecture

## Purpose

Triggers define how input completes an interaction.

Examples:

```text
Press
    One button press completes immediately.

Hold
    Input must remain held for a duration.

Mash
    Input must be pressed repeatedly inside a time window.
```

Triggers answer one question:

```text
Has this interaction's input requirement completed?
```

Triggers do not answer:

```text
Is the player close enough?
Does the player have a key?
Should the door open?
Should the item be added to inventory?
```

Those responsibilities belong to conditions and receiver actors.

## Why Triggers Are Abstracted

If trigger behavior lived directly inside `UInteractorComponent`, every new input pattern would require editing the interactor:

```text
if Press
if Hold
if Mash
if TimedHold
if Sequence
if RhythmInput
if ChargeRelease
```

That becomes a giant switch statement. It is hard to maintain and makes the interactor responsible for too much.

By using `UInteractionTrigger`, new trigger types can be added as new classes:

```text
UChargeInteractionTrigger
USequenceInteractionTrigger
UTimedPressInteractionTrigger
UAnalogHoldInteractionTrigger
```

No existing option, condition, or receiver actor needs to change.

## Why Trigger Logic Is Separate From Execution

Trigger logic is input interpretation. Execution is gameplay reaction.

These should not be mixed.

A hold trigger should not know how to open a door. A mash trigger should not know how to add an item to inventory. A press trigger should not know how to start dialogue.

Keeping them separate allows:

- The same hold trigger to be used for hacking, reviving, looting, crafting, and opening heavy doors.
- The same actor to expose multiple trigger types.
- UI to visualize input progress without knowing gameplay effect.
- Gameplay actors to change behavior without rewriting trigger code.

## Runtime State Is Not Stored In Trigger Objects

Trigger objects are static behavior/configuration objects.

For example:

```text
UHoldInteractionTrigger
    HoldTime = 2.5 seconds
```

That value is configuration. It is safe to store on the trigger.

This is not safe:

```text
UHoldInteractionTrigger
    ElapsedTime = 1.2 seconds
```

Elapsed time is runtime state. It belongs to the interactor.

If elapsed time were stored on the trigger object, multiple players could share the same timer. This is especially dangerous because interaction options live on interactable components, and those components represent world objects that can be seen by multiple players.

Correct ownership:

```text
UHoldInteractionTrigger
    Static config:
        HoldTime

UInteractorComponent
    Runtime state:
        ActiveTriggerState.ElapsedTime
        ActiveTriggerState.Progress
        ActiveTriggerState.bInputHeld
```

## Base Class: UInteractionTrigger

`UInteractionTrigger` is the abstract base class for all trigger behavior.

It exposes four lifecycle methods:

```text
StartTrigger(...)
UpdateTrigger(...)
StopTrigger(...)
ResetTrigger(...)
```

All methods receive or modify `FInteractionTriggerRuntimeState`.

### `StartTrigger(...)`

Called when interaction input starts.

Typical usage:

- Press trigger completes immediately.
- Hold trigger moves to started state.
- Mash trigger increments press count.

Parameters:

```text
FInteractionTriggerContext Context
    Actor and input context for this event.

FInteractionTriggerRuntimeState& RuntimeState
    Mutable per-interactor state.
```

Return value:

```text
EInteractionTriggerState
    The new trigger state after processing the input start event.
```

### `UpdateTrigger(...)`

Called while the interaction is active.

Typical usage:

- Hold trigger accumulates elapsed time and progress.
- Mash trigger advances its input window timer.
- Press trigger usually does not need update after completion.

### `StopTrigger(...)`

Called when input is released or interaction is stopped.

Typical usage:

- Hold trigger cancels if released before completion.
- Mash trigger usually keeps progress alive after a release, because mash is made of repeated presses.
- Base trigger cancels if not completed.

This difference is important. A mash interaction should not reset every time the button is released. It should preserve `InputPressCount` until the mash window expires or completion is reached.

### `ResetTrigger(...)`

Clears runtime state.

The base implementation calls:

```cpp
RuntimeState.Reset();
```

This should be used when the interaction is fully complete, cancelled, or abandoned.

---

# Concrete Trigger Types

## UPressInteractionTrigger

The press trigger completes immediately on `StartTrigger(...)`.

Internal behavior:

```text
StartTrigger:
    InputPressCount = 1
    Progress = 1.0
    bInputHeld = Context.bInputHeld
    State = Completed
```

Use cases:

- Pick up item.
- Open simple door.
- Talk to NPC.
- Press button.
- Activate lever.

Press interactions should execute immediately after `StartTrigger(...)` returns `Completed`.

## UHoldInteractionTrigger

The hold trigger completes after input remains held for `HoldTime` seconds.

Static configuration:

```text
HoldTime
    Required hold duration in seconds.
```

Runtime data used:

```text
ElapsedTime
    Accumulates while held.

Progress
    Normalized 0.0 to 1.0 value for UI.

bInputHeld
    Determines whether the hold is still active.
```

Internal update flow:

```text
UpdateTrigger:
    if bInputHeld is false:
        State = Cancelled

    ElapsedTime += DeltaTime
    Progress = ElapsedTime / HoldTime

    if Progress >= 1.0:
        State = Completed
    else:
        State = InProgress
```

Use cases:

- Hack terminal.
- Revive teammate.
- Open heavy door.
- Loot container.
- Repair object.

UI should use `RuntimeState.Progress` to drive radial fill, progress bars, and hold prompts.

## UMashTrigger

The mash trigger completes after `RequiredPresses` presses inside `MashWindowTime` seconds.

Static configuration:

```text
RequiredPresses
    Number of presses required to complete.

MashWindowTime
    Maximum time allowed before the mash attempt cancels.
```

Runtime data used:

```text
InputPressCount
    Number of presses accumulated.

ElapsedTime
    Time elapsed since mash sequence started.

Progress
    InputPressCount / RequiredPresses.

State
    Started, InProgress, Completed, or Cancelled.
```

Important behavior:

```text
StartTrigger increments InputPressCount.
StopTrigger does not reset the sequence.
UpdateTrigger checks whether the mash window expired.
```

This matters because mash input is a sequence of press and release events. If release reset the runtime state, mash could never complete unless all presses happened without release, which is impossible for normal button mashing.

Use cases:

- Force open jammed door.
- Break free from grab.
- Override terminal.
- Struggle interaction.
- Emergency action.

---

# EInteractionTriggerState

## Purpose

`EInteractionTriggerState` is an explicit state machine for trigger evaluation.

Explicit states are important because interaction input is not always instantaneous. Hold and mash interactions need a way to represent intermediate progress, cancellation, and completion.

Without explicit states, code tends to become ambiguous:

```text
bool bTriggered
```

A single boolean cannot distinguish:

- Not started.
- Started but not updated.
- In progress.
- Completed.
- Cancelled.

The enum makes those states clear.

## States

### `None`

No interaction trigger is active.

This is the default state after reset.

Use this when:

- No input has started.
- Previous trigger state was cleared.
- UI should show no progress.

### `Started`

The trigger has received an input start event.

This is a transitional state. Some triggers move from `Started` to `Completed` immediately, while others move to `InProgress`.

Examples:

- Hold trigger starts when input is pressed.
- Mash trigger starts after first press.

### `InProgress`

The trigger is active but not complete.

Examples:

- Hold is partially filled.
- Mash has some but not all required presses.

UI usually consumes this state to show progress indicators.

### `Completed`

The trigger's input requirement has completed.

When code receives this state, it should execute the interaction.

Example:

```text
if TriggerState == Completed:
    ExecuteInteraction(...)
    Reset runtime state
```

### `Cancelled`

The trigger failed or was interrupted.

Examples:

- Hold was released early.
- Mash window expired.
- Focus was lost.
- Interaction became invalid.

When cancelled, runtime state should generally be reset and UI should clear progress.

## UI Usage

UI can interpret states like this:

```text
None:
    Hide progress.

Started:
    Show prompt, initialize progress.

InProgress:
    Show progress bar or radial fill.

Completed:
    Play completion feedback.

Cancelled:
    Clear progress or play fail feedback.
```

## Gameplay Usage

Gameplay code should treat `Completed` as the only state that executes interaction behavior.

Conditions still matter. Completion means the input requirement completed, not necessarily that final server authority validation has passed.

---

# FInteractionTriggerRuntimeState

## Purpose

`FInteractionTriggerRuntimeState` stores mutable trigger progress for one active interaction attempt.

This struct exists because triggers need runtime data, but trigger objects must not own it.

The runtime state is owned by `UInteractorComponent`, because the interactor is the entity performing the interaction.

## Why Runtime State Must Live On The Interactor

Consider two players holding the same terminal:

```text
Player A starts holding at t = 0.0
Player B starts holding at t = 1.0
```

If `UHoldInteractionTrigger` stored `ElapsedTime`, both players would write to the same timer. Player B could complete Player A's hold, or Player A could reset Player B's progress.

Correct behavior:

```text
Player A UInteractorComponent:
    ActiveTriggerState.ElapsedTime = 1.8

Player B UInteractorComponent:
    ActiveTriggerState.ElapsedTime = 0.4

Same terminal option:
    Trigger.HoldTime = 2.5
```

Static trigger config is shared conceptually. Runtime progress is per interactor.

## Variables

### `EInteractionTriggerState State`

Current lifecycle state of the trigger.

This is the completion state for the active interaction attempt.

Possible values:

- `None`
- `Started`
- `InProgress`
- `Completed`
- `Cancelled`

### `float ElapsedTime`

Time accumulated by the trigger.

Used by:

- Hold trigger to measure hold duration.
- Mash trigger to measure mash window duration.

This is not an absolute timestamp. It is relative elapsed time for the current interaction attempt.

If a future system needs absolute timing, such as replay comparison or server timestamp validation, a separate timestamp field can be added. The current implementation only requires elapsed duration.

### `float Progress`

Normalized progress value, usually from `0.0` to `1.0`.

Used by UI:

- Hold circle fill.
- Progress bar.
- Mash completion indicator.
- Interaction prompt animation.

For hold:

```text
Progress = ElapsedTime / HoldTime
```

For mash:

```text
Progress = InputPressCount / RequiredPresses
```

Progress is intentionally normalized so UI does not need to know trigger-specific details. A radial progress widget can read `Progress` regardless of whether the interaction is hold or mash.

### `int32 InputPressCount`

Number of input presses accumulated during the active trigger.

Used primarily by mash interactions.

This must be preserved between press and release events. If it is reset on release, mash interactions cannot work correctly.

### `bool bInputHeld`

Whether the input is currently held.

Used by hold triggers to determine whether the hold should continue.

If `bInputHeld` becomes false before progress reaches `1.0`, hold triggers cancel.

## `Reset()`

Clears all runtime values:

```text
State = None
ElapsedTime = 0
Progress = 0
InputPressCount = 0
bInputHeld = false
```

Reset should happen when:

- Interaction completes.
- Interaction is cancelled.
- Focus or target becomes invalid.
- Input is abandoned.

Reset should not happen after every mash release. Mash needs state preserved across repeated presses.

## UI Consumption

UI should not query hold trigger internals for progress. It should read:

```cpp
ActiveTriggerState.Progress
```

This allows UI to remain trigger-agnostic.

Example:

```text
if State == InProgress:
    ProgressWidget.SetPercent(Progress)
```

## Multiplayer Implications

Because runtime state is owned by the interactor:

- Each client can show local progress independently.
- Server can maintain authoritative progress if desired.
- Multiple players can interact with the same object without state collisions.
- Trigger objects remain reusable configuration.

---

# FInteractionTriggerContext

## Purpose

`FInteractionTriggerContext` is a small data object passed into trigger functions.

It contains the current actor and input information needed by trigger logic.

## Why Context Objects Exist

Triggers should not directly depend on character classes, player controllers, input components, or interactable actor internals.

Without a context object, triggers would need to ask questions like:

```text
Which actor is interacting?
Which actor is being interacted with?
Was input pressed this frame?
Was input released?
What is DeltaTime?
```

Passing a context object makes the contract explicit.

## Fields

### `AActor* Interactor`

The actor performing the interaction.

Usually:

- Player character.
- Pawn.
- AI actor.

### `AActor* InteractableActor`

The actor being interacted with.

This is usually the owner of the focused `UInteractableComponent`.

### `FGameplayTag InteractionTag`

The tag of the active interaction option.

This allows triggers or debug tools to know which interaction is currently being evaluated without needing the full option.

### `float DeltaTime`

Frame or update delta time.

Used by:

- Hold trigger to accumulate hold time.
- Mash trigger to advance its time window.

### `bool bInputPressed`

True when the current event is an input press/start event.

Used by:

- Mash trigger to count presses.
- Press trigger to complete immediately.

### `bool bInputReleased`

True when the current event is an input release/completion/cancel event.

Used by:

- Hold trigger to cancel early.
- General cleanup paths.

### `bool bInputHeld`

True while the input is currently held down.

Used by:

- Hold trigger to keep accumulating progress.

## Extensibility

Additional context fields can be added later without changing every trigger signature.

Possible future fields:

- Input strength for analog triggers.
- Server time.
- Predicted client time.
- Interaction source socket.
- Aim location.
- Hit result.
- Interaction option index.

---

# Interaction Conditions

## Purpose

Conditions validate whether an interaction option is currently allowed.

Conditions answer:

```text
Can this option be used right now?
```

They do not answer:

```text
Is input complete?
What gameplay effect should happen?
```

## Why Conditions Are Separate From Triggers

Distance, inventory, line of sight, and gameplay tags are validation rules. Hold, press, and mash are input rules.

Combining them creates fragile systems:

```text
HoldTriggerWithDistance
HoldTriggerWithDistanceAndKey
MashTriggerWithLineOfSight
PressTriggerWithInventory
```

That explodes into many specialized classes.

Instead, the framework composes:

```text
Trigger: Hold
Conditions:
    Distance
    Gameplay Tag
    Line of Sight
```

This is simpler, more reusable, and more designer-friendly.

## Evaluation Flow

```text
FInteractionOption::CanInteract(...)
    |
    v
Make FInteractionQuery
    |
    v
For each condition:
    Condition->CanInteract(Query)
        if false:
            option fails
All conditions pass:
    option succeeds
```

All conditions must pass.

## Base UInteractionCondition

The base condition validates that the query contains valid actors:

```text
Interactor must be valid.
InteractableActor must be valid.
```

Subclasses should call the base implementation before doing their own checks.

## UInteractionDistanceCondition

Validates that the interactor is within `MaxDistance` centimeters of the interactable actor.

Field:

```text
MaxDistance
    Maximum allowed distance in centimeters.
```

Flow:

```text
if base validation fails:
    return false

Distance = distance between actor locations
return Distance <= MaxDistance
```

Debugging:

The implementation logs whether the condition passed or failed and includes both current distance and max distance.

Gameplay uses:

- Player must be close enough to pick up item.
- Player must stand near terminal to hack.
- Player must be close enough to revive teammate.

## UInteractionGameplayTagCondition

Validates gameplay tags on the interactor and interactable actor.

Fields:

```text
RequiredInteractorTags
    Tags the interactor must have.

BlockedInteractorTags
    Tags that prevent the interactor from using the option.

RequiredInteractableTags
    Tags the interactable actor must have.

BlockedInteractableTags
    Tags that prevent the interactable actor from being interacted with.
```

This condition uses `IGameplayTagAssetInterface` to query owned tags.

Gameplay uses:

- Require player to have `State.HasKeycard`.
- Block interaction if player has `State.Downed`.
- Require door to have `Door.Locked`.
- Block use if interactable has `State.Disabled`.

## UInteractionLineOfSightCondition

Validates that a trace from the interactor's eye viewpoint to the interactable is not blocked.

Fields:

```text
TraceChannel
    Collision channel used for the line trace.

TargetHeightOffset
    Vertical offset added to the target location.
```

Gameplay uses:

- Prevent interacting through walls.
- Require clear view of pickup.
- Require line of sight to terminal screen.

## Chaining Conditions

Example:

```text
Hack Terminal
    Conditions:
        Distance <= 200 cm
        Line of sight clear
        Player has Gameplay.Ability.Hack
```

The option passes only if all three conditions pass.

---

# IInteractableReceiver

## Purpose

`IInteractableReceiver` is the gameplay execution interface.

It allows the framework to notify an actor that an interaction completed without casting to a specific actor type.

## Why This Interface Exists

The interaction framework should not know about:

- Doors.
- Pickups.
- NPCs.
- Terminals.
- Loot containers.
- Quest objects.
- Vehicles.

If the framework casts to these types, it becomes coupled to game-specific code. Every new interactable actor would require framework edits.

Instead:

```text
Actor implements IInteractableReceiver.
Framework calls HandleInteraction(...).
Actor decides what to do.
```

## Function

### `HandleInteraction(AActor* Interactor, const FInteractionOption& InteractionOption)`

Called when an interaction option has passed conditions and its trigger completed.

Parameters:

```text
Interactor
    Actor that completed the interaction.

InteractionOption
    Static option definition that was completed.
```

Expected implementation behavior:

- Check `InteractionOption.InteractionTag`.
- Run the appropriate gameplay reaction.
- Respect authority rules.
- Avoid assuming the interactor type unless needed.
- Prefer interfaces or components over direct casts.

Example:

```cpp
void ADoor::HandleInteraction_Implementation(AActor* Interactor, const FInteractionOption& InteractionOption)
{
    if (InteractionOption.InteractionTag == OpenDoorTag)
    {
        OpenDoor();
    }
}
```

## Multiplayer Benefits

The interface gives one clean execution point for authority validation.

Common multiplayer pattern:

```text
Client:
    Detects focus
    Shows UI
    Runs local trigger progress

Server:
    Revalidates option
    Executes HandleInteraction
    Replicates gameplay result
```

The interface keeps gameplay execution centralized on the target actor.

---

# Interactable Component

## Purpose

`UInteractableComponent` marks an actor as interactable and stores the actor's static interaction options.

It is the data-facing side of the interaction system.

## Responsibilities

`UInteractableComponent` owns:

- `InteractablePriority`
- `InteractionOptions`
- Focus state
- Option lookup
- Interaction execution routing

It does not own:

- Player input.
- Hold progress.
- Mash count.
- Detection timers.
- Actor-specific gameplay behavior.

## Important Fields

### `int32 InteractablePriority`

Used by the interactor scoring system when selecting between nearby interactables.

This is separate from `FInteractionOption::Priority`.

```text
InteractablePriority
    Which world object should be focused?

FInteractionOption::Priority
    Which option on that object should be selected?
```

### `TArray<FInteractionOption> InteractionOptions`

Static interaction options exposed by the actor.

Designers configure this array to describe what the actor can do.

## Option Lookup

### `GetInteractionOptions() const`

Returns the configured option array for UI or inspection.

### `FindBestInteractionOption(AActor* Interactor, FInteractionOption& OutOption, int32& OutOptionIndex) const`

Finds the highest-priority option that passes `CanInteract(...)`.

Parameters:

```text
Interactor
    Actor attempting the interaction.

OutOption
    Receives the selected option.

OutOptionIndex
    Receives the selected option index.
```

Return value:

```text
true
    A valid option was found.

false
    No option passed validation.
```

Important usage rule:

Always check the return value. If this function returns false, `OutOption` should not be used.

### `FindInteractionOption(FGameplayTag InteractionTag, int32 OptionIndex, FInteractionOption& OutOption) const`

Finds a specific option by index and/or gameplay tag.

This is useful for authoritative revalidation, where the client may request an option by index/tag and the server must find the matching static option again.

### `ExecuteInteraction(AActor* Interactor, const FInteractionOption& InteractionOption)`

Executes a completed interaction option.

Flow:

```text
Validate interactor and owner actor.
Re-run InteractionOption.CanInteract(...).
Check owner implements IInteractableReceiver.
Call IInteractableReceiver::HandleInteraction(...).
```

Re-running `CanInteract(...)` is important. It prevents stale UI or stale focus state from executing an interaction after the player moved away or conditions changed.

## Data-Driven Interactables

Interactables should remain data-driven. The component exposes options. The owning actor reacts.

This means the same component can be used on:

- Doors.
- Pickups.
- Terminals.
- NPCs.
- Vehicles.
- Puzzle actors.

The component does not need to know which one it is attached to.

---

# Interactor Component

## Purpose

`UInteractorComponent` is the "eyes and hands" of the actor performing interactions.

It owns:

- Nearby interactable detection.
- Focus selection.
- Highlight reconciliation.
- Active interaction input flow.
- Active trigger runtime state.

## Detection

The component supports timer-driven detection instead of relying on expensive per-frame world scans.

Detection includes:

- Sphere overlap detection.
- Capsule trace detection.
- Forward visibility checks.
- Screen-space checks.
- Focus scoring.

## Sphere Detection

Sphere detection finds nearby actors that own `UInteractableComponent`.

The interactor can use multiple local sphere offsets. This supports non-standard detection shapes, such as a character with extended reach or a vehicle-like pawn.

Flow:

```text
PerformSphereDetection
    |
    v
OverlapMultiByObjectType for each sphere offset
    |
    v
Filter actors without UInteractableComponent
    |
    v
Filter actors outside the view cone (MinimumFrontDot)
    |
    v
Filter actors off screen (player-controlled interactors only)
    |
    v
Filter actors without a clear line of sight (LineOfSightChannel)
    |
    v
Reconcile highlights
    |
    v
Select best candidate
    |
    v
Set focused interactable
```

## View Queries

The view, screen and visibility checks are not part of the interactor. They live in `UViewQueryLibrary` (`Source/UE5_Shooter/Utils/ViewQueryLibrary.h`), a Blueprint function library (category "View") meant for any system that needs them:

| Function | What it answers |
|---|---|
| `GetViewPoint(Viewer, OutLocation, OutForward)` | Where an actor looks from. A pawn with a player controller uses the controller's view (the active camera); anything else uses its eyes view point. |
| `GetActorBoundsCenter(Actor, bOnlyCollidingComponents)` | Center of the actor's bounds, or its location when it has no bounds. |
| `IsActorInFrontOfView(Target, ViewLocation, ViewForward, MinimumDot)` | Whether the target's bounds center is inside the view cone. |
| `IsActorInFrontOfCamera(Viewer, Target, MinimumDot)` | The same, from the viewer's `GetViewPoint`. |
| `IsActorOnScreen(PlayerController, Target, ScreenEdgePadding)` | Whether the screen area of the target's bounding box overlaps the padded viewport. A box the camera is inside counts as on screen. |
| `HasClearLineOfSight(Target, ViewLocation, ActorsToIgnore, TraceChannel, bDrawDebug, DebugDrawDuration)` | Whether a trace to the target's bounds center reaches it. Hitting the target itself counts as clear. |
| `GetScreenCenterProximity(PlayerController, Target)` | 1 when the target's bounds center is at the screen center, 0 at a corner, off screen or behind the camera. |
| `GetScreenCenterWorldRay(PlayerController, OutLocation, OutDirection)` | The world ray through the screen center. |

Every target check aims at the bounds, not the pivot, so a large actor whose pivot is off screen or behind a wall is still found. The interactor gets its view point from `GetViewPoint`, runs the cone, screen and line of sight checks per candidate, and uses `GetScreenCenterProximity` for focus scoring. The screen check and screen scoring need a player controller, so an AI interactor skips them.

## Focus Handling

Focus is the currently selected interactable component.

The interactor scores candidates based on settings such as distance and priority. When focus changes:

```text
Previous focused interactable:
    OnUnfocused()

New focused interactable:
    OnFocused()
```

Focus should be treated as detection state, not active interaction state.

## Why Focus Should Not Reset During Active Interaction

An important fix made to the interaction action path was avoiding unnecessary focus reset when a trigger completes or input is released.

Focus should be controlled by detection and focus selection, not by input completion.

If input code resets focus, several problems can happen:

- UI prompt disappears even though the player is still looking at the object.
- Mash interactions lose their target between presses.
- Hold interactions can behave inconsistently after completion.
- Detection and interaction state fight each other.

Correct ownership:

```text
Detection/focus code owns FocusedInteractable.
Interaction action code owns ActiveInteractionOption and ActiveTriggerState.
```

## Runtime Trigger Ownership

`UInteractorComponent` owns:

```text
FInteractionTriggerRuntimeState ActiveTriggerState
FInteractionOption ActiveInteractionOption
```

The interactor owns these because they describe the current input attempt by this actor.

## Mash Fix and Preserved Runtime State

Mash interactions require repeated calls to `StartTrigger(...)`.

The input sequence looks like:

```text
Press 1
Release
Press 2
Release
Press 3
Release
...
```

If the interactor resets `ActiveTriggerState` on every press or release, `InputPressCount` never accumulates. The mash interaction cannot complete.

The interaction action path was corrected so:

- `InteractStarted()` does not reset state when continuing the same active option.
- `InteractionCompleted()` respects the trigger's returned state.
- `UMashTrigger::StopTrigger()` can keep the trigger `InProgress`.
- Runtime state is reset only when completed or cancelled.

---

# Input Flow

## Enhanced Input Integration

The recommended Enhanced Input action is:

```text
IA_Interact
    Value Type: Boolean
    Enhanced Input Triggers: None
```

## Why IA_Interact Should Be Boolean

Enhanced Input should report raw button state:

```text
Started
Triggered
Completed
Canceled
```

The gameplay interaction framework decides whether the option is press, hold, or mash.

If Enhanced Input also has a hold trigger, then hold logic exists in two places:

```text
Enhanced Input Hold Trigger
UHoldInteractionTrigger
```

That makes behavior harder to reason about and harder for designers to configure per interaction option.

## Recommended Bindings

```cpp
EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AMyCharacter::Input_InteractStarted);
EnhancedInput->BindAction(InteractAction, ETriggerEvent::Triggered, this, &AMyCharacter::Input_InteractTriggered);
EnhancedInput->BindAction(InteractAction, ETriggerEvent::Completed, this, &AMyCharacter::Input_InteractCompleted);
EnhancedInput->BindAction(InteractAction, ETriggerEvent::Canceled, this, &AMyCharacter::Input_InteractCanceled);
```

Forward these calls to the interactor:

```cpp
Started   -> InteractStarted()
Triggered -> UpdateInteraction(DeltaTime)
Completed -> InteractionCompleted()
Canceled  -> InteractionCancelled()
```

The function used to be spelled `InteractionCancled()`. A function redirect in `Config/DefaultUE5_Shooter.ini` moves existing Blueprint nodes to the new name.

## Trigger-Specific Input Behavior

### Press

```text
Started:
    StartTrigger returns Completed.
    Interaction executes immediately.
```

### Hold

```text
Started:
    StartTrigger begins hold.

Triggered:
    UpdateTrigger accumulates DeltaTime.

Completed:
    StopTrigger cancels if not already completed.
```

### Mash

```text
Started:
    StartTrigger increments InputPressCount.

Completed:
    StopTrigger does not reset if still InProgress.

Triggered:
    UpdateTrigger advances mash window timer.
```

---

# UI Integration

## Interaction Prompt UI

Prompt UI should generally read from the focused interactable:

```text
FocusedInteractable
    |
    v
FindBestInteractionOption(...)
    |
    v
DisplayText, Description, Icon
```

If no valid option is found, hide or disable the prompt.

## Progress UI

Progress UI should read from `ActiveTriggerState`.

Important fields:

```text
State
Progress
ElapsedTime
InputPressCount
bInputHeld
```

## Hold Circle

For hold interactions:

```text
Progress = ElapsedTime / HoldTime
```

The UI should use:

```cpp
ActiveTriggerState.Progress
```

It should not need to cast to `UHoldInteractionTrigger` unless it wants to display exact seconds required.

## Mash Indicator

For mash interactions:

```text
Progress = InputPressCount / RequiredPresses
```

UI can show:

- Button pulse.
- Press count.
- Progress bar.
- Ring segments.
- Time remaining based on `ElapsedTime` and `MashWindowTime` if exposed.

## State-Driven UI

Recommended UI behavior:

```text
None:
    Hide progress.

Started:
    Initialize prompt/progress.

InProgress:
    Show progress.

Completed:
    Play success feedback.

Cancelled:
    Play cancel/fail feedback and clear.
```

## Debug UI

`FInteractionOption::PrintDebug(...)` can be used during development to inspect the active option configuration.

This is especially useful when a prompt appears but an interaction does not execute.

---

# Multiplayer Considerations

## Authority

The final gameplay effect should be authoritative.

Recommended pattern:

```text
Client:
    Detects focus.
    Shows prompt.
    Runs local trigger state for responsive UI.

Server:
    Receives requested interaction.
    Re-finds static option.
    Re-runs CanInteract.
    Executes IInteractableReceiver.
```

What the code does today:

- **Where detection runs.** `UInteractorComponent` runs detection, focus, highlight and the trigger only where its owner is locally controlled: a client's own pawn, a listen-server host, a standalone player, or an AI pawn on the server. It listens to the pawn's controller-changed event, so detection starts once the pawn is possessed (or its controller replicates) and stops when it is unpossessed.
- **What the client sends.** When a trigger completes (press, hold, mash, or an option with no trigger), the client calls `Server_TryToInteract(InteractableComponent, InteractionTag)`. Only the target and the tag of the option the player saw are sent, never the option itself, so a client cannot send fabricated triggers or conditions.
- **What the server checks.** The interactor must be within `SphereRadius + ServerReachTolerance` of the closest point of the interactable's bounds. `UInteractableComponent::FindServerInteractionOption` picks the server's own best option and accepts it only if its tag matches the request. `ExecuteInteraction` then runs that option's conditions on the server before calling `IInteractableReceiver::HandleInteraction`.
- **What is not authoritative.** Hold time and mash count are measured on the client. The server trusts that the input requirement was met. That is fine for co-op; a competitive game would also time the hold on the server.
- **Refusals are silent.** A refused request is logged at Verbose on `LogInteraction`; the client is not told. The next detection scan refreshes the prompt.

## Local Prediction

The system can support local prediction because trigger state is local to the interactor.

For example:

- Client immediately shows hold progress.
- Client predicts completion feedback.
- Server validates final execution.
- Server replicates final actor state.

## Replication

Static interaction data usually does not need frequent replication. It is configured on actors/components.

Runtime trigger state can be:

- Local-only for UI.
- Server-owned for strict authoritative interaction.
- Predicted on client and corrected by server.

The architecture does not force one model, but it avoids shared state that would make any multiplayer model unsafe.

## Why Trigger Assets Cannot Own State

Shared trigger state breaks multiplayer.

Example failure:

```text
Door option has HoldTrigger.
Player A starts hold.
HoldTrigger.ElapsedTime = 1.0
Player B starts hold.
HoldTrigger.ElapsedTime resets to 0.0
Player A loses progress.
```

Correct implementation:

```text
HoldTrigger.HoldTime = 2.5

Player A ActiveTriggerState.ElapsedTime = 1.0
Player B ActiveTriggerState.ElapsedTime = 0.0
```

## Server Revalidation

Never trust that an option was valid when the client started.

At execution time, re-check:

- Actor validity.
- Distance.
- Tags.
- Line of sight if required.
- Authority-only game state.

`UInteractableComponent::ExecuteInteraction(...)` re-runs `InteractionOption.CanInteract(...)` on the server's own copy of the option.

## How Conditions Are Evaluated

`FInteractionOption::CanInteract` calls each condition's `CheckInteraction`. The base `CheckInteraction` calls the `CanInteract` native event and, when it fails, returns the condition's `FailureReason` and `FailureType`. So a new condition, in C++ or Blueprint, only overrides `CanInteract` and fills in `FailureReason`. The distance and gameplay tag conditions override `CheckInteraction` to build their own reason text ("Too far away", "Requires: ...", "Blocked by: ...").

## Choosing Between Options

`UInteractableComponent::FindBestInteractionOption` lets the owner actor decide when it implements `IUInteractableOptionInterface`. Otherwise an option whose conditions pass beats one whose conditions fail, then the higher `Priority` wins, then the earlier entry. If no option passes, the best failing one is still returned so the prompt can show why it is unavailable. It returns false only when the actor has no options.

## Prompt Updates

The interactor tells the UI about the prompt only when something changes:

- **New focus, after an interaction, or `RefreshFocusForUI`:** always sends `OnInteractableDetected`, then `OnCanInteractChanged`.
- **Each detection scan:** re-checks the best option and its conditions, because distance, tags and line of sight change without events. It sends both events only if the option, prompt text, trigger type, UI properties, anchor location (more than 1 cm) or the usable/failure result differ from what it last sent.
- **When the target's options change:** `UInteractableComponent::OnInteractionOptionsChanged` makes every interactor focused on it refresh at once. It fires on the server right after an interaction executes, and on clients when the replicated `InteractionRevision` arrives. That counter replicates in the same update as the owner's own state, so a light switch's prompt flips as soon as its new state reaches the client.
- **Changes outside an interaction** (a timer, a delayed state change, a quest update): call `NotifyInteractionOptionsChanged()` on the interactable, for example from the owner's RepNotify. Without it the next scan picks the change up.
- `OnInteractionLost` fires once when focus moves away, or when the focused target is destroyed or has no option left.

---

# Extensibility

## Adding a New Trigger

Create a subclass of `UInteractionTrigger`.

Override the lifecycle methods needed:

```cpp
StartTrigger(...)
UpdateTrigger(...)
StopTrigger(...)
ResetTrigger(...)
```

Rules:

- Store configuration on the trigger.
- Store runtime progress in `FInteractionTriggerRuntimeState`.
- Return explicit `EInteractionTriggerState`.
- Do not execute gameplay from the trigger.

Example future triggers:

- Charge and release.
- Timed double press.
- Input sequence.
- Analog pressure hold.
- Rhythm timing window.

## Adding a New Condition

Create a subclass of `UInteractionCondition`.

Override:

```cpp
CanInteract_Implementation(const FInteractionQuery& Query) const
```

Rules:

- Return only pass/fail.
- Do not read input.
- Do not execute gameplay.
- Keep configuration on the condition.

Example future conditions:

- Inventory item condition.
- Quest state condition.
- Team/faction condition.
- Health state condition.
- Cooldown condition.
- Ownership condition.

## Adding New Interaction Types

No new enum is required.

Use gameplay tags:

```text
Interaction.Door.Open
Interaction.Door.Lock
Interaction.Item.Pickup
Interaction.NPC.Talk
Interaction.Vehicle.Enter
```

The receiver actor interprets the tag.

## Adding New UI Systems

UI can be built on:

- Focused interactable.
- Best interaction option.
- Active trigger runtime state.

No UI system should need to cast to door, pickup, terminal, or NPC.

## Adding New Gameplay Behaviors

Implement `IInteractableReceiver` on the actor.

Inside `HandleInteraction(...)`, inspect the interaction tag and execute behavior.

This keeps gameplay behavior local to the actor that owns it.

---

# Gameplay Examples

## Door Interaction

Static option:

```text
DisplayText: Open Door
InteractionTag: Interaction.Door.Toggle
Trigger: Press
Conditions:
    Distance <= 250
    Line of sight
```

Flow:

```text
Player focuses door.
Door's UInteractableComponent exposes Open Door option.
CanInteract checks distance and line of sight.
Player presses interact.
UPressInteractionTrigger returns Completed.
UInteractableComponent executes interaction.
Door actor receives HandleInteraction.
Door toggles open/closed.
```

Why this is scalable:

The interactor never casts to `ADoor`. The door owns its behavior.

## Pickup Interaction

Static option:

```text
DisplayText: Pick Up
InteractionTag: Interaction.Item.Pickup
Trigger: Press
Conditions:
    Distance <= 150
```

Flow:

```text
Player focuses pickup.
Best option is Pick Up.
Press trigger completes immediately.
Pickup actor receives HandleInteraction.
Pickup adds item to inventory or destroys itself.
```

Future extension:

Add an inventory condition without changing press trigger or interactor detection.

## Terminal Hold Interaction

Static option:

```text
DisplayText: Hack
InteractionTag: Interaction.Terminal.Hack
Trigger: Hold, 2.5 seconds
Conditions:
    Distance <= 200
    Gameplay tag: player can hack
```

Flow:

```text
Player focuses terminal.
Player presses interact.
Hold trigger enters Started.
Player keeps holding.
UpdateTrigger accumulates elapsed time.
RuntimeState.Progress drives circular UI.
Progress reaches 1.0.
Trigger returns Completed.
Terminal receives HandleInteraction.
Terminal activates hack result.
```

Why runtime state matters:

The terminal's hold trigger stores only `HoldTime`. The player's interactor stores `ElapsedTime` and `Progress`. Multiple players can hack the same terminal independently.

## Mash Interaction

Static option:

```text
DisplayText: Override
InteractionTag: Interaction.Terminal.Override
Trigger: Mash, 5 presses in 3 seconds
Conditions:
    Distance <= 175
```

Flow:

```text
Press 1:
    StartTrigger increments InputPressCount to 1.
    State = InProgress.

Release:
    StopTrigger keeps state InProgress.

Press 2:
    StartTrigger increments InputPressCount to 2.

Update:
    UpdateTrigger advances ElapsedTime and checks MashWindowTime.

RequiredPresses reached:
    State = Completed.
    Interaction executes.
```

Bug avoided:

The interactor must not reset runtime state on every release. If it did, `InputPressCount` would return to zero and mash would never complete.

---

# Design Philosophy

## Modularity

Each class has one job.

```text
Interactor:
    Detect and drive input/runtime state.

Interactable:
    Expose options and route execution.

Option:
    Define static interaction data.

Condition:
    Validate availability.

Trigger:
    Interpret input completion.

Runtime State:
    Store per-interactor progress.

Receiver:
    Execute actor-specific gameplay.
```

## Separation of Concerns

The framework avoids mixing unrelated responsibilities.

This prevents:

- Giant player interaction functions.
- Hardcoded door/pickup/NPC casts.
- Trigger classes that execute gameplay.
- Conditions that read input.
- Options that store runtime state.
- UI that knows actor-specific gameplay classes.

## Data-Driven Design

Interaction behavior is composed from data:

```text
Option = UI + Tag + Trigger + Conditions + Priority
```

Designers can author many interaction behaviors by combining reusable pieces.

## Runtime Ownership Rules

```text
FInteractionOption
    Owns static option configuration.

UInteractionTrigger
    Owns trigger behavior and static trigger configuration.

UInteractionCondition
    Owns validation rule configuration.

UInteractorComponent
    Owns runtime input and trigger state.

IInteractableReceiver
    Owns gameplay reaction.
```

These ownership rules are what keep the system safe for multiplayer and large-scale gameplay development.

## Multiplayer-Safe Architecture

The system is not multiplayer-safe because every feature is already replicated. It is multiplayer-ready because the ownership boundaries are correct.

That distinction matters.

Correct ownership makes it possible to add:

- Server validation.
- Client prediction.
- Reconciliation.
- Replicated actor state.
- AI interaction.
- Split-screen interaction.

Without rewriting the entire framework.

## Gameplay Flexibility

The system supports new gameplay interactions through composition.

To create a new interaction:

```text
Add option.
Choose trigger.
Add conditions.
Implement receiver behavior.
```

No player rewrite. No giant switch. No monolithic manager.

That is the core design goal of the interaction system.

---

# Production Guidelines

## Do

- Use gameplay tags to identify interaction meaning.
- Keep interaction options static.
- Store runtime progress on the interactor.
- Re-run conditions before execution.
- Use interfaces for gameplay reaction.
- Add new triggers as new trigger classes.
- Add new validation rules as new condition classes.
- Drive UI from `FInteractionTriggerRuntimeState`.
- Keep input bindings generic.

## Do Not

- Store hold progress inside `FInteractionOption`.
- Store mash count inside `UMashTrigger`.
- Cast directly to door, pickup, terminal, or NPC from the interactor.
- Put hold/mash gameplay logic inside Enhanced Input triggers.
- Execute actor-specific gameplay from `UInteractionTrigger`.
- Reset focus from interaction input code unless focus is truly invalid.
- Ignore the return value of `FindBestInteractionOption(...)`.

## Recommended Mental Model

Think of the system like this:

```text
FInteractionOption:
    "What interaction is available?"

UInteractionCondition:
    "Is it allowed right now?"

UInteractionTrigger:
    "Has the input requirement completed?"

FInteractionTriggerRuntimeState:
    "How far through the current attempt is this interactor?"

UInteractableComponent:
    "What options does this actor expose?"

UInteractorComponent:
    "What is this player focused on and what input attempt is active?"

IInteractableReceiver:
    "What should this actor do when the interaction completes?"
```

This separation is what allows the interaction framework to remain clear, extensible, and production-friendly as the project grows.
