import ctypes
import os
import subprocess
from array import array
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
CAPTURES = ROOT / ".tools" / "task092" / "captures"
SIDE = 241
# PC units; float rounding only, against relief of about 50 to 60 units.
TOLERANCE = 0.001


def test_desert_heightfield(tmp_path):
    binary = tmp_path / "test_desert"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-ffp-contract=off",
            *(str(SOURCE / name) for name in ("test_desert.c", "desert.c", "consistent_random.c")),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)


def read_floats(path):
    values = array("f")
    values.frombytes(path.read_bytes())
    return values


def test_desert_heightfield_matches_local_pc_captures(tmp_path):
    captures = sorted(CAPTURES.glob("StageDesert*-noise.f32"))
    if not captures:
        pytest.skip("no local PC terrain captures")
    library = tmp_path / "desert.so"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-shared",
            "-fPIC",
            "-ffp-contract=off",
            *(str(SOURCE / name) for name in ("desert.c", "consistent_random.c")),
            "-lm",
            "-o",
            str(library),
        ],
        check=True,
    )
    desert = ctypes.CDLL(str(library))
    failures = []
    for capture in captures:
        name, seed, _ = capture.stem.split("-")
        stage = int(name.removeprefix("StageDesert")) - 1
        noise = (ctypes.c_float * (SIDE * SIDE))()
        desert.desert_noise(noise, int(seed), stage)
        heights = (ctypes.c_float * (SIDE * SIDE + 1))()
        desert.desert_generate(heights, int(seed), stage)
        scale = heights[SIDE * SIDE]

        # The noise grid is the game's float[x, y]; the vertex list runs row by row.
        stock_noise = read_floats(capture)
        vertices = read_floats(capture.with_name(f"{name}-{seed}-vertices.f32"))
        assert len(stock_noise) == SIDE * SIDE and len(vertices) == SIDE * SIDE * 3
        noise_errors, height_errors = [], []
        for row in range(SIDE):
            for column in range(SIDE):
                i = column + row * SIDE
                noise_errors.append(abs(noise[i] - stock_noise[column * SIDE + row]))
                assert vertices[3 * i] == column - 120 and vertices[3 * i + 2] == 120 - row
                height_errors.append(abs(heights[i] - vertices[3 * i + 1] * 8 * scale))
        report = (
            f"{name} seed {seed}: noise max {max(noise_errors):.3g} mean {sum(noise_errors) / len(noise_errors):.3g}, "
            f"height max {max(height_errors):.3g} mean {sum(height_errors) / len(height_errors):.3g} PC units"
        )
        print(report)
        if max(height_errors) > TOLERANCE:
            failures.append(report)
    assert not failures
