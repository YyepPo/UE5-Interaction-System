"""
Builds the interactable glow overlay material and its instance.

Creates (or rebuilds, if they already exist):
    /UE5_Shooter/Blueprints/Interaction/Item/M_InteractableGlow
    /UE5_Shooter/Blueprints/Interaction/Item/MI_InteractableGlow

The material is a Translucent + Unlit overlay that:
    - pulses in and out over time (each object gets its own timing)
    - glows strongest on the silhouette edges (Fresnel) with a faint fill on the faces
    - has a bright band of light sweeping bottom to top across the object
    - fades out with distance from the camera
    - can be switched on/off from gameplay through the "GlowEnabled" parameter

Requirements:
    Python Editor Script Plugin enabled (Edit > Plugins > search "Python").

How to run (inside Unreal Editor):
    Tools > Execute Python Script... > pick this file
    or in the Output Log, switch the input box from "Cmd" to "Python" and run:
        exec(open(r"<full path to this file>").read())

Safe to run again: it clears and rebuilds the material graph each time.
Values already overridden in MI_InteractableGlow are kept.
"""

import unreal


ASSET_DIR = "/UE5_Shooter/Blueprints/Interaction/Item"
MATERIAL_NAME = "M_InteractableGlow"
INSTANCE_NAME = "MI_InteractableGlow"

# Horizontal distance between node columns in the graph. Column 0 is the main material node,
# higher column numbers are further to the left.
COLUMN_SPACING = 280

GROUP_COLOR = "1. Color"
GROUP_PULSE = "2. Pulse"
GROUP_SHAPE = "3. Shape"
GROUP_SWEEP = "4. Sweep"
GROUP_DISTANCE = "5. Distance"
GROUP_CONTROL = "6. Control"

MEL = unreal.MaterialEditingLibrary
ASSET_SUBSYSTEM = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
ASSET_TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


class GlowBuildError(RuntimeError):
    pass


# ---------------------------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------------------------

def column(index):
    return -COLUMN_SPACING * index


def node_label(node):
    if isinstance(node, unreal.MaterialExpressionParameter):
        return "{} '{}'".format(node.get_class().get_name(), node.get_editor_property("parameter_name"))

    return node.get_class().get_name()


def add_node(material, expression_class, column_index, y, **properties):
    node = MEL.create_material_expression(material, expression_class, column(column_index), y)

    if node is None:
        raise GlowBuildError("Failed to create node {}".format(expression_class.__name__))

    for property_name, value in properties.items():
        node.set_editor_property(property_name, value)

    return node


def add_scalar(material, name, default_value, group, sort_priority, column_index, y):
    return add_node(
        material,
        unreal.MaterialExpressionScalarParameter,
        column_index,
        y,
        parameter_name=name,
        default_value=default_value,
        group=group,
        sort_priority=sort_priority,
    )


def add_vector(material, name, default_value, group, sort_priority, column_index, y):
    return add_node(
        material,
        unreal.MaterialExpressionVectorParameter,
        column_index,
        y,
        parameter_name=name,
        default_value=default_value,
        group=group,
        sort_priority=sort_priority,
    )


def link(from_node, to_node, to_pin="", from_pin=""):
    """Connects from_node's output to to_node's input. Empty pin name means the first pin."""
    connected = MEL.connect_material_expressions(from_node, from_pin, to_node, to_pin)

    if not connected:
        raise GlowBuildError(
            "Failed to connect {} [{}] -> {} [{}]".format(
                node_label(from_node),
                from_pin or "first output",
                node_label(to_node),
                to_pin or "first input",
            )
        )


def link_to_material(from_node, material_property):
    connected = MEL.connect_material_property(from_node, "", material_property)

    if not connected:
        raise GlowBuildError("Failed to connect {} -> {}".format(node_label(from_node), material_property))


def asset_path(name):
    return "{}/{}".format(ASSET_DIR, name)


# ---------------------------------------------------------------------------------------------
# Assets
# ---------------------------------------------------------------------------------------------

def load_or_create_material():
    path = asset_path(MATERIAL_NAME)

    if ASSET_SUBSYSTEM.does_asset_exist(path):
        material = ASSET_SUBSYSTEM.load_asset(path)

        if not isinstance(material, unreal.Material):
            raise GlowBuildError("{} exists but is not a Material".format(path))

        MEL.delete_all_material_expressions(material)
        unreal.log("[InteractableGlow] Rebuilding existing material {}".format(path))
        return material

    material = ASSET_TOOLS.create_asset(MATERIAL_NAME, ASSET_DIR, unreal.Material, unreal.MaterialFactoryNew())

    if material is None:
        raise GlowBuildError("Failed to create material {}".format(path))

    unreal.log("[InteractableGlow] Created material {}".format(path))
    return material


def load_or_create_instance(parent_material):
    path = asset_path(INSTANCE_NAME)

    if ASSET_SUBSYSTEM.does_asset_exist(path):
        instance = ASSET_SUBSYSTEM.load_asset(path)

        if not isinstance(instance, unreal.MaterialInstanceConstant):
            raise GlowBuildError("{} exists but is not a Material Instance".format(path))
    else:
        instance = ASSET_TOOLS.create_asset(
            INSTANCE_NAME,
            ASSET_DIR,
            unreal.MaterialInstanceConstant,
            unreal.MaterialInstanceConstantFactoryNew(),
        )

        if instance is None:
            raise GlowBuildError("Failed to create material instance {}".format(path))

    MEL.set_material_instance_parent(instance, parent_material)
    MEL.update_material_instance(instance)
    return instance


# ---------------------------------------------------------------------------------------------
# Material settings
# ---------------------------------------------------------------------------------------------

def configure_material(material):
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_SURFACE)

    # Translucent so Opacity can fade the glow, Unlit so scene lighting does not shade it.
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", False)

    # Lets the overlay be used on skeletal meshes and instanced meshes without
    # the editor having to patch the asset the first time it is applied.
    material.set_editor_property("used_with_skeletal_mesh", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)


# ---------------------------------------------------------------------------------------------
# Graph sections
# ---------------------------------------------------------------------------------------------

def build_emissive(material):
    """Emissive Color = GlowColor * GlowIntensity"""
    glow_color = add_vector(material, "GlowColor", unreal.LinearColor(1.0, 0.9, 0.7, 1.0), GROUP_COLOR, 0, 2, -560)
    glow_intensity = add_scalar(material, "GlowIntensity", 4.0, GROUP_COLOR, 1, 2, -400)

    emissive = add_node(material, unreal.MaterialExpressionMultiply, 1, -500)
    link(glow_color, emissive, "A")
    link(glow_intensity, emissive, "B")

    return emissive


def build_pulse(material):
    """
    Pulse = Power(Sine(Time * PulseSpeed + PhaseOffset) * 0.5 + 0.5, PulseSharpness)
    PhaseOffset is derived from the object's world position so objects do not pulse in sync.
    Returns (pulse, phase_offset). Pulse is a 0..1 value that is near 0 most of the time and
    briefly rises to 1. The phase offset is reused by the sweep so it is de-synced per object too.
    """
    time = add_node(material, unreal.MaterialExpressionTime, 12, -260)
    pulse_speed = add_scalar(material, "PulseSpeed", 0.4, GROUP_PULSE, 0, 12, -160)

    scaled_time = add_node(material, unreal.MaterialExpressionMultiply, 11, -220)
    link(time, scaled_time, "A")
    link(pulse_speed, scaled_time, "B")

    object_position = add_node(material, unreal.MaterialExpressionObjectPositionWS, 13, -20)
    phase_seed = add_node(
        material,
        unreal.MaterialExpressionConstant3Vector,
        13,
        80,
        constant=unreal.LinearColor(0.0013, 0.0027, 0.0041, 0.0),
    )

    phase_hash = add_node(material, unreal.MaterialExpressionDotProduct, 12, 0)
    link(object_position, phase_hash, "A")
    link(phase_seed, phase_hash, "B")

    phase_offset = add_node(material, unreal.MaterialExpressionFrac, 11, 0)
    link(phase_hash, phase_offset)

    phased_time = add_node(material, unreal.MaterialExpressionAdd, 10, -140)
    link(scaled_time, phased_time, "A")
    link(phase_offset, phased_time, "B")

    # Period 1: one unit of input is one full wave.
    wave = add_node(material, unreal.MaterialExpressionSine, 9, -140, period=1.0)
    link(phased_time, wave)

    # (x + 1) * 0.5 remaps -1..1 to 0..1.
    wave_01 = add_node(material, unreal.MaterialExpressionConstantBiasScale, 8, -140, bias=1.0, scale=0.5)
    link(wave, wave_01)

    pulse_sharpness = add_scalar(material, "PulseSharpness", 3.0, GROUP_PULSE, 1, 8, -20)

    pulse = add_node(material, unreal.MaterialExpressionPower, 7, -120)
    link(wave_01, pulse, "Base")
    link(pulse_sharpness, pulse, "Exp")

    return pulse, phase_offset


def build_shape_mask(material):
    """Mask = Max(Fresnel(FresnelExponent), BaseFill)"""
    fresnel_exponent = add_scalar(material, "FresnelExponent", 3.0, GROUP_SHAPE, 0, 9, 220)

    fresnel = add_node(material, unreal.MaterialExpressionFresnel, 8, 220, base_reflect_fraction=0.0)
    link(fresnel_exponent, fresnel, "ExponentIn")

    base_fill = add_scalar(material, "BaseFill", 0.15, GROUP_SHAPE, 1, 8, 380)

    mask = add_node(material, unreal.MaterialExpressionMax, 7, 260)
    link(fresnel, mask, "A")
    link(base_fill, mask, "B")

    return mask


def build_sweep(material, phase_offset):
    """
    A band of light moving bottom to top over the object.
    Height = dot(WorldPosition - ObjectPosition, Up) / ObjectRadius        (about -1..1 over the object)
    Sweep  = (Frac(Time * SweepSpeed + PhaseOffset) - 0.5) * 3              (-1.5..1.5, so it pauses off the object)
    Band   = Saturate(1 - Abs(Height - Sweep) / SweepWidth) * SweepStrength
    """
    world_position = add_node(material, unreal.MaterialExpressionWorldPosition, 15, 560)
    object_position = add_node(material, unreal.MaterialExpressionObjectPositionWS, 15, 660)

    local_offset = add_node(material, unreal.MaterialExpressionSubtract, 14, 600)
    link(world_position, local_offset, "A")
    link(object_position, local_offset, "B")

    sweep_direction = add_node(
        material,
        unreal.MaterialExpressionConstant3Vector,
        14,
        720,
        constant=unreal.LinearColor(0.0, 0.0, 1.0, 0.0),
    )

    height = add_node(material, unreal.MaterialExpressionDotProduct, 13, 620)
    link(local_offset, height, "A")
    link(sweep_direction, height, "B")

    object_radius = add_node(material, unreal.MaterialExpressionObjectRadius, 13, 740)

    normalized_height = add_node(material, unreal.MaterialExpressionDivide, 12, 640)
    link(height, normalized_height, "A")
    link(object_radius, normalized_height, "B")

    time = add_node(material, unreal.MaterialExpressionTime, 16, 880)
    sweep_speed = add_scalar(material, "SweepSpeed", 0.3, GROUP_SWEEP, 0, 16, 980)

    scaled_time = add_node(material, unreal.MaterialExpressionMultiply, 15, 920)
    link(time, scaled_time, "A")
    link(sweep_speed, scaled_time, "B")

    phased_time = add_node(material, unreal.MaterialExpressionAdd, 14, 940)
    link(scaled_time, phased_time, "A")
    link(phase_offset, phased_time, "B")

    sweep_cycle = add_node(material, unreal.MaterialExpressionFrac, 13, 920)
    link(phased_time, sweep_cycle)

    # (x - 0.5) * 3 remaps 0..1 to -1.5..1.5.
    sweep_position = add_node(material, unreal.MaterialExpressionConstantBiasScale, 12, 920, bias=-0.5, scale=3.0)
    link(sweep_cycle, sweep_position)

    distance_to_band = add_node(material, unreal.MaterialExpressionSubtract, 11, 720)
    link(normalized_height, distance_to_band, "A")
    link(sweep_position, distance_to_band, "B")

    abs_distance = add_node(material, unreal.MaterialExpressionAbs, 10, 720)
    link(distance_to_band, abs_distance)

    sweep_width = add_scalar(material, "SweepWidth", 0.15, GROUP_SWEEP, 1, 10, 840)

    scaled_distance = add_node(material, unreal.MaterialExpressionDivide, 9, 740)
    link(abs_distance, scaled_distance, "A")
    link(sweep_width, scaled_distance, "B")

    inverted = add_node(material, unreal.MaterialExpressionOneMinus, 8, 740)
    link(scaled_distance, inverted)

    band_shape = add_node(material, unreal.MaterialExpressionSaturate, 7, 740)
    link(inverted, band_shape)

    sweep_strength = add_scalar(material, "SweepStrength", 0.8, GROUP_SWEEP, 2, 7, 860)

    band = add_node(material, unreal.MaterialExpressionMultiply, 6, 760)
    link(band_shape, band, "A")
    link(sweep_strength, band, "B")

    return band


def build_distance_fade(material):
    """
    DistanceFade = Saturate(1 - (Distance(Camera, Object) - FadeStart) / Max(FadeEnd - FadeStart, 1))
    1 when closer than FadeStartDistance, fades to 0 at FadeEndDistance.
    """
    camera_position = add_node(material, unreal.MaterialExpressionCameraPositionWS, 11, 1120)
    object_position = add_node(material, unreal.MaterialExpressionObjectPositionWS, 11, 1220)

    camera_distance = add_node(material, unreal.MaterialExpressionDistance, 10, 1160)
    link(camera_position, camera_distance, "A")
    link(object_position, camera_distance, "B")

    fade_start = add_scalar(material, "FadeStartDistance", 1500.0, GROUP_DISTANCE, 0, 10, 1300)
    fade_end = add_scalar(material, "FadeEndDistance", 2500.0, GROUP_DISTANCE, 1, 10, 1420)

    past_start = add_node(material, unreal.MaterialExpressionSubtract, 9, 1180)
    link(camera_distance, past_start, "A")
    link(fade_start, past_start, "B")

    fade_range = add_node(material, unreal.MaterialExpressionSubtract, 9, 1360)
    link(fade_end, fade_range, "A")
    link(fade_start, fade_range, "B")

    # Guards against a divide by zero if FadeEnd is set equal to (or below) FadeStart.
    safe_fade_range = add_node(material, unreal.MaterialExpressionMax, 8, 1360, const_b=1.0)
    link(fade_range, safe_fade_range, "A")

    fade_progress = add_node(material, unreal.MaterialExpressionDivide, 7, 1220)
    link(past_start, fade_progress, "A")
    link(safe_fade_range, fade_progress, "B")

    inverted = add_node(material, unreal.MaterialExpressionOneMinus, 6, 1220)
    link(fade_progress, inverted)

    distance_fade = add_node(material, unreal.MaterialExpressionSaturate, 5, 1220)
    link(inverted, distance_fade)

    return distance_fade


def build_opacity(material, pulse, mask, band, distance_fade):
    """Opacity = Saturate(Mask * Pulse + Band) * DistanceFade * MaxOpacity * GlowEnabled"""
    pulsed_mask = add_node(material, unreal.MaterialExpressionMultiply, 6, 120)
    link(mask, pulsed_mask, "A")
    link(pulse, pulsed_mask, "B")

    shape = add_node(material, unreal.MaterialExpressionAdd, 5, 300)
    link(pulsed_mask, shape, "A")
    link(band, shape, "B")

    clamped_shape = add_node(material, unreal.MaterialExpressionSaturate, 4, 300)
    link(shape, clamped_shape)

    faded = add_node(material, unreal.MaterialExpressionMultiply, 3, 320)
    link(clamped_shape, faded, "A")
    link(distance_fade, faded, "B")

    max_opacity = add_scalar(material, "MaxOpacity", 0.6, GROUP_COLOR, 2, 3, 460)

    limited = add_node(material, unreal.MaterialExpressionMultiply, 2, 340)
    link(faded, limited, "A")
    link(max_opacity, limited, "B")

    glow_enabled = add_scalar(material, "GlowEnabled", 1.0, GROUP_CONTROL, 0, 2, 480)

    opacity = add_node(material, unreal.MaterialExpressionMultiply, 1, 360)
    link(limited, opacity, "A")
    link(glow_enabled, opacity, "B")

    return opacity


# ---------------------------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------------------------

def build_interactable_glow():
    material = load_or_create_material()
    configure_material(material)

    emissive = build_emissive(material)
    pulse, phase_offset = build_pulse(material)
    mask = build_shape_mask(material)
    band = build_sweep(material, phase_offset)
    distance_fade = build_distance_fade(material)
    opacity = build_opacity(material, pulse, mask, band, distance_fade)

    link_to_material(emissive, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    link_to_material(opacity, unreal.MaterialProperty.MP_OPACITY)

    MEL.recompile_material(material)

    if not ASSET_SUBSYSTEM.save_loaded_asset(material, False):
        raise GlowBuildError("Failed to save {}".format(asset_path(MATERIAL_NAME)))

    instance = load_or_create_instance(material)

    if not ASSET_SUBSYSTEM.save_loaded_asset(instance, False):
        raise GlowBuildError("Failed to save {}".format(asset_path(INSTANCE_NAME)))

    unreal.log("[InteractableGlow] Done. Assign {} to a mesh's Overlay Material slot.".format(asset_path(INSTANCE_NAME)))


try:
    build_interactable_glow()
except GlowBuildError as error:
    unreal.log_error("[InteractableGlow] {}".format(error))
    raise
