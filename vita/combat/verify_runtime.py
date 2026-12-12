"""Exercise the combat VPK through the local vita_mcp checkout and a dedicated SDL emulator."""

import asyncio
import base64
import io
import json
import os
from mcp.client import Client
from pathlib import Path
from PIL import Image
from vita_mcp import server


async def main():
    for key in ("VITA3K_BIN", "VITA3K_DATA", "VITA_MCP_STATE", "VITA_MCP_CONTROL_DIR"):
        if not os.environ.get(key):
            raise RuntimeError(f"Configure an isolated run with {key}")
    build = Path(os.environ.get("VITA_COMBAT_RUNTIME_BUILD_DIR", ".tools/vita-combat-runtime"))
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
            print((await call("log_wait", source="vita3k", pattern=pattern, timeout=8))["matched"])

        if (await call("status"))["running"]:
            raise RuntimeError("The configured Vita3K instance is already busy")
        try:
            await call("deploy", vpk=str(vpk), title_id="MBVK00005", wait_for="Combat ready")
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
            print("PASS: controller, movement, PNG, pixel and SDL quit")
        finally:
            if (await call("status"))["running"]:
                await call("quit")


if __name__ == "__main__":
    asyncio.run(main())
