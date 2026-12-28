# pyright: reportMissingImports=false

"""
MCP server over the MegabonkLevels dev harness (see docs/development.md). Exposes the harness commands as
typed tools so an agent can drive the game without shelling out to run.py, and returns screenshots as inline
image content. stdout is the MCP protocol channel: nothing here may print to it.

Run: uv run --script scripts/mcp_server.py
"""

import anyio
import contextlib
import io
import jq
import json
import os
import re
import sys
import tempfile
import time
import toon_format
from mcp.server import MCPServer
from mcp.server.mcpserver import Context, Image
from mcp.server.mcpserver.exceptions import ToolError
from mcp_types import CallToolResult, TextContent
from megabonk_harness import run
from megabonk_harness.checkout import CheckoutNotFound, repo_root
from pathlib import Path
from PIL import Image as PilImage
from pydantic import Field, StrictBool
from typing import Annotated, Literal

TIMEOUT = 15.0
MAX_QUERY_DEPTH = run.MAX_QUERY_DEPTH
LAUNCH_MARKER = "DevHarness: enabled"
LOG_POLL_INTERVAL = 0.2
ENCODING_ENV = "MEGABONK_MCP_ENCODING"
ENCODINGS = ("json", "json-min", "toon")
DEFAULT_ENCODING = "json-min"
# Mirrors KeyNames.All in src/MegabonkLevels.Mod/key_names.cs; a test keeps the two in step.
KEY_NAMES = (
    *"ABCDEFGHIJKLMNOPQRSTUVWXYZ",
    *(f"Alpha{i}" for i in range(10)),
    *(f"Keypad{i}" for i in range(10)),
    *(f"F{i}" for i in range(1, 13)),
    "UpArrow", "DownArrow", "LeftArrow", "RightArrow",
    "Escape", "Return", "Backspace", "Delete", "Space", "Tab",
    "LeftShift", "RightShift", "LeftControl", "RightControl", "LeftAlt", "RightAlt",
    "BackQuote", "PageUp", "PageDown", "Home", "End",
)  # fmt: skip

mcp = MCPServer("megabonk")


def _game_dir() -> Path:
    return run.resolve_game_dir(run.load_lookup())


def _harness() -> Path:
    return _game_dir() / "harness"


def _encoding() -> str:
    encoding = run.load_lookup()(ENCODING_ENV) or DEFAULT_ENCODING
    if encoding not in ENCODINGS:
        raise ToolError(f"{ENCODING_ENV} must be one of {', '.join(ENCODINGS)}, got {encoding!r}")
    return encoding


def _encode(payload: object, wrap: bool = True) -> CallToolResult:
    """Encode a structured tool result per MEGABONK_MCP_ENCODING; json keeps indented text plus structured_content, the others send text only."""
    encoding = _encoding()
    if payload is None:
        return CallToolResult(content=[], structured_content={"result": None} if encoding == "json" and wrap else None)
    if encoding == "toon":
        text = toon_format.encode(payload)
    elif encoding == "json-min":
        text = json.dumps(payload, separators=(",", ":"))
    else:
        text = json.dumps(payload, indent=2)
    structured = ({"result": payload} if wrap else payload) if encoding == "json" else None
    return CallToolResult(content=[TextContent(type="text", text=text)], structured_content=structured)


async def _request(harness: Path, payload: dict[str, object], timeout: float, request=None) -> dict | None:
    """Send a harness command off the event loop; raise ToolError on a rejection, a timeout or an ok:false result."""
    outcome, result = await anyio.to_thread.run_sync(request or run.request_result, harness, payload, timeout)
    if outcome == "done" and not (result is not None and result.get("ok") is False):
        return result
    error = result.get("error") if result is not None else None
    raise ToolError(error if error else f"{payload['command']} {outcome}")


async def _command(harness: Path, payload: dict[str, object], timeout: float, request=None) -> CallToolResult:
    """Send a harness command and encode its result; the encoding is validated first so a bad setting does not follow a game action."""
    _encoding()
    return _encode(await _request(harness, payload, timeout, request))


@mcp.tool()
async def clear_console_log() -> CallToolResult:
    """Delete the in-game console's persisted history and scrollback (UserData/console_log.jsonl) so the next launch starts with an empty console. Use it after changing behaviour or output that earlier console lines recorded, since the console replays old output after a relaunch. A running game keeps its in-memory history until it relaunches, so call this before relaunch. Returns the path and whether a log was removed."""
    log = run.console_log_path(_game_dir())
    return _encode({"path": str(log), "removed": run.clear_console_log(_game_dir())}, wrap=False)


@mcp.tool()
async def paths() -> CallToolResult:
    """Return the resolved game_dir, harness folder, latest_log path and levels_dir (where the editor saves custom levels), so harness command files can be written without hand-typing the prefix path."""
    game = _game_dir()
    return _encode(
        {
            "game_dir": str(game),
            "harness": str(game / "harness"),
            "latest_log": str(run.latest_log_path(game)),
            "levels_dir": str(game / "UserData" / "Levels"),
        },
        wrap=False,
    )


@mcp.tool()
async def relaunch(
    ctx: Context,
    level: str | None = None,
    map: int | None = None,
    stage: int | None = None,
    tier: int | None = None,
    seed: int | None = None,
    unseeded: bool = False,
    no_level: bool = False,
) -> CallToolResult:
    """Quit and relaunch the game, load a level, enter editor with 2 Feathers, enemy spawns on and normal damage; MEGABONK_RELAUNCH_FEATHERS sets the Feathers amount (0 leaves it alone); MEGABONK_RELAUNCH_SPAWNS=false stops spawns and MEGABONK_RELAUNCH_INVULNERABLE=true makes the player invulnerable; returns the final state. no_level stops at the main menu without loading a level or entering the editor, e.g. to check the stock character screen. map (eMap value, e.g. 64 for Hell), stage, tier and seed optionally replace those fields of the level file for this load only. unseeded leaves seeding to the game, which rolls its own seed instead of the mod forcing one; it cannot be combined with seed."""
    if unseeded and seed is not None:
        raise ToolError("relaunch: unseeded and seed cannot both be set")
    game_dir = _game_dir()
    harness = game_dir / "harness"
    level_path = None if no_level else Path(level) if level else run.example_forest_level()
    task = run.launch_task(run.resolve_macos_runtime(run.load_lookup()))
    errors: list[str] = []
    progress = {"step": 0}

    def on_step(message: str) -> None:
        progress["step"] += 1
        with contextlib.suppress(Exception):
            anyio.from_thread.run(ctx.report_progress, float(progress["step"]), None, message)

    overrides = {k: v for k, v in (("map", map), ("stage", stage), ("tier", tier), ("seed", seed)) if v is not None}
    if unseeded:
        overrides["unseeded"] = True
    ok = await anyio.to_thread.run_sync(
        run.relaunch,
        harness,
        game_dir,
        level_path,
        TIMEOUT,
        task,
        on_step,
        errors.append,
        overrides,
        run.resolve_relaunch_spawns(run.load_lookup()),
        run.resolve_relaunch_invulnerable(run.load_lookup()),
        run.resolve_relaunch_feathers(run.load_lookup()),
    )
    if not ok:
        raise ToolError("; ".join(errors) if errors else "relaunch failed")
    return await _command(harness, run.build_command("state"), TIMEOUT)


@mcp.tool()
async def load(
    level: str,
    map: int | None = None,
    stage: int | None = None,
    tier: int | None = None,
    seed: int | None = None,
    unseeded: bool = False,
    character: str | None = None,
) -> CallToolResult:
    """Load a level file and start it. character (calcium, tonymczoom or squeaker) names the run's character when MEGABONK_DEV is on; the default is Tony McZoom. map (eMap value, e.g. 64 for Hell), stage, tier and seed optionally replace those fields of the level file for this load only; the file is not modified. unseeded leaves seeding to the game, which rolls its own seed instead of the mod forcing one; it cannot be combined with seed."""
    if unseeded and seed is not None:
        raise ToolError("load: unseeded and seed cannot both be set")
    payload = run.build_load_level_command(run.to_game_path(Path(level).resolve()), map, stage, tier, seed, character, unseeded)
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def quit() -> bool:
    """Quit the game and wait for the process to exit; a game that is not running counts as quit."""
    harness = _harness()
    if not await anyio.to_thread.run_sync(run.running_game_pids):
        return True
    await _request(harness, run.build_command("quit"), TIMEOUT)
    return await anyio.to_thread.run_sync(run.wait_for_exit)


@mcp.tool()
async def screenshot(
    *,
    directory: str | None = None,
    filename: str | None = None,
    overwrite: bool = False,
    scale: float | None = None,
    crop: list[int] | None = None,
) -> list[Image | str]:
    """Save a PNG (default: timestamped name in the repo's gitignored .tools/evidence), returning inline image and absolute path. Creates directories; refuses to replace an existing file unless overwrite is true. filename must be a single .png basename. To cut token cost, crop [x, y, width, height] (screenshot pixels) and scale (0 to 1] shrink the inline image only; the saved file is the full capture."""
    if filename is not None and (
        not filename
        or any(c in filename for c in '/\\\x00<>:"|?*')
        or any(ord(c) < 32 for c in filename)
        or not filename.lower().endswith(".png")
    ):
        raise ToolError("screenshot: filename must be a single .png basename without path separators or invalid characters")
    if scale is not None and not 0 < scale <= 1:
        raise ToolError("screenshot: scale must be greater than 0 and at most 1")
    if crop is not None and (len(crop) != 4 or crop[0] < 0 or crop[1] < 0 or crop[2] <= 0 or crop[3] <= 0):
        raise ToolError("screenshot: crop must be [x, y, width, height] with x and y >= 0 and positive width and height")
    harness = _harness()
    try:
        folder = Path(directory if directory is not None else run.evidence_dir()).resolve()
        out = folder / (filename if filename is not None else f"megabonk-{time.time_ns()}.png")
        if not overwrite and (out.exists() or out.is_symlink()):
            raise FileExistsError(f"{out} already exists")
        folder.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix=".megabonk-", dir=folder) as staging:
            capture = Path(staging) / "capture.png"
            await _request(harness, run.build_command("screenshot", run.to_game_path(capture)), TIMEOUT)
            captured = await anyio.to_thread.run_sync(run.wait_for_png, capture, TIMEOUT)
            if not captured:
                raise ToolError(f"screenshot: no valid PNG at {capture} after {TIMEOUT}s; retry the capture")
            image = Image(data=_shrink_png(capture.read_bytes(), scale, crop), format="png")
            if overwrite:
                os.replace(capture, out)
            else:
                out.hardlink_to(capture)
        return [image, f"Saved screenshot to {out}"]
    except FileExistsError as exc:
        raise ToolError(f"screenshot: destination exists; choose another filename or directory: {exc}") from exc
    except (OSError, ValueError) as exc:
        raise ToolError(f"screenshot: cannot save PNG; check directory, filename and write permissions: {exc}") from exc


def _shrink_png(data: bytes, scale: float | None, crop: list[int] | None) -> bytes:
    if scale is None and crop is None:
        return data
    with PilImage.open(io.BytesIO(data)) as source:
        image = source.convert("RGBA")
    if crop is not None:
        x, y, width, height = crop
        if x + width > image.width or y + height > image.height:
            raise ToolError(f"screenshot: crop {crop} is outside the {image.width}x{image.height} capture")
        image = image.crop((x, y, x + width, y + height))
    if scale is not None:
        image = image.resize((max(1, round(image.width * scale)), max(1, round(image.height * scale))), PilImage.LANCZOS)
    buffer = io.BytesIO()
    image.save(buffer, format="PNG")
    return buffer.getvalue()


@mcp.tool()
async def state() -> CallToolResult:
    """Return the game's current state (level, editor, player, tool, selection)."""
    return await _command(_harness(), run.build_command("state"), TIMEOUT)


@mcp.tool()
async def console(line: str) -> CallToolResult:
    """Run a raw console line without opening the overlay. Returns result.ok and result.lines (the overlay's printed lines); refusals such as 'requires MEGABONK_DEV' have result.ok false. Uses the same registry, gating, scrollback and history as typed input."""
    try:
        payload = run.build_console_command(line)
    except ValueError as error:
        raise ToolError(str(error)) from error
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def editor(on: bool) -> CallToolResult:
    """Enter or leave editor mode (frozen run, free-fly camera), like pressing F8."""
    return await _command(_harness(), run.build_editor_command(on), TIMEOUT)


@mcp.tool()
async def freeze() -> CallToolResult:
    """Pause gameplay through MyTime.Pause."""
    return await _command(_harness(), run.build_command("freeze"), TIMEOUT)


@mcp.tool()
async def resume() -> CallToolResult:
    """Unpause gameplay through MyTime.Unpause."""
    return await _command(_harness(), run.build_command("resume"), TIMEOUT)


@mcp.tool()
async def hud(on: bool) -> CallToolResult:
    """Show or hide the stock HUD, its minimap coordinate label and follow-player health bar, without resetting the coordinate toggle."""
    return await _command(_harness(), run.build_hud_command(on), TIMEOUT)


@mcp.tool()
async def coordinates(on: bool) -> CallToolResult:
    """Show or hide coordinates in gameplay or editor mode without changing the HUD, pause or camera. Also toggled with F7; off by default."""
    return await _command(_harness(), run.build_coordinates_command(on), TIMEOUT)


@mcp.tool()
async def invulnerable(on: bool) -> CallToolResult:
    """Make the player survive enemy damage (on) or restore normal damage (off)."""
    return await _command(_harness(), run.build_command("invulnerable" if on else "vulnerable"), TIMEOUT)


@mcp.tool()
async def kill() -> CallToolResult:
    """End the run at once by killing the player through PlayerHealth.KillPlayer, even when invulnerable; the game shows its death screen."""
    return await _command(_harness(), run.build_command("kill"), TIMEOUT)


@mcp.tool()
async def restart_run() -> CallToolResult:
    """Run the game's own restart, the death screen's Retry button (MapController.RestartRun), without OS-level input on the Rewired menu."""
    return await _command(_harness(), run.build_command("restart-run"), TIMEOUT)


@mcp.tool()
async def damage(amount: Annotated[int, Field(strict=True, ge=1, le=99)], nonlethal: StrictBool = True) -> CallToolResult:
    """Apply any integer 1–99 HP damage, bypassing shield, through normal game reactions and cooldowns. Nonlethal preserves at least 1 HP by default; false may end the run. Returns requested/actual damage, before/after health and blocked/clamped status."""
    try:
        payload = run.build_damage_command(amount, nonlethal)
    except ValueError as error:
        raise ToolError(str(error)) from error
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def press_death_confirm() -> CallToolResult:
    """Press Confirm on the death screen ("you ded"), opening the run summary, through the button's own handler. Returns {screenWasOpen, button}. Waits up to 15 s for the Confirm button to activate, since it appears a few seconds after the kill. Errors, with no side effects, when the death screen is still not showing or its Confirm button is still not interactable after that."""
    return await _command(_harness(), run.build_command("press-death-confirm"), TIMEOUT, run.request_press)


@mcp.tool()
async def press_summary_restart() -> CallToolResult:
    """Press the run summary screen's Restart button, the player-facing path that ends in MapController.RestartRun, unlike restart_run which skips both screens. Returns {screenWasOpen, button}. Waits up to 15 s for the summary to show. Errors, with no side effects, when the summary is still not showing or the button is still not interactable after that."""
    return await _command(_harness(), run.build_command("press-summary-restart"), TIMEOUT, run.request_press)


@mcp.tool()
async def music(action: str, track: int | None = None) -> CallToolResult:
    """Control the level's music like the console's music.* verbs. action is play (resume), pause, next, prev, track (with a 1-based track number), list or now. next, prev, track, list and now act on a pack or runtime-mp3 playlist and reply 'no custom playlist on this stage' elsewhere; play and pause also work on stock music. Returns message (the console text), playlist, count, current (1-based) and tracks."""
    try:
        payload = run.build_music_command(action, track)
    except ValueError as error:
        raise ToolError(str(error)) from error
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def kill_enemies(target: str) -> CallToolResult:
    """Kill the nearest enemy (nearest), every live enemy (all) or every boss (bosses) by submitting lethal damage through the game's own enemy damage path, so the death events a real kill raises fire. Returns the target, how many were found and killed, and how many were bosses; read the boss events with log_wait. A freshly spawned boss took no damage (hpAfter equal to hpBefore, killed 0) while the editor froze the run, and for a short time after it was left; retry once the run has been unfrozen for a few seconds."""
    try:
        payload = run.build_kill_enemies_command(target)
    except ValueError as error:
        raise ToolError(str(error)) from error
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def spawn_enemy(
    name: str, distance: float | None = None, count: int | None = None, lateral: float | None = None, boss: bool = False
) -> CallToolResult:
    """Place an EnemyData by asset name (for example Mummy, Pharaoh1, GhostKingData, Miniboss_SkeletonKing; list them with query_objects EnemyData) ahead of the gameplay camera through EnemyManager.SpawnEnemy. distance is horizontal units ahead (default 10, up to 200), count spreads 1 to 20 enemies 4 units apart, lateral shifts the group sideways (negative is left) and boss sets the game's Boss flag. A distance of 0.1 with a lateral offset puts the enemy at the player's camera depth, which makes pixel heights comparable. Freeze the run first for a stationary frame; bosses and ghosts need about a second of play to finish spawning in. Returns the ids and positions."""
    try:
        payload = run.build_spawn_enemy_command(name, distance, count, boss, lateral)
    except ValueError as error:
        raise ToolError(str(error)) from error
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def final_stage() -> CallToolResult:
    """Load the final boss stage through the game's own MapController.LoadFinalStage on a live run, which plays the intro cinematic and starts the final fight. invulnerable is cleared by the stage change and the boss kills the player within seconds, so send invulnerable again once the stage has loaded."""
    return await _command(_harness(), run.build_command("final-stage"), TIMEOUT)


@mcp.tool()
async def character_screen(on: bool) -> CallToolResult:
    """Restrict the game's Character Selection screen to Calcium and Tony McZoom, pinned first with every other character greyed out (on), or restore the stock grid (off). Applies at once if the screen is built and whenever it opens."""
    return await _command(_harness(), run.build_character_screen_command(on), TIMEOUT)


@mcp.tool()
async def spawns(on: bool) -> CallToolResult:
    """Allow new enemy spawns (on) or stop them (off). Off leaves enemies already alive and resets on level load; state reports spawnsOff."""
    return await _command(_harness(), run.build_spawns_command(on), TIMEOUT)


@mcp.tool()
async def perf(
    verb: str,
    count: int | None = None,
    value: float | None = None,
    target: str | None = None,
    enabled: bool | None = None,
    hp: int | None = None,
) -> CallToolResult:
    """Frame-time profiler, gated on the dev harness. verb is report, status, start, reset, spawn, timescale, toggle, vsync, render, physics, animation, health or census. start clears the frame buffer and timers and begins a window; report returns frame percentiles (mean/p50/p90/p99/max ms), enemy counts, live player hp and the per-tick and per-patch ms totals; status returns the live toggles. spawn adds count enemies (1-300) in a dense disc around the player. timescale holds MyTime.timeScale at value (0.05-20), or releases it when value is omitted. toggle switches one mod tick (target KillFloor, PositionLabel, LevelMusic, ...) or one stock patch probe (target EnemyManager.Update, AnimatedMesh.Update, ...) off and on with enabled, or every tick and probe with target all. vsync off lifts the 60 fps cap so cost inside the frame budget shows up; restore it with vsync on. render off hides only the enemies' renderers (Renderer.enabled=false on the live enemies) so AI, physics and animation keep running: the render-only A/B against the same population with render on; status carries renderCull and enemyPositionSum. physics off makes every Rigidbody under the live enemies kinematic (isKinematic=true) so they leave the solver with AI, renderers and animation running; status carries physicsFreeze with rigidbodiesKinematic, what the arm suppresses and a fidelity note, because a kinematic swarm also loses its contacts and any movement driven through Rigidbody.velocity. animation off disables Behaviour.enabled on the live enemies' AnimatedMesh and Animator components with renderers, colliders and rigidbodies running; status carries animationCull with behavioursOff and per-type counts. The three controls are independent: arm one at a time and status says which are armed. health keeps the player alive through a window the way the invulnerable verb does (Mirror and Feathers stacks) and additionally writes hit points (hp, default 1000000): a death screen pauses the run and poisons the sample, so call health before spawning a swarm. reset restores the time scale, every toggle, the render cull, the physics freeze, the animation cull and the invulnerability grant. Frames are only counted while the game runs, so resume and vsync off before a window and never call screenshot inside one."""
    if verb not in run.PERF_ACTIONS:
        raise ToolError(f"unknown perf verb '{verb}'; expected {', '.join(run.PERF_ACTIONS)}")
    if verb == "spawn" and not (count is not None and 1 <= count <= run.PERF_MAX_ENEMIES):
        raise ToolError(f"perf spawn needs count from 1 to {run.PERF_MAX_ENEMIES}")
    if verb == "timescale" and value is not None and not run.PERF_MIN_TIME_SCALE <= value <= run.PERF_MAX_TIME_SCALE:
        raise ToolError(f"perf timescale needs value from {run.PERF_MIN_TIME_SCALE} to {run.PERF_MAX_TIME_SCALE}")
    if verb == "toggle" and (not target or enabled is None):
        raise ToolError("perf toggle needs target and enabled")
    if verb == "vsync" and enabled is None:
        raise ToolError("perf vsync needs enabled")
    if verb in ("render", "physics", "animation") and enabled is None:
        raise ToolError(f"perf {verb} needs enabled")
    if verb == "health" and hp is not None and not 1 <= hp <= run.PERF_MAX_PLAYER_HP:
        raise ToolError(f"perf health needs hp from 1 to {run.PERF_MAX_PLAYER_HP}")
    return await _command(
        _harness(),
        run.build_perf_command(verb, count, value, target, enabled, hp if verb == "health" else None),
        TIMEOUT,
    )


@mcp.tool()
async def camera(position: list[float] | None = None, rotation: list[float] | None = None, clear: bool = False) -> CallToolResult:
    """Hold the camera at a world pose (position and rotation euler degrees), or return it to the game with clear."""
    if clear:
        payload = run.build_command("camera-clear")
    elif position is not None and rotation is not None:
        payload = run.build_camera_command(tuple(position), tuple(rotation))
    else:
        raise ToolError("camera: give position and rotation, or clear=true")
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def key(key: str, modifiers: list[str] | None = None, action: Literal["tap", "down", "up"] = "tap") -> CallToolResult:
    """Inject a key for the editor (not the game's own input). Valid names are listed under "Key, mouse and type commands" in docs/development.md (A-Z, Alpha0-9, F1-F12, arrows, Escape, Return, Space, Tab, shift/control/alt). tap presses and releases over the next frames (one frame down, one up; with modifiers they are held around it, four frames); down holds until up. modifiers only apply to tap. Returns once the mod queued it, so take a screenshot after a moment to see the effect."""
    if modifiers and action != "tap":
        raise ToolError("key: modifiers are only valid with action=tap")
    unknown = [name for name in (key, *(modifiers or [])) if name not in KEY_NAMES]
    if unknown:
        raise ToolError(f"key: the mod does not accept {unknown}; valid names: {', '.join(KEY_NAMES)}")
    return await _command(_harness(), run.build_key_command(action, key, modifiers), TIMEOUT)


@mcp.tool()
async def mouse(
    action: Literal["move", "click", "down", "up", "scroll", "clear"],
    x: float | None = None,
    y: float | None = None,
    button: int = 0,
    delta: float | None = None,
) -> CallToolResult:
    """Inject mouse input for the editor. x and y are screenshot pixels with the origin at the top left, the same space as the screenshot tool and the screen field of state. move needs x and y; click, down and up take an optional x and y (both or neither) that move the pointer first, and button 0 left, 1 right, 2 middle; scroll turns the wheel by delta notches (positive up) after the optional move and needs delta; the console scrolls three lines per notch while the pointer is over it; clear returns the pointer to the real cursor. A click is one frame down then one frame up, so a screenshot straight after may predate its effect."""
    if (x is None) != (y is None):
        raise ToolError("mouse: give both or neither of x and y")
    if action == "move" and x is None:
        raise ToolError("mouse: move needs x and y")
    if action == "scroll" and delta is None:
        raise ToolError("mouse: scroll needs delta")
    if action != "scroll" and delta is not None:
        raise ToolError("mouse: delta only applies to scroll")
    position = (x, y) if x is not None and y is not None else None
    payload = run.build_mouse_command(action, position, button if action in ("click", "down", "up") else None, delta)
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def ui_tree(x: float | None = None, y: float | None = None) -> CallToolResult:
    """List the editor's widgets (toolbar buttons and tools, load list, palette entries and tabs) as {name, x, y, width, height, enabled} in screenshot pixels, the space of the screenshot and mouse tools. Give both x and y to also get `at`, the name of the first listed widget under that pixel (null over the world). Names are what click_widget takes; enabled is false for a button that ignores clicks (Undo with nothing to undo); anything on another palette page is not listed. Needs editor mode."""
    if (x is None) != (y is None):
        raise ToolError("ui_tree: give both or neither of x and y")
    position = (x, y) if x is not None and y is not None else None
    return await _command(_harness(), run.build_ui_tree_command(position), TIMEOUT)


@mcp.tool()
async def ui_buttons(x: float | None = None, y: float | None = None) -> CallToolResult:
    """List the game's own active, visible buttons (main menu, Shop, Unlocks, death summary, reward windows) as {name, label, kind, x, y, width, height, interactable}, topmost first, in screenshot pixels (the space of the screenshot and mouse tools). Names are the hierarchy path from the scene root, with [i] among same-named siblings and #n for any remaining repeat, so they stay the same across launches; label is the button's text. interactable comes from the game's own state (Selectable and every CanvasGroup above it). Give both x and y to also get `at`, the name of the topmost listed button under that pixel (null over empty space). Works outside editor mode; it only reads, so pressing is a separate step."""
    if (x is None) != (y is None):
        raise ToolError("ui_buttons: give both or neither of x and y")
    position = (x, y) if x is not None and y is not None else None
    return await _command(_harness(), run.build_ui_buttons_command(position), TIMEOUT)


@mcp.tool()
async def press_button(name: str) -> CallToolResult:
    """Press the stock button or toggle named as ui_buttons lists it (the hierarchy path, e.g. UI/Tabs/Menu/Content/Main/Buttons/B_Play), through its own click handling, so the game reacts as it does to a player's click. A Button runs its onClick; a Toggle is flipped and the result carries isOn. Returns {name, label, kind}. The name is matched against a fresh listing; matching is case-sensitive, with a differently cased name accepted only when exactly one listed name matches. An unknown or hidden name is an error listing the available names, and a non-interactable button is an error; neither has any side effect. Works outside editor mode. The effect lands over the next frames, so poll ui_buttons for the expected buttons before reading or taking a screenshot. A press of a Shop Buy button can spend silver."""
    return await _command(_harness(), run.build_press_button_command(name), TIMEOUT)


@mcp.tool()
async def material_dump(object: str | None = None) -> CallToolResult:  # noqa: A002
    """Dump the shader, keywords, textures and colours of every material under the scene objects whose own or ancestor name contains `object` (case-insensitive, default Warehouse), with counts of shaders, keyword sets and materials with no texture. Use it to find out why a pack mesh renders flat white; compare the keywords with a textured game material (shader_report lists those)."""
    return await _command(_harness(), run.build_material_dump_command(object), TIMEOUT)


@mcp.tool()
async def kf1_light(
    ambient: float | None = None, sun_strength: float | None = None, sun_fill: float | None = None
) -> CallToolResult:
    """Read or write the KF1 pack's key light on its loaded materials: the ambient floor and the shadowed sun share in 0..1, sun strength in 0..4 (the shader clamps only the first two, so a stronger sun can push a lit face to white). Omit all three to read them. Writes last only for this process: the bundle's own values come back on the next launch, so record what you keep. Use it to probe how much range the level's lighting is leaving on the table before rebuilding the pack."""
    return await _command(_harness(), run.build_kf1_light_command(ambient, sun_strength, sun_fill), TIMEOUT)


@mcp.tool()
async def save_level(level: str | None = None) -> CallToolResult:
    """Save the editor's level like the Save button, optionally as `level` (normalized to a safe *.mblevel.json file name; omitted, the save field's text is used). Returns {name, path, edits}. Needs editor mode with a live run; a failed write is an error."""
    return await _command(_harness(), run.build_save_level_command(level), TIMEOUT)


@mcp.tool()
async def new_level(
    level: str | None = None,
    map: int | None = None,
    stage: int | None = None,
    tier: int | None = None,
    size: int | None = None,
) -> CallToolResult:
    """Write a blank from-scratch level (a flat `size` by `size` grid, default 7, at least 3, with the spawn at the centre and the boss spawner two cells east) and start it in the editor, as `level` (normalized; default the first free untitled-N; an existing name is an error). `map` is the eMap value (default 1, Forest), `stage` the stage index and `tier` the map tier (both default 0). Returns {name, path}. Loads through the normal level load, so the current run is replaced; a grid larger than the stage's stock size is an error."""
    return await _command(_harness(), run.build_new_level_command(level, map, stage, tier, size), TIMEOUT)


@mcp.tool()
async def palette() -> CallToolResult:
    """List every editor palette entry for the loaded map as {count, entries}, each entry [catalog id, display name, category, map]. It covers all five maps (about 490 rows), so prefer `run.py palette` redirected to a file and filtered with jq over reading it inline."""
    return await _command(_harness(), run.build_command("palette"), TIMEOUT)


@mcp.tool()
async def list_levels() -> CallToolResult:
    """List the saved custom-level files as {directory, levels}; the names are what the editor's Load list shows and what a load needs after the directory."""
    return await _command(_harness(), run.build_command("list-levels"), TIMEOUT)


@mcp.tool()
async def click_widget(name: str) -> CallToolResult:
    """Left-click the centre of the named editor widget, e.g. Save, Undo, Tool:Place, Tab:All, Palette:<entry id>; take names from ui_tree (case-insensitive). Returns the widget's rect. An unknown name is an error that lists the known names, and a disabled widget is an error too. Like mouse click, the effect lands over the next frames, so read state or take a screenshot after a moment. Tool:<tool> selects that tool, same as its hotkey (key Alpha1 to Alpha6). Needs editor mode."""
    return await _command(_harness(), run.build_click_widget_command(name), TIMEOUT)


@mcp.tool()
async def type_text(text: str) -> CallToolResult:
    """Type 1 to 200 characters into the focused editor text field, one character per frame; \\b is backspace and \\n is return. A screenshot straight after may show only part of the text."""
    return await _command(_harness(), run.build_type_command(text), TIMEOUT)


@mcp.tool()
async def teleport(position: list[float] | None = None, cell: list[int] | None = None) -> CallToolResult:
    """Move the player. Give exactly one of position (world [x, y, z], the feet point) or cell ([cx, cz], the grid used by state; needs a loaded custom level). Returns the body position and cell at the moment of the call; the transform catches up within about a second, so wait before reading state. Targets below the kill floor are rejected."""
    if (position is None) == (cell is None):
        raise ToolError("teleport: give exactly one of position or cell")
    if position is not None and len(position) != 3:
        raise ToolError("teleport: position needs three numbers")
    if cell is not None and len(cell) != 2:
        raise ToolError("teleport: cell needs two integers")
    payload = run.build_teleport_command(
        tuple(position) if position is not None else None, tuple(cell) if cell is not None else None
    )
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def item(name: str, amount: int | None = None) -> CallToolResult:
    """Read or set the player's amount of a game item. name is a case-sensitive EItem member such as Mirror or Feathers. Without amount it only reads; with amount (0 to 999) it sets the amount exactly, 0 removing the item. Returns {item, before, after}. An unknown name or out-of-range amount is rejected and nothing changes."""
    return await _command(_harness(), run.build_item_command(name, amount), TIMEOUT)


@mcp.tool()
async def silver(amount: int | None = None) -> CallToolResult:
    """Read or set the profile's silver balance; no run needs to be live. Without amount it only reads; with amount (an integer from 0 to 2,000,000,000) it sets the balance exactly through the game's own AddSilver/RemoveSilver and saves the profile at once. Returns {before, after}. A negative or above-cap amount is a tool error and nothing is sent. A set writes the profile and funds Shop purchases, so set it back when a check is done."""
    if amount is not None and not 0 <= amount <= run.MAX_SILVER_AMOUNT:
        raise ToolError(f"silver: amount must be an integer from 0 to {run.MAX_SILVER_AMOUNT}")
    return await _command(_harness(), run.build_silver_command(amount), TIMEOUT)


@mcp.tool()
async def gold(amount: Annotated[int, Field(strict=True)] | Literal["max"] | None = None) -> CallToolResult:
    """Read or set the live player's gold; a run must be live. Without amount it only reads; with amount (an integer from 0 to 2,000,000,000, or the literal string "max" for the cap) it sets the gold exactly through the game's own ChangeGold, applied in per-frame chunks. Returns {before, after}. Gold is run-scoped: a set dies with the run and never writes the profile. A negative, above-cap or unknown-word amount is a tool error and nothing is sent."""
    try:
        payload = run.build_gold_command(amount)
    except ValueError as error:
        raise ToolError(str(error)) from error
    return await _command(_harness(), payload, TIMEOUT)


@mcp.tool()
async def grind_slide(held: bool | None = None) -> CallToolResult:
    """Hold the slide button down (held=true), release it (held=false), or hand the read back to the real device (omit held) for the grind gate on a level with grindRequiresSlide. The gate reads the button through Rewired, which the harness cannot inject, so this stands in for the keyboard: the button is a hold, so held means a rail touch starts a grind and the grind keeps running and chains through joints, and released means a rail touch is refused and a grind already running ends at once. An armed override outlives the test that set it, so omit held before handing the keyboard to a person. Returns {held, slideHeld}, slideHeld being what the gate sees afterwards."""
    return await _command(_harness(), run.build_grind_slide_command(held), TIMEOUT)


@mcp.tool()
async def fall_damage() -> CallToolResult:
    """Report the fall-damage inputs for the live player: character, hp, maxHp, minFallDamageSpeed, maxFallDamageSpeed, the FallDamageReduction stat, grounded and fallSpeed, plus the same thresholds and stat modifiers stored for Calcium and Tony McZoom. Read-only; used to compare how the two characters fall before and after a patch."""
    return await _command(_harness(), run.build_fall_damage_command(), TIMEOUT)


def _compile_jq(expression: str) -> "jq._Program":
    try:
        return jq.compile(expression)
    except ValueError as exc:
        raise ToolError(f"query_objects: invalid jq expression {expression!r}: {exc}") from exc


def _run_jq(program: "jq._Program", data: object) -> object:
    try:
        outputs = program.input_value(data).all()
    except ValueError as exc:
        raise ToolError(f"query_objects: jq failed: {exc}") from exc
    return outputs[0] if len(outputs) == 1 else outputs


@mcp.tool()
async def query_objects(type: str, fields: list[str] | None = None, depth: int = 0, jq: str | None = None) -> CallToolResult:
    """List every loaded UnityEngine.Object of the named type (short or full class name, e.g. MapData) as {type, count, objects: [{name, ...fields}]}, reading the live game with no rebuild. fields are public field or property names to read besides name; enums come back as their integer value, so a live asset that disagrees with the Il2Cpp dump shows. An unknown type or field is an error naming it. depth expands nested assets (stage arrays, MapParameters, noises) that many levels deep, 0 to 6: an object becomes {$type, ...members} with name where available, a collection becomes an array (or {count, truncated: true, items} beyond 64 items), and a cycle carries {$cycle: true}. Non-ScriptableObject Unity objects expand fields only. Read-only; works with a run active or frozen. jq is an optional jq expression applied to that result before it is returned, e.g. `.objects[] | select(.eMap == 64) | .name`: one output is returned as is, several or none as a list."""
    if not type:
        raise ToolError("query_objects: type must not be empty")
    if any(not name for name in fields or []):
        raise ToolError("query_objects: fields must not contain an empty name")
    if not isinstance(depth, int) or isinstance(depth, bool) or not 0 <= depth <= MAX_QUERY_DEPTH:
        raise ToolError(f"query_objects: depth must be an integer from 0 to {MAX_QUERY_DEPTH}")
    program = _compile_jq(jq) if jq is not None else None
    _encode(None)
    reply = await _request(_harness(), run.build_query_objects_command(type, fields, depth), TIMEOUT)
    result = reply.get("result") if reply else None
    return _encode(_run_jq(program, result) if program is not None else result)


@mcp.tool()
async def dismiss_levelup(choice: int = 0) -> CallToolResult:
    """Pick the upgrade at the zero-based index choice in the open level-up dialog without a click. With no dialog open it succeeds and changes nothing (dialogWasOpen false)."""
    return await _command(_harness(), run.build_dismiss_levelup_command(choice), TIMEOUT)


@mcp.tool()
async def dismiss_offers(choice: int | None = None, skip: bool = False) -> CallToolResult:
    """Act on the open reward window (level-up, shrine offers, chest, microwave) without a click. Default closes it without choosing; choice N picks the offer at zero-based index N; skip skips a level-up without choosing (level-up window only). With no window open it succeeds and changes nothing (windowWasOpen false). Returns windowWasOpen, window, action and closed."""
    return await _command(_harness(), run.build_dismiss_offers_command(choice, skip), TIMEOUT)


@mcp.tool()
async def interact(type: str, max_distance: float | None = None, force: bool = False) -> CallToolResult:
    """Activate the nearest interactable of a given type through the game's own CanInteract/Interact, bypassing the hover gate in DetectInteractables. type is required and filters by substring of the class or object name (e.g. Magnet, InteractableBossSpawner); an untyped call could hit any nearby interactable, such as the boss spawner. max_distance limits candidates to that many units from the player; force calls Interact even when CanInteract returns false. Returns interacted, name, type, distance, prompt, canInteract, result and candidates."""
    if not type or not type.strip():
        raise ToolError("interact: type is required, for example Magnet or InteractableBossSpawner")
    return await _command(_harness(), run.build_interact_command(type, max_distance, force), TIMEOUT)


@mcp.tool()
async def log_tail(pattern: str | None = None, since_launch: bool = True, max_lines: int = 50) -> list[str]:
    """Read BepInEx/LogOutput.log: filter to the current session, to lines matching a regex, and to the last N lines."""
    regex = _compile_pattern("log_tail", pattern) if pattern is not None else None
    lines = _log_lines(run.latest_log_path(_game_dir()), since_launch)
    if regex is not None:
        lines = [line for line in lines if regex.search(line)]
    return lines[-max_lines:]


@mcp.tool()
async def log_wait(pattern: str, timeout: float = 30.0, since_launch: bool = True) -> str:
    """Block until BepInEx/LogOutput.log has a line matching the regex pattern, then return that line; a tool error on timeout. since_launch (default true) only considers lines after the last `DevHarness: enabled`. Use it after load or relaunch instead of sleeping, e.g. pattern `KillFloor: armed`."""
    regex = _compile_pattern("log_wait", pattern)
    log = run.latest_log_path(_game_dir())
    deadline = time.monotonic() + timeout
    while True:
        match = await anyio.to_thread.run_sync(_first_log_match, log, regex, since_launch)
        if match is not None:
            return match
        if time.monotonic() >= deadline:
            raise ToolError(f"log_wait: timeout after {timeout}s waiting for {pattern!r} in {log}")
        await anyio.sleep(LOG_POLL_INTERVAL)


def _compile_pattern(tool: str, pattern: str) -> re.Pattern[str]:
    try:
        return re.compile(pattern)
    except re.error as exc:
        raise ToolError(f"{tool}: invalid pattern {pattern!r}: {exc}") from exc


def _log_lines(log: Path, since_launch: bool) -> list[str]:
    try:
        lines = log.read_text(errors="ignore").splitlines()
    except OSError:
        return []
    if since_launch:
        starts = [i for i, line in enumerate(lines) if LAUNCH_MARKER in line]
        if starts:
            lines = lines[starts[-1] :]
    return lines


def _first_log_match(log: Path, regex: re.Pattern[str], since_launch: bool) -> str | None:
    return next((line for line in _log_lines(log, since_launch) if regex.search(line)), None)


def main() -> None:
    try:
        repo_root()
    except CheckoutNotFound as error:
        sys.exit(f"megabonk-mcp: {error}")
    mcp.run()


if __name__ == "__main__":
    main()
