"""KF1's own lighting record for Mountain Pass, read from the exported T3D and measured from reference frames.

The T3D is the authority for what the original level asks the renderer to do: zone fog, the ambient term,
the sky zone's geometry and fog, the Sunlight actors and the emitters the level parks in its fog groups.
The frame side measures the original and the port over matched regions, because the guest captures arrive
with black padding around the viewport and whole-file means would read darker than the game ever showed.
"""

import argparse
import json
import math
import numpy as np
import re
import sys
from kf1_mountain_pass import SCALE, rotation_matrix, world_point
from pathlib import Path
from PIL import Image

ACTOR_START = re.compile(r"^Begin Actor Class=(\w+) Name=(\S+)")
ACTOR_PROPERTY = re.compile(r"^    ([A-Za-z0-9_()]+)=(.*)$")
REFERENCE = re.compile(r"\w+'([^']+)'")
SIDES = ("native", "port")
LIGHTING_CLASSES = {
    "LevelInfo",
    "ZoneInfo",
    "SkyZoneInfo",
    "Sunlight",
    "Light",
    "StaticMeshActor",
    "Emitter",
}


def _float(value):
    try:
        return float(value)
    except (TypeError, ValueError):
        return None


def _components(value, keys, default=0.0):
    """The named members of a `(X=..,Y=..,Z=..)` style property."""
    numbers = {}
    for match in re.finditer(r"\b(" + "|".join(keys) + r")=(-?[\d.]+)", value or ""):
        numbers[match.group(1)] = float(match.group(2))
    return tuple(numbers.get(key, default) for key in keys)


def _color(value):
    """A `(B=..,G=..,R=..)` byte triple as floats, or None when the actor carries no color."""
    if value is None or not re.search(r"\bR=", value):
        return None
    blue, green, red = _components(value, ("B", "G", "R"))
    return (red / 255, green / 255, blue / 255)


def _reference_name(value):
    match = REFERENCE.search(value or "")
    return match.group(1) if match else None


def _boolean(value):
    return None if value is None else value.strip().lower() == "true"


def _actors(text, classes=LIGHTING_CLASSES):
    """Top-level properties of every lighting actor; nested brush and instance blocks are never captured."""
    actors, current = [], None
    for line in text.splitlines():
        if (start := ACTOR_START.match(line)) is not None:
            current = {"class": start.group(1), "name": start.group(2), "props": {}}
        elif line.startswith("End Actor"):
            if current is not None and current["class"] in classes:
                actors.append(current)
            current = None
        elif current is not None and (prop := ACTOR_PROPERTY.match(line)) is not None:
            current["props"][prop.group(1)] = prop.group(2)
    return actors


def ue_rgb(hue, saturation, brightness):
    """Unreal's ColorFromHSV: hue, saturation and brightness are 0..255 with 0 red, 85 green, 170 blue."""
    value = brightness / 255
    if saturation == 0:
        return (value, value, value)
    sector, fraction = divmod(hue / 255 * 6, 1)
    sat = saturation / 255
    low = value * (1 - sat)
    near = value * (1 - sat * fraction)
    far = value * (1 - sat * (1 - fraction))
    table = (
        (value, far, low),
        (near, value, low),
        (low, value, far),
        (low, near, value),
        (far, low, value),
        (value, low, near),
    )
    return table[min(int(sector), 5)]


def _port_point(location, scale=SCALE):
    """Unreal X forward, Y right, Z up onto the port's axes, at the scale the converter gives geometry."""
    return world_point(location, (0.0, 0.0, 0.0), scale)


def _fog(props):
    """The zone's linear distance fog, in port meters; UE2 blends over the same straight range the port does."""
    start = _float(props.get("DistanceFogStart")) if "DistanceFogStart" in props else None
    end = _float(props.get("DistanceFogEnd")) if "DistanceFogEnd" in props else None
    return {
        "color": _color(props.get("DistanceFogColor")),
        "start": None if start is None else start * SCALE,
        "end": None if end is None else end * SCALE,
    }


def _zone_number(props):
    match = re.search(r"ZoneNumber=(-?\d+)", props.get("Region", ""))
    return int(match.group(1)) if match else None


def _zone_name(props):
    """The zone actor's own name from `Region=(Zone=ZoneInfo'KF-MountainPass.ZoneInfo7',...)`."""
    match = re.search(r"Zone=(\w+)'([^']*)'", props.get("Region", ""))
    return match.group(2).split(".")[-1] if match else None


def sun_direction(pitch, yaw, roll=0):
    """Unit vector the Sunlight shines along, in the port's axes, from the same rotator math the props use."""
    forward = [row[0] for row in rotation_matrix(pitch, yaw, roll)]  # Unreal's +X; roll about the beam is a no-op.
    return _port_point(forward, scale=1.0)


def _glow(props):
    return {
        "ambient_glow": (_float(props.get("AmbientGlow")) or 0.0) / 255,
        "scale_glow": _float(props.get("ScaleGlow")) if "ScaleGlow" in props else 1.0,
    }


def _card(props):
    return {
        "name": props["__name__"],
        "mesh": _reference_name(props.get("StaticMesh")),
        "skin": _reference_name(props.get("Skins(0)")),
        "zone": _zone_number(props),
        "zone_name": _zone_name(props),
        "location": _port_point(_components(props.get("Location"), ("X", "Y", "Z"))),
        "rotation": tuple(int(n) for n in _components(props.get("Rotation"), ("Pitch", "Yaw", "Roll"))),
        "draw_scale": _components(props.get("DrawScale3D"), ("X", "Y", "Z"), 1.0),
        "cull_distance": _float(props.get("CullDistance")),
        **_glow(props),
    }


def _sun(props):
    pitch, yaw, roll = (int(n) for n in _components(props.get("Rotation"), ("Pitch", "Yaw", "Roll")))
    hue = int(_float(props.get("LightHue")) or 0)
    saturation = int(_float(props.get("LightSaturation")) or 0)
    brightness = _float(props.get("LightBrightness")) or 0.0
    return {
        "name": props["__name__"],
        "hue": hue,
        "saturation": saturation,
        "color": ue_rgb(hue, saturation, 255),
        "strength": brightness / 255,
        "rotation": (pitch, yaw, roll),
        "direction": sun_direction(pitch, yaw, roll),
        "location": _port_point(_components(props.get("Location"), ("X", "Y", "Z"))),
    }


def _fog_card(props):
    """The level's own fog sheets: self-lit, non-colliding cards the level names after fog."""
    names = " ".join(filter(None, (_reference_name(props.get("StaticMesh")), _reference_name(props.get("Skins(0)")))))
    return "fog" in names.lower() and _boolean(props.get("bCollideActors")) is False


def parse_lighting(text):
    """Every actor that decides how the original level is lit, in the units and axes the port renders in."""
    by_class = {}
    for actor in _actors(text):
        by_class.setdefault(actor["class"], []).append(actor["props"] | {"__name__": actor["name"]})

    level_props = by_class.get("LevelInfo", [{}])[0]
    sky_props = by_class.get("SkyZoneInfo", [None])[0]
    sky_meshes = [props for props in by_class.get("StaticMeshActor", []) if "SkyZoneInfo" in props.get("Region", "")]
    brightness = [_float(props.get("LightBrightness")) or 0.0 for props in by_class.get("Light", [])]
    radii = [_float(props.get("LightRadius")) for props in by_class.get("Light", [])]
    radii = [radius * SCALE for radius in radii if radius is not None]

    emitters = {}
    for props in by_class.get("Emitter", []):
        group = (props.get("Group") or "").strip('"').split(",")[-1].strip()
        if not group or group == "None":
            continue
        entry = emitters.setdefault(group, {"count": 0, "opacity": None, "draw_style": None, "texture": None})
        entry["count"] += 1
        entry["opacity"] = _float(props.get("Opacity")) if entry["opacity"] is None else entry["opacity"]
        entry["draw_style"] = props.get("DrawStyle") if entry["draw_style"] is None else entry["draw_style"]
        entry["texture"] = _reference_name(props.get("Texture")) if entry["texture"] is None else entry["texture"]

    origin = None
    sky_location = None
    if sky_props is not None:
        sky_location = _components(sky_props.get("Location"), ("X", "Y", "Z"))
        origin = _port_point(sky_location)
    parts = []
    for props in sky_meshes:
        part = _card(props)
        location = _components(props.get("Location"), ("X", "Y", "Z"))
        part["offset"] = None if sky_location is None else _port_point(tuple(a - b for a, b in zip(location, sky_location, strict=False)))
        parts.append(part)

    return {
        "level": {
            "bloom": {
                "contrast": _float(level_props.get("BloomContrast")),
                "blur_mult": _float(level_props.get("BloomBlurMult")),
                "ratio": _float(level_props.get("BloomRatio")),
                "ratio_min": _float(level_props.get("BloomRatioMinimum")),
                "ratio_max": _float(level_props.get("BloomRatioMaximum")),
            },
            "fog": _fog(level_props),
            "color_correction": not (_boolean(level_props.get("bNoKFColorCorrection")) or False),
        },
        "zones": [
            {
                "name": props["__name__"],
                "zone_number": _zone_number(props),
                "terrain": _boolean(props.get("bTerrainZone")) or False,
                "distance_fog": _boolean(props.get("bDistanceFog")) or False,
                "fog": _fog(props),
                "ambient": {
                    "brightness": (_float(props.get("AmbientBrightness")) or 0.0) / 255,
                    "vector": _components(props.get("AmbientVector"), ("X", "Y", "Z")),
                },
                "overlay_color": _color(props.get("KFOverlayColor")),
                "color_correction": _boolean(props.get("bNewKFColorCorrection")),
                "location": _port_point(_components(props.get("Location"), ("X", "Y", "Z"))),
            }
            for props in by_class.get("ZoneInfo", [])
        ],
        "sky": {
            "name": sky_props["__name__"] if sky_props else None,
            "zone_number": _zone_number(sky_props) if sky_props else None,
            "origin": origin,
            "fog": _fog(sky_props) if sky_props else {"color": None, "start": None, "end": None},
            "ambient": {
                "hue": int(_float(sky_props.get("AmbientHue"))) if sky_props and "AmbientHue" in sky_props else None,
                "saturation": (
                    int(_float(sky_props.get("AmbientSaturation"))) if sky_props and "AmbientSaturation" in sky_props else None
                ),
            },
            "parts": parts,
        },
        "suns": [_sun(props) for props in by_class.get("Sunlight", [])],
        "lights": {
            "count": len(brightness),
            "lit": sum(1 for value in brightness if value > 0),
            "brightness_sum": sum(brightness),
            "radius_max": max(radii) if radii else None,
        },
        "fog_cards": [
            _card(props)
            for props in by_class.get("StaticMeshActor", [])
            if "SkyZoneInfo" not in props.get("Region", "") and _fog_card(props)
        ],
        "emitters": emitters,
    }


SKY_TINT_SHARE = 0.5  # How far the sky zone's orange ambient pulls the dome from white; its own saturation overshoots the native sky.
SKY_TINT_SCALE = 0.90  # Brightness of the tinted dome, fitted to the upper region of the six poses.
SUN_GLOW_WARM = (2.78, 1.62, 1.38)  # The original's sky where the glow lands over the dome's: the median linear color ratio, so red rises most.
SUN_GLOW_SHAPE = (32.0, 2.61)  # Azimuth falloff and amplitude around the key light's bearing, fitted to the open poses' shared sky.
SUN_GLOW_BAND = (0.03, 0.08)  # Center and width, in sine of elevation: the warmth peaks two degrees above the terrain line and is gone by eighteen.
AMBIENT_FLOOR = 0.50  # Stands in for the baked outdoor light the port has no lightmap for; fitted to the measured poses.
SUN_FILL = 0.5  # Share of the key light the shadowed hemisphere keeps, standing in for the bounce a lightmap carries.
SUN_SCALE = 0.40  # The T3D sun arrives mostly baked in the original; at full strength the port's Lambert term doubles ground contrast.


def port_lighting(record):
    """The values the KF1 shader needs, resolved from the record into one fog band, one key sun and one ambient floor.

    Every playable zone in Mountain Pass asks for the same fog, so one setting covers the level; the level's own
    fog is the fallback for a level that sets none. The brightest Sunlight is the key light: the two fill suns at
    brightness 8 of 255 are below the precision of the port's 8-bit vertex tint. The record keeps the beam
    direction, which points where the light travels; the shader's Lambert term wants the way back to the sun.
    The key light's strength is scaled down and the ambient floor raised because the original delivers most of it
    through a lightmap the export does not carry, both fitted to the measured poses in `docs/kf1-mountain-pass.md`.
    The dome's sun glow keeps that key light's bearing but sits in a low band of sky, which is where the original
    paints its warmth; the band, the falloff and the amplitude are fitted to the shared sky of the four open poses.
    """
    zones = [zone for zone in record["zones"] if zone["fog"]["color"] is not None and zone["fog"]["end"] is not None]
    band = max(zones, key=lambda zone: zone["fog"]["end"])["fog"] if zones else record["level"]["fog"]
    suns = [sun for sun in record["suns"] if sun["strength"] > 0]
    key = max(suns, key=lambda sun: sun["strength"]) if suns else None
    sun = [-component for component in key["direction"]] if key else None
    planar = math.hypot(sun[0], sun[2]) if sun else 0.0
    sky_fog = record["sky"]["fog"]
    sky_ambient = record["sky"]["ambient"]
    sky_tint = None
    if sky_ambient["hue"] is not None and sky_ambient["saturation"] is not None:
        warm = ue_rgb(sky_ambient["hue"], sky_ambient["saturation"], 255)
        sky_tint = [SKY_TINT_SCALE * (1 - SKY_TINT_SHARE + SKY_TINT_SHARE * channel) for channel in warm]
    return {
        "fog_color": list(band["color"]) if band["color"] else None,
        "fog_start": band["start"],
        "fog_end": band["end"],
        "sun_direction": sun,
        "sun_color": list(key["color"]) if key else None,
        "sun_strength": key["strength"] * SUN_SCALE if key else 0.0,
        "ambient": AMBIENT_FLOOR,
        "sun_fill": SUN_FILL,
        "sky_fog_color": list(sky_fog["color"]) if sky_fog["color"] else None,
        "sky_fog_start": sky_fog["start"],
        "sky_fog_end": sky_fog["end"],
        "sky_tint": sky_tint,
        "sun_glow_direction": [sun[0] / planar, 0.0, sun[2] / planar] if planar else None,
        "sun_glow_color": list(SUN_GLOW_WARM) if planar else [1.0, 1.0, 1.0],
        "sun_glow_shape": list(SUN_GLOW_SHAPE) if planar else [0.0, 0.0],
        "sun_glow_band": list(SUN_GLOW_BAND) if planar else [0.0, 0.0],
    }


def unity_material_settings(record):
    """The record's port lighting renamed to the fields the Unity pack builder deserializes."""
    port = port_lighting(record)
    return {
        "fogColor": port["fog_color"],
        "fogStart": port["fog_start"],
        "fogEnd": port["fog_end"],
        "sunDirection": port["sun_direction"],
        "sunColor": port["sun_color"],
        "sunStrength": port["sun_strength"],
        "ambient": port["ambient"],
        "sunFill": port["sun_fill"],
        "skyFogColor": port["sky_fog_color"],
        "skyFogStart": port["sky_fog_start"],
        "skyFogEnd": port["sky_fog_end"],
        "skyTint": port["sky_tint"],
        "sunGlowColor": port["sun_glow_color"],
        "sunGlowDirection": port["sun_glow_direction"],
        "sunGlowShape": port["sun_glow_shape"],
        "sunGlowBand": port["sun_glow_band"],
    }


def port_capture_commands(record_path, out_dir, drop=(400.0, 20.0, 400.0)):
    """The harness lines that re-shoot the port side of every verified pose.

    The pose record carries the port position, forward and up that `task kf1:oracle-verify` derived from the
    original's own read-back, so the port view is aimed the way the original's pawn was. Editor mode has to be
    off or `EditorMode.Fly` overwrites the pose every frame; the pawn is parked away from the poses so the
    first-person weapon cannot fill a frame.
    """
    lines = [
        "uv run scripts/run.py editor off",
        "uv run scripts/run.py spawns off",
        "uv run scripts/run.py hud off",
        "uv run scripts/run.py teleport " + " ".join(f"{coordinate:.3f}" for coordinate in drop),
    ]
    for pose in json.loads(Path(record_path).read_text()):
        forward = pose["port"]["forward"]
        yaw = math.degrees(math.atan2(forward[0], forward[2])) % 360.0
        pitch = -math.degrees(math.asin(max(-1.0, min(1.0, forward[1]))))
        position = " ".join(f"{coordinate:.3f}" for coordinate in pose["port"]["camera_position"])
        frame = Path(out_dir) / (pose["id"] + ".png")
        lines += [
            f"uv run scripts/run.py camera {position} --rot {pitch:.3f} {yaw:.3f} 0",
            f"uv run scripts/run.py screenshot {frame}",
            "uv run scripts/run.py query-objects Camera --fields fieldOfView"
            f" | uv run python scripts/kf1_lighting.py --frame {frame} --side port --pitch {-pitch:.2f}"
            f" --record-camera {Path(out_dir) / (pose['id'] + '.camera.json')}",
        ]
    return lines


def active_viewport(image, threshold=2):
    """Bounding box of the rendered pixels; the guest capture leaves the rest of the canvas black."""
    box = image.convert("L").point(lambda value: 255 if value > threshold else 0).getbbox()
    if box is None:
        raise ValueError("Frame has no pixels above the padding threshold")
    return box


def camera_record(side, path, fov, axis, pitch, source):
    """What a capture says about its own optics, with the viewport it actually rendered measured off the frame."""
    with Image.open(path) as opened:
        viewport = active_viewport(opened)
    left, top, right, bottom = viewport
    return {
        "side": side,
        "fov": fov,
        "axis": axis,
        "pitch": pitch,
        "viewport": list(viewport),
        "aspect": (right - left) / (bottom - top),
        "source": source,
    }


def camera_path(path):
    """The camera record belongs beside the frame it describes."""
    path = Path(path)
    return path.with_name(f"{path.stem}.camera.json")


def load_camera(path):
    """The record beside a capture: the comparison reads the camera instead of assuming one."""
    sidecar = camera_path(path)
    if not sidecar.exists():
        raise FileNotFoundError(f"{sidecar.name} is missing, so the camera behind {Path(path).name} is unknown")
    return json.loads(sidecar.read_text())


def pose_pitch(port_pose):
    """Pitch in degrees, positive up, of a verified pose as the port's own forward vector reports it."""
    return math.degrees(math.asin(max(-1.0, min(1.0, port_pose["forward"][1]))))


def record_oracle_cameras(oracle, record, fov, port_dir=None, port_fov=85.0, poses=None):
    """Write the camera record beside every frame of a capture set, so the comparison reads cameras, not guesses.

    Both reference sides are the same engine at the same pose, so they share the original's vertical angle and
    pitch; the port side gets its own FOV because Unity's fieldOfView is a different number again.
    """
    oracle = Path(oracle)
    port_dir = oracle / "replay-final" / "port" if port_dir is None else Path(port_dir)
    verified = json.loads(Path(record).read_text())
    pitches = {pose["id"]: pose_pitch(pose["port"]) for pose in verified}
    written = []
    for pose in poses if poses is not None else list(pitches):
        if pose not in pitches:
            raise KeyError(f"{pose}: the pose record has no verified camera to read a pitch from")
        frames = {
            "native": oracle / "guest-native" / "png" / f"{pose}.png",
            "wine": oracle / "replay-final" / "shots" / WINE_SHOTS[pose],
            "port": port_dir / f"{pose}.png",
        }
        missing = sorted(frame.name for frame in frames.values() if not frame.exists())
        if missing:
            raise FileNotFoundError(f"{pose}: no frame for {', '.join(missing)}")
        for side, frame in frames.items():
            camera = camera_record(
                side,
                frame,
                fov=port_fov if side == "port" else fov,
                axis="vertical",
                pitch=pitches[pose],
                source=(
                    "Camera.fieldOfView assumed at the value the running game reports for its perspective "
                    "Camera, pitch from the verified pose record; not read from the game at capture time"
                    if side == "port"
                    else "User.ini DesiredFOV 85.0 on the 4:3 reference aspect, pitch from the verified pose record"
                ),
            )
            camera_path(frame).write_text(json.dumps(camera, indent=1, sort_keys=True) + "\n")
            written.append(camera_path(frame))
    return written


def port_camera_record(payload, pitch, viewport):
    """The port camera as the running game reports it: Unity's fieldOfView is the vertical angle."""
    main = next((camera for camera in payload.get("objects", []) if camera.get("name") == "Camera"), None)
    if main is None:
        raise ValueError("the live query returned no Camera object to read fieldOfView from")
    if main.get("orthographic"):
        raise ValueError("the game's Camera is orthographic, which has no field of view to match")
    left, top, right, bottom = viewport
    details = [f"Camera.fieldOfView {main['fieldOfView']} read from the running game while"]
    details.append("orthographic" if main.get("orthographic") else "perspective")
    if main.get("pixelWidth") and main.get("pixelHeight"):
        details.append(f"{main['pixelWidth']}x{main['pixelHeight']}")
    if main.get("nearClipPlane") is not None and main.get("farClipPlane") is not None:
        details.append(f"near {main['nearClipPlane']} far {main['farClipPlane']}")
    return {
        "side": "port",
        "fov": main["fieldOfView"],
        "axis": "vertical",
        "pitch": pitch,
        "viewport": list(viewport),
        "aspect": (right - left) / (bottom - top),
        "source": " ".join(details),
    }


def region_means(image, box=None):
    """Mean R, G and B of a region normalized to 0..1; the hue half of the comparison that luma cannot show."""
    crop = image.convert("RGB")
    if box is not None:
        crop = crop.crop(box)
    width, height = crop.size
    if not width or not height:
        raise ValueError(f"Empty region {box}")
    pixels = crop.tobytes()
    totals = [0, 0, 0]
    for index in range(0, len(pixels), 3):
        totals[0] += pixels[index]
        totals[1] += pixels[index + 1]
        totals[2] += pixels[index + 2]
    count = width * height
    return tuple(total / count / 255 for total in totals)


def region_luma(image, box=None):
    """Mean Rec.601 luma of a region normalized to 0..1, over the whole frame when no box is given."""
    red, green, blue = region_means(image, box)
    return red * 0.299 + green * 0.587 + blue * 0.114


def _viewport_box(image, box):
    """A region named in fractions of the rendered viewport, so capture padding cannot move the sample."""
    left, top, right, bottom = active_viewport(image)
    width, height = right - left, bottom - top
    return tuple(
        round(edge) for edge in (left + box[0] * width, top + box[1] * height, left + box[2] * width, top + box[3] * height)
    )


RAY_REGIONS = ("lower", "middle", "upper")


def _camera_aspect(camera):
    """The capture's aspect: what the record states, or measured off the viewport it recorded."""
    if "aspect" in camera:
        return camera["aspect"]
    left, top, right, bottom = camera["viewport"]
    return (right - left) / (bottom - top)


def camera_angles(camera):
    """(vertical, horizontal) degrees: the authored FOV fixes one axis, the capture's aspect gives the other."""
    half = math.radians(camera["fov"] / 2)
    aspect = _camera_aspect(camera)
    if camera["axis"] == "vertical":
        return camera["fov"], math.degrees(2 * math.atan(math.tan(half) * aspect))
    return math.degrees(2 * math.atan(math.tan(half) / aspect)), camera["fov"]


def visible_elevation(camera):
    """Elevation in degrees, positive up, of the frame's lower and upper edge."""
    vertical, _ = camera_angles(camera)
    return camera["pitch"] - vertical / 2, camera["pitch"] + vertical / 2


def visible_azimuth(camera):
    """Azimuth in degrees, positive to the right, of the frame's left and right edge."""
    _, horizontal = camera_angles(camera)
    return -horizontal / 2, horizontal / 2


def ray_fractions(camera, elevation, azimuth):
    """Where a world ray lands: viewport fractions (column, row) of a pinhole, so linear in the tangent."""
    vertical, horizontal = camera_angles(camera)
    column = 0.5 + math.tan(math.radians(azimuth)) / (2 * math.tan(math.radians(horizontal / 2)))
    row = 0.5 - math.tan(math.radians(elevation - camera["pitch"])) / (2 * math.tan(math.radians(vertical / 2)))
    return column, row


def shared_bands(cameras, bands=None):
    """Elevation thirds of the range every side can see, inside the azimuth window the narrowest frame allows."""
    bands = len(RAY_REGIONS) if bands is None else bands
    floor = max(visible_elevation(camera)[0] for camera in cameras.values())
    ceiling = min(visible_elevation(camera)[1] for camera in cameras.values())
    if ceiling <= floor:
        raise ValueError("The captures share no elevation: no ray can be matched")
    azimuth = min(abs(edge) for camera in cameras.values() for edge in visible_azimuth(camera))
    step = (ceiling - floor) / bands
    return [
        {
            "region": region,
            "elevation": (floor + step * index, floor + step * (index + 1)),
            "azimuth": (-azimuth, azimuth),
        }
        for index, region in enumerate(RAY_REGIONS[:bands])
    ]


def band_box(camera, band):
    """The band as fractions of that side's viewport, refused rather than clamped when it leaves the frame."""
    column_left, row_top = ray_fractions(camera, band["elevation"][1], band["azimuth"][0])
    column_right, row_bottom = ray_fractions(camera, band["elevation"][0], band["azimuth"][1])
    floor, ceiling = visible_elevation(camera)
    left_edge, right_edge = visible_azimuth(camera)
    if band["elevation"][0] < floor - 1e-9 or band["elevation"][1] > ceiling + 1e-9:
        raise ValueError(
            f"Band {band['region']} needs elevation {band['elevation']} on the {camera['side']} side, "
            f"which sees {floor:.1f} to {ceiling:.1f}"
        )
    if band["azimuth"][0] < left_edge - 1e-9 or band["azimuth"][1] > right_edge + 1e-9:
        raise ValueError(
            f"Band {band['region']} needs azimuth {band['azimuth']} on the {camera['side']} side, "
            f"which sees {left_edge:.1f} to {right_edge:.1f}"
        )
    return column_left, row_top, column_right, row_bottom


LUMA_WEIGHTS = np.array([0.299, 0.587, 0.114])

# Left, upper, right, lower fractions of the viewport: below the sky, above the first-person weapon and HUD.
TONE_BAND = (0.18, 0.40, 0.82, 0.85)
TONE_DARK_LUMA = 24.0
TONE_BRIGHT_LUMA = 160.0

# Median of the per-frame statistics over the sampled KF2 walkthrough, measured in TONE_BAND.
KF2_TONE_TARGET = {
    "mean": 53.1,
    "p5": 14.6,
    "p50": 47.3,
    "p95": 110.0,
    "dark": 13.5,
    "bright": 0.8,
    "saturation": 47.5,
}
TONE_STATISTICS = tuple(KF2_TONE_TARGET)
TONE_GAP_WEIGHTS = {"p5": 1.0, "p50": 1.0, "p95": 1.0, "dark": 1.0, "bright": 1.0, "saturation": 1.0}


def tone_statistics(image, band=TONE_BAND):
    """The world band's luma spread and chroma: blacks, highlights and color, which a frame mean hides."""
    array = np.asarray(image.convert("RGB").crop(_viewport_box(image, band)), dtype=np.float64)
    if array.size == 0:
        raise ValueError(f"Empty tone band {band}")
    luma = array @ LUMA_WEIGHTS
    highest, lowest = array.max(axis=2), array.min(axis=2)
    chroma = (highest - lowest) / np.maximum(highest, 1.0)
    return {
        "mean": float(luma.mean()),
        "p5": float(np.percentile(luma, 5)),
        "p50": float(np.percentile(luma, 50)),
        "p95": float(np.percentile(luma, 95)),
        "dark": float((luma < TONE_DARK_LUMA).mean()) * 100,
        "bright": float((luma > TONE_BRIGHT_LUMA).mean()) * 100,
        "saturation": float(chroma.mean()) * 100,
    }


def tone_score(observed, target=KF2_TONE_TARGET):
    """Total distance from the KF2 reference, in luma points and percentage points. Zero is the target."""
    return sum(weight * abs(observed[name] - target[name]) for name, weight in TONE_GAP_WEIGHTS.items())


def tone_profile(paths, band=TONE_BAND):
    """Median of the per-frame tone statistics, so one pale or dark frame cannot set the target."""
    rows = []
    for path in paths:
        with Image.open(path) as opened:
            rows.append(tone_statistics(opened, band))
    if not rows:
        raise ValueError("No frames to measure")
    return {name: float(np.median([row[name] for row in rows])) for name in TONE_STATISTICS}


KF2_FRAMES_DIR = Path(__file__).resolve().parents[1] / "tools" / "kf2_mountain_pass_frames"
KF2_TONE_STRIDE = 8


def kf2_tone_frames(directory=KF2_FRAMES_DIR):
    """Every eighth frame of the KF2 walkthrough capture; the folder is local-only, so this can be empty."""
    return sorted(directory.glob("frame_*.jpg"))[::KF2_TONE_STRIDE]


POSES = ("spawn", "road", "exterior", "interior", "trader", "lake")
WINE_SHOTS = {  # The frames accepted by `task kf1:oracle-verify`, from replay-final/verified-poses.json.
    "spawn": "Shot00005.png",
    "road": "Shot00006.png",
    "exterior": "Shot00007.png",
    "interior": "Shot00008.png",
    "trader": "Shot00009.png",
    "lake": "Shot00010.png",
}


def pose_measurements(pose, paths, cameras):
    """Luma and mean color of each matched ray band for each side, measured inside that side's own viewport."""
    missing = [side for side in paths if side not in cameras]
    if missing:
        raise KeyError(missing[0])
    rows = []
    for band in shared_bands({side: cameras[side] for side in paths}):
        row = {
            "pose": pose,
            "region": band["region"],
            "rays": {"elevation": list(band["elevation"]), "azimuth": list(band["azimuth"])},
            "viewport": {},
            "camera": {},
            "sides": {},
        }
        for side, path in paths.items():
            camera = cameras[side]
            with Image.open(path) as opened:
                image = opened.convert("RGB")
                row["viewport"][side] = active_viewport(image)
                box = _viewport_box(image, band_box(camera, band))
                row["sides"][side] = {
                    "luma": region_luma(image, box),
                    "rgb": [round(channel, 4) for channel in region_means(image, box)],
                }
            row["camera"][side] = camera
        reference = row["sides"]["native"]["luma"]
        for side, values in row["sides"].items():
            if side != "native":
                row[f"{side}_ratio"] = None if reference == 0 else values["luma"] / reference
        rows.append(row)
    return rows


def compare_capture(oracle, poses=POSES, port_dir=None):
    """The three sides of every accepted pose: the guest-native reference, the Wine frame and the port render.

    Each frame needs the camera record beside it, so the matched rays come from what the captures say about
    their own optics rather than from a FOV this script remembers.
    """
    oracle = Path(oracle)
    port_dir = oracle / "replay-final" / "port" if port_dir is None else Path(port_dir)
    rows = []
    for pose in poses:
        paths = {
            "native": oracle / "guest-native" / "png" / f"{pose}.png",
            "wine": oracle / "replay-final" / "shots" / WINE_SHOTS[pose],
            "port": port_dir / f"{pose}.png",
        }
        missing = sorted(str(path) for path in paths.values() if not path.exists())
        if missing:
            raise FileNotFoundError(f"{pose}: no frame for {', '.join(missing)}")
        cameras = {side: load_camera(path) for side, path in paths.items()}
        rows.extend(pose_measurements(pose, paths, cameras))
    return rows


def _print_comparison(rows):
    print(
        f'{"pose":<9}{"band":<8}{"elevation":>16}{"native":>8}{"wine":>8}{"port":>8}{"wine x":>9}{"port x":>8}  native rgb           port rgb'
    )
    for row in rows:
        sides = row["sides"]
        floor, ceiling = row["rays"]["elevation"]
        print(
            f'{row["pose"]:<9}{row["region"]:<8}'
            f'{f"{floor:+.1f}..{ceiling:+.1f}":>16}'
            f'{sides["native"]["luma"]:>8.3f}{sides["wine"]["luma"]:>8.3f}{sides["port"]["luma"]:>8.3f}'
            f'{row["wine_ratio"]:>9.2f}{row["port_ratio"]:>8.2f}  '
            f'{tuple(sides["native"]["rgb"])} {tuple(sides["port"]["rgb"])}'
        )


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("t3d", nargs="?", type=Path, help="Exported T3D to read the lighting actors from")
    parser.add_argument("--json", type=Path, help="Write the lighting record here instead of printing it")
    parser.add_argument("--table", action="store_true", help="Print the record as rows instead of JSON")
    parser.add_argument("--compare", type=Path, help="Measure the captured poses under this oracle directory")
    parser.add_argument(
        "--port", type=Path, help="With --compare, read the port side from this directory instead of the accepted capture"
    )
    parser.add_argument("--out", type=Path, help="Write the comparison rows here as JSON")
    parser.add_argument("--pack", type=Path, help="Write the lighting the Unity pack builder reads here as JSON")
    parser.add_argument("--poses", type=Path, help="Print the harness lines that re-shoot the port side of this pose record")
    parser.add_argument("--shots", type=Path, default=Path("port-shots"), help="Directory the pose screenshots land in")
    parser.add_argument(
        "--record-cameras",
        action="store_true",
        help="Write a camera record beside every frame of the --compare capture set",
    )
    parser.add_argument("--port-fov", type=float, default=85.0, help="Vertical FOV to record for the port side")
    parser.add_argument("--frame", type=Path, help="Write a camera record for this capture")
    parser.add_argument("--record-camera", type=Path, help="Where the camera record for --frame is written")
    parser.add_argument("--side", default="port", help="Which side a --frame record belongs to")
    parser.add_argument("--fov", type=float, help="The authored FOV of a --frame record, when it is not read live")
    parser.add_argument("--axis", default="vertical", help="Which axis a --fov was authored on: vertical or horizontal")
    parser.add_argument("--pitch", type=float, default=0.0, help="Camera pitch in degrees, positive up, for a --frame record")
    parser.add_argument("--source", default="recorded by hand", help="Where a --frame record's numbers came from")
    args = parser.parse_args()
    if args.record_cameras:
        if args.compare is None:
            parser.error("--record-cameras needs --compare")
        if args.fov is None:
            parser.error("--record-cameras needs --fov: a frame cannot report the angle it was shot at")
        verified = args.poses if args.poses else args.compare / "guest-native" / "verified-poses.json"
        for path in record_oracle_cameras(args.compare, verified, fov=args.fov, port_dir=args.port, port_fov=args.port_fov):
            print(path)
        return
    if args.record_camera is not None:
        if args.frame is None:
            parser.error("--record-camera needs --frame")
        if args.side == "port":
            payload = json.loads(sys.stdin.read())
            with Image.open(args.frame) as opened:
                viewport = active_viewport(opened)
            record = port_camera_record(payload, pitch=args.pitch, viewport=viewport)
        else:
            if args.fov is None:
                parser.error(f"--side {args.side} needs --fov: only the running game can be queried live")
            record = camera_record(args.side, args.frame, fov=args.fov, axis=args.axis, pitch=args.pitch, source=args.source)
        args.record_camera.parent.mkdir(parents=True, exist_ok=True)
        args.record_camera.write_text(json.dumps(record, indent=1, sort_keys=True) + "\n")
        print(args.record_camera)
        return
    if args.poses is not None:
        for line in port_capture_commands(args.poses, args.shots):
            print(line)
        return
    if args.pack is not None:
        if args.t3d is None:
            parser.error("--pack needs a T3D to read the lighting from")
        args.pack.parent.mkdir(parents=True, exist_ok=True)
        args.pack.write_text(
            json.dumps(unity_material_settings(parse_lighting(args.t3d.read_text(errors="replace"))), indent=2) + "\n"
        )
        print(args.pack)
        return
    if args.compare is not None:
        rows = compare_capture(args.compare, port_dir=args.port)
        if args.out is not None:
            args.out.parent.mkdir(parents=True, exist_ok=True)
            args.out.write_text(json.dumps(rows, indent=2, sort_keys=True) + "\n")
        _print_comparison(rows)
        return
    if args.t3d is None:
        parser.error("a T3D path is required")
    record = parse_lighting(args.t3d.read_text(errors="replace"))
    if args.json is not None:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(record, indent=2, sort_keys=True) + "\n")
        print(args.json)
        return
    if args.table:
        for zone in record["zones"]:
            print(f'zone {zone["name"]:<14} #{zone["zone_number"]:<3} fog={zone["fog"]} ambient={zone["ambient"]}')
        print(
            f'sky {record["sky"]["name"]} #{record["sky"]["zone_number"]} origin={record["sky"]["origin"]} fog={record["sky"]["fog"]}'
        )
        for part in record["sky"]["parts"]:
            print(f'  part {part["mesh"]:<44} skin={part["skin"]} glow={part["ambient_glow"]:.3f}/{part["scale_glow"]:.3f}')
        for card in record["fog_cards"]:
            print(f'  fog card {card["name"]:<22} zone={card["zone_name"]} glow={card["ambient_glow"]:.3f} at {card["location"]}')
        for sun in record["suns"]:
            color = ",".join(f"{channel:.3f}" for channel in sun["color"])
            print(f'sun {sun["name"]:<12} rgb=({color}) strength={sun["strength"]:.3f} dir={sun["direction"]}')
        print(f'lights {record["lights"]}')
        print(f'emitters { {name: entry["count"] for name, entry in record["emitters"].items()} }')
        return
    print(json.dumps(record, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
