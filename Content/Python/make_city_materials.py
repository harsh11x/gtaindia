"""Create the city's flat-colour materials.

The city is built from engine primitives, so its whole look comes from these materials: asphalt,
pavement, water, three concrete tones, brick, tin, tarpaulin, glass, foliage, trunks, lamps and
vendor fabric. Simple unlit-ish constants keep the massing model readable and cheap.

Idempotent: existing materials are left alone.

Usage:
    scripts/run_py.sh Content/Python/make_city_materials.py

Prints one greppable line: CITY_MATERIALS_RESULT=created:N exists:N failed:N
"""

import unreal

MATERIAL_DIR = "/Game/City/Materials"

# name: (linear rgb, roughness, metallic, opacity or None, emissive strength)
MATERIALS = {
    "M_Asphalt": ((0.030, 0.032, 0.036), 0.95, 0.0, None, 0.0),
    "M_Pavement": ((0.240, 0.228, 0.206), 0.92, 0.0, None, 0.0),
    "M_Water": ((0.035, 0.115, 0.140), 0.10, 0.0, 0.88, 0.0),
    "M_Concrete": ((0.400, 0.380, 0.345), 0.86, 0.0, None, 0.0),
    "M_ConcreteLight": ((0.600, 0.565, 0.500), 0.82, 0.0, None, 0.0),
    "M_ConcreteDark": ((0.230, 0.220, 0.205), 0.90, 0.0, None, 0.0),
    "M_Brick": ((0.360, 0.175, 0.120), 0.88, 0.0, None, 0.0),
    "M_Tin": ((0.330, 0.310, 0.280), 0.55, 0.35, None, 0.0),
    "M_TinDark": ((0.160, 0.150, 0.140), 0.60, 0.30, None, 0.0),
    "M_Tarpaulin": ((0.140, 0.190, 0.230), 0.80, 0.0, None, 0.0),
    "M_GlassBlue": ((0.120, 0.190, 0.240), 0.12, 0.65, None, 0.0),
    "M_Foliage": ((0.085, 0.185, 0.075), 0.90, 0.0, None, 0.0),
    "M_Trunk": ((0.120, 0.085, 0.060), 0.95, 0.0, None, 0.0),
    "M_Lamp": ((0.075, 0.078, 0.082), 0.50, 0.55, None, 0.0),
    "M_FabricRed": ((0.480, 0.120, 0.095), 0.85, 0.0, None, 0.0),
    "M_FabricYellow": ((0.640, 0.480, 0.120), 0.85, 0.0, None, 0.0),
    "M_RoadPaint": ((0.780, 0.775, 0.740), 0.65, 0.0, None, 0.0),
    "M_SignGreen": ((0.055, 0.300, 0.170), 0.55, 0.0, None, 0.0),
    "M_SignBlue": ((0.060, 0.150, 0.360), 0.55, 0.0, None, 0.0),
    "M_Wire": ((0.030, 0.030, 0.032), 0.80, 0.0, None, 0.0),
    "M_Tank": ((0.035, 0.035, 0.040), 0.35, 0.0, None, 0.0),
    "M_CarPaintWhite": ((0.640, 0.630, 0.600), 0.45, 0.10, None, 0.0),
    "M_CarPaintBlue": ((0.060, 0.095, 0.230), 0.45, 0.10, None, 0.0),
    "M_CarGlass": ((0.050, 0.060, 0.075), 0.20, 0.30, None, 0.0),
}


def _set_constant(mat, expression_class, value, x, y):
    expression = unreal.MaterialEditingLibrary.create_material_expression(mat, expression_class, x, y)
    return expression


def create_material(name, rgb, roughness, metallic, opacity, emissive):
    asset_path = "{}/{}".format(MATERIAL_DIR, name)
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.log("[city] {} exists".format(asset_path))
        return "exists"

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = asset_tools.create_asset(name, MATERIAL_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        unreal.log_error("[city] could not create {}".format(asset_path))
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

    if opacity is not None:
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property("two_sided", True)
        alpha = library.create_material_expression(material, unreal.MaterialExpressionConstant, -420, 300)
        alpha.set_editor_property("r", opacity)
        library.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)

    if emissive > 0.0:
        glow = library.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -420, 440)
        glow.set_editor_property("constant", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        library.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    library.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    unreal.log("[city] created {}".format(asset_path))
    return "created"


def main():
    counts = {"created": 0, "exists": 0, "failed": 0}
    for name, (rgb, roughness, metallic, opacity, emissive) in MATERIALS.items():
        try:
            counts[create_material(name, rgb, roughness, metallic, opacity, emissive)] += 1
        except Exception as exc:  # keep going so one bad material cannot block the city
            counts["failed"] += 1
            unreal.log_error("[city] {} failed: {}".format(name, exc))

    unreal.log("CITY_MATERIALS_RESULT=created:{} exists:{} failed:{}".format(
        counts["created"], counts["exists"], counts["failed"]))


main()
