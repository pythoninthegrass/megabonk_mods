import io
import json
import kf1_lighting as lighting
import math
import pytest
import sys
from pathlib import Path
from PIL import Image

REPO = Path(__file__).resolve().parents[1]
T3D = REPO / ".tools" / "kf1" / "export" / "KF-MountainPass.t3d"

# The properties below are copied from the real actors, so a fixture change means the level changed.
T3D_HEAD = """Begin Map
Begin Actor Class=LevelInfo Name=LevelInfo0
    TimeSeconds=617.883972
    Title="KF-MountainPass_Day"
    BloomContrast=4.000000
    BloomBlurMult=0.750000
    BloomRatio=0.300000
    BloomRatioMinimum=0.300000
    BloomRatioMaximum=0.400000
    DistanceFogColor=(B=0,G=0,R=0)
    DistanceFogStart=-3000.000000
    DistanceFogEnd=12000.000000
    bNoKFColorCorrection=True
End Actor
Begin Actor Class=ZoneInfo Name=ZoneInfo2
    bTerrainZone=True
    bDistanceFog=True
    AmbientVector=(X=0.066961,Y=0.066961,Z=0.066961)
    AmbientBrightness=2
    DistanceFogColor=(B=62,G=65,R=67)
    DistanceFogStart=-2000.000000
    DistanceFogEnd=10000.000000
    bNewKFColorCorrection=True
    KFOverlayColor=(B=128,G=128,R=128)
    Region=(Zone=ZoneInfo'KF-MountainPass.ZoneInfo2',iLeaf=679,ZoneNumber=8)
    Location=(X=5036.081055,Y=-3572.592285,Z=388.000000)
End Actor
Begin Actor Class=SkyZoneInfo Name=SkyZoneInfo1
    bDistanceFog=True
    AmbientHue=30
    AmbientSaturation=200
    DistanceFogColor=(B=83,G=114,R=121)
    DistanceFogStart=0.000000
    DistanceFogEnd=2000.000000
    bNoKFColorCorrection=True
    bNewKFColorCorrection=True
    Region=(Zone=SkyZoneInfo'KF-MountainPass.SkyZoneInfo1',iLeaf=708,ZoneNumber=9)
    Location=(X=16894.085938,Y=-2048.339844,Z=-48.000000)
    DrawScale=0.500000
End Actor
Begin Actor Class=Sunlight Name=Sunlight6
    LightHue=29
    LightSaturation=50
    LightBrightness=160.000000
    Region=(Zone=ZoneInfo'KF-MountainPass.ZoneInfo7',iLeaf=697,ZoneNumber=1)
    Location=(X=126.646896,Y=-615.257385,Z=1988.356445)
    Rotation=(Pitch=-5304,Yaw=-6760)
    DrawScale3D=(X=4.000000,Y=4.000000,Z=4.000000)
End Actor
Begin Actor Class=Sunlight Name=Sunlight7
    LightHue=45
    LightSaturation=220
    LightBrightness=8.000000
    Region=(Zone=ZoneInfo'KF-MountainPass.ZoneInfo7',iLeaf=697,ZoneNumber=1)
    Location=(X=196.696609,Y=-619.848145,Z=1988.356445)
    Rotation=(Pitch=-5304,Yaw=-27488)
    DrawScale3D=(X=2.000000,Y=2.000000,Z=2.000000)
End Actor
Begin Actor Class=StaticMeshActor Name=StaticMeshActor287
    StaticMesh=StaticMesh'HemispheresSM.BasicHEM.krasnyi_HEM'
    bAcceptsProjectors=False
    Region=(Zone=SkyZoneInfo'KF-MountainPass.SkyZoneInfo1',iLeaf=708,ZoneNumber=9)
    Location=(X=16896.000000,Y=-2048.000000,Z=-352.000000)
    Rotation=(Yaw=-23552)
    Skins(0)=Texture'KF-MountainPass.GUP-MountainSky'
    AmbientGlow=32
    bShadowCast=False
End Actor
Begin Actor Class=StaticMeshActor Name=StaticMeshActor3406
    StaticMesh=StaticMesh'HemispheresSM.FogRing.Hedgehog_fogring2'
    Region=(Zone=SkyZoneInfo'KF-MountainPass.SkyZoneInfo1',iLeaf=708,ZoneNumber=9)
    Location=(X=16896.994141,Y=-2044.000000,Z=-65.000809)
    Rotation=(Pitch=-32768)
    DrawScale3D=(X=0.050000,Y=0.050000,Z=0.100000)
    Skins(0)=Texture'KF-MountainPass.GUP-MountainFogRing2'
    AmbientGlow=170
    ScaleGlow=0.000000
    bShadowCast=False
End Actor
Begin Actor Class=StaticMeshActor Name=StaticMeshActor3407
    StaticMesh=StaticMesh'HemispheresSM.FogRing.Hedgehog_fogring2'
    Region=(Zone=SkyZoneInfo'KF-MountainPass.SkyZoneInfo1',iLeaf=708,ZoneNumber=9)
    Location=(X=16897.000000,Y=-2044.000000,Z=-65.000000)
    DrawScale3D=(X=0.050000,Y=0.050000,Z=0.100000)
    Skins(0)=Texture'KF-MountainPass.GUP-MountainFogRing2'
    AmbientGlow=170
    ScaleGlow=0.000000
    bShadowCast=False
End Actor
Begin Actor Class=StaticMeshActor Name=StaticMeshActor3216
    StaticMesh=StaticMesh'KF-MountainPass.GUP-OuterTrees'
    CullDistance=6000.000000
    Region=(Zone=SkyZoneInfo'KF-MountainPass.SkyZoneInfo1',iLeaf=708,ZoneNumber=9)
    Location=(X=16908.000000,Y=-2100.000000,Z=-46.000000)
    DrawScale3D=(X=0.005000,Y=0.005000,Z=0.005000)
    AmbientGlow=30
    ScaleGlow=0.500000
    bShadowCast=False
End Actor
Begin Actor Class=StaticMeshActor Name=StaticMeshActor3229
    StaticMesh=StaticMesh'KF-MountainPass.GUP-OuterHill'
    CullDistance=6000.000000
    Region=(Zone=SkyZoneInfo'KF-MountainPass.SkyZoneInfo1',iLeaf=708,ZoneNumber=9)
    Location=(X=16920.000000,Y=-2096.000000,Z=-46.000000)
    DrawScale3D=(X=0.005000,Y=0.005000,Z=0.005000)
    ScaleGlow=0.500000
    bShadowCast=False
End Actor
Begin Actor Class=StaticMeshActor Name=StaticMeshActor2026
    StaticMesh=StaticMesh'HemispheresSM.FogRing.Hedgehog_fogring2'
    Region=(Zone=ZoneInfo'KF-MountainPass.ZoneInfo7',iLeaf=577,ZoneNumber=1)
    Location=(X=1145.000000,Y=-392.000000,Z=-1839.000000)
    DrawScale3D=(X=12.000000,Y=11.000000,Z=8.000000)
    Skins(0)=Texture'KF-MountainPass.GUP-MountainFogRing2'
    AmbientGlow=150
    ScaleGlow=0.000000
    bShadowCast=False
    bCollideActors=False
End Actor
Begin Actor Class=Emitter Name=Emitter9
    Opacity=0.100000
    DrawStyle=PTDS_Brighten
    Texture=Texture'KFX.KFSmoke'
    Group="None,Emitters_RoadHaze"
    Region=(Zone=ZoneInfo'KF-MountainPass.ZoneInfo7',iLeaf=848,ZoneNumber=1)
End Actor
Begin Actor Class=Emitter Name=Emitter12
    Opacity=0.050000
    MaxParticles=6
    Texture=Texture'KFX.KFSmoke'
    Group="None,RoadFogEmitters"
End Actor
Begin Actor Class=Emitter Name=Emitter13
    Opacity=0.200000
    Texture=Texture'KFX.KFFlame'
End Actor
Begin Actor Class=Light Name=Light292
    LightHue=21
    LightSaturation=0
    LightBrightness=100.000000
    LightRadius=4.000000
    Region=(Zone=SkyZoneInfo'KF-MountainPass.SkyZoneInfo1',iLeaf=708,ZoneNumber=9)
    Location=(X=16193.528320,Y=-1472.381226,Z=68.000000)
End Actor
Begin Actor Class=Light Name=Light300
    LightHue=27
    LightSaturation=200
    LightBrightness=0.000000
    LightRadius=64.000000
End Actor
End Map
"""


def test_level_bloom_and_its_own_fog_defaults_come_from_levelinfo():
    record = lighting.parse_lighting(T3D_HEAD)

    assert record["level"]["bloom"] == {"contrast": 4.0, "blur_mult": 0.75, "ratio": 0.3, "ratio_min": 0.3, "ratio_max": 0.4}
    assert record["level"]["color_correction"] is False
    assert record["level"]["fog"] == {"color": (0.0, 0.0, 0.0), "start": -115.5, "end": 462.0}


def test_zone_fog_and_ambient_are_moved_into_port_units():
    record = lighting.parse_lighting(T3D_HEAD)

    zone = record["zones"][0]
    assert zone["name"] == "ZoneInfo2" and zone["zone_number"] == 8
    assert zone["terrain"] is True and zone["distance_fog"] is True
    assert zone["fog"]["color"] == pytest.approx((67 / 255, 65 / 255, 62 / 255))
    assert zone["fog"]["start"] == pytest.approx(-77.0) and zone["fog"]["end"] == pytest.approx(385.0)
    assert zone["ambient"]["brightness"] == pytest.approx(2 / 255)
    assert zone["ambient"]["vector"] == pytest.approx((0.066961, 0.066961, 0.066961))
    assert zone["overlay_color"] == pytest.approx((0.5019607843137255,) * 3)
    assert zone["color_correction"] is True


def test_the_playable_zones_all_ask_for_the_same_fog_so_one_setting_covers_the_level():
    record = lighting.parse_lighting(T3D.read_text(errors="replace"))

    assert len(record["zones"]) == 11
    settings = {(zone["fog"]["color"], zone["fog"]["start"], zone["fog"]["end"]) for zone in record["zones"]}
    assert len(settings) == 1
    color, start, end = settings.pop()
    assert color == pytest.approx((67 / 255, 65 / 255, 62 / 255))
    assert (start, end) == pytest.approx((-77.0, 385.0))
    ambient = {zone["name"]: zone["ambient"]["brightness"] for zone in record["zones"]}
    assert set(ambient.values()) == {0.0, 2 / 255}
    assert ambient["ZoneInfo7"] == 0.0  # the big outdoor zone has no ambient term at all: its light is baked
    assert all(zone["distance_fog"] for zone in record["zones"])


def test_sky_zone_fogs_warmer_and_closer_than_the_playable_zones():
    sky = lighting.parse_lighting(T3D_HEAD)["sky"]

    assert sky["name"] == "SkyZoneInfo1" and sky["zone_number"] == 9
    assert sky["fog"]["color"] == pytest.approx((121 / 255, 114 / 255, 83 / 255))
    assert sky["fog"]["start"] == pytest.approx(0.0) and sky["fog"]["end"] == pytest.approx(77.0)
    assert sky["ambient"]["hue"] == 30 and sky["ambient"]["saturation"] == 200


def test_sky_zone_geometry_is_recorded_as_sky_not_as_world_props():
    sky = lighting.parse_lighting(T3D_HEAD)["sky"]

    assert [part["mesh"] for part in sky["parts"]] == [
        "HemispheresSM.BasicHEM.krasnyi_HEM",
        "HemispheresSM.FogRing.Hedgehog_fogring2",
        "HemispheresSM.FogRing.Hedgehog_fogring2",
        "KF-MountainPass.GUP-OuterTrees",
        "KF-MountainPass.GUP-OuterHill",
    ]
    dome, ring, _, trees, hill = sky["parts"]
    assert dome["skin"] == "KF-MountainPass.GUP-MountainSky"
    assert dome["ambient_glow"] == pytest.approx(32 / 255) and dome["scale_glow"] == pytest.approx(1.0)
    assert dome["rotation"] == (0, -23552, 0)
    assert ring["skin"] == "KF-MountainPass.GUP-MountainFogRing2"
    assert ring["ambient_glow"] == pytest.approx(170 / 255) and ring["scale_glow"] == 0.0
    assert ring["draw_scale"] == pytest.approx((0.05, 0.05, 0.10)) and ring["rotation"] == (-32768, 0, 0)
    assert trees["ambient_glow"] == pytest.approx(30 / 255) and trees["scale_glow"] == pytest.approx(0.5)
    assert trees["cull_distance"] == pytest.approx(6000.0)
    assert hill["ambient_glow"] == 0.0 and hill["skin"] is None


def test_the_sky_parts_sit_around_the_sky_zone_origin_the_original_draws_them_from():
    sky = lighting.parse_lighting(T3D_HEAD)["sky"]

    origin, parts = sky["origin"], sky["parts"]
    assert origin == pytest.approx([3.85 * -2048.339844 / 100, 3.85 * -48.0 / 100, 3.85 * 16894.085938 / 100])
    dome, ring = parts[0], parts[1]
    assert dome["offset"] == pytest.approx(
        [3.85 * 0.339844 / 100, 3.85 * (-352.0 + 48.0) / 100, 3.85 * (16896.0 - 16894.085938) / 100]
    )
    assert math.dist(ring["offset"], (0.0, 0.0, 0.0)) < math.dist(dome["offset"], (0.0, 0.0, 0.0))


def test_fog_rings_inside_a_playable_zone_are_recorded_separately_from_the_sky():
    record = lighting.parse_lighting(T3D_HEAD)

    card = record["fog_cards"][0]
    assert card["mesh"] == "HemispheresSM.FogRing.Hedgehog_fogring2"
    assert card["zone"] == 1 and card["zone_name"] == "ZoneInfo7"
    assert card["skin"] == "KF-MountainPass.GUP-MountainFogRing2"
    assert card["ambient_glow"] == pytest.approx(150 / 255)
    assert card["location"][1] == pytest.approx(3.85 * -1839.0 / 100)  # below the playable ground: the valley floor
    assert [part["mesh"] for part in record["sky"]["parts"]].count("HemispheresSM.FogRing.Hedgehog_fogring2") == 2


def test_emitters_are_counted_by_the_group_the_level_hides_them_in():
    record = lighting.parse_lighting(T3D_HEAD)

    assert record["emitters"] == {
        "Emitters_RoadHaze": {"count": 1, "opacity": 0.1, "draw_style": "PTDS_Brighten", "texture": "KFX.KFSmoke"},
        "RoadFogEmitters": {"count": 1, "opacity": 0.05, "draw_style": None, "texture": "KFX.KFSmoke"},
    }


def test_unreal_hue_saturation_and_brightness_become_a_color():
    assert lighting.ue_rgb(0, 255, 255) == pytest.approx((1.0, 0.0, 0.0))
    assert lighting.ue_rgb(85, 255, 255) == pytest.approx((0.0, 1.0, 0.0), abs=0.01)
    assert lighting.ue_rgb(170, 255, 255) == pytest.approx((0.0, 0.0, 1.0), abs=0.01)
    assert lighting.ue_rgb(29, 0, 128) == pytest.approx((0.5019607843137255,) * 3)
    assert lighting.ue_rgb(29, 255, 0) == (0.0, 0.0, 0.0)
    assert lighting.ue_rgb(30, 200, 255)[0] > lighting.ue_rgb(30, 200, 255)[2]  # the sky zone's warm ambient


def test_sunlight_carries_its_color_separate_from_its_strength():
    sun = lighting.parse_lighting(T3D_HEAD)["suns"][0]

    assert sun["name"] == "Sunlight6"
    assert sun["color"] == pytest.approx(lighting.ue_rgb(29, 50, 255))
    assert sun["strength"] == pytest.approx(160 / 255)
    assert sun["hue"] == 29 and sun["saturation"] == 50


def test_sunlight_direction_follows_its_pitch_and_yaw_in_port_axes():
    sun = lighting.parse_lighting(T3D_HEAD)["suns"][0]

    pitch = -5304 * math.tau / 65536
    x, y, z = sun["direction"]
    assert math.hypot(x, y, z) == pytest.approx(1.0)
    assert y == pytest.approx(math.sin(pitch))
    assert math.hypot(x, z) == pytest.approx(math.cos(pitch))
    assert math.atan2(x, z) == pytest.approx(-6760 * math.tau / 65536, abs=1e-9)


def test_the_sun_shares_the_axes_every_prop_uses():
    assert lighting.sun_direction(0, 0) == pytest.approx((0.0, 0.0, 1.0))
    assert lighting.sun_direction(0, 16384) == pytest.approx((1.0, 0.0, 0.0))
    assert lighting.sun_direction(-16384, 0) == pytest.approx((0.0, -1.0, 0.0))
    assert lighting.sun_direction(0, 0, 32768) == pytest.approx((0.0, 0.0, 1.0))


def test_a_level_without_the_actors_invents_no_light():
    sparse = """Begin Actor Class=ZoneInfo Name=ZoneInfo7
    bTerrainZone=True
    bDistanceFog=True
    DistanceFogColor=(B=62,G=65,R=67)
End Actor
Begin Actor Class=Light Name=Light1
    LightBrightness=0.000000
End Actor
Begin Actor Class=Light Name=Light2
    LightBrightness=16.000000
End Actor
End Map
"""
    record = lighting.parse_lighting(sparse)

    zone = record["zones"][0]
    assert zone["ambient"] == {"brightness": 0.0, "vector": (0.0, 0.0, 0.0)}
    assert zone["fog"]["start"] is None and zone["fog"]["end"] is None
    assert record["sky"] == {
        "name": None,
        "zone_number": None,
        "origin": None,
        "fog": {"color": None, "start": None, "end": None},
        "ambient": {"hue": None, "saturation": None},
        "parts": [],
    }
    assert record["suns"] == []
    assert record["fog_cards"] == []
    assert record["lights"] == {"count": 2, "lit": 1, "brightness_sum": 16.0, "radius_max": None}


def test_the_point_lights_that_survive_are_counted_with_their_reach():
    lights = lighting.parse_lighting(T3D_HEAD)["lights"]

    assert lights["count"] == 2
    assert lights["lit"] == 1
    assert lights["brightness_sum"] == pytest.approx(100.0)
    assert lights["radius_max"] == pytest.approx(64.0 * lighting.SCALE)


def test_port_lighting_picks_one_fog_band_one_key_sun_and_an_ambient_floor():
    record = lighting.parse_lighting(T3D.read_text(errors="replace"))

    port = lighting.port_lighting(record)

    assert port["fog_color"] == pytest.approx((67 / 255, 65 / 255, 62 / 255))
    assert (port["fog_start"], port["fog_end"]) == pytest.approx((-77.0, 385.0))
    key = max(record["suns"], key=lambda sun: sun["strength"])
    assert port["sun_color"] == pytest.approx(key["color"])
    assert port["sun_strength"] == pytest.approx(key["strength"] * lighting.SUN_SCALE)
    assert 0.0 < port["ambient"] < 1.0


def test_shadowed_faces_keep_a_share_of_the_sun_because_the_port_bakes_no_lightmap():
    """With no lightmap, a one-sided Lambert term leaves every surface facing away from the sun pure black.

    Card foliage is the worst case: its quads face all directions, so half of them went black in the lake and
    trader views while the original's baked light kept them a dark but readable brown-green.
    """
    port = lighting.port_lighting(lighting.parse_lighting(T3D.read_text(errors="replace")))

    assert 0.0 < lighting.SUN_FILL <= 1.0
    assert port["sun_fill"] == pytest.approx(lighting.SUN_FILL)


def test_the_key_light_is_weakened_and_the_ambient_raised_because_a_lambert_term_is_not_a_lightmap():
    """Calibrated against the six verified poses, not guessed.

    The T3D's Sunlight asks for brightness 160 of 255, but in the original almost all of that arrives through the
    baked lightmap, which the port has no substitute for. Drawing it as a real directional light at full strength
    doubled the shading contrast of open ground (the port's p10-to-p90 spread at `spawn` lower was 2.5x where the
    native measures 1.4x) and left the sun-facing ground 2.3x over. Fitting the two port constants over the 18
    measured regions lands on ambient 0.50 with the sun at 40% strength: rmse of the log ratio 0.304, against
    0.369 with the sun at full strength.
    """
    record = lighting.parse_lighting(T3D.read_text(errors="replace"))
    port = lighting.port_lighting(record)
    key = max(record["suns"], key=lambda sun: sun["strength"])

    assert 0.0 < lighting.SUN_SCALE < 1.0
    assert port["sun_strength"] == pytest.approx(key["strength"] * lighting.SUN_SCALE)
    assert key["strength"] == pytest.approx(160 / 255)  # the record keeps what the level actually asked for


def test_port_lighting_points_at_the_sun_so_upward_normals_can_catch_it():
    """The record stores the beam direction, which points down; a Lambert term needs the way back up to the sun."""
    record = lighting.parse_lighting(T3D.read_text(errors="replace"))
    port = lighting.port_lighting(record)

    key = max(record["suns"], key=lambda sun: sun["strength"])
    assert port["sun_direction"] == pytest.approx([-component for component in key["direction"]])
    assert port["sun_direction"][1] > 0
    assert math.hypot(*port["sun_direction"]) == pytest.approx(1.0)


def test_port_lighting_carries_the_sky_zones_own_fog_for_the_sky_pieces():
    """The sky zone fogs from 0 to 2000 units in warm tan, not the world's gray from a negative start."""
    port = lighting.port_lighting(lighting.parse_lighting(T3D_HEAD))

    assert port["sky_fog_color"] == pytest.approx((121 / 255, 114 / 255, 83 / 255))
    assert (port["sky_fog_start"], port["sky_fog_end"]) == pytest.approx((0.0, 2000 * lighting.SCALE))


def test_the_sky_tint_is_the_sky_zones_warm_ambient_light_shared_toward_white_and_scaled():
    """The sky zone's ambient (hue 30, saturation 200) is orange; the original's sky reads only mildly warm.

    Share and scale are fitted to the geometric-mean native/port channel ratios over the six upper regions
    (0.93, 0.79, 0.66 against the untinted dome), the same way AMBIENT_FLOOR is fitted.
    """
    port = lighting.port_lighting(lighting.parse_lighting(T3D_HEAD))
    warm = lighting.ue_rgb(30, 200, 255)

    assert 0.0 < lighting.SKY_TINT_SHARE < 1.0 and 0.0 < lighting.SKY_TINT_SCALE <= 1.0
    expected = [lighting.SKY_TINT_SCALE * (1 - lighting.SKY_TINT_SHARE + lighting.SKY_TINT_SHARE * c) for c in warm]
    assert port["sky_tint"] == pytest.approx(expected)
    assert port["sky_tint"][0] > port["sky_tint"][1] > port["sky_tint"][2]


def test_the_shader_multiplies_sky_pieces_by_the_sky_tint():
    builder, shader = pack_sources()

    assert "_Kf1SkyTint" in shader and "_Kf1SkyTint" in builder
    assert "result.rgb *= _Kf1SkyTint.rgb" in shader


def test_the_sky_glow_faces_the_suns_azimuth_rather_than_the_beam():
    """The original paints its warmth in the sun's bearing, not along the Sunlight beam.

    Back-projecting the warmest sky pixels of the four open-sky poses puts them at azimuth -35 to -63,
    which brackets the beam's -52.9, while the beam itself sits at elevation +29.1. A lobe aimed at the
    beam warms high sky the original keeps neutral, so the glow takes the beam's bearing and leaves its
    height to the band.
    """
    port = lighting.port_lighting(lighting.parse_lighting(T3D_HEAD))
    beam = port["sun_direction"]

    direction = port["sun_glow_direction"]
    planar = math.hypot(beam[0], beam[2])
    assert direction[1] == pytest.approx(0.0)
    assert math.hypot(direction[0], direction[2]) == pytest.approx(1.0)
    assert direction[0] * beam[0] / planar + direction[2] * beam[2] / planar == pytest.approx(1.0)
    assert direction[1] < beam[1]


def test_the_sky_glow_warms_a_band_of_sky_just_above_the_horizon():
    """The warmth sits in a band of sky a few degrees tall, not on the horizon line and not at the beam.

    Back-projecting the original's sky pixel by pixel, its added red-minus-green is strongest about two degrees
    above the terrain line, falls to a third of that by nine degrees, and is gone by eighteen. A band peaked on the
    horizon would warm the silhouettes the original leaves neutral, and one that followed the beam would warm high
    sky the original keeps neutral.
    """
    azimuth_power, amplitude = lighting.SUN_GLOW_SHAPE
    center, width = lighting.SUN_GLOW_BAND
    port = lighting.port_lighting(lighting.parse_lighting(T3D_HEAD))

    assert azimuth_power > 1.0 and amplitude > 0.0
    assert 0.0 <= center < 0.15 and 0.0 < width < 0.4
    assert port["sun_glow_shape"] == pytest.approx(list(lighting.SUN_GLOW_SHAPE))
    assert port["sun_glow_band"] == pytest.approx([center, width])
    red, green, blue = port["sun_glow_color"]
    assert red > green > blue > 1.0  # every channel rises toward the original's halo, red most: that is the warmth


def test_the_sky_glow_is_inert_for_a_level_that_has_no_sun():
    port = lighting.port_lighting(lighting.parse_lighting("Begin Actor Class=LevelInfo Name=LevelInfo0\nEnd Actor\n"))

    assert port["sun_glow_direction"] is None
    assert port["sun_glow_color"] == pytest.approx([1.0, 1.0, 1.0])
    assert port["sun_glow_shape"] == pytest.approx([0.0, 0.0])
    assert port["sun_glow_band"] == pytest.approx([0.0, 0.0])


def test_the_sky_glow_reaches_only_the_dome_and_is_an_identity_when_unbound():
    """The dome's glow lives in the sky branch and defaults to a no-op."""
    builder, shader = pack_sources()

    sky_branch = shader.rsplit("if (_Kf1Sky)", 1)[1].split("if (_HasEmission)")[0]
    assert "result.rgb *= _Kf1SkyTint.rgb" in sky_branch
    for property_name in ("_Kf1SunGlow", "_Kf1SunGlowShape", "_Kf1SunGlowDirection", "_Kf1SunGlowBand"):
        assert property_name in shader and property_name in builder
    assert 'Vector) = (0, 0, 0, 0)' in shader and 'Color) = (1, 1, 1, 0)' in shader
    assert "float3 ray = normalize(i.worldPos - _WorldSpaceCameraPos)" in sky_branch
    assert "result.rgb *= 1 + glow * (_Kf1SunGlow.rgb - 1)" in sky_branch
    assert "exp(" in sky_branch and "abs(ray.y)" in sky_branch
    assert "saturate(1 - abs(ray.y)" not in sky_branch  # the band is a fitted curve, not a triangle on the horizon


def test_port_lighting_has_no_sky_fog_when_the_level_has_no_sky_zone():
    port = lighting.port_lighting(lighting.parse_lighting("Begin Actor Class=LevelInfo Name=LevelInfo0\nEnd Actor\n"))

    assert (port["sky_fog_color"], port["sky_fog_start"], port["sky_fog_end"]) == (None, None, None)
    assert port["sky_tint"] is None


def test_actor_ambient_glow_is_bound_with_a_zero_default():
    builder, shader = pack_sources()

    assert 'material.SetFloat("_Kf1AmbientGlow", spec.ambientGlow / 255f);' in builder
    assert '_Kf1AmbientGlow ("Actor ambient glow", Range(0, 1)) = 0' in shader


def test_port_lighting_falls_back_to_the_level_fog_when_no_zone_asks_for_one():
    record = lighting.parse_lighting("Begin Actor Class=LevelInfo Name=LevelInfo0\nEnd Actor\n")

    port = lighting.port_lighting(record)

    assert port["fog_color"] is None
    assert (port["fog_start"], port["fog_end"]) == (None, None)
    assert port["sun_direction"] is None and port["sun_strength"] == 0.0


def test_port_lighting_is_what_the_pack_binder_writes_into_the_materials():
    """The shader reads these names, so a renamed key is a silently unlit pack."""
    port = lighting.port_lighting(lighting.parse_lighting(T3D_HEAD))

    assert set(port) == {
        "fog_color",
        "fog_start",
        "fog_end",
        "sun_direction",
        "sun_color",
        "sun_strength",
        "ambient",
        "sun_fill",
        "sky_fog_color",
        "sky_fog_start",
        "sky_fog_end",
        "sky_tint",
        "sun_glow_direction",
        "sun_glow_color",
        "sun_glow_shape",
        "sun_glow_band",
    }
    builder = (REPO / "unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs").read_text()
    shader = (REPO / "unity/pack-authoring/Assets/Kf1Surface.shader").read_text()
    for property_name in (
        "_Kf1FogColor",
        "_Kf1FogRange",
        "_Kf1SunDir",
        "_Kf1SunColor",
        "_Kf1SunStrength",
        "_Kf1Ambient",
        "_Kf1Lighting",
        "_Kf1Fill",
    ):
        assert property_name in shader, property_name
        assert property_name in builder, property_name
    assert "lighting.json" in builder
    # the build log has to say what it bound, or a stale lighting.json is invisible
    assert "zone lighting" in builder
    # the shadowed hemisphere keeps a fraction of the key light instead of falling to black
    assert "* _Kf1Fill" in shader


def test_the_additive_terrain_layers_take_the_zone_lighting_because_their_weights_sum_to_one():
    """Each terrain layer is its own additive pass, so one scalar on every pass is that scalar applied once.

    Lit on the base pass only, the five layers above it added their texture at full strength, and those layers
    carry most of the ground: the open ground at `spawn` measured 2.26x the native because nothing multiplied it
    down, and no fog reached it either.
    """
    builder = (REPO / "unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs").read_text()

    assert 'spec.alphaMode is "OPAQUE" or "MASK" or "ADD"' in builder


def test_the_fog_of_a_weighted_terrain_pass_is_scaled_by_its_weight_so_the_layers_add_it_once():
    """Lerping each splat pass toward the whole fog color adds the fog once per layer where layers overlap."""
    builder = (REPO / "unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs").read_text()
    shader = (REPO / "unity/pack-authoring/Assets/Kf1Surface.shader").read_text()

    assert "public bool weightedFog;" in builder
    assert 'material.SetFloat("_Kf1FogWeighted", spec.weightedFog ? 1 : 0);' in builder
    assert "_Kf1FogWeighted" in shader
    assert "lerp(result.rgb, _Kf1FogColor.rgb * fogWeight, fog)" in shader
    assert "lerp(1, i.color.r, _Kf1FogWeighted)" in shader


def test_unity_material_settings_uses_the_names_the_builder_deserializes():
    port = lighting.unity_material_settings(lighting.parse_lighting(T3D_HEAD))

    assert set(port) == {
        "fogColor",
        "fogStart",
        "fogEnd",
        "sunDirection",
        "sunColor",
        "sunStrength",
        "ambient",
        "sunFill",
        "skyFogColor",
        "skyFogStart",
        "skyFogEnd",
        "skyTint",
        "sunGlowDirection",
        "sunGlowColor",
        "sunGlowShape",
        "sunGlowBand",
    }
    assert port["fogColor"] == pytest.approx((67 / 255, 65 / 255, 62 / 255))
    assert port["sunStrength"] == pytest.approx(160 / 255 * lighting.SUN_SCALE)
    builder = (REPO / "unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs").read_text()
    for name in port:
        assert f"public float[] {name};" in builder or f"public float {name};" in builder, name


def padded_frame():
    image = Image.new("RGB", (40, 20), (0, 0, 0))
    for x in range(4, 24):
        for y in range(2, 12):
            image.putpixel((x, y), (10, 140, 250))
    return image


def test_active_viewport_ignores_the_capture_padding():
    assert lighting.active_viewport(padded_frame()) == (4, 2, 24, 12)


def test_an_all_black_frame_is_not_a_viewport():
    with pytest.raises(ValueError, match="padding threshold"):
        lighting.active_viewport(Image.new("RGB", (8, 8), (0, 0, 0)))


def test_region_luma_uses_rec601_weights_over_the_box():
    image = Image.new("RGB", (2, 1), (255, 0, 0))
    image.putpixel((1, 0), (0, 255, 0))

    assert lighting.region_luma(image, (0, 0, 1, 1)) == pytest.approx(0.299)
    assert lighting.region_luma(image) == pytest.approx((0.299 + 0.587) / 2)
    assert lighting.region_luma(Image.new("RGB", (1, 1), (255, 255, 255))) == pytest.approx(1.0)


def test_region_means_separates_a_hue_error_from_a_brightness_error():
    image = Image.new("RGB", (2, 1), (200, 100, 50))
    image.putpixel((1, 0), (200, 100, 50))

    assert lighting.region_means(image) == pytest.approx((200 / 255, 100 / 255, 50 / 255))
    assert lighting.region_luma(image) == pytest.approx(0.299 * 200 / 255 + 0.587 * 100 / 255 + 0.114 * 50 / 255)


def test_an_empty_region_is_an_error():
    with pytest.raises(ValueError, match="Empty region"):
        lighting.region_luma(Image.new("RGB", (4, 4)), (1, 1, 1, 3))
    with pytest.raises(ValueError, match="Empty region"):
        lighting.region_means(Image.new("RGB", (4, 4)), (1, 1, 3, 1))


def test_padding_drops_the_whole_frame_mean_below_the_viewport_mean():
    image = padded_frame()
    viewport = lighting.active_viewport(image)

    assert lighting.region_luma(image) < lighting.region_luma(image, viewport)


def side_frames():
    """Native and port frames of one pose: the port sky is far brighter, the ground matches."""
    native = Image.new("RGB", (40, 20), (0, 0, 0))
    port = Image.new("RGB", (20, 10), (0, 0, 0))
    for image, sky, ground in ((native, (30, 40, 50), (60, 60, 60)), (port, (200, 220, 240), (60, 60, 60))):
        width, height = image.size
        for x in range(width):
            for y in range(height):
                image.putpixel((x, y), sky if y < height // 2 else ground)
    return native, port


def test_port_capture_commands_aim_the_port_camera_where_the_original_stood(tmp_path):
    record = tmp_path / "verified-poses.json"
    record.write_text(
        json.dumps(
            [
                {"id": "spawn", "port": {"camera_position": [-65.8, 39.2, 46.5], "forward": [0.0, 0.0, 1.0], "up": [0, 1, 0]}},
                {"id": "trader", "port": {"camera_position": [0.0, 1.0, 2.0], "forward": [0.0, 0.5, 0.866], "up": [0, 1, 0]}},
            ]
        )
    )

    lines = lighting.port_capture_commands(record, "shots")

    assert lines[:4] == [
        "uv run scripts/run.py editor off",
        "uv run scripts/run.py spawns off",
        "uv run scripts/run.py hud off",
        "uv run scripts/run.py teleport 400.000 20.000 400.000",
    ]
    assert lines[4:] == [
        "uv run scripts/run.py camera -65.800 39.200 46.500 --rot -0.000 0.000 0",
        "uv run scripts/run.py screenshot shots/spawn.png",
        "uv run scripts/run.py query-objects Camera --fields fieldOfView"
        " | uv run python scripts/kf1_lighting.py --frame shots/spawn.png --side port --pitch 0.00"
        " --record-camera shots/spawn.camera.json",
        "uv run scripts/run.py camera 0.000 1.000 2.000 --rot -30.000 0.000 0",
        "uv run scripts/run.py screenshot shots/trader.png",
        "uv run scripts/run.py query-objects Camera --fields fieldOfView"
        " | uv run python scripts/kf1_lighting.py --frame shots/trader.png --side port --pitch 30.00"
        " --record-camera shots/trader.camera.json",
    ]


def test_compare_capture_can_take_the_port_frames_from_a_fresh_capture(tmp_path):
    """Lighting work re-shoots the port side only, so the comparison has to accept a new port directory."""
    native, port = side_frames()
    oracle = tmp_path / "oracle"
    (oracle / "guest-native" / "png").mkdir(parents=True)
    (oracle / "replay-final" / "shots").mkdir(parents=True)
    (oracle / "replay-final" / "port").mkdir(parents=True)
    native.save(oracle / "guest-native" / "png" / "spawn.png")
    port.save(oracle / "replay-final" / "shots" / lighting.WINE_SHOTS["spawn"])
    port.save(oracle / "replay-final" / "port" / "spawn.png")
    fresh = tmp_path / "reshoot"
    fresh.mkdir()
    Image.new("RGB", (20, 10), (51, 51, 51)).save(fresh / "spawn.png")
    frames = {
        oracle / "guest-native" / "png" / "spawn.png": native_camera(),
        oracle / "replay-final" / "shots" / lighting.WINE_SHOTS["spawn"]: native_camera(viewport=(0, 0, 20, 10)),
        oracle / "replay-final" / "port" / "spawn.png": port_camera(),
        fresh / "spawn.png": port_camera(),
    }
    for frame, camera in frames.items():
        lighting.camera_path(frame).write_text(json.dumps(camera))

    accepted = lighting.compare_capture(oracle, poses=["spawn"])
    rows = lighting.compare_capture(oracle, poses=["spawn"], port_dir=fresh)

    assert {row["pose"] for row in rows} == {"spawn"}
    assert all(row["sides"]["port"]["luma"] == pytest.approx(0.2, abs=1e-3) for row in rows)
    assert any(abs(row["sides"]["port"]["luma"] - 0.2) > 0.01 for row in accepted)


def test_cameras_that_share_no_elevation_are_an_error_not_an_empty_table():
    """A mismatched pose pair has to fail loudly rather than report a band nobody can see."""
    with pytest.raises(ValueError, match="no ray can be matched"):
        lighting.shared_bands({"native": native_camera(pitch=-80.0), "port": port_camera(pitch=80.0)})


def test_pose_measurements_report_each_side_inside_its_own_viewport(tmp_path):
    """The guest capture pads its canvas, so a band has to be placed relative to the rendered pixels."""
    native, port = side_frames()
    padded = Image.new("RGB", (80, 40), (0, 0, 0))
    padded.paste(native, (10, 6))
    native_path, port_path = tmp_path / "native.png", tmp_path / "port.png"
    padded.save(native_path)
    port.save(port_path)
    cameras = {"native": native_camera(), "port": port_camera()}

    rows = lighting.pose_measurements("spawn", {"native": native_path, "port": port_path}, cameras)

    band = lighting.shared_bands(cameras)[0]
    left, top, right, bottom = lighting.band_box(native_camera(), band)
    assert [row["region"] for row in rows] == list(lighting.RAY_REGIONS)
    assert rows[0]["viewport"] == {"native": (10, 6, 50, 26), "port": (0, 0, 20, 10)}
    assert rows[0]["sides"]["native"]["luma"] == pytest.approx(
        lighting.region_luma(native, (round(left * 40), round(top * 20), round(right * 40), round(bottom * 20)))
    )
    assert rows[0]["sides"]["native"]["luma"] != pytest.approx(lighting.region_luma(padded))
    assert rows[0]["port_ratio"] == pytest.approx(rows[0]["sides"]["port"]["luma"] / rows[0]["sides"]["native"]["luma"])


def pack_sources():
    builder = (REPO / "unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs").read_text()
    shader = (REPO / "unity/pack-authoring/Assets/Kf1Surface.shader").read_text()
    return builder, shader


def test_the_shader_pins_sky_pieces_to_the_camera_behind_everything_without_touching_other_materials():
    """Everything lives in the kf1 bundle's own shader, so no other map or the HUD can be moved by it."""
    builder, shader = pack_sources()

    assert "_Kf1Sky (" in shader
    assert "if (_Kf1Sky)" in shader
    assert "mul((float3x3)unity_ObjectToWorld, v.vertex.xyz) + _WorldSpaceCameraPos" in shader
    assert "UNITY_REVERSED_Z" in shader  # the sky sits on the far plane, so the world always draws over it
    assert 'material.SetFloat("_Kf1Sky", 1);' in builder
    assert "RenderSettings" not in builder


def test_sky_pieces_never_write_depth_and_draw_after_the_games_own_skybox():
    """The skybox draws after the opaque queue at far-plane depth, so a sky queued before it is painted over."""
    builder, _ = pack_sources()

    assert "if (spec.sky)" in builder
    sky = builder[builder.index("if (spec.sky)") :]
    assert 'material.SetFloat("_DepthWrite", 0);' in sky.split("}")[0]
    assert "RenderQueue.GeometryLast" in sky.split("}")[0]


def test_sky_pieces_take_the_sky_zones_fog_and_no_sun_and_self_lit_ones_take_no_sun():
    builder, _ = pack_sources()

    assert "public bool sky;" in builder
    assert "public bool selfLit;" in builder
    assert "lighting.skyFogColor" in builder
    assert "lighting != null && !spec.sky && !spec.selfLit" in builder


def test_only_the_sky_ring_gets_a_measured_gain_and_the_fog_colour_gain_is_gone():
    """Native hides both sky-zone ring copies and the whole wedge falls to plain terrain, so the veil is the ring's own.
    Hiding the two world fog sheets moves no pixel by more than 16, so no sheet-wide brightness or fog color gain is supported."""
    builder, shader = pack_sources()

    assert "public bool skyFogRing;" in builder
    assert "spec.skyFogRing ? 4f : 1f" in builder
    assert "_Kf1FogGain" not in builder and "_Kf1FogGain" not in shader
    assert "diffuse.rgb * i.color.rgb * _Kf1DiffuseGain" in shader
    assert "fogWeight = lerp(1, i.color.r, _Kf1FogWeighted);" in shader
    assert "!spec.skyFogRing && lighting?.skyTint?.Length == 3" in builder
    assert "!spec.skyFogRing && lighting?.sunGlowColor?.Length == 3" in builder


def test_the_fog_ring_draws_both_faces_because_the_eye_sits_inside_the_pitched_copy():
    """The level's second ring copy is authored with Rotation=(Pitch=-32768), so the valley floor is veiled by that
    dome's inner surface; culling back faces leaves every ray below the horizon plain."""
    builder, _ = pack_sources()

    assert "spec.doubleSided || spec.skyFogRing ? CullMode.Off : CullMode.Back" in builder


def test_the_sky_pieces_lose_to_the_world_through_the_depth_test_not_a_ztest_override():
    """Native's sky zone sits behind the opaque world, which is what cuts the veil off at the boardwalk. Only the
    shader's default LEqual is remapped for reversed Z, so a CompareFunction property would never fail."""
    builder, shader = pack_sources()
    sky = builder[builder.index("if (spec.sky)") :]

    assert "_Kf1DepthTest" not in shader and "_Kf1DepthTest" not in builder
    assert "ZTest" not in shader
    assert "(int)RenderQueue.GeometryLast + 1" in sky.split("}")[0]
    assert "spec.skyFogRing ? 1 : 0" in sky.split("}")[0]


def test_sky_meshes_get_bounds_large_enough_that_culling_cannot_drop_them():
    """Their baked vertices sit near the sky origin, hundreds of meters off the map, while they draw at the camera."""
    builder, _ = pack_sources()

    assert "mesh.bounds = new Bounds(" in builder
    assert "node.sky" in builder


def banded_frame(rows_of, outside=40):
    """A 100x100 frame whose tone band holds the given rows, with one gray painted in everything the band excludes."""
    pixels = [outside] * (100 * 100 * 3)
    for y in range(40, 85):
        for x in range(18, 82):
            value = rows_of(y - 40, x - 18)
            for channel in range(3):
                pixels[(y * 100 + x) * 3 + channel] = value
    return Image.frombytes("RGB", (100, 100), bytes(pixels))


def test_tone_statistics_separates_the_black_floor_from_the_highlight_ceiling():
    """A frame's tone is its spread, so the darkest pixels and the brightest are reported apart from the mean."""
    image = banded_frame(lambda row, column: 5 if row < 22 else 100)

    stats = lighting.tone_statistics(image)

    assert stats["mean"] == pytest.approx(53.6, abs=0.2)
    assert stats["p5"] == pytest.approx(5.0, abs=0.1)
    assert stats["p95"] == pytest.approx(100.0, abs=0.1)
    assert stats["dark"] == pytest.approx(22 / 45 * 100, abs=0.2)
    assert stats["bright"] == 0.0


def test_tone_statistics_measures_only_the_world_band_of_the_frame():
    """The sky above the band and the HUD and weapon below it belong to other measurements and to neither game's world."""
    with_sky_and_hud = banded_frame(lambda row, column: 5 if row < 22 else 100)
    painted = with_sky_and_hud.copy()
    painted.paste(Image.new("RGB", (100, 40), (255, 255, 255)), (0, 0))
    painted.paste(Image.new("RGB", (100, 15), (255, 255, 255)), (0, 85))
    painted.paste(Image.new("RGB", (18, 45), (255, 255, 255)), (0, 40))
    painted.paste(Image.new("RGB", (18, 45), (255, 255, 255)), (82, 40))

    assert lighting.tone_statistics(painted) == lighting.tone_statistics(with_sky_and_hud)


def test_tone_statistics_reads_a_capture_inside_its_own_viewport():
    """The guest leaves black padding around its viewport, and counting it as pixels would invent a black floor."""
    padded = Image.new("RGB", (140, 140), (0, 0, 0))
    padded.paste(banded_frame(lambda row, column: 5 if row < 22 else 100), (20, 20))

    assert lighting.tone_statistics(padded) == lighting.tone_statistics(banded_frame(lambda row, column: 5 if row < 22 else 100))


def test_tone_statistics_reports_the_chroma_the_lighting_never_adds():
    """Saturation is the other half of the deficit: KF1's own textures are dull and our ambient is a flat gray."""
    gray = banded_frame(lambda row, column: 120)
    flat = banded_frame(lambda row, column: 0)
    pixels = list(flat.tobytes())
    for index in range((40 * 100 + 18) * 3, (85 * 100 + 82) * 3, 3):
        pixels[index] = 180
    saturated = Image.frombytes("RGB", flat.size, bytes(pixels))

    assert lighting.tone_statistics(gray)["saturation"] == pytest.approx(0.0, abs=0.1)
    assert lighting.tone_statistics(saturated)["saturation"] == pytest.approx(100.0, abs=0.1)


def test_tone_score_totals_the_gap_over_every_tone_statistic():
    """One number per candidate: how far its blacks, midtones, highlights and chroma sit from the KF2 reference."""
    assert lighting.tone_score(lighting.KF2_TONE_TARGET) == 0.0

    observed = dict(lighting.KF2_TONE_TARGET)
    observed["p5"] -= 10.0
    observed["p50"] += 3.0
    observed["p95"] += 10.0
    observed["dark"] -= 4.0
    observed["bright"] += 2.0
    observed["saturation"] -= 8.0
    assert lighting.tone_score(observed) == pytest.approx(37.0)


def test_tone_score_ignores_the_mean_because_the_port_already_sits_above_every_reference():
    """The frame mean is not the deficit here, so moving it must not move the score."""
    brighter = dict(lighting.KF2_TONE_TARGET)
    brighter["mean"] += 25.0

    assert lighting.tone_score(brighter) == 0.0


def test_tone_score_penalizes_a_crushed_frame_and_a_washed_one_alike():
    """Pulling everything down to make the blacks appear must not read as progress toward the reference."""
    crushed = dict(lighting.KF2_TONE_TARGET)
    washed = dict(lighting.KF2_TONE_TARGET)
    for key in ("mean", "p5", "p50", "p95"):
        crushed[key] *= 0.4
        washed[key] = min(255.0, washed[key] * 1.8)
    washed["dark"] = 0.0

    assert lighting.tone_score(crushed) > 40.0
    assert lighting.tone_score(washed) > 40.0


def test_the_recorded_kf2_tone_target_is_the_median_of_the_sampled_frames():
    """The constants are a measurement of the reference frames, so drift in either is caught here."""
    frames = lighting.kf2_tone_frames()
    if not frames:
        pytest.skip("tools/kf2_mountain_pass_frames is a local-only reference")

    measured = lighting.tone_profile(frames)
    for statistic, recorded in lighting.KF2_TONE_TARGET.items():
        assert measured[statistic] == pytest.approx(recorded, abs=1.0), statistic


def test_the_kf2_target_asks_for_the_blacks_and_chroma_the_port_lacks():
    """The recorded table has to describe a contrasty, saturated frame or the task it feeds has no target."""
    assert lighting.KF2_TONE_TARGET["p5"] < 25.0
    assert lighting.KF2_TONE_TARGET["dark"] > 5.0
    assert lighting.KF2_TONE_TARGET["saturation"] > 35.0
    assert lighting.KF2_TONE_TARGET["p95"] > 100.0


def port_camera(**overrides):
    """The port side's camera: the live fieldOfView Unity reports, vertical, with the capture's aspect."""
    camera = {"side": "port", "fov": 85.0, "axis": "vertical", "pitch": 0.0, "viewport": (0, 0, 1512, 982)}
    camera.update(overrides)
    return camera


def native_camera(**overrides):
    """The original's camera: the vertical angle the reference frames were shot at, at its own aspect."""
    camera = {"side": "native", "fov": 73.7, "axis": "vertical", "pitch": 0.0, "viewport": (0, 0, 2084, 775)}
    camera.update(overrides)
    return camera


def test_the_authored_axis_and_the_aspect_give_both_angles():
    vertical, horizontal = lighting.camera_angles(port_camera())
    assert vertical == pytest.approx(85.0)
    assert horizontal == pytest.approx(math.degrees(2 * math.atan(math.tan(math.radians(42.5)) * (1512 / 982))))

    vertical, horizontal = lighting.camera_angles(port_camera(fov=90.0, axis="horizontal"))
    assert horizontal == pytest.approx(90.0)
    assert vertical == pytest.approx(math.degrees(2 * math.atan(math.tan(math.radians(45.0)) / (1512 / 982))))


def test_a_ray_on_the_view_axis_lands_at_the_frame_centre_whatever_the_camera():
    for camera in (port_camera(), native_camera(), port_camera(fov=60.0), native_camera(pitch=-7.0)):
        assert lighting.ray_fractions(camera, elevation=camera["pitch"], azimuth=0.0) == pytest.approx((0.5, 0.5))


def test_rows_are_linear_in_the_tangent_of_the_angle_above_the_axis():
    camera = port_camera(pitch=-7.0)
    vertical_tangent = math.tan(math.radians(85.0 / 2))
    for elevation in (-20.0, -7.0, 0.0, 12.0):
        column, row = lighting.ray_fractions(camera, elevation=elevation, azimuth=0.0)
        assert column == pytest.approx(0.5)
        assert row == pytest.approx(0.5 - math.tan(math.radians(elevation + 7.0)) / (2 * vertical_tangent))
    above = lighting.ray_fractions(camera, elevation=10.0, azimuth=0.0)[1]
    below = lighting.ray_fractions(camera, elevation=-24.0, azimuth=0.0)[1]
    assert (0.5 - above) == pytest.approx(below - 0.5)


def test_a_camera_looking_down_lifts_the_world_toward_the_top_of_the_frame():
    """The verified pitched poses look down, so a level ray has to sample above the frame center."""
    level = lighting.ray_fractions(port_camera(pitch=0.0), elevation=0.0, azimuth=0.0)[1]
    road = lighting.ray_fractions(port_camera(pitch=-7.0), elevation=0.0, azimuth=0.0)[1]
    trader = lighting.ray_fractions(port_camera(pitch=-4.4), elevation=0.0, azimuth=0.0)[1]

    assert level == pytest.approx(0.5)
    assert road < trader < 0.5


def test_columns_are_linear_in_the_tangent_of_the_azimuth():
    camera = port_camera()
    horizontal_tangent = math.tan(math.radians(lighting.camera_angles(camera)[1] / 2))
    for azimuth in (-30.0, 0.0, 25.0):
        column, row = lighting.ray_fractions(camera, elevation=0.0, azimuth=azimuth)
        assert row == pytest.approx(0.5)
        assert column == pytest.approx(0.5 + math.tan(math.radians(azimuth)) / (2 * horizontal_tangent))
    left = lighting.ray_fractions(camera, elevation=0.0, azimuth=-20.0)[0]
    right = lighting.ray_fractions(camera, elevation=0.0, azimuth=20.0)[0]
    assert (0.5 - left) == pytest.approx(right - 0.5)


def test_the_shared_bands_are_thirds_of_the_elevation_both_cameras_can_see():
    cameras = {"native": native_camera(pitch=-7.0), "port": port_camera(pitch=-7.0)}
    bands = lighting.shared_bands(cameras)
    floor = max(lighting.visible_elevation(camera)[0] for camera in cameras.values())
    ceiling = min(lighting.visible_elevation(camera)[1] for camera in cameras.values())

    assert [band["region"] for band in bands] == ["lower", "middle", "upper"]
    assert bands[0]["elevation"][0] == pytest.approx(floor)
    assert bands[-1]["elevation"][1] == pytest.approx(ceiling)
    assert (ceiling - floor) / 3 == pytest.approx(bands[0]["elevation"][1] - floor)
    for lower, upper in zip(bands, bands[1:], strict=False):
        assert lower["elevation"][1] == pytest.approx(upper["elevation"][0])
    for band in bands:
        for camera in cameras.values():
            assert band["elevation"][0] >= lighting.visible_elevation(camera)[0] - 1e-9
            assert band["elevation"][1] <= lighting.visible_elevation(camera)[1] + 1e-9


def test_the_shared_azimuth_window_is_the_narrower_frame():
    """The Wine capture is the same engine at 1.6, so it is the side that limits the azimuth."""
    cameras = {"native": native_camera(), "wine": native_camera(viewport=(0, 0, 1280, 800)), "port": port_camera()}
    narrowest = min(lighting.camera_angles(camera)[1] / 2 for camera in cameras.values())
    bands = lighting.shared_bands(cameras)

    assert narrowest == pytest.approx(lighting.camera_angles(cameras["wine"])[1] / 2)
    for band in bands:
        assert band["azimuth"] == pytest.approx((-narrowest, narrowest))


def test_a_pitched_camera_narrows_the_shared_band_to_what_every_side_sees():
    level = lighting.shared_bands({"native": native_camera(), "port": port_camera()})
    pitched = lighting.shared_bands({"native": native_camera(pitch=-7.0), "port": port_camera(pitch=-7.0)})

    assert pitched[0]["elevation"][0] < level[0]["elevation"][0]
    assert pitched[-1]["elevation"][1] < level[-1]["elevation"][1]
    assert pitched[-1]["elevation"][1] == pytest.approx(73.7 / 2 - 7.0)


def test_a_band_outside_one_side_of_the_frame_is_rejected_by_name():
    band = {"region": "upper", "elevation": (30.0, 40.0), "azimuth": (-20.0, 20.0)}

    with pytest.raises(ValueError, match="native"):
        lighting.band_box(native_camera(), band)
    assert lighting.band_box(port_camera(), band) == pytest.approx(
        (
            0.5 - math.tan(math.radians(20.0)) / (2 * math.tan(math.radians(lighting.camera_angles(port_camera())[1] / 2))),
            0.5 - math.tan(math.radians(40.0)) / (2 * math.tan(math.radians(42.5))),
            0.5 + math.tan(math.radians(20.0)) / (2 * math.tan(math.radians(lighting.camera_angles(port_camera())[1] / 2))),
            0.5 - math.tan(math.radians(30.0)) / (2 * math.tan(math.radians(42.5))),
        )
    )


def test_a_band_whose_azimuth_leaves_a_frame_is_rejected_too():
    band = {"region": "middle", "elevation": (-5.0, 5.0), "azimuth": (-70.0, 70.0)}

    with pytest.raises(ValueError, match="port"):
        lighting.band_box(port_camera(), band)


def test_a_camera_record_reads_the_viewport_from_the_frame_that_shows_it(tmp_path):
    """Padding is capture noise, so the aspect and viewport have to come off the pixels, not the record."""
    frame = tmp_path / "spawn.png"
    padded_frame().save(frame)

    camera = lighting.camera_record("native", frame, fov=73.7, axis="vertical", pitch=-7.0, source="User.ini FOVAngle")

    assert camera["viewport"] == [4, 2, 24, 12]
    assert camera["aspect"] == pytest.approx(20 / 10)
    assert camera["fov"] == 73.7 and camera["axis"] == "vertical" and camera["pitch"] == -7.0
    assert camera["side"] == "native" and camera["source"] == "User.ini FOVAngle"


def test_a_frame_without_its_camera_record_is_refused_by_name(tmp_path):
    frame = tmp_path / "spawn.png"
    padded_frame().save(frame)

    with pytest.raises(FileNotFoundError, match="spawn.camera.json"):
        lighting.load_camera(frame)

    (tmp_path / "spawn.camera.json").write_text(json.dumps({"fov": 85.0, "axis": "vertical"}))
    assert lighting.load_camera(frame) == {"fov": 85.0, "axis": "vertical"}


def test_a_side_with_no_camera_cannot_be_compared(tmp_path):
    native, port = side_frames()
    native_path, port_path = tmp_path / "native.png", tmp_path / "port.png"
    native.save(native_path)
    port.save(port_path)

    with pytest.raises(KeyError, match="native"):
        lighting.pose_measurements("spawn", {"native": native_path, "port": port_path}, {"port": port_camera()})


def test_every_measured_band_names_the_rays_it_sampled_and_the_camera_behind_them(tmp_path):
    native, port = side_frames()
    native_path, port_path = tmp_path / "native.png", tmp_path / "port.png"
    native.save(native_path)
    port.save(port_path)

    rows = lighting.pose_measurements(
        "road",
        {"native": native_path, "port": port_path},
        {"native": native_camera(pitch=-7.0), "port": port_camera(pitch=-7.0)},
    )

    assert [row["region"] for row in rows] == ["lower", "middle", "upper"]
    assert all(row["rays"]["elevation"][0] < row["rays"]["elevation"][1] for row in rows)
    assert all(row["rays"]["azimuth"][0] < row["rays"]["azimuth"][1] for row in rows)
    assert all(row["camera"]["native"]["fov"] == 73.7 and row["camera"]["port"]["fov"] == 85.0 for row in rows)
    assert rows[0]["port_ratio"] == pytest.approx(1.0)
    assert rows[-1]["port_ratio"] > 3.0


def test_the_port_capture_records_a_camera_for_the_frame_it_just_shot(tmp_path):
    """The comparison reads each side's camera, so the capture step has to write one down while it shoots."""
    record = tmp_path / "verified-poses.json"
    record.write_text(
        json.dumps(
            [{"id": "road", "port": {"camera_position": [1.0, 2.0, 3.0], "forward": [0.0, -0.121869, 0.992546], "up": [0, 1, 0]}}]
        )
    )

    lines = lighting.port_capture_commands(record, "shots")

    assert "uv run scripts/run.py camera 1.000 2.000 3.000 --rot 7.000 0.000 0" in lines
    assert "uv run scripts/run.py screenshot shots/road.png" in lines
    assert any(
        line.endswith("shots/road.camera.json") and "query-objects Camera" in line and "--pitch -7.00" in line for line in lines
    )


def test_the_port_camera_record_reads_its_fov_from_the_running_game():
    """Unity's fieldOfView is the vertical angle; the record says so instead of the comparison assuming it."""
    payload = {
        "type": "Camera",
        "count": 2,
        "objects": [{"name": "MinimapCamera", "fieldOfView": 60}, {"name": "Camera", "fieldOfView": 85}],
    }
    frame = tmp_path_frame = None

    camera = lighting.port_camera_record(payload, pitch=-7.02, viewport=(0, 0, 1512, 982))

    assert camera["fov"] == 85.0
    assert camera["axis"] == "vertical" and camera["pitch"] == -7.02 and camera["side"] == "port"
    assert camera["aspect"] == pytest.approx(1512 / 982)
    assert "fieldOfView" in camera["source"]

    with pytest.raises(ValueError, match="no Camera"):
        lighting.port_camera_record({"objects": [{"name": "MapCamera", "fieldOfView": 60}]}, pitch=0.0, viewport=(0, 0, 8, 8))


def test_the_port_camera_record_carries_what_the_live_query_reported():
    """The record says which camera it read and how it was set up, so the read is auditable without the game."""
    payload = {
        "type": "Camera",
        "objects": [
            {"name": "MinimapCamera", "fieldOfView": 60, "orthographic": True},
            {
                "name": "Camera",
                "fieldOfView": 85,
                "orthographic": False,
                "pixelWidth": 1512,
                "pixelHeight": 982,
                "nearClipPlane": 0.2,
                "farClipPlane": 800,
            },
        ],
    }

    camera = lighting.port_camera_record(payload, pitch=0.0, viewport=(0, 0, 1512, 982))

    assert camera["fov"] == 85.0
    assert camera["source"].startswith("Camera.fieldOfView 85 read from the running game")
    assert "perspective" in camera["source"] and "1512x982" in camera["source"]
    assert "near 0.2" in camera["source"] and "far 800" in camera["source"]

    flat = {"objects": [{"name": "Camera", "fieldOfView": 60, "orthographic": True}]}
    with pytest.raises(ValueError, match="orthographic"):
        lighting.port_camera_record(flat, pitch=0.0, viewport=(0, 0, 8, 8))


def test_the_port_record_cli_turns_a_live_query_and_a_frame_into_a_record(tmp_path, monkeypatch, capsys):
    """The capture pipeline pipes the harness query into this verb, so that path is the one that must work."""
    frame = tmp_path / "road.png"
    Image.new("RGB", (16, 12), (30, 30, 30)).save(frame)
    query = json.dumps({"type": "Camera", "objects": [{"name": "Camera", "fieldOfView": 85, "orthographic": False}]})
    monkeypatch.setattr(sys, "stdin", io.StringIO(query))
    monkeypatch.setattr(
        sys,
        "argv",
        ["kf1_lighting.py", "--record-camera", str(tmp_path / "road.camera.json"), "--frame", str(frame),
         "--side", "port", "--pitch", "-7.0"],
    )

    lighting.main()

    record = json.loads((tmp_path / "road.camera.json").read_text())
    assert record["fov"] == 85.0 and record["pitch"] == -7.0 and record["side"] == "port"
    assert record["viewport"] == [0, 0, 16, 12] and record["axis"] == "vertical"
    assert "85" in record["source"]
    assert capsys.readouterr().out.strip() == str(tmp_path / "road.camera.json")


def oracle_fixture(tmp_path, poses=("spawn", "trader")):
    """A miniature oracle: three sides per pose plus the pose record the port aim came from."""
    native, port = side_frames()
    oracle = tmp_path / "oracle"
    (oracle / "guest-native" / "png").mkdir(parents=True)
    (oracle / "replay-final" / "shots").mkdir(parents=True)
    port_dir = oracle / "replay-final" / "port"
    port_dir.mkdir()
    for _index, pose in enumerate(poses):
        native.save(oracle / "guest-native" / "png" / f"{pose}.png")
        port.save(oracle / "replay-final" / "shots" / lighting.WINE_SHOTS[pose])
        port.save(port_dir / f"{pose}.png")
    forward = {"spawn": [0.0, 0.0, 1.0], "trader": [0.0, -math.sin(math.radians(4.4)), math.cos(math.radians(4.4))]}
    record = tmp_path / "verified-poses.json"
    record.write_text(
        json.dumps(
            [
                {"id": pose, "port": {"camera_position": [0.0, 1.0, 2.0], "forward": forward[pose], "up": [0, 1, 0]}}
                for pose in poses
            ]
        )
    )
    return oracle, port_dir, record


def test_recording_the_oracle_cameras_gives_every_side_a_camera_written_down(tmp_path):
    """compare_capture refuses to guess, so one command has to be able to write all 18 records."""
    oracle, port_dir, record = oracle_fixture(tmp_path)

    written = lighting.record_oracle_cameras(oracle, record, fov=73.74, port_dir=port_dir, port_fov=85.0)

    assert len(written) == 6
    for side, _pose, pitch in (("native", "trader", -4.4), ("wine", "trader", -4.4), ("port", "trader", -4.4)):
        path = {"native": oracle / "guest-native" / "png" / "trader.png", "wine": oracle / "replay-final" / "shots" / lighting.WINE_SHOTS["trader"], "port": port_dir / "trader.png"}[side]
        camera = lighting.load_camera(path)
        assert camera["side"] == side and camera["axis"] == "vertical"
        assert camera["fov"] == (85.0 if side == "port" else 73.74)
        assert camera["pitch"] == pytest.approx(pitch, abs=0.01)
        assert camera["viewport"] == list(lighting.active_viewport(Image.open(path)))
        assert camera["aspect"] == pytest.approx(
            (camera["viewport"][2] - camera["viewport"][0]) / (camera["viewport"][3] - camera["viewport"][1])
        )
    assert "verified pose record" in lighting.load_camera(port_dir / "trader.png")["source"]
    assert (oracle / "guest-native" / "png" / "spawn.camera.json").exists()


def test_a_pose_the_capture_lacks_cannot_get_a_camera_record(tmp_path):
    oracle, port_dir, record = oracle_fixture(tmp_path, poses=["spawn"])
    (oracle / "replay-final" / "shots" / lighting.WINE_SHOTS["spawn"]).unlink()

    with pytest.raises(FileNotFoundError, match="spawn"):
        lighting.record_oracle_cameras(oracle, record, fov=73.74, port_dir=port_dir, port_fov=85.0)


def test_the_recorded_cameras_are_what_the_comparison_measures_through(tmp_path):
    oracle, port_dir, record = oracle_fixture(tmp_path, poses=["spawn"])
    lighting.record_oracle_cameras(oracle, record, fov=73.74, port_dir=port_dir, port_fov=85.0)

    rows = lighting.compare_capture(oracle, poses=["spawn"], port_dir=port_dir)

    assert len(rows) == 3
    assert [row["region"] for row in rows] == list(lighting.RAY_REGIONS)
    assert rows[0]["camera"]["port"]["fov"] == 85.0 and rows[0]["camera"]["native"]["fov"] == 73.74
    assert rows[0]["rays"]["elevation"][0] == pytest.approx(-73.74 / 2)
