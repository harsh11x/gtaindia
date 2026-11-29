"""Create the NPC materials: skin tones, clothes, hair and vendor props.

The characters are built from engine primitives (see AGTAIndiaNpcCharacter), so their whole look is
these flat colours. Idempotent: existing materials are left alone.

Usage:
    scripts/run_py.sh Content/Python/make_character_materials.py

Prints one greppable line: CHARACTER_MATERIALS_RESULT=created:N exists:N failed:N
"""

import unreal

MATERIAL_DIR = "/Game/City/Characters"

# name: (linear rgb, roughness, metallic)
MATERIALS = {
    # Skin tones — a range, no ranking implied.
    "M_Skin1": ((0.310, 0.185, 0.115), 0.72, 0.0),
    "M_Skin2": ((0.255, 0.145, 0.090), 0.72, 0.0),
    "M_Skin3": ((0.360, 0.225, 0.145), 0.72, 0.0),
    "M_Skin4": ((0.205, 0.120, 0.075), 0.72, 0.0),

    "M_Hair": ((0.030, 0.025, 0.022), 0.60, 0.0),

    # Kurtas / shirts.
    "M_KurtaWhite": ((0.720, 0.700, 0.650), 0.80, 0.0),
    "M_KurtaBlue": ((0.120, 0.200, 0.380), 0.80, 0.0),
    "M_KurtaGreen": ((0.120, 0.290, 0.190), 0.80, 0.0),
    "M_KurtaSaffron": ((0.700, 0.360, 0.090), 0.80, 0.0),
    "M_KurtaPink": ((0.620, 0.280, 0.360), 0.80, 0.0),
    "M_KurtaGrey": ((0.330, 0.330, 0.340), 0.80, 0.0),

    # Sarees and dupattas.
    "M_SareeRed": ((0.560, 0.090, 0.090), 0.78, 0.0),
    "M_SareeGreen": ((0.110, 0.360, 0.200), 0.78, 0.0),
    "M_SareeBlue": ((0.110, 0.180, 0.420), 0.78, 0.0),
    "M_SareeYellow": ((0.700, 0.560, 0.110), 0.78, 0.0),
    "M_SareePink": ((0.700, 0.300, 0.430), 0.78, 0.0),

    "M_Dhoti": ((0.760, 0.735, 0.680), 0.82, 0.0),
    "M_CapWhite": ((0.800, 0.790, 0.760), 0.75, 0.0),

    # Vendor props.
    "M_PropMetal": ((0.560, 0.570, 0.590), 0.28, 0.80),
    "M_PropWood": ((0.310, 0.200, 0.110), 0.85, 0.0),
    "M_PropCloth": ((0.430, 0.440, 0.470), 0.90, 0.0),
    "M_PropPaper": ((0.780, 0.760, 0.710), 0.85, 0.0),
    "M_PropProduce": ((0.230, 0.420, 0.110), 0.75, 0.0),
}


def create_material(name, rgb, roughness, metallic):
    asset_path = "{}/{}".format(MATERIAL_DIR, name)
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.log("[npc] {} exists".format(asset_path))
        return "exists"

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = asset_tools.create_asset(name, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        unreal.log_error("[npc] could not create {}".format(asset_path))
        return "failed"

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

    library.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    unreal.log("[npc] created {}".format(asset_path))
    return "created"


def main():
    counts = {"created": 0, "exists": 0, "failed": 0}
    for name, (rgb, roughness, metallic) in MATERIALS.items():
        try:
            counts[create_material(name, rgb, roughness, metallic)] += 1
        except Exception as exc:  # one bad material must not block the rest
            counts["failed"] += 1
            unreal.log_error("[npc] {} failed: {}".format(name, exc))

    unreal.log("CHARACTER_MATERIALS_RESULT=created:{} exists:{} failed:{}".format(
        counts["created"], counts["exists"], counts["failed"]))


main()
