"""Create the story materials: Rambo's torn clothes, police uniform, the police SUV and its lights.

The characters are primitive assemblies (see UGTAIndiaPrimitiveBodyComponent), so their whole look
is these flat colours. Nothing here is a third-party asset: every material is generated from
constants by this script.

Idempotent: existing materials are left alone, except the SUV glass, which is upgraded in place to a
translucent material the first time this script runs after that change, so the men in the cab show.

Usage:
    scripts/run_py.sh Content/Python/make_story_materials.py

Prints one greppable line: STORY_MATERIALS_RESULT=created:N exists:N failed:N
"""

import unreal

CHARACTER_DIR = "/Game/City/Characters"

# name: (linear rgb, roughness, metallic, emissive strength)
MATERIALS = {
    # --- Rambo ---
    "M_ShirtTorn": ((0.470, 0.445, 0.400), 0.94, 0.0, 0.0),     # washed-out kurta, grey with dirt
    "M_TrousersWorn": ((0.095, 0.110, 0.145), 0.90, 0.0, 0.0),  # dark cotton, gone grey
    "M_Dirt": ((0.130, 0.098, 0.070), 0.96, 0.0, 0.0),
    "M_Bruise": ((0.300, 0.090, 0.080), 0.85, 0.0, 0.0),
    "M_Boot": ((0.022, 0.022, 0.026), 0.70, 0.0, 0.0),

    # --- police uniform (fictional city force) ---
    "M_PoliceKhaki": ((0.330, 0.290, 0.165), 0.88, 0.0, 0.0),
    "M_PoliceWhite": ((0.560, 0.560, 0.545), 0.85, 0.0, 0.0),
    "M_PoliceNavy": ((0.045, 0.060, 0.115), 0.82, 0.0, 0.0),
    "M_PoliceTrim": ((0.020, 0.022, 0.028), 0.55, 0.15, 0.0),
    "M_BadgeGold": ((0.720, 0.540, 0.140), 0.30, 0.90, 0.0),

    # --- police SUV (boxy body, blue side stripe, chrome, glass, rubber) ---
    "M_BoleroBody": ((0.660, 0.655, 0.630), 0.42, 0.10, 0.0),
    "M_BoleroStripe": ((0.045, 0.150, 0.420), 0.45, 0.10, 0.0),
    "M_BoleroDark": ((0.030, 0.032, 0.036), 0.65, 0.20, 0.0),
    "M_BoleroChrome": ((0.700, 0.710, 0.730), 0.22, 1.00, 0.0),
    "M_BoleroGlass": ((0.070, 0.090, 0.110), 0.12, 0.40, 0.0),
    "M_BeaconRed": ((0.600, 0.060, 0.050), 0.35, 0.0, 22.0),
    "M_BeaconBlue": ((0.070, 0.160, 0.620), 0.35, 0.0, 22.0),
    "M_Headlight": ((0.950, 0.900, 0.760), 0.30, 0.0, 8.0),
    "M_Taillight": ((0.520, 0.040, 0.030), 0.35, 0.0, 4.0),
}

# Smoked glass, thin enough to see a man through: name -> opacity.
TRANSLUCENT = {
    "M_BoleroGlass": 0.22,
}


def build_graph(material, rgb, roughness, metallic, emissive, opacity):
    library = unreal.MaterialEditingLibrary

    base_color = library.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -420, -160)
    base_color.set_editor_property("constant", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    library.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)

    rough = library.create_material_expression(material, unreal.MaterialExpressionConstant, -420, 20)
    rough.set_editor_property("r", roughness)
    library.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    metal = library.create_material_expression(material, unreal.MaterialExpressionConstant, -420, 160)
    metal.set_editor_property("r", metallic)
    library.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)

    if opacity is not None:
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property("two_sided", True)
        alpha = library.create_material_expression(material, unreal.MaterialExpressionConstant, -420, 620)
        alpha.set_editor_property("r", opacity)
        library.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)

    if emissive > 0.0:
        # Emissive colour = base colour * strength, so beacons and lamps glow on their own.
        colour_for_emissive = library.create_material_expression(
            material, unreal.MaterialExpressionConstant3Vector, -420, 320
        )
        colour_for_emissive.set_editor_property(
            "constant", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0)
        )
        strength = library.create_material_expression(material, unreal.MaterialExpressionConstant, -420, 460)
        strength.set_editor_property("r", emissive)
        multiply = library.create_material_expression(material, unreal.MaterialExpressionMultiply, -180, 380)
        library.connect_material_expressions(colour_for_emissive, "", multiply, "A")
        library.connect_material_expressions(strength, "", multiply, "B")
        library.connect_material_property(multiply, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    library.recompile_material(material)


def create_material(name, rgb, roughness, metallic, emissive):
    asset_path = "{}/{}".format(CHARACTER_DIR, name)
    opacity = TRANSLUCENT.get(name)

    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        material = unreal.EditorAssetLibrary.load_asset(asset_path) if opacity is not None else None
        if material is None or material.get_editor_property("blend_mode") == unreal.BlendMode.BLEND_TRANSLUCENT:
            unreal.log("[story] {} exists".format(asset_path))
            return "exists"

        # Opaque from an earlier run: rebuild the graph in place, keeping the asset and its references.
        unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
        build_graph(material, rgb, roughness, metallic, emissive, opacity)
        unreal.EditorAssetLibrary.save_loaded_asset(material)
        unreal.log("[story] upgraded {} to translucent".format(asset_path))
        return "exists"

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = asset_tools.create_asset(name, CHARACTER_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        unreal.log_error("[story] could not create {}".format(asset_path))
        return "failed"

    build_graph(material, rgb, roughness, metallic, emissive, opacity)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    unreal.log("[story] created {}".format(asset_path))
    return "created"


def main():
    counts = {"created": 0, "exists": 0, "failed": 0}
    for name, (rgb, roughness, metallic, emissive) in MATERIALS.items():
        try:
            counts[create_material(name, rgb, roughness, metallic, emissive)] += 1
        except Exception as exc:  # one bad material must not block the rest
            counts["failed"] += 1
            unreal.log_error("[story] {} failed: {}".format(name, exc))

    unreal.log("STORY_MATERIALS_RESULT=created:{} exists:{} failed:{}".format(
        counts["created"], counts["exists"], counts["failed"]))


main()
