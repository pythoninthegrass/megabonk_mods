"""Exercise the combat VPK through the local vita_mcp checkout and a dedicated SDL emulator."""

import asyncio
import base64
import io
import json
import os
import re
import sys
from mcp.client import Client
from pathlib import Path
from PIL import Image
from vita_mcp import server


async def main():
    if sys.argv[1:] not in ([], ["--forest"]):
        raise SystemExit("Usage: verify_runtime.py [--forest]")
    forest = bool(sys.argv[1:])
    for key in ("VITA3K_BIN", "VITA3K_DATA", "VITA_MCP_STATE", "VITA_MCP_CONTROL_DIR"):
        if not os.environ.get(key):
            raise RuntimeError(f"Configure an isolated run with {key}")
    build_var = "VITA_FOREST_BUILD_DIR" if forest else "VITA_COMBAT_RUNTIME_BUILD_DIR"
    default_build = ".tools/vita-forest" if forest else ".tools/vita-combat-runtime"
    build = Path(os.environ.get(build_var, default_build))
    vpk = (build / "megabonk-vita-combat.vpk").resolve(strict=True)
    async with Client(server.mcp) as client:

        async def call(name, **params):
            result = await client.call_tool(name, params)
            if result.is_error:
                raise RuntimeError(result.content[0].text)
            if name == "screenshot":
                return base64.b64decode(result.content[0].data)
            return json.loads(result.content[0].text)

        async def capture(name):
            png = await call("screenshot")
            image = Image.open(io.BytesIO(png))
            if image.size != (960, 544) or image.getcolors(9) is not None:
                raise RuntimeError(f"Unexpected {name} image")
            (build / f"{name}.png").write_bytes(png)
            return image

        async def wait(pattern):
            matched = (await call("log_wait", source="vita3k", pattern=pattern, timeout=8))["matched"]
            print(matched)
            return matched

        async def forest_play():
            await call("press", buttons=["cross"])
            await wait(r"screen=3 phase=0")
            selection = await capture("forest-selection")
            await call("press", buttons=["cross"])
            start = await wait(r"screen=2 phase=0 tick=0 .*live=20\b")
            await call("press", buttons=["leftstick_right"], hold_ms=600)
            x = re.search(r"x100=(-?\d+)", start)[1]
            await wait(rf"screen=2 phase=0 tick=[1-9]\d* x100=(?!{x} )-?\d+ z100=")
            image = await capture("forest-play")
            if image.tobytes() == selection.tobytes():
                raise RuntimeError("The Forest scene did not replace character selection")
            report = Path(os.environ["VITA3K_DATA"]) / "fs/ux0/data/megabonk-forest/run-metrics.csv"
            previous_rows = len(report.read_text().splitlines()) if report.exists() else 0
            await call("press", buttons=["start"])
            await wait(r"screen=0 phase=0")
            rows = report.read_text().splitlines()
            if len(rows) <= previous_rows or ",abandoned," not in rows[-1]:
                raise RuntimeError("The abandoned Forest run did not produce a metrics row")
            print("PASS: character selection, generated Forest, movement, metrics export and title return")

        if (await call("status"))["running"]:
            raise RuntimeError("The configured Vita3K instance is already busy")
        try:
            await call("deploy", vpk=str(vpk), title_id="MBVK00008" if forest else "MBVK00005",
                       wait_for="Combat ready")
            if forest:
                await forest_play()
            else:
                await call("press", buttons=["triangle"])
                await wait("screen=1 phase=0")
                setup = await capture("setup")
                point = await call("pixel", x=200, y=150)
                if point["rgba"] != bytes(setup.getpixel((200, 150))).hex():
                    raise RuntimeError("Pixel tool and screenshot disagree")
                for _ in range(2):
                    await call("press", buttons=["right"])
                await call("press", buttons=["cross"])
                await wait(r"screen=2 phase=0 tick=30 .*live=96\b")
                await capture("benchmark-96")
                await call("press", buttons=["start"])
                await wait("screen=0 phase=0")
                await call("press", buttons=["cross"])
                await wait(r"screen=2 phase=0 tick=0 .*live=20\b")
                await call("press", buttons=["leftstick_right", "rightstick_up"], hold_ms=750)
                await wait(r"screen=2 phase=0 tick=[1-9]\d* x100=[1-9]\d+")
                play = await capture("play")
                if play.tobytes() == setup.tobytes():
                    raise RuntimeError("The display did not change")
            await call("request_quit")
            async with asyncio.timeout(8):
                while (await call("status"))["running"]:
                    await asyncio.sleep(0.1)
            if not forest:
                print("PASS: controller, movement, PNG, pixel and SDL quit")
        finally:
            if (await call("status"))["running"]:
                await call("quit")


if __name__ == "__main__":
    asyncio.run(main())
