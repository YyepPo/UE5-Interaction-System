# Interaction System

An interaction framework for Unreal Engine 5.7, written in C++ and packaged as a plugin:
look at something, see what you can do with it, do it. New input styles and new rules are
added as subclasses, so the core code stays as it is.

Project page:
https://enes-pacarizi-portfolio.vercel.app/projects/interaction-system/

## Why

Interaction code often hardcodes one case: press E, on this object, if you are close enough.
As soon as a game wants a hold-to-open door, a mash-to-escape grab or "only with the key",
the core has to be edited again. This plugin keeps those three things apart: what an object
offers, how the input completes it, and whether it is allowed.

## Features

- **Two components.** `InteractorComponent` goes on the player and handles detection,
  focus and input. `InteractableComponent` goes on the object and declares what can be
  done with it.
- **Multiple options per object**, several of them on a single key.
- **Replicated state tags** that decide which options an object offers.
- **Triggers:** press, tap, hold and mash.
- **Conditions:** distance, gameplay tags and line of sight.
- **Server checked.** The client only asks; the server decides.
- **Event-driven UI.** The prompt hears about changes only when something changes.
- **Highlighting**, a prompt widget, and door, item and light switch Blueprints.

## Multiple options

An object holds a list of `InteractionOptions`. Each one has its own gameplay tag, trigger,
conditions, state tag rules, priority and UI text.

A door can offer **tap to open** and **hold to peek** on the same key: release early and the
tap runs, keep holding and the hold runs.

- Only the best option of each trigger type is offered. A usable option beats an unusable
  one, then higher `Priority` wins, then the earlier entry.
- `OnInteractableDetected` sends the best option. `OnInteractionOptionsDetected` sends the
  whole list, for a prompt with one row per option.
- `bSendOnlyUsableOptions` (on by default) leaves options with failing conditions out of
  that list.
- To share a key, use a tap and not a press. A press completes on key down, so the other
  options never run.
- An actor that implements `UInteractableOptionInterface` picks its own option instead, and
  offers only that one.

## Replicated state tags

`InteractableComponent` keeps the object's state as gameplay tags, such as `State.Door.Open`.
The server owns them and they replicate, so every player sees the same options.

| Function (server only) | What it does |
|---|---|
| `AddStateTag` | Adds a tag |
| `RemoveStateTag` | Removes a tag |
| `ReplaceStateTag` | Swaps one tag for another in a single change |
| `SetStateTag` | Sets a tag and removes the others under the same parent |

Each option has `RequiredStateTags` and `BlockedStateTags`. For example, "Open" requires
`State.Door.Close` and "Close" requires `State.Door.Open`.

Bind `OnStateTagsChanged` to update the object's visuals. It fires on the server and on
clients. A client can receive the tags before `BeginPlay`, so also read them once after
binding.

## Triggers and conditions

| Trigger | Completes when | Setting |
|---|---|---|
| Press | The key goes down | |
| Tap | The key is released quickly | `MaxTapTime` |
| Hold | The key is held long enough | `HoldTime` |
| Mash | Repeated presses fill the bar | `ProgressPerPress`, `DecayRate` |

| Condition | Passes when |
|---|---|
| Distance | The player is within `MaxDistance` |
| Gameplay Tag | The player and the object have the required tags and none of the blocked ones |
| Line of Sight | Nothing blocks the view to the object |

All of an option's conditions must pass. A failed condition returns a reason the UI can show.

Add your own by deriving from `InteractionTrigger` or `InteractionCondition`, in C++ or
Blueprint. A condition only needs to override `CanInteract`. A trigger also reports its type
through `GetTriggerType`; because one option is offered per type, a completely new type needs
its own value in `EActionTriggerType` to sit next to the others.

## Choosing what gets focus

When several objects are in reach, `InteractableScoringMode` on the interactor decides:
distance only, priority only, distance then priority, priority then distance, hybrid
threshold (the default), or closest to the screen center.

## Multiplayer

Detection and focus run only for the locally controlled player. When a trigger completes,
the client sends a request. The server checks the reach, that the object offers that option
right now, and the option's conditions, and then runs its own copy of the option.

## Install

Clone into your project's `Plugins` folder. The folder must be named `UE5_Shooter`,
because the Blueprints reference that plugin name.

```
git clone https://github.com/YyepPo/UE5-Interaction-System.git Plugins/UE5_Shooter
```

Then regenerate project files and build. The project needs to be a C++ project.
The gameplay tags ship with the plugin in `Config/Tags`.

## Hook up your character

1. Add an `InteractorComponent` to the character. Detection starts on its own
   (`bAutoStartDetection`).
2. Bind your interact input action to `InteractStarted` (key down), `UpdateInteraction`
   (while held), `InteractionCompleted` (key up) and `InteractionCancelled`.
3. If conditions need tags on the player, use `Shooter_Pawn` as the parent class, or
   implement Unreal's `GameplayTagAssetInterface` (C++ only).
4. To show the prompt, create `WBP_OverlayWidget` in your player controller and add it to
   the viewport. The prompt looks for the `InteractorComponent` on the owning player's pawn.

## Make something interactable

1. Create a child of `BP_InteractableBase`, or add an `InteractableComponent` to your own
   replicated actor.
2. Add one or more entries to `InteractionOptions`.
3. Implement `InteractableReceiver` and react in `HandleInteraction`. The option's tag says
   which one ran.

Detection only finds actors with collision of a type listed in `SphereObjectTypes` on the
interactor: WorldDynamic, PhysicsBody and Pawn by default. WorldStatic is not included.

## Not included

Some Blueprints use meshes from Epic's sample projects, which are not redistributed here.
Assign your own after cloning:

| Blueprint | Missing asset |
|---|---|
| `BP_Door` | Door mesh |
| `BP_LightSwitch_Button_Interactable` | Button mesh and the light bulb Blueprint it controls |

The character, player controller and interact input action are not included either.

## Documentation

[InteractionSystemArchitecture.md](Source/UE5_Shooter/InteractionSystem/InteractionSystemArchitecture.md)
is the longer technical breakdown of the design. It was written before the tap trigger,
state tags and multiple options, so this README is the reference for those.

## License

[MIT](LICENSE) for the source code and the author's own Blueprints and materials. You can
use, change and share them, including in commercial projects, as long as you keep the
copyright notice. The icon textures may have their own terms and are not covered.
