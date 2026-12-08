# Interaction System

A replicated, data-driven interaction system for Unreal Engine 5.7, packaged as a plugin.

- Interactor and interactable components
- Press, hold, tap and mash triggers
- Conditions based on gameplay tags
- Highlighting and an interaction prompt widget
- Door, item and light switch Blueprints

The design is described in
[InteractionSystemArchitecture.md](Source/UE5_Shooter/InteractionSystem/InteractionSystemArchitecture.md).

## Install

Clone into your project's `Plugins` folder. The folder must be named `UE5_Shooter`,
because the Blueprints reference that plugin name.

```
git clone https://github.com/YyepPo/UE5-Interaction-System.git Plugins/UE5_Shooter
```

Then regenerate project files and build. The project needs to be a C++ project.
The gameplay tags ship with the plugin in `Config/Tags`.

## Hook up your character

1. Add an `InteractorComponent` to the character.
2. Implement `PlayerInterface` and return the camera from `GetPlayerCameraComponent`.
3. If conditions need tags on the player, use `Shooter_Pawn` as the parent class, or
   implement `GameplayTagReceiverInterface` and Unreal's `GameplayTagAssetInterface`.
4. Call `StartSphereDetection` to start looking for interactables.
5. Bind your interact input action to `InteractStarted`, `UpdateInteraction`,
   `InteractionCompleted` and `InteractionCancelled`.

## Make something interactable

Create a child of `BP_InteractableBase`, or add an `InteractableComponent` to your own
actor and implement `InteractableReceiver`. React in `HandleInteraction`.

## Not included

Some Blueprints use meshes from Epic's sample projects, which are not redistributed here.
Assign your own after cloning:

| Blueprint | Missing asset |
|---|---|
| `BP_Door` | Door mesh |
| `BP_LightSwitch_Button_Interactable` | Button mesh and the light bulb Blueprint it controls |

The character, player controller and interact input action are not included either.
