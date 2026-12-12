import hashlib
import json
import kf1_mountain_pass as kf1
import level_geometry as geometry
import math
import pytest
import re
import struct
from kf1_t3d import actor, box_brush, polygon
from PIL import Image


def test_additive_brush_render_collision_and_floor(tmp_path):
    brush = """Begin Actor Class=Brush Name=Floor
    CsgOper=CSG_Add
    PrePivot=(X=2)
    Location=(X=12,Z=50)
    Begin Brush Name=Model1
       Begin PolyList
          Begin Polygon Texture=Test.Floors.Stone Link=0
             Origin   +0,+0,+0
             TextureU +1,+0,+0
             TextureV +0,+1,+0
             Vertex   +0,+0,+0
             Vertex   +16,+0,+0
             Vertex   +16,+8,+0
             Vertex   +0,+8,+0
          End Polygon
       End PolyList
    End Brush
End Actor
"""
    path = tmp_path / "out/Test/Texture/Stone.tga"
    path.parent.mkdir(parents=True)
    Image.new("RGB", (16, 8)).save(path)
    excluded = [
        brush.replace("CSG_Add", "CSG_Subtract"),
        brush.replace("Class=Brush", "Class=ShopVolume"),
        brush.replace("Test.Floors.Stone", "Engine.BlackTexture"),
        brush.replace("    CsgOper=CSG_Add\n", ""),
    ]
    brushes = kf1.parse_brushes(brush + "".join(excluded))
    heights = [[32768] * 2 for _ in range(2)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    mesh = kf1.unpack_map(tmp_path / "out", [], heights, terrain, brushes, layers=terrain_layer_fixture(tmp_path / "out"))
    (floor,) = mesh["meshes"][1:]
    (primitive,) = floor["primitives"]
    assert floor["name"] == "Floor"
    assert primitive["indices"] == [0, 1, 2, 0, 2, 3]
    assert primitive["positions"][:3] == pytest.approx([0, 50 * kf1.SCALE, 10 * kf1.SCALE])
    assert primitive["uv"] == [0, 1, 1, 1, 1, 0, 0, 0]
    assert (tmp_path / mesh["materials"][primitive["material"]]["texture"]).samefile(path)
    assert mesh["collision"]["indices"][6:] == [4, 5, 6, 4, 6, 7]
    assert mesh["collision"]["positions"][12:] == primitive["positions"]
    assert kf1.floor_placement(kf1.collision_triangles(mesh["collision"]), (12, 4, 55), kf1.ORIGIN, kf1.SCALE)[
        1
    ] == pytest.approx(50 * kf1.SCALE)
    path.unlink()
    missing = kf1.unpack_map(tmp_path / "out", [], heights, terrain, brushes, layers=terrain_layer_fixture(tmp_path / "out"))
    rgba = missing["meshes"][1]["primitives"][0]["rgba"]
    assert len(rgba) == 16
    assert max(rgba[:3]) < 180 and rgba[3] == 255


def test_a_brush_the_boolean_cannot_close_still_renders_beside_the_compiled_skin(tmp_path):
    face = polygon([(0, 0, 50), (64, 0, 50), (64, 64, 50), (0, 64, 50)], "Test.Floors.Stone")
    floor = actor("Floor", "CSG_Add", [face])
    room = box_brush("Room", "CSG_Add", (256, 0, 0), (288, 32, 32), "Test.Floors.Stone")
    write_tga(tmp_path / "out", "Test.Floors.Stone", Image.new("RGB", (16, 16)))
    brushes = kf1.parse_brushes(floor + room)
    heights = [[32768] * 2 for _ in range(2)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    mesh = kf1.unpack_map(
        tmp_path / "out", [], heights, terrain, brushes, csg=True, layers=terrain_layer_fixture(tmp_path / "out")
    )
    names = [entry["name"] for entry in mesh["meshes"]]
    assert names == ["Terrain", "Room", "Floor"]
    triangles = {entry["name"]: sum(len(p["indices"]) // 3 for p in entry["primitives"]) for entry in mesh["meshes"]}
    assert triangles["Room"] == 12 and triangles["Floor"] == 2
    assert len(mesh["collision"]["indices"]) // 3 == triangles["Room"] + triangles["Floor"] + 2
    assert kf1.floor_placement(kf1.collision_triangles(mesh["collision"]), (32, 32, 60), kf1.ORIGIN, kf1.SCALE)[
        1
    ] == pytest.approx(50 * kf1.SCALE)


def test_brush_material_finds_a_group_exported_texture(tmp_path):
    meshes = tmp_path / "out"
    path = meshes / "Pkg/Common/Floor.tga"
    path.parent.mkdir(parents=True)
    Image.new("RGB", (4, 2)).save(path)
    material, size = kf1.brush_material(meshes, "Pkg.Common.Floor")
    assert (tmp_path / material["texture"]).samefile(path)
    assert size == (4, 2)
    assert "baseColor" not in material


def test_mountain_pass_brushes_use_the_exported_road_and_building_textures():
    meshes = kf1.WORK / "out"
    if not (meshes / "KillingFloorTextures/LondonCommon/LondonStreetTarmac.tga").is_file():
        pytest.skip("needs the group-exported Mountain Pass brush textures")
    references = (
        "Architecture_T.Rooftops.concreteroof",
        "Architecture_T2.Plaster.Stucco_1480_colored",
        "KillingFloorLabTextures.LabCommon.Door_Inset",
        "KillingFloorTextures.LondonCommon.ConcreteFloor",
        "KillingFloorTextures.LondonCommon.LondonStreetTarmac",
        "KillingFloorTextures.LondonCommon.PaintFleckedWindow",
        "Landscape_T.Soil.earth_1051",
    )
    missing = []
    for reference in references:
        material, _ = kf1.brush_material(meshes, reference)
        if material.get("texture") != "out/" + reference.replace(".", "/") + ".tga":
            missing.append(reference)
    assert not missing


def test_two_brush_faces_share_a_non_square_texture_with_independent_origins(tmp_path):
    meshes = tmp_path / "out"
    path = meshes / "Test/Floors/Stone.tga"
    path.parent.mkdir(parents=True)
    Image.new("RGB", (8, 4)).save(path)
    first = {
        "texture": "Test.Floors.Stone",
        "Origin": (10, 20, 0),
        "TextureU": (1, 0, 0),
        "TextureV": (0, 1, 0),
        "Vertex": [(10, 20, 0), (26, 20, 0), (26, 24, 0)],
    }
    second = first | {
        "Origin": (6, 8, 4),
        "TextureU": (0, 1, 0),
        "TextureV": (-1, 0, 0),
        "Vertex": [(6, 8, 4), (6, 24, 4), (2, 24, 4)],
    }
    materials, rendered, positions, indices = [], [], [], []
    brush = {"name": "Floor", "op": "CSG_Add", "offset": (3, 5, 12), "faces": [first, second]}
    kf1.append_brushes(meshes, [brush], materials, rendered, positions, indices)
    (material,) = materials
    (primitive,) = rendered[0]["primitives"]
    assert material["texture"] == "out/Test/Floors/Stone.tga"
    assert primitive["uv"] == [0, 1, 2, 1, 2, 0] * 2
    assert primitive["indices"] == indices == [0, 1, 2, 3, 4, 5]
    assert primitive["positions"] == positions


def test_hand_picked_colors_are_stored_linear_for_the_vertex_tint_shader(tmp_path):
    assert kf1.srgb_to_linear(0.5) == pytest.approx(0.214, abs=1e-3)
    material, _ = kf1.brush_material(tmp_path, "Pkg.Group.Missing")
    assert material["baseColor"][0] == pytest.approx(kf1.srgb_to_linear(0.32))


def test_standing_kf_human_matches_player_capsule():
    assert pytest.approx(3.85) == 2 * 50 * kf1.SCALE


def test_actor_scalar_scale_and_skin_slot():
    actor = kf1.parse_actors(SAMPLE.replace('    Tag="StaticMeshActor"', '    DrawScale=3.0'))[0]
    assert actor["scale"] == pytest.approx((2.7, 2.7, 2.7))
    assert actor["skins"][0] == "KF-MountainPass.GUP-MountainSky"


VEHICLE_MESHES = (
    "KillingFloorStatics.London_police_car",
    "KillingFloorStatics.LanciaStatic1",
    "KillingFloorStatics.LondonCabASE",
    "KillingFloorStatics.ArmyTruck",
    "KillingFloorStatics.TWBus",
    "KillingFloorStatics.Ambulance",
    "KF-MountainPass.GUP-Lorry1",
    "KF-MountainPass.GUP-CamperTrailer",
)
LORRY_PARTS = (
    "KF-MountainPass.GUP-LorryDoorLeft",
    "KF-MountainPass.GUP-LorryDoorRight",
    "KF-MountainPass.GUP-LorryCargoDoor",
)


def vehicle_actor(name, mesh, location=(0, 0, 0), scale=(1, 1, 1)):
    return {"name": name, "mesh": mesh, "location": location, "rotation": (0, 0, 0), "scale": scale}


def test_cars_and_trucks_are_enlarged_and_nothing_else():
    assert pytest.approx(1.2) == kf1.VEHICLE_SCALE
    assert frozenset(VEHICLE_MESHES) == kf1.VEHICLE_MESHES
    assert frozenset(LORRY_PARTS) == kf1.LORRY_PART_MESHES
    for mesh in VEHICLE_MESHES:
        (enlarged,) = kf1.enlarge_vehicles([vehicle_actor("V", mesh, (100, 0, 50), (3.5, -3.5, 2.0))])
        assert enlarged["scale"] == pytest.approx((4.2, -4.2, 2.4))
        assert enlarged["location"] == (100, 0, 50)
    for mesh in ("22Patch.ChopperBroken", "KillingFloorStatics.StreeLamp", "KillingFloorStatics.Oil_Drum", None):
        actor = vehicle_actor("O", mesh, (100, 0, 50), (3.5, 3.5, 3.5))
        assert kf1.enlarge_vehicles([actor]) == [actor]


def test_lorry_parts_grow_about_the_nearest_lorry_so_they_stay_attached():
    near, far = (1000, 0, 0), (-9000, 0, 0)
    actors = [
        vehicle_actor("LorryNear", "KF-MountainPass.GUP-Lorry1", near),
        vehicle_actor("LorryFar", "KF-MountainPass.GUP-Lorry1", far),
        vehicle_actor("Door", "KF-MountainPass.GUP-LorryDoorLeft", (1100, 50, 20)),
    ]
    door = kf1.enlarge_vehicles(actors)[2]
    assert door["scale"] == pytest.approx((1.2, 1.2, 1.2))
    assert door["location"] == pytest.approx((1120, 60, 24))


def test_enlarge_vehicles_does_not_mutate_its_input():
    actors = [vehicle_actor("V", VEHICLE_MESHES[0], scale=(1, 1, 1))]
    kf1.enlarge_vehicles(actors)
    assert actors[0]["scale"] == (1, 1, 1)


def write_unit_triangle(meshes, package, name, group="StaticMesh", span=1.0):
    """A single triangle whose vertices reach `span`, in the glTF meters umodel writes; the converter scales by MESH_UNITS and SCALE."""
    folder = meshes / package / group
    folder.mkdir(parents=True, exist_ok=True)
    data = struct.pack("<9f3H2x", 0, 0, 0, 0, span, 0, span, 0, 0, 0, 1, 2)
    (folder / f"{name}.bin").write_bytes(data)
    gltf = {
        "buffers": [{"uri": f"{name}.bin", "byteLength": len(data)}],
        "bufferViews": [
            {"buffer": 0, "byteOffset": 0, "byteLength": 36},
            {"buffer": 0, "byteOffset": 36, "byteLength": 6},
        ],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3", "min": [0, 0, 0], "max": [span, span, 0]},
            {"bufferView": 1, "componentType": 5123, "count": 3, "type": "SCALAR"},
        ],
        "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1}]}],
    }
    (folder / f"{name}.gltf").write_text(json.dumps(gltf))


def test_unpack_map_renders_an_enlarged_car_larger_than_a_street_lamp(tmp_path):
    meshes = tmp_path / "out"
    write_unit_triangle(meshes, "KillingFloorStatics", "LanciaStatic1")
    write_unit_triangle(meshes, "KillingFloorStatics", "StreeLamp")
    heights = [[32768] * 2 for _ in range(2)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    actors = [
        vehicle_actor("Car", "KillingFloorStatics.LanciaStatic1"),
        vehicle_actor("Lamp", "KillingFloorStatics.StreeLamp"),
    ]
    mesh = kf1.unpack_map(meshes, kf1.enlarge_vehicles(actors), heights, terrain, layers=terrain_layer_fixture(meshes))
    rendered = {m["name"]: m["primitives"][0]["positions"] for m in mesh["meshes"][1:]}
    assert max(rendered["Car"]) == pytest.approx(1.2 * max(rendered["Lamp"]))


def test_exported_shader_finds_diffuse_in_named_package_with_cutout_alpha(tmp_path):
    meshes = tmp_path / "out"
    mat = meshes / "Foliage/Shader/Needles.mat"
    mat.parent.mkdir(parents=True)
    mat.write_text("Diffuse=Branch\n")
    texture = meshes / "Foliage/Texture/Branch.tga"
    texture.parent.mkdir()
    image = Image.new("RGBA", (2, 1), (40, 60, 20, 255))
    image.putpixel((0, 0), (0, 0, 0, 0))
    image.save(texture)
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Foliage.Trees.Needles", {})
    assert material["texture"] == "out/Foliage/Texture/Branch.tga"
    assert material["alphaMode"] == "MASK"


@pytest.mark.parametrize(
    ("shader", "diffuse"),
    [
        ("WyreTex.Static.WyreMiddleFoliage_shdr", "WyreTex.Static.WyreFoliageTex"),
        ("WyreTex.Statics.FoliageB_shdr", "WyreTex.Statics.FoliageBTex"),
    ],
)
def test_missing_fir_shader_keeps_its_authored_mask_with_native_texture_flags(tmp_path, shader, diffuse):
    meshes = tmp_path / "out"
    image = Image.new("RGBA", (4, 4), (0, 0, 0, 0))
    image.putpixel((2, 2), (0, 0, 0, 255))
    texture = write_tga(meshes, diffuse, image)
    (tmp_path / "native-materials.log").write_text(f"TEXTURE {diffuse} False False False\n")

    material = kf1.static_material(kf1.material_index(meshes), meshes, shader, {}, qualified=True)

    assert material["name"] == shader
    assert material["alphaMode"] == "MASK"
    assert material["alphaCutoff"] == pytest.approx(128 / 255)
    assert material["depthWrite"] == "On"
    assert material["texture"] == texture.relative_to(tmp_path).as_posix()
    assert "colorKey" not in material


def test_real_fir_shader_export_takes_precedence_over_fallback(tmp_path):
    meshes = tmp_path / "out"
    diffuse = "WyreTex.Statics.FoliageBTex"
    write_tga(meshes, diffuse, Image.new("RGB", (4, 4), (20, 40, 10)))
    shader = meshes / "WyreTex/Statics/FoliageB_shdr.props.txt"
    shader.parent.mkdir(parents=True, exist_ok=True)
    shader.write_text(f"Diffuse = Texture'{diffuse}'\nOutputBlending = OB_Masked\nAlphaRef = 64\n")

    material = kf1.static_material(kf1.material_index(meshes), meshes, "WyreTex.Statics.FoliageB_shdr", {}, qualified=True)

    assert material["alphaCutoff"] == pytest.approx(64 / 255)


def test_diffuse_only_fir_shader_export_cannot_erase_the_authored_mask(tmp_path):
    meshes = tmp_path / "out"
    diffuse = "WyreTex.Statics.FoliageBTex"
    write_tga(meshes, diffuse, Image.new("RGBA", (4, 4), (20, 40, 10, 0)))
    shader = meshes / "WyreTex/Statics/FoliageB_shdr.mat"
    shader.parent.mkdir(parents=True, exist_ok=True)
    shader.write_text(f"DiffuseSource={diffuse}\n")
    (tmp_path / "native-materials.log").write_text(f"TEXTURE {diffuse} False False False\n")

    material = kf1.static_material(kf1.material_index(meshes), meshes, "WyreTex.Statics.FoliageB_shdr", {}, qualified=True)

    assert material["alphaMode"] == "MASK"
    assert material["alphaCutoff"] == pytest.approx(128 / 255)


def test_bus_texture_keeps_all_pixels_when_dark_texels_are_inside_the_border(tmp_path):
    meshes = tmp_path / "out"
    diffuse = "KillingFloorTextures.Vehicles.KFTWBusTex"
    image = Image.new("RGBA", (4, 4), (120, 100, 80, 255))
    image.putpixel((2, 2), (0, 0, 0, 255))
    texture = write_tga(meshes, diffuse, image)
    (tmp_path / "native-materials.log").write_text(f"TEXTURE {diffuse} False False False\n")

    material = kf1.static_material(kf1.material_index(meshes), meshes, diffuse, {}, qualified=True)

    assert material["alphaMode"] == "OPAQUE"
    assert "alphaCutoff" not in material
    with Image.open(tmp_path / material["texture"]) as imported:
        assert imported.tobytes() == image.tobytes()
        assert material["texture"] == texture.relative_to(tmp_path).as_posix()


def masked_texture(meshes, reference, pixels):
    """A masked texture written the way the export writes one, with the props sidecar that asks for a cutout."""
    texture = meshes / "Props/Texture" / f"{reference}.tga"
    texture.parent.mkdir(parents=True, exist_ok=True)
    pixels.save(texture)
    texture.with_suffix(".props.txt").write_text("bMasked = true\nbAlphaTexture = false\nbTwoSided = true\n")
    return texture


def blended_texture(meshes, reference, pixels, blending="FB_Modulate"):
    """A sheet written the way the export writes one, with the props sidecar that asks for that blending."""
    texture = meshes / "Props/Texture" / f"{reference}.tga"
    texture.parent.mkdir(parents=True, exist_ok=True)
    pixels.save(texture)
    texture.with_suffix(".props.txt").write_text(f"FrameBufferBlending = {blending}\nbTwoSided = true\n")
    return texture


def keyed_sheet():
    """umodel writes a color-keyed texture with the keyed background transparent and the art in front of it opaque."""
    pixels = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    for x in range(4, 12):
        for y in range(4, 12):
            pixels.putpixel((x, y), (90, 84, 78, 255))
    return pixels


def test_a_modulated_sheet_with_a_working_alpha_channel_is_clipped_to_its_content(tmp_path):
    """A modulating sheet multiplies the framebuffer, so its keyed texels, black in the color, paint the world black.

    Mountain Pass draws 29 grunge sheets with Foundry_T.Grunge.Grunge_2_SHDR over its walls and trees; while their
    alpha went unused each one was a black card where the original shows the surface behind it.
    """
    meshes = tmp_path / "out"
    blended_texture(meshes, "Grunge", keyed_sheet())

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Grunge", {}, qualified=True)

    assert material["alphaMode"] == "MODULATE"
    assert material["alphaCoverage"] is True


def test_a_translucent_sheet_with_a_working_alpha_channel_is_clipped_to_its_content(tmp_path):
    """Broken glass is its shape in glass, not a black pane drawn over what it lies on."""
    meshes = tmp_path / "out"
    blended_texture(meshes, "Glass", keyed_sheet(), blending="FB_Translucent")

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Glass", {}, qualified=True)

    assert material["alphaMode"] == "TRANSLUCENT"
    assert material["alphaCoverage"] is True


def test_an_opaque_texture_with_a_working_alpha_channel_is_left_alone(tmp_path):
    """Nothing cuts against an opaque surface, so an alpha channel it never used stays unused."""
    meshes = tmp_path / "out"
    blended_texture(meshes, "Solid", keyed_sheet(), blending="OB_Normal")

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Solid", {}, qualified=True)

    assert material["alphaMode"] == "OPAQUE"
    assert "alphaCoverage" not in material


def test_a_blended_sheet_without_a_working_alpha_channel_is_left_alone(tmp_path):
    """An all-opaque alpha channel says nothing about the sheet, so nothing is clipped away by it."""
    meshes = tmp_path / "out"
    pixels = Image.new("RGBA", (16, 16), (90, 84, 78, 255))
    blended_texture(meshes, "Stain", pixels)

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Stain", {}, qualified=True)

    assert material["alphaMode"] == "MODULATE"
    assert "alphaCoverage" not in material


def test_a_masked_texture_whose_alpha_is_all_opaque_keys_its_flat_border(tmp_path):
    """umodel writes some DXT1 diffs opaque, leaving the keyed background in the color alone. (logs, decals)"""
    meshes = tmp_path / "out"
    pixels = Image.new("RGBA", (16, 16), (127, 127, 127, 255))
    for x in range(4, 12):
        for y in range(4, 12):
            pixels.putpixel((x, y), (20, 18, 16, 255))
    masked_texture(meshes, "Logs", pixels)

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Logs", {}, qualified=True)

    assert material["alphaMode"] == "MASK"
    assert material["colorKey"] == [127, 127, 127]


def test_a_masked_texture_with_a_real_alpha_channel_keeps_its_colors(tmp_path):
    """A texture that carries its own mask needs no key, whatever its border looks like."""
    meshes = tmp_path / "out"
    pixels = Image.new("RGBA", (16, 16), (127, 127, 127, 0))
    for x in range(4, 12):
        for y in range(4, 12):
            pixels.putpixel((x, y), (20, 18, 16, 255))
    masked_texture(meshes, "Logs", pixels)

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Logs", {}, qualified=True)

    assert material["alphaMode"] == "MASK"
    assert "colorKey" not in material


def test_a_keyed_masked_texture_is_rewritten_with_a_transparent_background(tmp_path):
    """Unity's own image loader cannot decode umodel's RLE TGAs, so the keyed texels are baked in Python."""
    meshes = tmp_path / "out"
    pixels = Image.new("RGBA", (16, 16), (127, 127, 127, 255))
    for x in range(4, 12):
        for y in range(4, 12):
            pixels.putpixel((x, y), (20, 18, 16, 255))
    masked_texture(meshes, "Logs", pixels)

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Logs", {}, qualified=True)

    baked = meshes.parent / material["texture"]
    assert material["texture"].startswith("keyed/")
    assert (tmp_path / "keyed").is_dir()
    with Image.open(baked) as image:
        rgba = image.convert("RGBA")
    assert rgba.getpixel((0, 0))[3] == 0, "the keyed background became transparent"
    assert rgba.getpixel((8, 8))[:3] == (20, 18, 16)
    assert rgba.getpixel((8, 8))[3] == 255, "content keeps its texels"
    assert material["colorKey"] == [127, 127, 127]


def test_the_keyed_bake_does_not_touch_a_texture_that_carries_its_own_mask(tmp_path):
    meshes = tmp_path / "out"
    pixels = Image.new("RGBA", (16, 16), (127, 127, 127, 0))
    for x in range(4, 12):
        for y in range(4, 12):
            pixels.putpixel((x, y), (20, 18, 16, 255))
    masked_texture(meshes, "Logs", pixels)

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Logs", {}, qualified=True)

    assert material["texture"] == "out/Props/Texture/Logs.tga"
    assert not (tmp_path / "keyed").exists()


def test_a_masked_skin_with_a_noisy_border_is_not_keyed(tmp_path):
    """A fully opaque skin with dark texels is content, not a keyed card. (bus, concrete)"""
    meshes = tmp_path / "out"
    pixels = Image.new("RGBA", (16, 16), (255, 255, 255, 255))
    for x in range(16):
        for y in range(16):
            pixels.putpixel((x, y), ((x * 37 + y * 11) % 256, (x * 91) % 256, (y * 53) % 256, 255))
    for x in range(4, 12):
        for y in range(4, 12):
            pixels.putpixel((x, y), (0, 0, 0, 255))
    masked_texture(meshes, "Bus", pixels)

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Bus", {}, qualified=True)

    assert material["alphaMode"] == "MASK"
    assert "colorKey" not in material


def test_a_masked_skin_with_a_hairline_frame_is_not_keyed(tmp_path):
    """One row of border texels in that color is a seam, not a background worth punching out."""
    meshes = tmp_path / "out"
    pixels = Image.new("RGBA", (64, 64), (200, 190, 180, 255))
    for x in range(64):
        pixels.putpixel((x, 0), (0, 0, 0, 255))
        pixels.putpixel((x, 63), (0, 0, 0, 255))
    for y in range(64):
        pixels.putpixel((0, y), (0, 0, 0, 255))
        pixels.putpixel((63, y), (0, 0, 0, 255))
    masked_texture(meshes, "Sign", pixels)

    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Sign", {}, qualified=True)

    assert "colorKey" not in material


def test_source_flags_keep_specular_alpha_opaque(tmp_path):
    meshes = tmp_path / "out"
    texture = meshes / "Props/Metal/Paint.tga"
    texture.parent.mkdir(parents=True)
    image = Image.new("RGBA", (2, 1), (100, 100, 100, 255))
    image.putpixel((0, 0), (100, 100, 100, 0))
    image.save(texture)
    texture.with_suffix(".props.txt").write_text("bMasked = false\nbAlphaTexture = false\nbTwoSided = false\n")
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Metal.Paint", {}, qualified=True)
    assert material["alphaMode"] == "OPAQUE"
    assert material["doubleSided"] is False


def test_native_texture_flags_distinguish_alpha_blend_from_cutout(tmp_path):
    meshes = tmp_path / "out"
    texture = meshes / "Props/Metal/Paint.tga"
    texture.parent.mkdir(parents=True)
    Image.new("RGBA", (2, 1)).save(texture)
    audit = tmp_path / "native-materials.log"
    audit.write_text("TEXTURE Props.Metal.Paint False True True\n")
    material = kf1.static_material(kf1.material_index(meshes), meshes, "props.metal.paint", {}, qualified=True)
    assert material["alphaMode"] == "BLEND"
    assert material["doubleSided"] is True
    assert material["depthWrite"] == "Off"
    assert "alphaCutoff" not in material


@pytest.mark.parametrize(
    ("blend", "alpha_test", "mode", "cutoff"),
    [
        ("FB_Overwrite", "true", "MASK", 128),
        ("FB_AlphaBlend", "true", "BLEND", 128),
        ("FB_Modulate", "false", "MODULATE", 0),
    ],
)
def test_nested_properties_supply_blend_cutoff_opacity_and_emission(tmp_path, blend, alpha_test, mode, cutoff):
    meshes = tmp_path / "out"
    group = meshes / "Props/Metal"
    group.mkdir(parents=True)
    for name in ("Paint", "Coverage", "Glow"):
        Image.new("RGBA", (2, 1)).save(group / f"{name}.tga")
    (group / "Glass.props.txt").write_text(
        f"FrameBufferBlending = {blend} (0)\nAlphaTest = {alpha_test}\n"
        "AlphaRef = 128\nZWrite = false\nTwoSided = true\nMaterial = Shader'Metal.Base'\n"
    )
    (group / "Base.props.txt").write_text(
        "Diffuse = Texture'Metal.Paint'\nOpacity = Texture'Metal.Coverage'\n"
        "SelfIllumination = Texture'Metal.Glow'\nOutputBlending = OB_Normal (0)\nTwoSided = false\n"
    )
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Metal.Glass", {}, qualified=True)
    assert material["texture"] == "out/Props/Metal/Paint.tga"
    assert material["opacityTexture"] == "out/Props/Metal/Coverage.tga"
    assert material["emissionTexture"] == "out/Props/Metal/Glow.tga"
    assert material["alphaMode"] == mode
    assert material.get("alphaCutoff", 0) == pytest.approx(cutoff / 255)
    assert material["doubleSided"] is True
    assert material["depthWrite"] == "Off"


def test_material_graph_uses_fallback_after_cycle_or_missing_input(tmp_path):
    meshes = tmp_path / "out"
    group = meshes / "Props/Metal"
    group.mkdir(parents=True)
    (group / "A.props.txt").write_text("Diffuse = Shader'Metal.B'\nFallbackMaterial = Texture'Metal.Paint'\n")
    (group / "B.props.txt").write_text("Material = Shader'Metal.A'\nFallbackMaterial = Texture'Metal.Missing'\n")
    Image.new("RGB", (1, 1)).save(group / "Paint.tga")
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Metal.A", {}, qualified=True)
    assert material["texture"] == "out/Props/Metal/Paint.tga"
    (group / "Paint.tga").unlink()
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Metal.A", {}, qualified=True)
    assert "texture" not in material
    assert material["baseColor"] == [0.3, 0.3, 0.3, 1]


def test_missing_separate_opacity_does_not_use_diffuse_alpha(tmp_path):
    meshes = tmp_path / "out"
    group = meshes / "Props/Metal"
    group.mkdir(parents=True)
    (group / "Paint.props.txt").write_text(
        "Diffuse = Texture'Metal.Base'\nOpacity = Texture'Metal.Missing'\nOutputBlending = OB_Normal (0)\n"
    )
    image = Image.new("RGBA", (2, 1), (20, 40, 60, 255))
    image.putpixel((0, 0), (20, 40, 60, 0))
    image.save(group / "Base.tga")
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Metal.Paint", {}, qualified=True)
    assert material["texture"] == "out/Props/Metal/Base.tga"
    assert material["alphaMode"] == "OPAQUE"
    assert "opacityTexture" not in material


def test_pan_keeps_frequency_phase_and_amplitude_separate(tmp_path):
    meshes = tmp_path / "out"
    group = meshes / "Props/Water"
    group.mkdir(parents=True)
    (group / "Moving.props.txt").write_text(
        "Material = Texture'Water.Base'\n"
        "UOscillationType = OT_Pan (0)\nUOscillationRate = 0.10\n"
        "UOscillationPhase = 0.25\nUOscillationAmplitude = 0.01\n"
        "VOscillationType = OT_Pan (0)\nVOscillationRate = 0.20\n"
        "VOscillationPhase = 0.50\nVOscillationAmplitude = 0.02\n"
    )
    Image.new("RGB", (1, 1)).save(group / "Base.tga")
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Water.Moving", {}, qualified=True)
    assert material["uvPan"] == [0.1, 0.2, 0.25, 0.5, 0.01, -0.02]


def test_explicit_skin_does_not_borrow_a_same_named_texture_from_another_package(tmp_path):
    texture = tmp_path / "out/Other/Texture/Floor.tga"
    texture.parent.mkdir(parents=True)
    Image.new("RGB", (1, 1)).save(texture)
    meshes = tmp_path / "out"
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Missing.Room.Floor", {}, qualified=True)
    assert "texture" not in material
    assert material["baseColor"] == [0.3, 0.3, 0.3, 1]


def test_source_slots_and_actor_skins_keep_materials_scoped(tmp_path):
    meshes = tmp_path / "out"
    write_unit_triangle(meshes, "Props", "Crate")
    path = kf1.mesh_path(meshes, "Props.Crate")
    gltf = json.loads(path.read_text())
    gltf["materials"] = [
        {"name": "Grain", "extras": {"ue2Material": "Red.Wood.Grain"}},
        {"name": "dummy_material_1", "extras": {"ue2Material": None}},
    ]
    primitives = gltf["meshes"][0]["primitives"]
    primitives.append(dict(primitives[0], material=1))
    path.write_text(json.dumps(gltf))
    references = ("Red.Wood.Grain", "Blue.Wood.Grain")
    for package in ("Red", "Blue"):
        texture = meshes / package / "Wood" / "Grain.tga"
        texture.parent.mkdir(parents=True)
        Image.new("RGB", (1, 1)).save(texture)
    # A same-named diffuse outside the authored group must not win.
    other = meshes / "Blue" / "Other" / "Grain.tga"
    other.parent.mkdir()
    Image.new("RGB", (1, 1)).save(other)
    actors = [vehicle_actor(name, "Props.Crate") for name in ("Default", "Red", "Blue", "BlueAgain")]
    for actor, reference in zip(actors[1:], (*references, references[1]), strict=True):
        actor["skins"] = {0: reference}
    heights = [[32768] * 2 for _ in range(2)]
    mesh = kf1.unpack_map(
        meshes,
        actors,
        heights,
        kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE),
        layers=terrain_layer_fixture(meshes),
    )
    assert all("texture" not in mesh["materials"][actor["primitives"][1]["material"]] for actor in mesh["meshes"][1:])
    assert [mesh["materials"][actor["primitives"][0]["material"]]["texture"] for actor in mesh["meshes"][1:]] == [
        "out/Red/Wood/Grain.tga",
        "out/Red/Wood/Grain.tga",
        "out/Blue/Wood/Grain.tga",
        "out/Blue/Wood/Grain.tga",
    ]
    assert {
        (row["slot"], row["source"], row["status"]): row["count"] for row in mesh["staticMaterialSlots"]
    } == {
        (1, None, "empty"): 4,
        (0, references[0], "textured"): 2,
        (0, references[1], "textured"): 2,
    }


def test_qualified_source_follows_a_cross_package_diffuse_chain(tmp_path):
    meshes = tmp_path / "out"
    shader = meshes / "Props" / "Shader" / "Paint.mat"
    shader.parent.mkdir(parents=True)
    shader.write_text("Diffuse=Coat\nDiffuseSource=Paints.Outdoors.Coat\n")
    texture = meshes / "Paints" / "Outdoors" / "Coat.tga"
    texture.parent.mkdir(parents=True)
    Image.new("RGB", (1, 1)).save(texture)
    material = kf1.static_material(kf1.material_index(meshes), meshes, "Props.Paint", {}, qualified=True)
    assert material["texture"] == "out/Paints/Outdoors/Coat.tga"


SAMPLE = """Begin Map
Begin Actor Class=StaticMeshActor Name=StaticMeshActor589
    StaticMesh=StaticMesh'KillingFloorStatics.ArmyTruck'
    Tag="StaticMeshActor"
    Location=(X=6004.5,Y=2746.25,Z=1.000000)
    Rotation=(Yaw=-19456)
    DrawScale3D=(X=0.900000,Y=0.900000,Z=0.900000)
    Skins(0)=Texture'KF-MountainPass.GUP-MountainSky'
End Actor
Begin Actor Class=PlayerStart Name=PlayerStart0
    Location=(X=1208.5,Y=-1708.5,Z=974.5)
    Rotation=(Pitch=16,Yaw=8192,Roll=-32)
End Actor
Begin Actor Class=ShopVolume Name=ShopVolume1
    Location=(X=-1336.000000,Y=-3432.000000,Z=192.000000)
    Begin Brush Name=Model131
       Begin PolyList
          Begin Polygon Link=0
             Location=(X=9,Y=9,Z=9)
             Vertex   -00128.000000,-00120.000000,-00128.000000
          End Polygon
       End PolyList
    End Brush
End Actor
Begin Actor Class=PathNode Name=PathNode3
    Location=(X=1,Y=2,Z=3)
End Actor
Begin Actor Class=KFRandomItemSpawn Name=KFRandomItemSpawn1
End Actor
End Map
"""


def bmp(rows):
    height, width = len(rows), len(rows[0])
    pixels = b"".join(struct.pack(f"<{width}H", *row) for row in reversed(rows))
    info = struct.pack("<IiiHHIIiiII", 40, width, height, 1, 16, 0, len(pixels), 0, 0, 0, 0)
    return b"BM" + struct.pack("<IHHI", 54 + len(pixels), 0, 0, 54) + info + pixels


def test_parse_actors_reads_the_requested_classes_with_their_transforms():
    actors = kf1.parse_actors(SAMPLE)
    assert [actor["class"] for actor in actors] == ["StaticMeshActor", "PlayerStart", "ShopVolume", "KFRandomItemSpawn"]
    truck = actors[0]
    assert truck["name"] == "StaticMeshActor589"
    assert truck["mesh"] == "KillingFloorStatics.ArmyTruck"
    assert truck["location"] == (6004.5, 2746.25, 1.0)
    assert truck["rotation"] == (0, -19456, 0)
    assert truck["scale"] == (0.9, 0.9, 0.9)


def test_parse_actors_defaults_missing_properties_and_ignores_brush_internals():
    start, shop, spawn = kf1.parse_actors(SAMPLE)[1:]
    assert start["rotation"] == (16, 8192, -32)
    assert start["scale"] == (1, 1, 1)
    assert start["mesh"] is None
    assert shop["location"] == (-1336.0, -3432.0, 192.0)
    assert spawn["location"] == (0, 0, 0)


def test_parse_actors_filters_by_class():
    assert [a["name"] for a in kf1.parse_actors(SAMPLE, classes={"PlayerStart"})] == ["PlayerStart0"]


def test_world_point_keeps_handedness_and_puts_unreal_up_on_y():
    origin, scale = (10, 20, 30), 0.5
    assert kf1.world_point((10, 20, 30), origin, scale) == [0, 0, 0]
    assert kf1.world_point((12, 20, 30), origin, scale) == [0, 0, 1]
    assert kf1.world_point((10, 24, 30), origin, scale) == [2, 0, 0]
    assert kf1.world_point((10, 20, 36), origin, scale) == [0, 3, 0]
    x, y, z = ([c for c in kf1.world_point(point, (0, 0, 0), 1)] for point in ((1, 0, 0), (0, 1, 0), (0, 0, 1)))
    cross = [x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]]
    assert cross == z


def test_rotation_matrix_turns_in_65536ths_and_applies_yaw_after_pitch_after_roll():
    def turn(angles, vector):
        matrix = kf1.rotation_matrix(*angles)
        return [round(sum(row[i] * vector[i] for i in range(3)), 6) for row in matrix]

    assert turn((0, 16384, 0), (1, 0, 0)) == [0, 1, 0]
    assert turn((16384, 0, 0), (1, 0, 0)) == [0, 0, 1]
    assert turn((0, 0, 16384), (0, 1, 0)) == [0, 0, -1]
    assert turn((0, 0, 0), (1, 2, 3)) == [1, 2, 3]
    assert turn((16384, 16384, 0), (1, 0, 0)) == [0, 0, 1]
    assert turn((0, 32768, 0), (1, 0, 0)) == [-1, 0, 0]


def test_mesh_point_undoes_the_umodel_export_then_scales_rotates_and_translates():
    assert kf1.mesh_point((1, 2, 3), (0, 0, 0), (1, 1, 1), (0, 0, 0)) == pytest.approx((100, 300, 200))
    placed = kf1.mesh_point((1, 2, 3), (0, 16384, 0), (2, 1, 0.5), (10, 20, 30))
    assert placed == pytest.approx((10 - 300, 20 + 200, 30 + 100))


def test_read_heightmap_returns_rows_top_first_from_the_bottom_up_bmp():
    rows = [[1, 2, 3], [40000, 5, 6]]
    assert kf1.read_heightmap(bmp(rows)) == rows


def test_read_heightmap_rejects_other_formats():
    with pytest.raises(ValueError, match="16-bit"):
        kf1.read_heightmap(b"BM" + bytes(24) + struct.pack("<HH", 1, 8) + bytes(100))


def test_terrain_height_is_a_quarter_world_unit_per_value_step_around_flat_ground():
    assert kf1.terrain_height(32768) == 0
    assert kf1.terrain_height(32768 + 256) == 64
    assert kf1.terrain_height(32768 - 512) == -128


def test_terrain_points_center_the_grid_on_the_origin_at_64_units_per_sample():
    heights = [[32768] * 4 for _ in range(4)]
    heights[2][1] = 32768 + 256
    points = kf1.terrain_points(heights)
    assert points[0][0] == (-128, -128, 0)
    assert points[2][1] == (-64, 0, 64)
    assert points[3][3] == (64, 64, 0)


def test_terrain_triangles_cover_each_cell_and_face_up_in_world_space():
    heights = [[32768, 32768 + 256, 32768], [32768, 32768, 32768], [32768, 32768, 32768]]
    triangles = kf1.terrain_triangles(heights, (0, 0, 0), 1)
    assert len(triangles) == 8
    assert all(len(points) == 3 for points, _surface in triangles)
    assert geometry.floor_height(triangles, (-64, 1000, -64)) == pytest.approx(0, abs=1e-6)
    peak = kf1.world_point((0, -64, 64), (0, 0, 0), 1)
    assert geometry.floor_height(triangles, (peak[0], 1000, peak[2])) == pytest.approx(64)
    midway = kf1.world_point((0, -32, 32), (0, 0, 0), 1)
    assert 0 < geometry.floor_height(triangles, (midway[0], 1000, midway[2])) < 64


def test_floor_placement_drops_a_point_on_the_terrain_with_clearance():
    triangles = kf1.terrain_triangles([[32768 + 256] * 3 for _ in range(3)], (0, 0, 0), 0.5)
    placement = kf1.floor_placement(triangles, (0, 0, 100), (0, 0, 0), 0.5, clearance=2)
    assert placement == [0, 34, 0]


def test_floor_placement_refuses_points_with_no_floor_nearby():
    triangles = kf1.terrain_triangles([[32768] * 3 for _ in range(3)], (0, 0, 0), 1)
    with pytest.raises(ValueError, match="No floor"):
        kf1.floor_placement(triangles, (5000, 5000, 0), (0, 0, 0), 1)
    with pytest.raises(ValueError, match="No floor"):
        kf1.floor_placement(triangles, (0, 0, 900), (0, 0, 0), 1, reach=100)


def test_floor_slope_measures_the_tilt_of_the_floor_under_a_point():
    assert geometry.floor_slope(with_surfaces(ground(-4, -4, 4, 4)), (0, 1, 0)) == pytest.approx(0.0)
    assert geometry.floor_slope(with_surfaces(ramp(0, 0, 2, 2, 0.0, 2.0)), (1, 3, 1)) == pytest.approx(45.0)
    assert geometry.floor_slope(with_surfaces(ground(-4, -4, 4, 4)), (100, 0, 100)) is None


def test_floor_slope_measures_the_highest_floor_and_not_a_steeper_one_under_it():
    steep = ramp(-2, -2, 2, 2, -4.0, -2.0)  # 27 degrees
    assert geometry.floor_slope(with_surfaces(ground(-4, -4, 4, 4) + steep), (0.5, 1, 0.5)) == pytest.approx(0.0)
    assert geometry.floor_slope(with_surfaces(steep), (0.5, 1, 0.5)) == pytest.approx(26.57, abs=0.01)


def ground(x0, z0, x1, z1, y=0.0):
    """A horizontal slab top between two corners, wound up in the way the floor queries expect."""
    corners = [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)]
    return [(corners[0], corners[2], corners[1]), (corners[0], corners[3], corners[2])]


def ramp(x0, z0, x1, z1, low, high):
    """A tilted slab top rising from one x edge to the other, so its tilt is atan2(high - low, x1 - x0)."""
    corners = [(x0, low, z0), (x1, high, z0), (x1, high, z1), (x0, low, z1)]
    return [(corners[0], corners[2], corners[1]), (corners[0], corners[3], corners[2])]


def face(x0, z0, x1, z1, low, high):
    """A vertical wall face running from one plan point to another between two heights."""
    a, b, c, d = (x0, low, z0), (x1, low, z1), (x1, high, z1), (x0, high, z0)
    return [(a, b, c), (a, c, d)]


def faces_of(x0, z0, x1, z1, low, high):
    """The four wall faces around a rectangle, on its exact boundary."""
    corners = [(x0, z0), (x1, z0), (x1, z1), (x0, z1)]
    return [triangle for k in range(4) for triangle in face(*corners[k], *corners[(k + 1) % 4], low, high)]


def sealed_room(x0, z0, x1, z1, floor_y=0.0, height=3.0):
    """A room with a floor and walls on all four sides: everything inside is cut off from outside."""
    return ground(x0, z0, x1, z1, floor_y) + faces_of(x0, z0, x1, z1, floor_y, floor_y + height)


def with_surfaces(triangles):
    """The (triangle, surface) pairs the level builder's floor queries take."""
    return [(triangle, None) for triangle in triangles]


def test_walkable_reach_walks_the_whole_open_floor():
    reach = geometry.walkable_reach(ground(-20, -20, 20, 20), (0, 0, 0))
    assert reach.status((18, 0, 18)) == "reachable"
    assert reach.status((-18, 0, -18)) == "reachable"


def test_walkable_reach_does_not_walk_through_a_wall():
    triangles = ground(-20, -20, 20, 20) + sealed_room(-4, -4, 4, 4)
    inside = geometry.walkable_reach(triangles, (0, 0, 0))
    assert inside.status((0, 0, 0)) == "reachable"
    assert inside.status((12, 0, 12)) == "unreachable"
    outside = geometry.walkable_reach(triangles, (12, 0, 12))
    assert outside.status((0, 0, 0)) == "unreachable"
    assert outside.status((12, 0, 12)) == "reachable"


def test_walkable_reach_walks_through_a_doorway():
    corners = [(-4, -4), (4, -4), (4, 4), (-4, 4)]
    walls = [triangle for k in (0, 2, 3) for triangle in face(*corners[k], *corners[(k + 1) % 4], 0.0, 3.0)]
    walls += face(4, 4, 4, 2, 0.0, 3.0) + face(4, -2, 4, -4, 0.0, 3.0)
    triangles = ground(-20, -20, 20, 20) + ground(-4, -4, 4, 4) + walls
    assert geometry.walkable_reach(triangles, (12, 0, 12)).status((0, 0, 0)) == "reachable"


def test_walkable_reach_steps_up_within_the_step_height_only():
    climbed = ground(-20, -20, 20, 20) + ground(-4, -4, 4, 4, geometry.STEP_HEIGHT)
    reach = geometry.walkable_reach(climbed, (12, 0, 12))
    assert reach.status((0, 0, 0), floor=geometry.STEP_HEIGHT) == "reachable"
    wall_high = ground(-20, -20, 20, 20) + ground(-4, -4, 4, 4, geometry.STEP_HEIGHT + 0.1)
    reach = geometry.walkable_reach(wall_high, (12, 0, 12))
    assert reach.status((0, 0, 0), floor=geometry.STEP_HEIGHT + 0.1) == "unreachable"


def test_walkable_reach_steps_down_within_the_drop_height_only():
    height = geometry.DROP_HEIGHT
    plateau = ground(-4, -4, 4, 4, height) + faces_of(-4, -4, 4, 4, 0.0, height)
    reach = geometry.walkable_reach(ground(-20, -20, 20, 20) + plateau, (0, height, 0))
    assert reach.status((0, height, 0), floor=height) == "reachable"
    assert reach.status((12, 0, 12), floor=0.0) == "reachable"
    cliff = geometry.DROP_HEIGHT + 0.1
    sheer = ground(-20, -20, 20, 20) + ground(-4, -4, 4, 4, cliff) + faces_of(-4, -4, 4, 4, 0.0, cliff)
    assert geometry.walkable_reach(sheer, (0, cliff, 0)).status((12, 0, 12), floor=0.0) == "unreachable"


def test_walkable_reach_lets_a_face_overhead_pass():
    """A ceiling or balcony above crouch height is not a wall the player has to walk around."""
    balcony = ground(-4, -4, 4, 4, 6.0) + faces_of(-4, -4, 4, 4, 6.0 - geometry.CROUCH_HEIGHT, 9.0)
    triangles = ground(-20, -20, 20, 20) + balcony
    assert geometry.walkable_reach(triangles, (12, 0, 12)).status((0, 0, 0)) == "reachable"


def test_walkable_reach_does_not_cross_a_corner_between_two_ledges():
    triangles = ground(-4, 0, 0, 4) + ground(0, -4, 4, 0)
    assert geometry.walkable_reach(triangles, (-2, 0, 2)).status((2, 0, -2)) == "unreachable"
    assert geometry.walkable_reach(triangles, (-2, 0, 2)).status((-2, 0, 2)) == "reachable"


def test_walkable_reach_reports_a_point_with_no_floor():
    reach = geometry.walkable_reach(ground(-4, -4, 4, 4), (0, 0, 0))
    assert reach.status((100, 0, 100)) == "no floor"
    assert reach.status((0, 0, 0)) == "reachable"


def test_walkable_reach_seeds_from_the_nearest_floor_when_the_point_is_off_it():
    triangles = ground(-4, -4, 4, 4)
    assert geometry.walkable_reach(triangles, (5.5, 0, 0)).status((0, 0, 0)) == "reachable"


REAL_VENDOR_COORDINATES = kf1.VENDOR_COORDINATES


@pytest.fixture(autouse=True)
def no_vendors_unless_a_test_sets_them(monkeypatch):
    monkeypatch.setattr(kf1, "VENDOR_COORDINATES", ())


def level_actors(*specs):
    return kf1.parse_actors(
        "\n".join(
            f"Begin Actor Class={cls} Name={cls}{i}\n    Location=(X={x},Y={y},Z=10)\n    Rotation=(Yaw={yaw})\nEnd Actor"
            for i, (cls, x, y, yaw) in enumerate(specs)
        ),
        classes=kf1.ACTOR_CLASSES | {"PathNode"},
    )


def level_terrain():
    return kf1.terrain_triangles([[32768] * 8 for _ in range(8)], kf1.ORIGIN, kf1.SCALE)


def wide_terrain():
    return kf1.terrain_triangles([[32768] * 32 for _ in range(32)], kf1.ORIGIN, kf1.SCALE)


def export_point(spot):
    """A Megabonk position back in the Unreal coordinates the level export stores."""
    x, y, z = spot
    return (z / kf1.SCALE, x / kf1.SCALE, y / kf1.SCALE)


def anchored_actors(*specs):
    """Like level_actors, with every position given where the player would stand in Megabonk units."""
    return kf1.parse_actors(
        "\n".join(
            f"Begin Actor Class={cls} Name={cls}{i}\n    Location=(X={p[0]},Y={p[1]},Z={p[2]})\n    Rotation=(Yaw={yaw})\nEnd Actor"
            for i, (cls, spot, yaw) in enumerate(specs)
            for p in [export_point(spot)]
        ),
        classes=kf1.ACTOR_CLASSES | {"PathNode"},
    )


def test_make_level_anchors_spawn_boss_shrines_chests_and_powerups_on_the_floor():
    actors = level_actors(
        ("PlayerStart", 0, 0, 16384),
        ("ZombieVolume", 64, 0, 0),
        ("ZombieVolume", -192, 0, 0),
        ("ShopVolume", 128, 0, 0),
        ("KFRandomItemSpawn", -640, 0, 0),
        ("KFRandomItemSpawn", 0, 640, 0),
        ("KFAmmoPickup", 0, -128, 0),
    )
    level = kf1.make_level(wide_terrain(), actors)
    assert level["spawn"]["position"][1] == pytest.approx(2, abs=0.01)
    assert level["spawn"]["rotation"] == [0, 90, 0]
    assert level["bossSpawner"]["position"][2] == pytest.approx(kf1.SCALE * -192, abs=0.01)
    assert level["bossSpawner"]["position"][1] == pytest.approx(0, abs=0.01)
    assert len(level["shrineSpots"]) == 1
    assert len(level["powerupSpots"]) == 1
    assert all(spot[1] == pytest.approx(0, abs=0.01) for spot in level["shrineSpots"] + level["powerupSpots"])
    chests = [json.loads(edit["payload"]) for edit in level["edits"][1:]]
    assert [chest["catalogId"] for chest in chests] == ["interactable/chest"] * 2
    assert all(chest["position"]["y"] == pytest.approx(0.5, abs=0.01) for chest in chests)
    assert level["killFloorY"] < 0


def test_make_level_only_emits_fields_the_runtime_already_reads():
    level = kf1.make_level(level_terrain(), level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0)))
    assert set(level) <= kf1.LEVEL_FIELDS
    assert json.loads(json.dumps(level)) == level
    assert level["schemaVersion"] == 4
    assert level["baseline"] == "none"
    assert {"grid", "spawn", "bossSpawner"} <= set(level)
    assert {"pitRecoveryDamage", "pitRecoveryInland"} <= kf1.LEVEL_FIELDS


def test_make_level_returns_pit_falls_rather_than_killing_them():
    """The health penalty matches the Conker Colors level, which is the only other level that recovers."""
    level = kf1.make_level(level_terrain(), level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0)))
    assert level["pitRecoveryDamage"] == 15
    assert level["pitRecoveryInland"] is True
    assert level["killFloorY"] < -34


def test_shrine_spots_include_grounded_path_nodes_beyond_the_maximum_shrine_count():
    actors = level_actors(
        ("PlayerStart", 0, 0, 0),
        ("ZombieVolume", 64, 0, 0),
        ("ShopVolume", -64, 0, 0),
        ("PathNode", 8000, 0, 0),
        *(("PathNode", x, y, 0) for x in range(-192, 193, 32) for y in (-128, 128)),
    )
    level = kf1.make_level(level_terrain(), actors)
    spots = level["shrineSpots"]
    assert len({tuple(spot) for spot in spots}) == level["extraShrinesMax"] + len(level["guaranteedShrineKinds"]) + 1
    assert all(y == 0 for _, y, _ in spots)


def test_make_level_skips_and_reports_anchors_with_no_terrain_floor():
    actors = level_actors(
        ("PlayerStart", 0, 0, 0),
        ("ZombieVolume", 64, 0, 0),
        ("ShopVolume", 100000, 0, 0),
        ("KFRandomItemSpawn", 0, 100000, 0),
        ("KFAmmoPickup", -100000, 0, 0),
    )
    skipped = []
    level = kf1.make_level(level_terrain(), actors, skipped)
    assert sorted(item.split()[0] for item in skipped) == ["KFAmmoPickup", "KFRandomItemSpawn", "ShopVolume"]
    assert level["shrineSpots"] == level["powerupSpots"] == []
    assert level["edits"] == [kf1.bundle_placement_edit()]


def terrain_grid(surface_at):
    """A heightmap whose terrain surface, in Megabonk units, follows surface_at(x, z)."""
    size, half = 27, 13
    step = kf1.SAMPLE_UNITS

    def value(x, z):
        return int(round(kf1.FLAT_HEIGHT + surface_at(x, z) / kf1.SCALE * 256 / step))

    return [
        [value(kf1.SCALE * (row - half) * step, kf1.SCALE * (column - half) * step) for column in range(size)]
        for row in range(size)
    ]


def test_make_level_drops_anchor_spots_buried_under_the_terrain():
    triangles = ground(-30, -30, 30, 30)
    heights = terrain_grid(lambda x, z: 3.0 if z < 2.0 else -1.0)
    actors = anchored_actors(
        ("PlayerStart", (0, 0, 4), 0),
        ("ZombieVolume", (10, 0, 4), 0),
        ("ShopVolume", (6, 0, 4), 0),
        ("ShopVolume", (-6, 0, -4), 0),
        ("KFRandomItemSpawn", (-6, 0, -4), 0),
    )
    skipped = []
    level = kf1.make_level(with_surfaces(triangles), actors, skipped, heights=heights)
    assert [round(spot[0]) for spot in level["shrineSpots"]] == [6]
    assert level["powerupSpots"] == []
    buried = [item for item in skipped if "buried under the terrain" in item]
    assert sorted(item.split()[0] for item in buried) == ["KFRandomItemSpawn", "ShopVolume"]


def test_make_level_reports_a_spawn_buried_under_the_terrain():
    triangles = ground(-30, -30, 30, 30)
    actors = anchored_actors(("PlayerStart", (0, 0, 0), 0), ("ZombieVolume", (10, 0, 0), 0))
    skipped = []
    level = kf1.make_level(with_surfaces(triangles), actors, skipped, heights=terrain_grid(lambda x, z: 3.0))
    assert [round(n) for n in level["spawn"]["position"][::2]] == [0, 0]
    assert any(item.startswith("PlayerStart") and "buried under the terrain" in item for item in skipped)


def test_make_level_drops_anchor_spots_the_player_cannot_walk_to():
    triangles = ground(-30, -30, 30, 30) + sealed_room(-8, -6, -4, -2)
    actors = anchored_actors(
        ("PlayerStart", (0, 0, 0), 0),
        ("ZombieVolume", (10, 0, 0), 0),
        ("ShopVolume", (-6, 0, -4), 0),
        ("KFAmmoPickup", (-6, 0, -4), 0),
        ("KFRandomItemSpawn", (-5, 0, -3), 0),
    )
    skipped = []
    level = kf1.make_level(with_surfaces(triangles), actors, skipped)
    assert level["shrineSpots"] == []
    assert level["powerupSpots"] == []
    assert level["edits"] == [kf1.bundle_placement_edit()]
    assert sorted(item.split()[0] for item in skipped) == ["KFAmmoPickup", "KFRandomItemSpawn", "ShopVolume"]
    assert all("unreachable from the player spawn" in item for item in skipped)


def test_make_level_drops_anchor_spots_on_a_face_too_steep_to_stand_on():
    steep = ramp(4, -2, 6, 2, 0.0, 1.4)  # 35 degrees: the player slides off it
    gentle = ramp(-6, -2, -4, 2, 0.0, 0.6)  # 17 degrees
    triangles = ground(-30, -30, 30, 30) + steep + gentle
    actors = anchored_actors(
        ("PlayerStart", (0, 0, 0), 0),
        ("ZombieVolume", (10, 0, 0), 0),
        ("ShopVolume", (5, 1.4, 0), 0),
        ("ShopVolume", (-5, 0.6, 0), 0),
        ("KFAmmoPickup", (5, 1.4, 0), 0),
    )
    skipped = []
    level = kf1.make_level(with_surfaces(triangles), actors, skipped)
    assert [round(spot[0]) for spot in level["shrineSpots"]] == [-5]
    assert level["powerupSpots"] == []
    assert sorted(item.split()[0] for item in skipped) == ["KFAmmoPickup", "ShopVolume"]
    assert all("too steep to stand on" in item for item in skipped)


def test_make_level_fills_shrines_from_reachable_path_nodes_when_a_shop_is_sealed():
    triangles = ground(-30, -30, 30, 30) + sealed_room(-8, -6, -4, -2)
    actors = anchored_actors(
        ("PlayerStart", (0, 0, 0), 0),
        ("ZombieVolume", (10, 0, 0), 0),
        ("ShopVolume", (-6, 0, -4), 0),
        ("PathNode", (-6, 0, -4), 0),
        *(("PathNode", (x, 0, 12), 0) for x in range(-24, 25, 4)),
    )
    skipped = []
    level = kf1.make_level(with_surfaces(triangles), actors, skipped)
    assert level["shrineSpots"]
    assert all(tuple(spot) in {(float(x), 0.0, 12.0) for x in range(-24, 25, 4)} for spot in level["shrineSpots"])
    assert any(item.startswith("ShopVolume") and "unreachable" in item for item in skipped)


def test_make_level_picks_the_farthest_reachable_boss_volume():
    triangles = ground(-30, -30, 30, 30) + sealed_room(-14, -2, -10, 2)
    actors = anchored_actors(
        ("PlayerStart", (0, 0, 0), 0),
        ("ZombieVolume", (-12, 0, 0), 0),
        ("ZombieVolume", (8, 0, 0), 0),
    )
    skipped = []
    level = kf1.make_level(with_surfaces(triangles), actors, skipped)
    assert level["bossSpawner"]["position"][0] == pytest.approx(8.0)
    assert len([item for item in skipped if item.startswith("ZombieVolume") and "unreachable" in item]) == 1


def test_make_level_keeps_a_boss_volume_when_none_of_them_is_reachable():
    triangles = ground(-30, -30, 30, 30) + sealed_room(-14, -2, -10, 2) + sealed_room(6, -2, 10, 2)
    actors = anchored_actors(
        ("PlayerStart", (0, 0, 0), 0),
        ("ZombieVolume", (-12, 0, 0), 0),
        ("ZombieVolume", (8, 0, 0), 0),
    )
    skipped = []
    level = kf1.make_level(with_surfaces(triangles), actors, skipped)
    assert abs(level["bossSpawner"]["position"][0]) == pytest.approx(12.0)
    assert any("no boss volume is reachable" in item for item in skipped)


def test_make_level_picks_the_farthest_boss_volume_that_has_a_floor():
    actors = level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", -192, 0, 0), ("ZombieVolume", 100000, 0, 0))
    boss = kf1.make_level(level_terrain(), actors)["bossSpawner"]["position"]
    assert boss[2] == pytest.approx(kf1.SCALE * -192, abs=0.01)


def test_make_level_refuses_a_spawn_with_no_floor():
    actors = level_actors(("PlayerStart", 100000, 0, 0), ("ZombieVolume", 64, 0, 0))
    with pytest.raises(ValueError, match="No floor"):
        kf1.make_level(level_terrain(), actors)


@pytest.mark.parametrize("missing", ["PlayerStart", "ZombieVolume"])
def test_make_level_needs_a_spawn_and_a_boss_volume(missing):
    actors = [a for a in level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0)) if a["class"] != missing]
    with pytest.raises(ValueError, match=missing):
        kf1.make_level(level_terrain(), actors)


RECORDED_FALLS = {
    "west": ((-222, -11, 0), (-249.47, -43.62, 6.81)),
    "east": ((151, 1, 0), (210.02, -48.81, 14.2)),
    "negative z": ((0, 1, -220), (0, -30.18, -246.16)),
    "positive z": ((0, 51, 200), (-17.58, -46.33, 251.67)),
    "missing wall": ((-111, 38, 250), (-123.91, -22.91, 300.33)),
    "former invisible floor": ((4, 1, -220), (4.77, -26.31, -251.24)),
}

BRIDGE_SIDE_STAND = (101.106, 17.326, 226.056)


CELL = geometry.CELL_SIZE
BODY = 0.5  # the player's capsule radius, so a box only stops him if it covers the space his body takes


def wall_covers(wall, x, z, inset=0.0):
    """Whether a boundary box covers a plan point, given the yaw the perimeter emits."""
    centre, size = wall["center"], wall["size"]
    dx, dz = x - centre[0], z - centre[2]
    if wall["yaw"]:
        yaw = math.radians(-wall["yaw"])
        dx, dz = dx * math.cos(yaw) - dz * math.sin(yaw), dx * math.sin(yaw) + dz * math.cos(yaw)
    return abs(dx) < size[0] / 2 - inset and abs(dz) < size[2] / 2 - inset


def wall_blocks(wall, x, z, floor, clearance=0.0):
    """Whether a boundary box fills the space a player standing on that floor would take."""
    return (
        wall_covers(wall, x, z, inset=clearance)
        and wall["center"][1] - wall["size"][1] / 2 < floor + 1.0
        and wall["center"][1] + wall["size"][1] / 2 > floor + 3.0
    )


def walls_by_cell(walls):
    """Boundary boxes bucketed by the cells their footprint reaches, so a check reads a handful."""
    bucketed = {}
    for wall in walls:
        centre, size = wall["center"], wall["size"]
        run, thickness = size[0] / 2, size[2] / 2
        half_x, half_z = (thickness, run) if wall["yaw"] else (run, thickness)
        for i in range(int((centre[0] - half_x) // CELL) - 1, int((centre[0] + half_x) // CELL) + 2):
            for j in range(int((centre[2] - half_z) // CELL) - 1, int((centre[2] + half_z) // CELL) + 2):
                bucketed.setdefault((i, j), []).append(wall)
    return bucketed


def blocking(bucketed, x, z, floor, clearance=0.5):
    """Whether any box near that plan point fills the space a body standing on that floor would take."""
    near = bucketed.get((int(x // CELL), int(z // CELL)), ())
    return any(wall_blocks(wall, x, z, floor, clearance) for wall in near)


def reachable_cells(cells, blocked, seed):
    """The walking cells reachable from a seed, crossing a shared edge only where no box stands on it."""
    reached, frontier = {seed}, [seed]
    while frontier:
        i, j = frontier.pop()
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            other = (i + di, j + dj)
            if other in reached or other not in cells:
                continue
            if (i, j, di, dj) in blocked or (other[0], other[1], -di, -dj) in blocked:
                continue
            reached.add(other)
            frontier.append(other)
    return reached


def start_cell(cells):
    """A walking cell to flood the map from: the one nearest its middle."""
    return min(cells, key=lambda cell: cell[0] ** 2 + cell[1] ** 2)


def assert_fences_the_solid_edge(walls, solid):
    """Every way off the collision's own edge toward the open sky beyond the map has a box across it."""
    bucketed = walls_by_cell(walls)
    open_air = geometry._beyond(solid)
    for (i, j), height in solid.items():
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)):
            other = (i + di, j + dj)
            if other in solid or other not in open_air:
                continue
            x, z = (i + 0.5 + di / 2) * CELL, (j + 0.5 + dj / 2) * CELL
            assert blocking(bucketed, x, z, height - 1.0, clearance=BODY), (i, j, di, dj)


def assert_keeps_the_walking_ground(walls, cells):
    """No box stands where the player walks, and none cuts a cell off from the rest of the map."""
    bucketed = walls_by_cell(walls)
    blocked = set()
    for (i, j), height in cells.items():
        x, z = (i + 0.5) * CELL, (j + 0.5) * CELL
        assert not blocking(bucketed, x, z, height), (i, j)
        for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            other = (i + di, j + dj)
            if other not in cells:
                continue
            step = min(height, cells[other])
            if blocking(bucketed, x + di * CELL / 2, z + dj * CELL / 2, step):
                blocked.add((i, j, di, dj))
    seed = start_cell(cells)
    assert reachable_cells(cells, blocked, seed) == reachable_cells(cells, set(), seed)


def walking_ground(collision):
    """The fine cells the player can stand on and walk, at the slope he walks rather than slides."""
    return geometry.playable_cells(
        [points for points, _surface in collision], geometry.CELL_SIZE, 45.0, None, (), kf1.KILL_FLOOR_Y
    )


def solid_ground(collision):
    """Every fine cell with a floor at all, the steep collar the player slides down included."""
    return geometry.playable_cells(
        [points for points, _surface in collision], geometry.CELL_SIZE, 90.0, None, (), kf1.KILL_FLOOR_Y
    )


def border_collision():
    """The heightmap's triangles as pack collision, with the ground the dark border hides cut away."""
    heights, visible = border_fixture()
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    kept = kf1.walkable_terrain_indices(heights, indices, visible)
    return kf1.collision_triangles({"positions": positions, "indices": kept})


def test_walls_are_the_shared_perimeter_of_the_collision():
    terrain = kf1.terrain_triangles([[32768] * 16 for _ in range(16)], (0, 0, 0), 0.02)
    walls = kf1.walls(terrain)
    assert walls
    assert walls == geometry.perimeter(
        [points for points, _surface in terrain],
        cell=kf1.PERIMETER_CELL,
        kill_floor=kf1.KILL_FLOOR_Y,
        bottom=kf1.KILL_FLOOR_Y,
    )


def test_walls_fence_the_ground_left_inside_the_dark_border():
    """The ring followed the whole heightmap, so a runner walked out through it into the border."""
    collision = border_collision()
    walls = kf1.walls(collision)
    assert walls
    kept = [point for face, _surface in collision for point in face]
    edge = max(max(abs(point[0]), abs(point[2])) for point in kept)
    rim = max(max(abs(wall["center"][0]), abs(wall["center"][2])) for wall in walls)
    assert rim <= edge + 3 * kf1.PERIMETER_CELL
    heightmap = kf1.terrain_triangles(border_fixture()[0], kf1.ORIGIN, kf1.SCALE)
    horizon = max(max(abs(point[0]), abs(point[2])) for face, _surface in heightmap for point in face)
    assert rim < horizon - geometry.CELL_SIZE


def test_walls_reach_from_below_the_kill_floor_to_above_the_highest_ground():
    collision = border_collision()
    walls = kf1.walls(collision)
    assert walls
    tallest = max(point[1] for face, _surface in collision for point in face)
    for wall in walls:
        assert wall["center"][1] - wall["size"][1] / 2 <= kf1.KILL_FLOOR_Y
        assert wall["center"][1] + wall["size"][1] / 2 >= tallest


def test_walls_close_every_way_off_the_collision():
    """The ring has to stand where the player would otherwise slide off the map and fall into the border."""
    collision = border_collision()
    cells = solid_ground(collision)
    assert cells
    assert_fences_the_solid_edge(kf1.walls(collision), cells)


def test_walls_keep_every_walkable_cell_reachable():
    """A box the player cannot pass is only allowed where he was leaving; the map's own routes stay open."""
    collision = border_collision()
    cells = walking_ground(collision)
    assert cells
    assert_keeps_the_walking_ground(kf1.walls(collision), cells)


def test_walls_follow_collision_that_reaches_past_the_terrain():
    """Ground the player can stand on beyond the terrain edge still has to be fenced in."""
    edge = kf1.walls(with_surfaces(ground(-20, -20, 20, 20)))
    assert all(wall["center"][0] < 30 for wall in edge)
    extended = kf1.walls(with_surfaces(ground(-20, -20, 20, 20) + ground(20, -20, 44, 20)))
    assert any(wall["center"][0] > 30 for wall in extended)


def installed_pack():
    """The collision and perimeter prepare wrote for the pack the game loads."""
    if not (kf1.WORK / kf1.MESH_NAME).exists():
        pytest.skip("prepare has not run on this box")
    return json.loads((kf1.WORK / kf1.MESH_NAME).read_text())


def test_the_installed_boundary_stops_every_recorded_fall():
    """Each recorded fall starts on the map and ends in the border, so a wall has to cross the way out."""
    walls = installed_pack()["perimeter"]
    for route, (start, end) in RECORDED_FALLS.items():
        path = [
            (start[0] + (end[0] - start[0]) * step / 400, start[2] + (end[2] - start[2]) * step / 400)
            for step in range(401)
        ]
        assert any(wall_covers(wall, x, z) for wall in walls for x, z in path), route


def test_the_installed_boundary_fences_the_collision_and_keeps_the_walking_ground():
    """The ring the game loads closes the collision's own edge and protects the walking ground it does not replace."""
    mesh = installed_pack()
    collision = kf1.collision_triangles(mesh["collision"])
    assert_fences_the_solid_edge(mesh["perimeter"], solid_ground(collision))
    assert_keeps_the_walking_ground(mesh["perimeter"], walking_ground(collision))
    assert not any(wall_covers(wall, BRIDGE_SIDE_STAND[0], BRIDGE_SIDE_STAND[2]) for wall in mesh["perimeter"])


def test_object_edit_is_shared_with_conker():
    import conker_colors

    assert conker_colors.geometry.object_edit is geometry.object_edit
    edit = geometry.object_edit("interactable/chest", (1, 2, 3), 90)
    assert edit["opType"] == "object.place"
    assert json.loads(edit["payload"]) == {
        "catalogId": "interactable/chest",
        "position": {"x": 1, "y": 2, "z": 3},
        "rotation": {"x": 90, "y": 0, "z": 0},
        "scale": {"x": 1, "y": 1, "z": 1},
    }


def test_mesh_path_names_the_package_and_mesh_and_ignores_the_group(tmp_path):
    assert kf1.mesh_path(tmp_path, "KillingFloorStatics.ArmyTruck") == tmp_path / "KillingFloorStatics/StaticMesh/ArmyTruck.gltf"
    assert kf1.mesh_path(tmp_path, "HemispheresSM.BasicHEM.krasnyi_HEM") == tmp_path / "HemispheresSM/StaticMesh/krasnyi_HEM.gltf"


def test_render_primitive_places_an_umodel_mesh_with_up_facing_world_triangles():
    data = struct.pack("<9f2f2f2f3I", 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0.25, 1, 0, 0, 1, 2)
    gltf = {
        "bufferViews": [{"byteOffset": offset} for offset in (0, 36, 60)],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"},
            {"bufferView": 1, "componentType": 5126, "count": 3, "type": "VEC2"},
            {"bufferView": 2, "componentType": 5125, "count": 3, "type": "SCALAR"},
        ],
    }
    primitive = {"attributes": {"POSITION": 0, "TEXCOORD_0": 1}, "indices": 2}
    result = kf1.render_primitive(gltf, data, primitive, (0, 0, 0), (1, 1, 1), (0, 0, 0), (0, 0, 0), 0.01, material=7)
    assert result["positions"] == pytest.approx([0, 0, 0, 1, 0, 0, 0, 0, 1])
    assert result["indices"] == [0, 2, 1]
    assert result["uv"] == [0, 1, 0, 0.75, 1, 1]
    assert result["rgba"] == []
    assert result["material"] == 7
    a, b, c = (result["positions"][i : i + 3] for i in (0, 6, 3))
    assert (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]) > 0


def test_verify_export_rejects_a_different_level_file(tmp_path, monkeypatch):
    t3d = tmp_path / "KF-MountainPass.t3d"
    t3d.write_bytes(b"fixture")
    monkeypatch.setattr(kf1, "T3D_SHA256", hashlib.sha256(b"fixture").hexdigest())
    kf1.verify_export(t3d)
    t3d.write_bytes(b"wrong")
    with pytest.raises(ValueError, match="KF-MountainPass"):
        kf1.verify_export(t3d)


def test_read_accessor_reads_unsigned_short_indices_that_umodel_writes():
    data = struct.pack("<3H", 0, 2, 65535)
    gltf = {
        "bufferViews": [{"byteOffset": 0}],
        "accessors": [{"bufferView": 0, "componentType": 5123, "count": 3, "type": "SCALAR"}],
    }
    assert geometry.read_accessor(gltf, data, 0) == [(0,), (2,), (65535,)]


def test_boss_spawner_is_regular_size_with_only_the_cylinder_hidden():
    level = kf1.make_level(level_terrain(), level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0)))
    boss = level["bossSpawner"]
    assert "scale" not in boss
    assert boss["hiddenChildren"] == geometry.BOSS_PORTAL_HIDDEN_CHILDREN == ["BottomPiece"]
    assert "bossRedirect" not in level


TERRAIN_LAYERS = {
    0: ("Landscape_T.Soil.earth_1051", "KF-MountainPass.Main_Dirt", 2.0, 2.0),
    1: ("Landscape_T.Grass.grass_2589", "KF-MountainPass.Main_Grass", 2.0, 2.0),
    2: ("KF-MountainPass.GUP-MountainRock", "KF-MountainPass.Main_Rock", 2.0, 2.0),
    3: ("KF-MountainPass.GUP-GravelRocks", "KF-MountainPass.Main_Gravel", 1.5, 1.5),
    4: ("WyreTex.Common.MudGround", "KF-MountainPass.Main_Forest", 2.0, 2.0),
    6: ("KF-MountainPass.GUP-MountainGrass", "KF-MountainPass.Main_DecoGrass", 1.0, 1.0),
    7: ("KF-MountainPass.Main_DecoGrass", "KF-MountainPass.Main_DecoFoliage", 1.0, 1.0),
}
TERRAIN_DECO = {
    0: ("WyreStatics.Forest.WyreMiddleFoliage", "KF-MountainPass.Main_DecoFoliage"),
    1: ("KF-MountainPass.GUP-GrassLOD", "KF-MountainPass.Main_DecoGrass"),
}


def terrain_actor(layers=TERRAIN_LAYERS, deco=TERRAIN_DECO, visibility=None):
    """A TerrainInfo1 actor as UCC batchexport writes it, with only the given numeric slots."""

    def layer(slot, diffuse, mask, uscale, vscale):
        return (
            f"    Layers({slot})=(Texture=Texture'{diffuse}',AlphaMap=Texture'{mask}',"
            f"UScale={uscale:.6f},VScale={vscale:.6f},TerrainMatrix=("
            f"XPlane=(X={1 / (64 * uscale):.6f}),YPlane=(Y={1 / (64 * vscale):.6f}),ZPlane=(Z=4.000000),"
            "WPlane=(W=1.000000,X=0.015625,Y=0.015625,Z=524272.000000)))\n"
        )

    def deco_layer(slot, mesh, density_map):
        return (
            f"    DecoLayers({slot})=(ShowOnTerrain=1,DensityMap=Texture'{density_map}',"
            f"StaticMesh=StaticMesh'{mesh}',ScaleMultiplier=(X=(Min=0.800000,Max=1.000000),"
            "Y=(Min=0.800000,Max=1.000000),Z=(Min=0.500000,Max=1.000000),"
            "FadeoutRadius=(Min=3000.000000,Max=3000.000000),DensityMultiplier=(Min=0.500000,Max=0.750000),"
            "MaxPerQuad=1,AlignToTerrain=1)\n"
        )

    return (
        "Begin Actor Class=TerrainInfo Name=TerrainInfo2\n"
        "    Layers(5)=(Texture=Texture'Bogus.Other',AlphaMap=Texture'Bogus.Hidden',UScale=1.000000,VScale=1.000000,"
        "TerrainMatrix=(XPlane=(X=0.015625),YPlane=(Y=0.015625),ZPlane=(Z=4.000000),"
        "WPlane=(W=1.000000,X=0.031250,Y=0.031250,Z=524272.000000)))\nEnd Actor\n"
        "Begin Actor Class=TerrainInfo Name=TerrainInfo1\n"
        "    TerrainMap=Texture'KF-MountainPass.Terrain_Main'\n"
        + "".join(layer(slot, *layers[slot]) for slot in sorted(layers))
        + "".join(deco_layer(slot, *deco[slot]) for slot in sorted(deco))
        + "    DecoLayerOffset=-4.000000\n"
        + "".join(f"    QuadVisibilityBitmap({index})={word}\n" for index, word in sorted((visibility or {}).items()))
        + "End Actor\n"
    )


def write_tga(meshes, reference, image, folder=None):
    package, *parts = reference.split(".")
    path = meshes / package / (folder or parts[0] if len(parts) == 2 else "Texture") / f"{parts[-1]}.tga"
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path)
    return path


def write_mesh(meshes, reference, folder=None):
    package, *parts = reference.split(".")
    path = meshes / package / (folder or parts[0] if len(parts) == 2 else "StaticMesh") / f"{parts[-1]}.gltf"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("{}")
    return path


def alpha_mask(size=8):
    """A umodel-exported mask: flat gray color with the layer weight in the alpha channel."""
    image = Image.new("RGBA", (size, size))
    image.putdata([(127, 127, 127, round(255 * i / (size * size - 1))) for i in range(size * size)])
    return image


def export_terrain(meshes, layers=TERRAIN_LAYERS, deco=TERRAIN_DECO, texture_folder=None, skip=()):
    """Write umodel's exported files for every reference the terrain names, textures in the given folder."""
    for _, (diffuse, mask, _, _) in layers.items():
        for reference in (diffuse, mask):
            if reference not in skip:
                write_tga(
                    meshes,
                    reference,
                    alpha_mask() if "Main_" in reference else Image.new("RGB", (16, 16)),
                    texture_folder,
                )
    for _, (mesh, density_map) in deco.items():
        if mesh not in skip:
            write_mesh(meshes, mesh)
        if density_map not in skip and density_map not in {layer[1] for layer in layers.values()}:
            write_tga(meshes, density_map, alpha_mask(), texture_folder)


def test_terrain_layers_keep_numeric_slots_and_uv_settings():
    terrain = kf1.parse_terrain_layers(terrain_actor())
    assert sorted(terrain["layers"]) == [0, 1, 2, 3, 4, 6, 7]
    assert terrain["heightmap"] == "KF-MountainPass.Terrain_Main"
    assert terrain["deco_offset"] == pytest.approx(-4.0)
    gravel = terrain["layers"][3]
    assert gravel["diffuse"] == "KF-MountainPass.GUP-GravelRocks"
    assert gravel["mask"] == "KF-MountainPass.Main_Gravel"
    assert (gravel["uscale"], gravel["vscale"]) == (1.5, 1.5)
    assert gravel["matrix"]["u"] == pytest.approx(1 / 96, rel=1e-4)
    assert gravel["matrix"]["v"] == pytest.approx(1 / 96, rel=1e-4)
    foliage = terrain["deco_layers"][0]
    assert foliage["mesh"] == "WyreStatics.Forest.WyreMiddleFoliage"
    assert foliage["density_map"] == "KF-MountainPass.Main_DecoFoliage"
    assert foliage["align_to_terrain"] is True
    assert foliage["density"] == pytest.approx((0.5, 0.75))
    assert foliage["scale"]["z"] == pytest.approx((0.5, 1.0))


def test_terrain_layers_come_only_from_terrain_info1(tmp_path):
    layers = {slot: TERRAIN_LAYERS[slot] for slot in (0, 7)}
    terrain = kf1.parse_terrain_layers(terrain_actor(layers=layers, deco={}))
    assert sorted(terrain["layers"]) == [0, 7]


def test_terrain_inventory_keeps_same_named_objects_apart(tmp_path):
    meshes = tmp_path / "out"
    layers = {
        0: ("Landscape_T.Soil.rock", "Landscape_T.Common.MudGround", 2.0, 2.0),
        1: ("Landscape_T.Grass.rock", "WyreTex.Common.MudGround", 2.0, 2.0),
    }
    export_terrain(meshes, layers=layers, deco={})
    rows = kf1.terrain_inventory(meshes, terrain_actor(layers=layers, deco={}))["layers"]
    assert [row["diffuse"]["file"] for row in rows] == ["Landscape_T/Soil/rock.tga", "Landscape_T/Grass/rock.tga"]
    assert [row["mask"]["file"] for row in rows] == ["Landscape_T/Common/MudGround.tga", "WyreTex/Common/MudGround.tga"]


def test_terrain_inventory_falls_back_to_umodel_class_folders(tmp_path):
    meshes = tmp_path / "out"
    export_terrain(meshes, texture_folder="Texture")
    rows = kf1.terrain_inventory(meshes, terrain_actor())["layers"]
    assert rows[0]["diffuse"]["file"] == "Landscape_T/Texture/earth_1051.tga"
    assert rows[0]["deco_layers"] == []


@pytest.mark.parametrize("missing", ["Landscape_T.Soil.earth_1051", "KF-MountainPass.GUP-GrassLOD"])
def test_terrain_inventory_names_the_missing_qualified_object(tmp_path, missing):
    meshes = tmp_path / "out"
    export_terrain(meshes, skip=(missing,))
    with pytest.raises(ValueError, match=re.escape(missing)):
        kf1.terrain_inventory(meshes, terrain_actor())


def test_terrain_mask_weight_is_the_alpha_channel(tmp_path):
    summary = kf1.mask_summary(write_tga(tmp_path, "KF-MountainPass.Main_Grass", alpha_mask(16)))
    assert summary["channel"] == "alpha"
    assert summary["distinct"] == 256
    assert summary["mean"] == pytest.approx(0.5, abs=0.01)
    assert summary["covered"] == pytest.approx(0.5, abs=0.01)


def test_terrain_mask_channel_falls_back_to_color_and_reports_a_constant_mask(tmp_path):
    image = Image.new("RGBA", (4, 4))
    image.putdata([(i * 17 % 256, 0, 0, 255) for i in range(16)])
    assert kf1.mask_summary(write_tga(tmp_path, "KF-MountainPass.Main_Painted", image))["channel"] == "red"
    flat = Image.new("RGBA", (4, 4), (127, 127, 127, 255))
    assert kf1.mask_summary(write_tga(tmp_path, "KF-MountainPass.Main_Dirt", flat))["channel"] == "constant"


def test_terrain_inventory_reports_a_mask_used_as_a_surface(tmp_path):
    meshes = tmp_path / "out"
    export_terrain(meshes)
    rows = {row["slot"]: row for row in kf1.terrain_inventory(meshes, terrain_actor())["layers"]}
    assert rows[7]["role"] == "mask-as-diffuse"
    assert rows[0]["role"] == rows[6]["role"] == "ground"
    assert rows[6]["deco_layers"] == [1]
    assert rows[7]["deco_layers"] == [0]
    assert rows[0]["deco_layers"] == []
    assert rows[2]["diffuse"]["width"] == 16
    assert rows[2]["mask"]["width"] == 8
    assert rows[3]["units_per_tile"] == pytest.approx([96.0, 96.0])


def layer_spec(slot, mask, uscale, vscale):
    """One terrain layer as parse_terrain_layers reports it, for the weight and UV math."""
    return {
        "slot": slot,
        "diffuse": f"Fixture.Diffuse{slot}",
        "mask": mask,
        "uscale": uscale,
        "vscale": vscale,
        "matrix": {"u": 1 / (64 * uscale), "v": 1 / (64 * vscale)},
    }


def asymmetric_masks(rows, columns):
    """A constant ground layer plus an asymmetric second layer, so a transposed read cannot pass."""
    return {
        0: [[1.0] * columns for _ in range(rows)],
        1: [[(row * columns + column) / (rows * columns - 1) for column in range(columns)] for row in range(rows)],
    }


def test_terrain_layer_weights_follow_mask_rows_and_columns_without_transposing():
    heights = [[32768] * 3 for _ in range(2)]
    layers = {0: layer_spec(0, "KF-MountainPass.Main_Dirt", 2.0, 2.0), 1: layer_spec(1, "Main_Grass", 2.0, 2.0)}
    weights = kf1.terrain_layer_weights(heights, layers, asymmetric_masks(2, 3))
    assert weights[1] == pytest.approx([0.0, 1 / 5, 2 / 5, 3 / 5, 4 / 5, 1.0])
    assert weights[0] == pytest.approx([1.0] * 6)


def test_terrain_layer_weights_keep_the_ground_whole_under_a_partial_layer():
    heights = [[32768] * 2 for _ in range(2)]
    layers = {0: layer_spec(0, "Main_Dirt", 2.0, 2.0), 1: layer_spec(1, "Main_Grass", 2.0, 2.0)}
    masks = {0: [[1.0] * 2 for _ in range(2)], 1: [[0.0, 0.5], [1.0, 0.5]]}
    weights = kf1.terrain_layer_weights(heights, layers, masks)
    assert weights[1] == pytest.approx([0.0, 0.5, 1.0, 0.5])
    assert weights[0] == pytest.approx([1.0] * 4)


def test_terrain_layer_weights_divide_the_surface_between_the_later_slots():
    heights = [[32768] * 2 for _ in range(2)]
    layers = {
        0: layer_spec(0, "Main_Dirt", 2.0, 2.0),
        3: layer_spec(3, "Main_Gravel", 1.5, 1.5),
        6: layer_spec(6, "Main_DecoGrass", 1.0, 1.0),
    }
    masks = {0: [[1.0] * 2 for _ in range(2)], 3: [[1.0, 0.5], [0.0, 0.5]], 6: [[1.0, 0.5], [0.0, 0.0]]}
    weights = kf1.terrain_layer_weights(heights, layers, masks)
    assert weights[6] == pytest.approx([1.0, 0.5, 0.0, 0.0])
    assert weights[3] == pytest.approx([0.0, 0.25, 0.0, 0.5])
    assert weights[0] == pytest.approx([1.0] * 4)


def test_terrain_layer_weights_fill_the_cells_no_later_slot_covers():
    heights = [[32768] * 2 for _ in range(2)]
    layers = {0: layer_spec(0, "Main_Dirt", 2.0, 2.0), 1: layer_spec(1, "Main_Grass", 2.0, 2.0)}
    masks = {0: [[1.0, 1.0], [1.0, 0.0]], 1: [[1.0, 1.0], [1.0, 0.0]]}
    weights = kf1.terrain_layer_weights(heights, layers, masks)
    assert weights[1] == pytest.approx([1.0, 1.0, 1.0, 0.0])
    assert weights[0] == pytest.approx([1.0, 1.0, 1.0, 1.0])


def test_terrain_layer_weights_never_starve_the_ground_under_a_fully_covering_layer():
    """The spawn's plateau of 253 in Main_DecoGrass used to renormalize the base earth down to a vertex color of 8."""
    heights = [[32768] * 2 for _ in range(2)]
    plateau = 253 / 255
    layers = {
        0: layer_spec(0, "Main_Dirt", 2.0, 2.0),
        1: layer_spec(1, "Main_Grass", 2.0, 2.0),
        6: layer_spec(6, "Main_DecoGrass", 1.0, 1.0),
    }
    masks = {0: [[1.0] * 2 for _ in range(2)], 1: [[0.0] * 2 for _ in range(2)], 6: [[plateau] * 2 for _ in range(2)]}
    weights = kf1.terrain_layer_weights(heights, layers, masks)
    assert weights[0] == pytest.approx([1.0] * 4)
    assert weights[6] == pytest.approx([plateau] * 4)
    assert min(kf1.weight_color(value)[0] for value in weights[0]) >= 200


def test_terrain_layer_uv_tiles_the_two_axes_at_the_layer_rates():
    heights = [[32768] * 3 for _ in range(2)]
    layer = layer_spec(3, "Main_Gravel", 2.0, 1.0)
    uv = kf1.terrain_layer_uv(heights, layer)
    assert uv == pytest.approx(
        [
            -64 / 128,
            -64 / 64,
            0.0,
            -64 / 64,
            64 / 128,
            -64 / 64,
            -64 / 128,
            0.0,
            0.0,
            0.0,
            64 / 128,
            0.0,
        ]
    )


def test_terrain_layer_uv_keeps_the_matrices_sign_and_uses_no_fallback():
    heights = [[32768] * 2 for _ in range(2)]
    layer = layer_spec(1, "Main_Grass", 1.0, 1.0)
    layer["matrix"] = {"u": -1 / 64, "v": 1 / 64}
    uv = kf1.terrain_layer_uv(heights, layer)
    assert uv == pytest.approx([64 / 64, -64 / 64, 0.0, -64 / 64, 64 / 64, 0.0, 0.0, 0.0])


def constant_mask(value, size=2):
    """A mask whose weight is the same everywhere, in the channel umodel exports it in."""
    return Image.new("RGBA", (size, size), (127, 127, 127, value))


def test_terrain_masks_put_the_mask_corner_on_the_matching_map_corner(tmp_path):
    heights = [[32768] * 2 for _ in range(2)]
    layers = {0: layer_spec(0, "KF-MountainPass.Main_Dirt", 2.0, 2.0)}
    image = Image.new("RGBA", (2, 2), (127, 127, 127, 0))
    image.putpixel((1, 0), (127, 127, 127, 255))
    write_tga(tmp_path, "KF-MountainPass.Main_Dirt", image)
    (coverage,) = kf1.terrain_masks(tmp_path, heights, layers).values()
    assert coverage == [[0.0, 1.0], [0.0, 0.0]]


def test_terrain_masks_resample_a_mask_that_is_not_the_sample_grid(tmp_path):
    heights = [[32768] * 4 for _ in range(4)]
    layers = {0: layer_spec(0, "KF-MountainPass.Main_Dirt", 2.0, 2.0)}
    write_tga(tmp_path, "KF-MountainPass.Main_Dirt", constant_mask(204))
    (coverage,) = kf1.terrain_masks(tmp_path, heights, layers).values()
    assert flat(coverage) == pytest.approx([204 / 255] * 16)


def test_terrain_masks_name_a_layer_mask_that_is_not_exported(tmp_path):
    layers = {1: layer_spec(1, "KF-MountainPass.Main_Grass", 2.0, 2.0)}
    with pytest.raises(ValueError, match="KF-MountainPass.Main_Grass"):
        kf1.terrain_masks(tmp_path, [[32768] * 2 for _ in range(2)], layers)


def test_paintable_layers_drop_the_layer_whose_diffuse_is_a_mask():
    layers = {
        0: layer_spec(0, "KF-MountainPass.Main_Dirt", 2.0, 2.0),
        6: layer_spec(6, "KF-MountainPass.Main_DecoGrass", 1.0, 1.0),
    }
    layers[7] = {**layer_spec(7, "KF-MountainPass.Main_DecoFoliage", 1.0, 1.0), "diffuse": "KF-MountainPass.Main_DecoGrass"}
    assert sorted(kf1.paintable_layers(layers)) == [0, 6]


def terrain_layer_fixture(meshes, slots=(0, 1), coverages=(255, 128), sizes=(4, 4)):
    """Parsed layers with their masks and diffuses on disk, one constant coverage per slot."""
    layers = {}
    for slot, coverage, size in zip(slots, coverages, sizes):
        layers[slot] = layer_spec(slot, f"KF-MountainPass.Main_L{slot}", 2.0, 2.0)
        write_tga(meshes, layers[slot]["mask"], constant_mask(coverage, size))
        write_tga(meshes, layers[slot]["diffuse"], Image.new("RGB", (16, 16)))
    return layers


def test_terrain_layer_primitives_paint_the_base_opaque_and_the_rest_added(tmp_path):
    meshes = tmp_path / "out"
    heights = [[32768] * 2 for _ in range(2)]
    layers = terrain_layer_fixture(meshes)
    materials = []
    primitives = kf1.terrain_layer_primitives(meshes, heights, layers, materials)
    assert [material["alphaMode"] for material in materials] == ["OPAQUE", "ADD"]
    assert [material["texture"] for material in materials] == [
        "out/Fixture/Texture/Diffuse0.tga",
        "out/Fixture/Texture/Diffuse1.tga",
    ]
    assert all(material["doubleSided"] and material["wrapS"] == 10497 and material["tiled"] for material in materials)
    assert [primitive["material"] for primitive in primitives] == [0, 1]
    assert primitives[0]["rgba"] == [255, 255, 255, 255] * 4
    assert primitives[1]["rgba"] == [128, 128, 128, 255] * 4


def uv_of(primitive):
    """A primitive's UVs keyed by vertex position, so a welded primitive compares to a full one."""
    return {
        tuple(primitive["positions"][3 * k : 3 * k + 3]): tuple(primitive["uv"][2 * k : 2 * k + 2])
        for k in range(len(primitive["positions"]) // 3)
    }


def tiled_vertices(heights, layer):
    """The heightmap's vertices with the UVs the layer's TerrainMatrix gives them."""
    positions, _ = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    uv = kf1.terrain_layer_uv(heights, layer)
    return {
        tuple(round(n, 4) for n in positions[3 * k : 3 * k + 3]): tuple(uv[2 * k : 2 * k + 2]) for k in range(len(positions) // 3)
    }


def test_terrain_layer_primitives_tile_each_layer_at_its_own_rate(tmp_path):
    meshes = tmp_path / "out"
    heights = [[32768] * 3 for _ in range(2)]
    layers = terrain_layer_fixture(meshes, slots=(0, 3), coverages=(255, 255), sizes=(4, 4))
    layers[3]["uscale"] = layers[3]["vscale"] = 1.0
    layers[3]["matrix"] = {"u": 1 / 64, "v": 1 / 64}
    materials = []
    base, painted = kf1.terrain_layer_primitives(meshes, heights, layers, materials)
    assert uv_of(base) == tiled_vertices(heights, layers[0])
    assert uv_of(painted) == tiled_vertices(heights, layers[3])
    assert base["uv"][0] == pytest.approx(-0.5)
    assert painted["uv"][0] == pytest.approx(-1.0)


def test_terrain_layer_primitives_cover_every_triangle_and_drop_the_unreached_ones(tmp_path):
    meshes = tmp_path / "out"
    heights = [[32768] * 5 for _ in range(5)]
    layers = terrain_layer_fixture(meshes, slots=(0, 1), coverages=(255, 0), sizes=(4, 4))
    image = Image.new("RGBA", (5, 5), (127, 127, 127, 0))
    image.putpixel((0, 0), (127, 127, 127, 255))
    write_tga(meshes, layers[1]["mask"], image)
    materials = []
    base, painted = kf1.terrain_layer_primitives(meshes, heights, layers, materials)
    assert len(base["indices"]) == 2 * 4 * 4 * 3
    assert len(painted["indices"]) == 6
    assert len(painted["positions"]) == 12


def test_terrain_layer_primitives_name_a_missing_diffuse(tmp_path):
    meshes = tmp_path / "out"
    layers = {0: layer_spec(0, "KF-MountainPass.Main_Dirt", 2.0, 2.0)}
    write_tga(meshes, layers[0]["mask"], constant_mask(255))
    with pytest.raises(ValueError, match="Fixture.Diffuse0"):
        kf1.terrain_layer_primitives(meshes, [[32768] * 2 for _ in range(2)], layers, [])


def test_quad_visibility_uses_the_heightmap_stride_and_skips_the_last_column():
    assert list(kf1.quad_visibility({0: 0b11000}, 3)) == [0, 0, 0, 1, 0, 0, 0, 0, 0]


def test_quad_visibility_keeps_the_mountain_pass_forest_quad_at_row_76_column_99():
    bit = 76 * 256 + 99
    visible = kf1.quad_visibility({bit // 32: 1 << (bit % 32)}, 255)
    assert kf1.quad_is_visible(visible, 76, 99, 255)
    assert sum(visible) == 1


def test_quad_visibility_reads_bit_zero_as_the_lowest_quad():
    assert [index for index, bit in enumerate(kf1.quad_visibility({0: 0b10000001}, 4)) if bit] == [0, 6]


def test_quad_visibility_treats_absent_words_as_hidden_and_words_past_the_grid_as_absent():
    visible = kf1.quad_visibility({0: -1, 3: 0b11}, 7)
    assert sum(visible) == 28
    assert not any(visible[28:])


def test_quad_visibility_draws_every_quad_when_the_export_omits_the_bitmap():
    assert kf1.quad_visibility({}, 4) is None


def test_parse_terrain_layers_keeps_the_quad_visibility_bitmap():
    assert kf1.parse_terrain_layers(terrain_actor(visibility={0: -1, 3: 0b11}))["quad_words"] == {
        0: 0xFFFFFFFF,
        3: 3,
    }
    assert kf1.parse_terrain_layers(terrain_actor())["quad_words"] == {}


def test_terrain_visible_indices_keep_terrain_mesh_triangles_for_the_marked_quads():
    heights = [[32768] * 4 for _ in range(4)]
    _, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    visible = kf1.quad_visibility({0: 0b0101}, 3)
    assert kf1.terrain_visible_indices(4, indices, visible) == indices[0:6] + indices[12:18]


def test_terrain_layer_primitives_drop_hidden_quads_from_every_layer(tmp_path):
    meshes = tmp_path / "out"
    heights = [[32768] * 3 for _ in range(3)]
    layers = terrain_layer_fixture(meshes, coverages=(255, 255))
    primitives = kf1.terrain_layer_primitives(meshes, heights, layers, [], visible=kf1.quad_visibility({0: 0b0011}, 2))
    assert all(len(primitive["indices"]) == 12 for primitive in primitives)
    assert set(primitives[0]["indices"]) == set(range(6))
    assert len(primitives[1]["positions"]) == 18


def test_terrain_layer_primitives_still_draw_the_base_under_a_layer_that_covers_it(tmp_path):
    """The base is the only opaque surface: a cell the added layers fully cover has to keep its base triangles."""
    meshes = tmp_path / "out"
    heights = [[32768] * 3 for _ in range(3)]
    layers = terrain_layer_fixture(meshes, coverages=(0, 255))
    base, painted = kf1.terrain_layer_primitives(meshes, heights, layers, [], visible=kf1.quad_visibility({0: 0b11011}, 2))
    assert base["rgba"] == [0, 0, 0, 255] * 9
    assert len(base["indices"]) == 4 * 6
    assert len(painted["indices"]) == 4 * 6


def test_unpack_map_hides_terrain_triangles_but_not_their_collision(tmp_path):
    meshes = tmp_path / "out"
    heights = [[32768] * 5 for _ in range(5)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    mesh = kf1.unpack_map(
        meshes,
        [],
        heights,
        terrain,
        layers=terrain_layer_fixture(meshes),
        visible=kf1.quad_visibility({0: 0b1}, 4),
    )
    base, painted = mesh["meshes"][0]["primitives"]
    assert len(base["indices"]) == len(painted["indices"]) == 6
    assert len(mesh["collision"]["indices"]) == 4 * 4 * 6
    assert len(mesh["collision"]["positions"]) == 3 * 5 * 5


def test_decoration_stays_off_hidden_quads():
    heights, layer = flat_heights(3), deco_layer(density=[2.0, 2.0], max_per_quad=4)
    visible = kf1.quad_visibility({0: 0b0001}, 2)
    hidden = kf1.deco_instances(heights, layer, uniform_mask(1.0, 3), 0, visible=visible)
    assert len(hidden) == 2
    assert all(-kf1.SAMPLE_UNITS <= x < 0 and -kf1.SAMPLE_UNITS <= y < 0 for x, y, _ in (i["location"] for i in hidden))
    assert len(kf1.deco_instances(heights, layer, uniform_mask(1.0, 3), 0)) == 8


def terrain_baseline(heights):
    """The vertices and indices the heightmap produced before it was textured."""
    return kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)


def test_unpack_map_layers_the_terrain_without_moving_a_vertex(tmp_path):
    meshes = tmp_path / "out"
    heights = [[32768 + 256 * column for column in range(3)] for _ in range(3)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    layers = terrain_layer_fixture(meshes, slots=(0, 1, 6), coverages=(255, 64, 192), sizes=(4, 4, 4))
    mesh = kf1.unpack_map(meshes, [], heights, terrain, [], layers=layers)
    positions, indices = terrain_baseline(heights)
    terrain_node, *others = mesh["meshes"]
    assert terrain_node["name"] == "Terrain"
    assert len(terrain_node["primitives"]) == 3
    assert not others
    base = set(zip(*(iter([round(n, 4) for n in positions]),) * 3))
    for primitive in terrain_node["primitives"]:
        every = set(zip(*(iter(primitive["positions"]),) * 3))
        assert every <= base
    assert mesh["collision"]["indices"] == indices
    assert mesh["collision"]["positions"] == [round(n, 4) for n in positions]
    assert [material.get("texture") for material in mesh["materials"][1:]] == [
        "out/Fixture/Texture/Diffuse0.tga",
        "out/Fixture/Texture/Diffuse1.tga",
        "out/Fixture/Texture/Diffuse6.tga",
    ]
    assert [primitive["material"] for primitive in terrain_node["primitives"]] == [1, 2, 3]


def test_unpack_map_needs_terrain_layers(tmp_path):
    heights = [[32768] * 2 for _ in range(2)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    with pytest.raises(TypeError):
        kf1.unpack_map(tmp_path / "out", [], heights, terrain, [])


def slope_field(heights):
    """The per-sample height gradient magnitude, for checking where a layer's mask paints."""
    grid = [[kf1.terrain_height(value) for value in row] for row in heights]
    size = len(heights)
    slope = [[0.0] * size for _ in range(size)]
    for row in range(1, size - 1):
        for column in range(1, size - 1):
            slope[row][column] = abs(grid[row + 1][column] - grid[row - 1][column]) + abs(
                grid[row][column + 1] - grid[row][column - 1]
            )
    return [value for row in slope for value in row]


def weighted_mean(values, weights):
    total = sum(weights)
    if not total:
        return 0.0
    return sum(weight * value for weight, value in zip(weights, values)) / total


def flat(coverage):
    """Row-major coverage as one sequence, to line it up with the slope field."""
    return [value for row in coverage for value in row]


def mask_source(row, column, size, mode):
    """The mask cell a terrain sample reads in one of the eight ways a square mask can be laid over the grid."""
    first, second = (column, row) if mode >= 4 else (row, column)
    if mode in (1, 3, 5, 7):
        first = size - 1 - first
    if mode in (2, 3, 6, 7):
        second = size - 1 - second
    return first, second


def mask_orientation(coverage, size, mode):
    """Coverage re-read through one of the eight possible mask orientations, mode 0 being as stored."""
    return [coverage[row][column] for row, column in (mask_source(r, c, size, mode) for r in range(size) for c in range(size))]


def test_terrain_table_has_one_row_per_occupied_slot(tmp_path):
    meshes = tmp_path / "out"
    export_terrain(meshes)
    table = kf1.terrain_table(kf1.terrain_inventory(meshes, terrain_actor()))
    assert table[0].startswith("| slot")
    assert all(name in table[0] for name in ("role", "weight channel", "units per tile"))
    assert [line.split("|")[1].strip() for line in table[2:]] == ["0", "1", "2", "3", "4", "6", "7"]
    assert any("Main_DecoFoliage" in line for line in table)


needs_kf1_export = pytest.mark.skipif(
    not (kf1.WORK / "export/KF-MountainPass.t3d").is_file(), reason="needs the KF1 batchexport under .tools/kf1/export"
)


@needs_kf1_export
def test_the_exported_terrain_info1_names_the_expected_layers():
    text = (kf1.WORK / "export/KF-MountainPass.t3d").read_text(encoding="latin-1")
    terrain = kf1.parse_terrain_layers(text)
    assert sorted(terrain["layers"]) == [0, 1, 2, 3, 4, 6, 7]
    assert [terrain["layers"][slot]["diffuse"] for slot in sorted(terrain["layers"])] == [
        TERRAIN_LAYERS[slot][0] for slot in sorted(TERRAIN_LAYERS)
    ]
    assert [terrain["layers"][slot]["uscale"] for slot in sorted(terrain["layers"])] == [2.0, 2.0, 2.0, 1.5, 2.0, 1.0, 1.0]
    assert terrain["deco_layers"][0]["mesh"] == "WyreStatics.Forest.WyreMiddleFoliage"
    for layer in terrain["layers"].values():
        assert layer["matrix"]["u"] == pytest.approx(1 / (kf1.SAMPLE_UNITS * layer["uscale"]), abs=1e-6)
        assert layer["matrix"]["v"] == pytest.approx(1 / (kf1.SAMPLE_UNITS * layer["vscale"]), abs=1e-6)
    if not (kf1.WORK / "out/Landscape_T").is_dir():
        pytest.skip("needs the umodel export of the terrain texture packages")
    inventory = kf1.terrain_inventory(kf1.WORK / "out", text)
    assert {row["mask"]["channel"] for row in inventory["layers"]} == {"alpha", "constant"}
    assert {row["mask"]["width"] for row in inventory["layers"]} == {256}
    assert {row["role"] for row in inventory["layers"]} == {"ground", "mask-as-diffuse"}


@needs_kf1_export
def test_the_exported_masks_share_the_heightmaps_row_and_column_order():
    """Rock paints the steep band and gravel the flat ground only in the heightmap's own orientation."""
    heights = kf1.read_heightmap((kf1.WORK / "export/Terrain_Main.bmp").read_bytes())
    text = (kf1.WORK / "export/KF-MountainPass.t3d").read_text(encoding="latin-1")
    layers = kf1.parse_terrain_layers(text)["layers"]
    if not all(kf1.exported_file(kf1.WORK / "out", layer["mask"]) for layer in layers.values()):
        pytest.skip("needs the umodel export of the layer masks")
    slope = slope_field(heights)
    everywhere = weighted_mean(slope, [1.0] * len(slope))
    coverage = kf1.terrain_masks(kf1.WORK / "out", heights, layers)
    rock = weighted_mean(slope, flat(coverage[2]))
    assert rock >= 2 * everywhere
    assert weighted_mean(slope, flat(coverage[1])) <= 0.75 * everywhere
    assert weighted_mean(slope, flat(coverage[3])) <= 0.5 * everywhere
    size = len(heights)
    turning = max(weighted_mean(slope, mask_orientation(coverage[2], size, mode)) for mode in range(1, 8))
    assert turning < rock


def test_make_level_declares_the_pack_and_places_the_bundle_asset_first():
    level = kf1.make_level(level_terrain(), level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0)))
    assert level["packs"] == {kf1.PACK_ID: kf1.PACK_VERSION}
    assert level["edits"][0] == {
        "opType": "object.place",
        "target": "",
        "payload": (
            '{"catalogId":"bundle:kf1/MountainPass","position":{"x":0,"y":0,"z":0},'
            '"rotation":{"x":0,"y":0,"z":0},"scale":{"x":1,"y":1,"z":1}}'
        ),
    }


def test_prepare_writes_no_separate_preview_level():
    assert not hasattr(kf1, "preview_level")
    assert not hasattr(kf1, "PREVIEW_LEVEL_NAME")


@needs_kf1_export
def test_the_generated_level_on_disk_loads_the_pack():
    level = json.loads((kf1.WORK / kf1.LEVEL_NAME).read_text())
    assert level["packs"] == {kf1.PACK_ID: kf1.PACK_VERSION}
    assert f"bundle:{kf1.PACK_ID}/{kf1.PACK_ASSET}" in level["edits"][0]["payload"]


def test_every_terrain_layer_marks_its_vertex_color_as_the_weight_the_fog_has_to_carry(monkeypatch, tmp_path):
    """The splat passes sum, so a fog lerped toward the full fog color on each pass adds it once per layer.

    The base layer and the added ones all carry their weight in the vertex color; flagging them lets the shader
    scale the fog by it, so the passes together add the fog once.
    """
    monkeypatch.setattr(
        kf1, "static_material", lambda *args: {"name": "ground", "texture": "t.tga", "wrapS": 10497, "wrapT": 10497}
    )
    for additive in (False, True):
        material = kf1.terrain_layer_material(0, tmp_path, {"diffuse": "ground"}, additive)
        assert material["weightedFog"] is True


def deco_layer(**changes):
    layer = {
        "slot": 1,
        "mesh": "Fixture.Grass",
        "density_map": "Fixture.Density",
        "align_to_terrain": True,
        "random_yaw": False,
        "max_per_quad": 1,
        "density": [0.5, 0.75],
        "scale": {"x": [0.8, 1.0], "y": [0.8, 1.0], "z": [0.5, 1.0]},
    }
    return {**layer, **changes}


def flat_heights(size=16):
    return [[kf1.FLAT_HEIGHT] * size for _ in range(size)]


def uniform_mask(weight, size=16):
    return [[weight] * size for _ in range(size)]


def column_mask(column, size=4):
    return [[1.0 if c == column else 0.0 for c in range(size)] for _ in range(size)]


def test_decoration_puts_nothing_where_the_density_map_is_empty():
    assert kf1.deco_instances(flat_heights(), deco_layer(), uniform_mask(0.0), -4) == []


def test_decoration_stays_inside_the_cells_its_density_map_weights():
    half = 2 * kf1.SAMPLE_UNITS
    instances = kf1.deco_instances(flat_heights(4), deco_layer(), column_mask(1), -4)
    assert instances
    assert all(-kf1.SAMPLE_UNITS <= x < 0 for x, _, _ in (i["location"] for i in instances))
    assert all(-half <= y < half for _, y, _ in (i["location"] for i in instances))


def test_decoration_density_stays_inside_the_layers_range_and_scales_the_count():
    layer = deco_layer(density=[0.5, 0.75])
    heavy = kf1.deco_instances(flat_heights(), layer, uniform_mask(1.0), -4)
    light = kf1.deco_instances(flat_heights(), layer, uniform_mask(0.25), -4)
    assert all(0.5 <= i["density"] <= 0.75 for i in heavy)
    assert len(heavy) > len(light) > 0


def test_decoration_scale_stays_inside_the_layers_ranges_per_axis():
    layer = deco_layer(scale={"x": [0.8, 1.0], "y": [0.8, 1.0], "z": [0.5, 1.0]})
    instances = kf1.deco_instances(flat_heights(), layer, uniform_mask(1.0), -4)
    assert len({i["scale"] for i in instances}) > 1
    for sx, sy, sz in (i["scale"] for i in instances):
        assert 0.8 <= sx <= 1.0 and 0.8 <= sy <= 1.0 and 0.5 <= sz <= 1.0


def test_decoration_sits_on_flat_ground_at_the_layer_offset_with_its_up_axis_vertical():
    instances = kf1.deco_instances(flat_heights(), deco_layer(), uniform_mask(1.0), -4)
    assert all(i["location"][2] == pytest.approx(-4) for i in instances)
    assert all(i["up"] == pytest.approx((0, 0, 1)) for i in instances)


def test_decoration_follows_a_slope_and_leans_with_it_when_aligned():
    heights = [[kf1.FLAT_HEIGHT + 256 * column for column in range(4)] for _ in range(4)]
    rise = kf1.SAMPLE_UNITS
    instances = kf1.deco_instances(heights, deco_layer(), uniform_mask(1.0), 0)
    assert instances
    for instance in instances:
        x = instance["location"][0]
        assert instance["location"][2] == pytest.approx((x + 2 * kf1.SAMPLE_UNITS) / kf1.SAMPLE_UNITS * rise)
        assert instance["up"] == pytest.approx(
            (-rise / math.hypot(rise, kf1.SAMPLE_UNITS), 0, kf1.SAMPLE_UNITS / math.hypot(rise, kf1.SAMPLE_UNITS))
        )


def test_decoration_stays_upright_when_the_layer_does_not_align_to_the_terrain():
    heights = [[kf1.FLAT_HEIGHT + 256 * column for column in range(4)] for _ in range(4)]
    instances = kf1.deco_instances(heights, deco_layer(align_to_terrain=False), uniform_mask(1.0), 0)
    assert instances
    assert all(i["up"] == (0, 0, 1) for i in instances)


def test_decoration_is_deterministic_for_a_seed_and_varies_between_seeds():
    args = (flat_heights(), deco_layer(), uniform_mask(1.0), -4)
    assert kf1.deco_instances(*args, seed=7) == kf1.deco_instances(*args, seed=7)
    assert kf1.deco_instances(*args, seed=7) != kf1.deco_instances(*args, seed=8)


def test_decoration_clears_a_radius_around_each_anchor():
    instances = kf1.deco_instances(flat_heights(), deco_layer(), uniform_mask(1.0), -4)
    anchor = kf1.world_point(instances[0]["location"], kf1.ORIGIN, kf1.SCALE)
    kept = kf1.clear_of_anchors(instances, [anchor], 5 * kf1.SCALE)
    assert 0 < len(kept) < len(instances)
    assert all(math.dist(kf1.world_point(i["location"], kf1.ORIGIN, kf1.SCALE), anchor) >= 5 * kf1.SCALE for i in kept)


def test_an_up_axis_rotation_maps_the_mesh_up_onto_the_terrain_normal():
    up = (0.6, 0.0, 0.8)
    rows = kf1.rotation_to_up(up, math.pi / 3)
    assert tuple(sum(row[i] * (0, 0, 1)[i] for i in range(3)) for row in rows) == pytest.approx(up)
    assert [n for row in kf1.rotation_to_up((0, 0, 1), 0) for n in row] == pytest.approx([1, 0, 0, 0, 1, 0, 0, 0, 1])


def test_decoration_primitives_merge_every_instance_into_one_primitive(tmp_path):
    meshes = tmp_path / "out"
    write_unit_triangle(meshes, "Fixture", "Grass")
    instances = kf1.deco_instances(flat_heights(), deco_layer(align_to_terrain=False), uniform_mask(1.0), 0)
    materials = []
    (primitive,) = kf1.deco_primitives(meshes, instances, "Fixture.Grass", materials)
    count = len(instances)
    assert count > 1
    assert len(primitive["positions"]) == 9 * count
    assert primitive["indices"][3:6] == [i + 3 for i in primitive["indices"][:3]]
    assert max(primitive["indices"]) == 3 * count - 1
    assert primitive["material"] == len(materials) - 1
    first = kf1.world_point(instances[0]["location"], kf1.ORIGIN, kf1.SCALE)
    assert primitive["positions"][:3] == pytest.approx(first, abs=1e-3)


def test_decoration_primitives_take_their_materials_from_the_slot_skins(tmp_path):
    meshes = tmp_path / "out"
    write_unit_triangle(meshes, "Fixture", "Grass")
    write_tga(meshes, "Fixture.Static.Leaf", Image.new("RGBA", (4, 4), (0, 0, 0, 255)))
    instances = kf1.deco_instances(flat_heights(), deco_layer(), uniform_mask(1.0), 0)
    materials = []
    kf1.deco_primitives(meshes, instances, "Fixture.Grass", materials, skins={0: "Fixture.Static.Leaf"})
    assert materials[-1]["name"] == "Fixture.Static.Leaf"
    assert "texture" in materials[-1]


def anchor_level():
    return {
        "spawn": {"position": [1, 2, 3]},
        "bossSpawner": {"position": [4, 5, 6]},
        "shrineSpots": [[7, 8, 9]],
        "powerupSpots": [[10, 11, 12]],
        "edits": [
            kf1.bundle_placement_edit(),
            geometry.object_edit("interactable/chest", [13, 14, 15]),
        ],
    }


def test_level_anchors_collect_spawn_boss_shrines_powerups_and_chests_but_not_the_bundle():
    assert sorted(kf1.level_anchors(anchor_level())) == [
        (1, 2, 3),
        (4, 5, 6),
        (7, 8, 9),
        (10, 11, 12),
        (13, 14, 15),
    ]


def test_level_anchors_include_vendor_spots():
    level = {**anchor_level(), "vendorSpots": [[16, 17, 18]]}
    assert (16, 17, 18) in kf1.level_anchors(level)


def test_append_decoration_adds_one_mesh_with_both_layers_and_leaves_the_anchors_clear(tmp_path):
    meshes = tmp_path / "out"
    export_terrain(meshes)
    write_unit_triangle(meshes, "KF-MountainPass", "GUP-GrassLOD")
    write_unit_triangle(meshes, "WyreStatics", "WyreMiddleFoliage", "Forest")
    write_tga(meshes, "WyreTex.Static.WyreFoliageTex", Image.new("RGBA", (4, 4), (0, 0, 0, 255)))
    write_tga(meshes, "WyreTex.Statics.FoliageBTex", Image.new("RGBA", (4, 4), (0, 0, 0, 255)))
    heights = flat_heights(8)
    terrain = kf1.parse_terrain_layers(terrain_actor())
    mesh = {"meshes": [{"name": "Terrain", "primitives": []}], "materials": [{}]}
    level = anchor_level()
    counts = kf1.append_decoration(meshes, mesh, heights, terrain, level)
    assert set(counts) == {0, 1} and all(counts.values())
    decoration = mesh["meshes"][-1]
    assert decoration["name"] == "Decoration"
    assert len(decoration["primitives"]) >= 2
    assert sum(len(p["positions"]) for p in decoration["primitives"]) > 0
    assert mesh["materials"][decoration["primitives"][0]["material"]]["alphaMode"] == "MASK"


def test_decoration_never_exceeds_max_per_quad_and_fills_it_when_density_is_high():
    layer = deco_layer(density=[3.0, 3.0], max_per_quad=2)
    assert len(kf1.deco_instances(flat_heights(5), layer, uniform_mask(1.0, 5), 0)) == 2 * 4 * 4
    capped = kf1.deco_instances(flat_heights(), deco_layer(density=[3.0, 3.0]), uniform_mask(1.0), 0)
    assert len(capped) == 15 * 15


def test_decoration_yaw_is_zero_unless_the_layer_asks_for_random_yaw():
    fixed = kf1.deco_instances(flat_heights(), deco_layer(), uniform_mask(1.0), 0)
    spun = kf1.deco_instances(flat_heights(), deco_layer(random_yaw=True), uniform_mask(1.0), 0)
    assert {i["yaw"] for i in fixed} == {0.0}
    assert len({i["yaw"] for i in spun}) > 1


def test_terrain_layers_read_max_per_quad_and_random_yaw():
    foliage = kf1.parse_terrain_layers(terrain_actor())["deco_layers"][0]
    assert foliage["max_per_quad"] == 1
    assert foliage["random_yaw"] is False


SKY_ORIGIN = (16000.0, -2000.0, -50.0)


def sky_zone_text(mesh="KF-MountainPass.GUP-OuterHill", location=(16100.0, -2000.0, -50.0), zone="SkyZoneInfo", name="Piece", rotation=None):
    rotation_line = "" if rotation is None else f"    Rotation=(Pitch={rotation['Pitch']},Yaw=0,Roll=0)\n"
    return f"""Begin Actor Class=SkyZoneInfo Name=SkyZoneInfo1
    Location=(X={SKY_ORIGIN[0]},Y={SKY_ORIGIN[1]},Z={SKY_ORIGIN[2]})
End Actor
Begin Actor Class=StaticMeshActor Name={name}
    StaticMesh=StaticMesh'{mesh}'
{rotation_line}    Region=(Zone={zone}'KF-MountainPass.{zone}1',iLeaf=708,ZoneNumber=9)
    Location=(X={location[0]},Y={location[1]},Z={location[2]})
End Actor
"""


def sky_classes():
    return kf1.ACTOR_CLASSES | {"SkyZoneInfo"}


def test_parse_actors_records_the_zone_class_each_mesh_sits_in():
    actors = kf1.parse_actors(sky_zone_text() + sky_zone_text(zone="ZoneInfo", name="Ground"), sky_classes())
    assert [(actor["name"], actor.get("zone")) for actor in actors] == [
        ("SkyZoneInfo1", None),
        ("Piece", "SkyZoneInfo"),
        ("SkyZoneInfo1", None),
        ("Ground", "ZoneInfo"),
    ]


def sky_mesh(tmp_path, actors, span=1.0):
    meshes = tmp_path / "out"
    write_unit_triangle(meshes, "KF-MountainPass", "GUP-OuterHill", span=span)
    heights = [[32768] * 2 for _ in range(2)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    return kf1.unpack_map(meshes, actors, heights, terrain, layers=terrain_layer_fixture(meshes))


def test_sky_zone_pieces_are_placed_relative_to_the_sky_zone_origin_in_a_sky_node(tmp_path):
    actors = kf1.parse_actors(sky_zone_text(), sky_classes())
    mesh = sky_mesh(tmp_path, actors, span=4000.0)
    (piece,) = [node for node in mesh["meshes"] if node["name"] == "Piece"]
    assert piece["sky"] is True
    positions = piece["primitives"][0]["positions"]
    assert positions[:3] == pytest.approx([0, 0, 100 * kf1.SCALE])
    assert mesh["materials"][piece["primitives"][0]["material"]]["sky"] is True


def test_a_sky_zone_piece_too_small_to_be_a_backdrop_keeps_the_place_it_was_authored_at(tmp_path):
    """The level placed 3 m fog-ring pebbles beside the sky zone origin; pinning those to the eye paints the lower sky."""
    actors = kf1.parse_actors(
        sky_zone_text(zone="SkyZoneInfo", name="Pebble") + sky_zone_text(zone="ZoneInfo", name="Ground"), sky_classes()
    )
    mesh = sky_mesh(tmp_path, actors, span=1.0)
    nodes = {node["name"]: node for node in mesh["meshes"]}
    pebble, ground = nodes["Pebble"], nodes["Ground"]
    assert not pebble.get("sky")
    assert not mesh["materials"][pebble["primitives"][0]["material"]].get("sky")
    assert pebble["primitives"][0]["positions"] == ground["primitives"][0]["positions"]


def test_pieces_outside_the_sky_zone_keep_world_placement_and_no_sky_flag(tmp_path):
    actors = kf1.parse_actors(sky_zone_text(zone="ZoneInfo", name="Ground"), sky_classes())
    mesh = sky_mesh(tmp_path, actors)
    (ground,) = [node for node in mesh["meshes"] if node["name"] == "Ground"]
    assert not ground.get("sky")
    assert ground["primitives"][0]["positions"][2] == pytest.approx(16100 * kf1.SCALE)
    assert "sky" not in mesh["materials"][ground["primitives"][0]["material"]]


def test_both_native_sky_fog_rings_bypass_the_backdrop_size_gate(tmp_path):
    """The level paints the valley with two copies of the ring dome, one pitched over; gluing only the upright one to the eye veils the sky and leaves the valley floor bare."""
    meshes = tmp_path / "out"
    write_unit_triangle(meshes, "HemispheresSM", "Hedgehog_fogring2", group="FogRing")
    ring = "HemispheresSM.FogRing.Hedgehog_fogring2"
    text = (
        sky_zone_text(mesh=ring, name="StaticMeshActor3407")
        + sky_zone_text(mesh=ring, name="StaticMeshActor3406", rotation={"Pitch": -32768})
        + sky_zone_text(mesh=ring, name="Valley", zone="ZoneInfo")
    )
    actors = kf1.parse_actors(text, sky_classes())
    heights = [[32768] * 2 for _ in range(2)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    mesh = kf1.unpack_map(meshes, actors, heights, terrain, layers=terrain_layer_fixture(meshes))
    nodes = {node["name"]: node for node in mesh["meshes"]}
    for name in ("StaticMeshActor3407", "StaticMeshActor3406"):
        node = nodes[name]
        assert node["sky"] is True
        assert node["primitives"][0]["positions"][:3] == pytest.approx([0, 0, 100 * kf1.SCALE])
        assert mesh["materials"][node["primitives"][0]["material"]]["skyFogRing"] is True
    upright = nodes["StaticMeshActor3407"]["primitives"][0]["positions"]
    pitched = nodes["StaticMeshActor3406"]["primitives"][0]["positions"]
    assert pitched[:3] == pytest.approx(upright[:3])  # Both copies ride on the eye, so they share one origin.
    offset = upright[:3]
    assert [p - u for p, u in zip(pitched, upright)] == pytest.approx([-2 * (u - o) for u, o in zip(upright, offset * 3)])
    valley = nodes["Valley"]
    assert not valley.get("sky")
    assert not mesh["materials"][valley["primitives"][0]["material"]].get("skyFogRing")


def test_a_mesh_and_skin_used_in_and_out_of_the_sky_zone_get_separate_materials(tmp_path):
    actors = kf1.parse_actors(sky_zone_text() + sky_zone_text(zone="ZoneInfo", name="Ground"), sky_classes())
    mesh = sky_mesh(tmp_path, actors, span=4000.0)
    nodes = {node["name"]: node for node in mesh["meshes"]}
    assert nodes["Piece"]["primitives"][0]["material"] != nodes["Ground"]["primitives"][0]["material"]


def test_ambient_glow_is_parsed_and_part_of_the_material_identity(tmp_path):
    text = sky_zone_text(zone="ZoneInfo", name="Unspecified")
    for name, glow in (("Valley", 150), ("Horizon", 170), ("HorizonCopy", 170)):
        actor = sky_zone_text(zone="ZoneInfo", name=name)
        text += actor.removesuffix("End Actor\n") + f"    AmbientGlow={glow}\nEnd Actor\n"
    actors = kf1.parse_actors(text, sky_classes())
    assert {actor["name"]: actor.get("ambientGlow") for actor in actors if actor["mesh"]} == {
        "Valley": 150,
        "Horizon": 170,
        "HorizonCopy": 170,
        "Unspecified": None,
    }

    mesh = sky_mesh(tmp_path, actors)
    slots = {node["name"]: node["primitives"][0]["material"] for node in mesh["meshes"] if node["name"] != "Terrain"}
    assert slots["Horizon"] == slots["HorizonCopy"]
    assert [mesh["materials"][slots[name]].get("ambientGlow") for name in ("Valley", "Horizon", "Unspecified")] == [
        150,
        170,
        None,
    ]


def test_valley_fog_sheets_are_self_lit_and_stay_in_the_world(tmp_path):
    meshes = tmp_path / "out"
    write_unit_triangle(meshes, "HemispheresSM", "Hedgehog_fogring2", group="FogRing")
    actors = kf1.parse_actors(
        sky_zone_text(mesh="HemispheresSM.FogRing.Hedgehog_fogring2", zone="ZoneInfo", name="Valley"), sky_classes()
    )
    heights = [[32768] * 2 for _ in range(2)]
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    mesh = kf1.unpack_map(meshes, actors, heights, terrain, layers=terrain_layer_fixture(meshes))
    (valley,) = [node for node in mesh["meshes"] if node["name"] == "Valley"]
    material = mesh["materials"][valley["primitives"][0]["material"]]
    assert material["selfLit"] is True
    assert not valley.get("sky")
    assert not material.get("sky")


def border_fixture():
    """Heights and a visibility grid where only the quads around the center are drawn."""
    quads = 26
    visible = bytearray(quads * quads)
    for row in range(11, 15):
        for column in range(11, 15):
            visible[row * quads + column] = 1
    return terrain_grid(lambda x, z: 0.0), visible


def test_beyond_dark_border_measures_the_distance_to_the_nearest_drawn_quad():
    heights, visible = border_fixture()
    assert not kf1.beyond_dark_border(heights, visible, (0.0, 0.0, 0.0))
    assert not kf1.beyond_dark_border(heights, visible, (0.0, 0.0, 12.0))
    assert kf1.beyond_dark_border(heights, visible, (0.0, 0.0, 20.0))
    assert kf1.beyond_dark_border(heights, visible, (-20.0, 0.0, 0.0))


def test_beyond_dark_border_is_off_without_a_visibility_bitmap():
    heights, _visible = border_fixture()
    assert not kf1.beyond_dark_border(heights, None, (0.0, 0.0, 20.0))


def test_make_level_drops_and_reports_spots_beyond_the_dark_border():
    heights, visible = border_fixture()
    actors = anchored_actors(
        ("PlayerStart", (0, 0, 0), 0),
        ("ZombieVolume", (4, 0, 0), 0),
        ("ShopVolume", (0, 0, 12), 0),
        ("ShopVolume", (0, 0, 20), 0),
        ("KFAmmoPickup", (12, 0, 0), 0),
        ("KFAmmoPickup", (-20, 0, 0), 0),
        ("KFRandomItemSpawn", (-12, 0, 0), 0),
        ("KFRandomItemSpawn", (0, 0, -20), 0),
        ("PathNode", (0, 0, 21), 0),
    )
    skipped = []
    level = kf1.make_level(with_surfaces(ground(-30, -30, 30, 30)), actors, skipped, heights=heights, visible=visible)
    chests = [json.loads(edit["payload"])["position"] for edit in level["edits"][1:]]
    assert [round(spot[2]) for spot in level["shrineSpots"]] == [12]
    assert [round(spot[0]) for spot in level["powerupSpots"]] == [12]
    assert [round(chest["x"]) for chest in chests] == [-12]
    beyond = [item for item in skipped if "beyond the dark border" in item]
    assert sorted(item.split()[0] for item in beyond) == ["KFAmmoPickup", "KFRandomItemSpawn", "ShopVolume"]


def test_walkable_terrain_indices_drop_quads_beyond_the_border_margin():
    heights, visible = border_fixture()
    _, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    kept = kf1.walkable_terrain_indices(heights, indices, visible)
    quads, step = len(heights) - 1, kf1.SAMPLE_UNITS * kf1.SCALE
    assert 0 < len(kept) < len(indices)
    for quad in range(quads * quads):
        row, column = divmod(quad, quads)
        drawn = [(r, c) for r in range(quads) for c in range(quads) if visible[r * quads + c]]
        gap = min(math.hypot(max(abs(c - column) - 1, 0), max(abs(r - row) - 1, 0)) for r, c in drawn) * step
        present = any(kept[k : k + 6] == indices[quad * 6 : quad * 6 + 6] for k in range(0, len(kept), 6))
        assert present == (gap <= kf1.BORDER_MARGIN)


def test_walkable_terrain_indices_keep_everything_without_a_visibility_bitmap():
    heights, _visible = border_fixture()
    _, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    assert kf1.walkable_terrain_indices(heights, indices, None) == indices


def test_walkable_terrain_keeps_the_floor_under_every_spot_inside_the_border():
    heights, visible = border_fixture()
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    kept = kf1.walkable_terrain_indices(heights, indices, visible)
    terrain = kf1.collision_triangles({"positions": positions, "indices": kept})
    for x in range(-40, 41, 2):
        for z in range(-40, 41, 2):
            spot = (float(x), 0.0, float(z))
            floor = geometry.floor_height(terrain, (x, 1.0, z))
            if kf1.beyond_dark_border(heights, visible, spot):
                continue
            assert floor == pytest.approx(0.0), spot


def test_walkable_terrain_leaves_no_floor_far_beyond_the_border():
    heights, visible = border_fixture()
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    kept = kf1.walkable_terrain_indices(heights, indices, visible)
    terrain = kf1.collision_triangles({"positions": positions, "indices": kept})
    assert geometry.floor_height(terrain, (0.0, 1.0, 28.0)) is None


def cut_off_island_fixture():
    """Border terrain where a standing slab reaches the drawn center and a second slab, past a gap, is cut off from it."""
    heights, visible = border_fixture()
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    kept = kf1.walkable_terrain_indices(heights, indices, visible)
    slabs = ground(-6, -6, 6, 6) + ground(8, -6, 12, 6)
    reach = geometry.walkable_reach(slabs, (0, 0, 0))
    return heights, positions, kept, visible, reach


def test_reachable_terrain_indices_drop_undrawn_quads_the_player_cannot_reach():
    heights, positions, kept, visible, reach = cut_off_island_fixture()
    pruned = kf1.reachable_terrain_indices(heights, positions, kept, visible, reach)
    terrain = kf1.collision_triangles({"positions": positions, "indices": pruned})
    assert geometry.floor_height(terrain, (8.6, 1.0, -1.2)) is None
    assert geometry.floor_height(terrain, (0.0, 1.0, 0.0)) == pytest.approx(0.0)
    assert geometry.floor_height(terrain, (-1.2, 1.0, 3.7)) == pytest.approx(0.0)


def test_reachable_terrain_indices_keep_unreachable_drawn_quads():
    heights, positions, kept, _visible, reach = cut_off_island_fixture()
    quads = len(heights) - 1
    visible = bytearray(quads * quads)
    visible[16 * quads + 12] = 1
    pruned = kf1.reachable_terrain_indices(heights, positions, kept, visible, reach)
    terrain = kf1.collision_triangles({"positions": positions, "indices": pruned})
    assert geometry.floor_height(terrain, (8.6, 1.0, -1.2)) == pytest.approx(0.0)


def test_reachable_terrain_indices_keep_everything_without_a_visibility_bitmap():
    heights, positions, kept, _visible, reach = cut_off_island_fixture()
    assert kf1.reachable_terrain_indices(heights, positions, kept, None, reach) == kept


def hidden_wall_fixture(plateau=12.0, floor=0.0):
    """Terrain whose far half rises over a brush floor the level draws while its near half the level draws itself."""
    heights = terrain_grid(lambda x, z: plateau if x >= 0.0 else 0.0)
    quads = len(heights) - 1
    visible = bytearray(quads * quads)
    for row in range(13):
        for column in range(quads):
            visible[row * quads + column] = 1
    return heights, visible, with_surfaces(ground(-16, -16, 16, 16, floor))


def test_hidden_walls_drop_undrawn_faces_standing_over_the_drawn_ground():
    heights, visible, drawn = hidden_wall_fixture()
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    kept = kf1.drop_hidden_walls(heights, positions, indices, visible, drawn)
    terrain = kf1.collision_triangles({"positions": positions, "indices": kept})
    assert geometry.floor_height(terrain, (1.0, 20.0, 0.0)) is None
    assert geometry.floor_height(terrain, (-6.0, 1.0, 0.0)) == pytest.approx(0.0)


def test_hidden_walls_keep_undrawn_faces_within_a_step_of_the_drawn_ground():
    plateau = kf1.WALL_CLEARANCE - 0.2
    heights, visible, drawn = hidden_wall_fixture(plateau)
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    kept = kf1.drop_hidden_walls(heights, positions, indices, visible, drawn)
    terrain = kf1.collision_triangles({"positions": positions, "indices": kept})
    assert geometry.floor_height(terrain, (1.0, 20.0, 0.0)) == pytest.approx(plateau, abs=0.05)


def test_hidden_walls_keep_undrawn_faces_with_nothing_drawn_beneath_them():
    heights, visible, _drawn = hidden_wall_fixture()
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    kept = kf1.drop_hidden_walls(heights, positions, indices, visible, with_surfaces(ground(-16, -16, 0.0, 16)))
    terrain = kf1.collision_triangles({"positions": positions, "indices": kept})
    assert geometry.floor_height(terrain, (1.0, 20.0, 0.0)) == pytest.approx(12.0, abs=0.05)


def test_hidden_walls_keep_undrawn_faces_buried_under_the_drawn_ground():
    heights, visible, drawn = hidden_wall_fixture(plateau=0.0, floor=8.0)
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    assert kf1.drop_hidden_walls(heights, positions, indices, visible, drawn) == indices


def test_hidden_walls_keep_everything_without_a_visibility_bitmap():
    heights, _visible, drawn = hidden_wall_fixture()
    positions, indices = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    assert kf1.drop_hidden_walls(heights, positions, indices, None, drawn) == indices


def drawn_triangles(mesh):
    """Every triangle the pack draws, with the actor it belongs to as its surface."""
    triangles = []
    for entry in mesh["meshes"]:
        for primitive in entry["primitives"]:
            points = primitive["positions"]
            vertices = [(points[i], points[i + 1], points[i + 2]) for i in range(0, len(points), 3)]
            faces = primitive.get("indices") or range(len(vertices))
            triangles.extend(((vertices[faces[k]], vertices[faces[k + 1]], vertices[faces[k + 2]]), entry["name"]) for k in range(0, len(faces), 3))
    return triangles


def top_over(triangles, x, z):
    """The highest point of any triangle whose plan extent covers a column, or None where nothing reaches it."""
    tops = [
        max(point[1] for point in face)
        for face, _surface in triangles
        if min(point[0] for point in face) <= x <= max(point[0] for point in face)
        and min(point[2] for point in face) <= z <= max(point[2] for point in face)
    ]
    return max(tops, default=None)


# Where the player met walls he could not see: the plaza's north edge, on the near side of the barricade at (100, 2, 172).
INVISIBLE_WALL_SPOTS = ((95.0, 165.0), (95.0, 167.0), (100.0, 166.0), (103.0, 169.0), (106.0, 168.0))


def test_the_installed_collision_has_no_wall_above_the_ground_the_level_draws():
    mesh = installed_pack()
    collision = kf1.collision_triangles(mesh["collision"])
    drawn = drawn_triangles(mesh)
    for x, z in INVISIBLE_WALL_SPOTS:
        floor, ceiling = top_over(drawn, x, z), top_over(collision, x, z)
        assert floor is not None and ceiling is not None, (x, z)
        assert ceiling - floor <= kf1.WALL_CLEARANCE, (x, z, floor, ceiling)


def authored_spots(level):
    """Every position the level places by hand: shrine spots, power-up spots and each placed interactable."""
    spots = [tuple(spot) for spot in level["shrineSpots"] + level.get("vendorSpots", []) + level["powerupSpots"]]
    for edit in level["edits"]:
        payload = json.loads(edit.get("payload") or "{}")
        position, catalog = payload.get("position"), payload.get("catalogId", "")
        if position and not catalog.startswith("bundle:"):
            spots.append((position["x"], position["y"], position["z"]))
    return spots


def test_the_installed_authored_spots_stand_on_ground_the_level_draws():
    """A spot the player reaches only by walking undrawn collision is a chest behind an invisible wall."""
    level = json.loads((kf1.WORK / kf1.LEVEL_NAME).read_text())
    reach = geometry.walkable_reach(
        [points for points, _surface in kf1.drawn_triangles(installed_pack()["meshes"])],
        level["spawn"]["position"],
        kill_floor=kf1.KILL_FLOOR_Y,
    )
    spots = authored_spots(level)
    assert len(spots) >= 46, len(spots)
    for spot in spots:
        assert reach.status(spot, floor=geometry.STEP_HEIGHT) == "reachable", spot
    assert reach.status((7.61, -21.29, -281.99), floor=geometry.STEP_HEIGHT) != "reachable"


def test_unpack_map_prunes_terrain_collision_beyond_the_border(tmp_path):
    meshes = tmp_path / "out"
    heights, visible = border_fixture()
    terrain = kf1.terrain_triangles(heights, kf1.ORIGIN, kf1.SCALE)
    mesh = kf1.unpack_map(meshes, [], heights, terrain, layers=terrain_layer_fixture(meshes), visible=visible)
    _, full = kf1.terrain_mesh(heights, kf1.ORIGIN, kf1.SCALE)
    assert len(mesh["collision"]["indices"]) == len(kf1.walkable_terrain_indices(heights, full, visible))
    assert len(mesh["collision"]["indices"]) < len(full)


def test_the_hat_frog_egg_point_is_beyond_the_dark_border_margin():
    assert kf1.BORDER_MARGIN < 44.6
    assert kf1.BORDER_MARGIN > 7.4


def test_make_level_places_the_vendor_coordinates_that_pass_and_reports_the_rest(monkeypatch):
    heights = terrain_grid(lambda x, z: 0.0)
    monkeypatch.setattr(kf1, "VENDOR_COORDINATES", ((6, 0, 4), (25, 3, 0), (100, 0, 100)))
    visible = border_fixture()[1]
    actors = anchored_actors(("PlayerStart", (0, 0, 0), 0), ("ZombieVolume", (4, 0, 0), 0))
    skipped = []
    level = kf1.make_level(with_surfaces(ground(-30, -30, 30, 30)), actors, skipped, heights=heights, visible=visible)
    assert [tuple(spot) for spot in level["vendorSpots"]] == [(6.0, 0.0, 4.0)]
    assert level["shrineSpots"] == []
    vendor = [item for item in skipped if item.startswith("Vendor")]
    assert len(vendor) == 2
    assert any(item.startswith("Vendor (100, 0, 100):") and "No floor" in item for item in vendor)
    assert any(item.startswith("Vendor (25, 3, 0):") and "beyond the dark border" in item for item in vendor)


def test_make_level_reports_a_vendor_coordinate_buried_under_the_terrain(monkeypatch):
    heights = terrain_grid(lambda x, z: 3.0 if x > 2 else 0.0)
    monkeypatch.setattr(kf1, "VENDOR_COORDINATES", ((6, 0, 4),))
    actors = anchored_actors(("PlayerStart", (0, 0, 0), 0), ("ZombieVolume", (-4, 0, 0), 0))
    skipped = []
    level = kf1.make_level(with_surfaces(ground(-30, -30, 30, 30)), actors, skipped, heights=heights)
    assert level["shrineSpots"] == []
    assert level["vendorSpots"] == []
    assert skipped == ["Vendor (6, 0, 4): buried under the terrain"]


def test_make_level_keeps_vendor_coordinates_out_of_the_shrine_spots(monkeypatch):
    heights = terrain_grid(lambda x, z: 0.0)
    monkeypatch.setattr(kf1, "VENDOR_COORDINATES", ((6, 0, 4), (-6, 0, 4)))
    actors = anchored_actors(("PlayerStart", (0, 0, 0), 0), ("ZombieVolume", (4, 0, 0), 0))
    level = kf1.make_level(with_surfaces(ground(-30, -30, 30, 30)), actors, [], heights=heights)
    vendors = {tuple(spot) for spot in level["vendorSpots"]}
    assert vendors == {(6.0, 0.0, 4.0), (-6.0, 0.0, 4.0)}
    assert vendors.isdisjoint(tuple(spot) for spot in level["shrineSpots"])


def test_vendor_spots_is_a_level_field():
    assert "vendorSpots" in kf1.LEVEL_FIELDS


def test_the_shady_guy_guarantee_and_shrine_budget_are_unchanged_by_vendor_spots():
    level = kf1.make_level(level_terrain(), level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0)))
    assert level["guaranteedShrineKinds"][0] == "shadyGuy"
    assert level["extraShrines"] + len(level["guaranteedShrineKinds"]) == kf1.SHRINE_TOTAL


def test_vendor_coordinates_are_the_three_trader_buildings():
    assert REAL_VENDOR_COORDINATES == ((137, 3, -168), (-157, 18, -9), (-133, 13, 191))


def test_the_shrine_budget_reaches_the_base_game_count_with_shady_guy_guaranteed():
    level = kf1.make_level(level_terrain(), level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0)))
    assert kf1.SHRINE_TOTAL == 14
    assert "shadyGuy" in level["guaranteedShrineKinds"]
    assert level["extraShrines"] == level["extraShrinesMax"]
    assert level["extraShrines"] + len(level["guaranteedShrineKinds"]) == kf1.SHRINE_TOTAL
    assert level["extraShrineKinds"] == ["charge"]


def open_field_actors():
    """A spawn, a boss volume, and a 21 by 21 grid of path nodes ten units apart on open ground."""
    return anchored_actors(
        ("PlayerStart", (0, 0, 0), 0),
        ("ZombieVolume", (95, 0, 95), 0),
        ("KFAmmoPickup", (3, 0, 3), 0),
        ("KFRandomItemSpawn", (-3, 0, 3), 0),
        *(("PathNode", (x, 0, z), 0) for x in range(-100, 101, 10) for z in range(-100, 101, 10)),
    )


def test_make_level_fills_chests_and_shrine_spots_to_the_base_game_density():
    level = kf1.make_level(with_surfaces(ground(-300, -300, 300, 300)), open_field_actors())
    chests = [json.loads(edit["payload"])["position"] for edit in level["edits"][1:]]
    assert kf1.CHEST_COUNT == 46
    assert len(chests) == kf1.CHEST_COUNT
    assert len(level["shrineSpots"]) >= kf1.SHRINE_TOTAL
    assert all(chest["y"] == pytest.approx(kf1.CHEST_CLEARANCE) for chest in chests)


def test_chests_keep_their_distance_from_each_other_and_from_shrine_and_powerup_spots():
    level = kf1.make_level(with_surfaces(ground(-300, -300, 300, 300)), open_field_actors())
    chests = [(c["x"], c["z"]) for c in (json.loads(e["payload"])["position"] for e in level["edits"][1:])]
    others = [(x, z) for x, _, z in level["shrineSpots"] + level["powerupSpots"]]
    for index, chest in enumerate(chests):
        for other in chests[index + 1 :] + others:
            assert math.dist(chest, other) >= kf1.CHEST_SPACING - 1e-6


def test_chests_stop_at_the_count_when_the_map_has_more_candidates():
    actors = open_field_actors()
    level = kf1.make_level(with_surfaces(ground(-300, -300, 300, 300)), actors)
    assert len(level["edits"]) - 1 == kf1.CHEST_COUNT
    assert len(set(tuple(sorted(json.loads(e["payload"])["position"].items())) for e in level["edits"][1:])) == kf1.CHEST_COUNT


def test_level_actors_with_few_nodes_make_fewer_chests_not_an_error():
    actors = level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0), ("PathNode", -64, 0, 0))
    level = kf1.make_level(level_terrain(), actors)
    assert len(level["edits"]) - 1 <= kf1.CHEST_COUNT


@needs_kf1_export
def test_the_generated_level_on_disk_holds_the_base_game_density_inside_the_border():
    level = json.loads((kf1.WORK / kf1.LEVEL_NAME).read_text())
    chests = [json.loads(edit["payload"])["position"] for edit in level["edits"][1:]]
    spots = level["shrineSpots"] + level["powerupSpots"] + [[c["x"], c["y"], c["z"]] for c in chests]
    source = kf1.WORK / "export"
    heights = kf1.read_heightmap((source / "Terrain_Main.bmp").read_bytes())
    text = (source / "KF-MountainPass.t3d").read_text(encoding="latin-1")
    visible = kf1.quad_visibility(kf1.parse_terrain_layers(text)["quad_words"], len(heights) - 1)
    assert len(chests) == kf1.CHEST_COUNT
    assert len(level["shrineSpots"]) >= kf1.SHRINE_TOTAL
    assert not any(kf1.beyond_dark_border(heights, visible, tuple(spot)) for spot in spots)
    assert all(math.dist((spot[0], spot[2]), (4, -284)) > 20 for spot in spots)


def test_the_level_rerolls_shrine_and_powerup_placement_each_run():
    level = kf1.make_level(level_terrain(), level_actors(("PlayerStart", 0, 0, 0), ("ZombieVolume", 64, 0, 0)))
    assert level["randomizePlacementsEachRun"] is True
    assert "randomizePlacementsEachRun" in kf1.LEVEL_FIELDS
