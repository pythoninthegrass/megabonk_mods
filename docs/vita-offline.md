# Vita offline content

The behavioral reference is Megabonk v1.0.69, Windows Steam build `21750826`, depot `3405342`, manifest `446680890915713051`. The local data export is [megabonk_data](https://github.com/pythoninthegrass/megabonk_data) at `093dac234d15b3c7d937a6d33ed4810ea2cc4bc2`. The export identifies itself as v1.0.69 and contains no embedded Steam manifest. The compiler pins the export files by SHA-256 independently of the player's build identity. [OpenBonk](https://github.com/martin2844/OpenBonk) at `5f0d282efdc7d44021d9d50dfb74871a8b8345fd` is a readable gameplay reference; its platform probes and unlock overrides are not stock game behavior.

## Compile the local catalog

With the supported data checkout beside this repository, run `task vita:offline:content`. For another location, set `VITA_MEGABONK_DATA_DIR` to the checkout root. The task reads five JSON files under `src/`. It rejects missing or modified files and only replaces `.tools/vita-offline/content.json` after the full catalog builds. Running it twice from the same inputs produces identical bytes. No game installation, executable, runtime module, art, or save is needed for this step.

The local output indexes data rows by their source IDs and includes quest predicates, known unlock rewards, challenge modifiers, and English localization. It retains disabled rows and item-pool flags so the gameplay implementation can distinguish unused definitions from obtainable content. A missing reward link in this catalog is not proof that a quest pays nothing: some rewards, localization, and event triggers are resolved by game logic. Keep the generated catalog in `.tools/`.

## Progression coverage

| Reference content | Data inventory |
| --- | --- |
| Forest and Desert | Three generated stages each. Tiers 1–3 select one through three stages; the preceding clear opens the next tier. Desert runs on the Forest tile grid as a graybox tuned toward the stock look: the same maze with more of its straight corridors rolled into ramps, and a sand ground, dune wall and haze sky palette. |
| Graveyard | One generated 16-minute stage, with Tier 3 enemy scaling and the crypt fight. |
| Characters and weapons | 21 character records and 30 weapon records, including quest-gated and starter content. |
| Tomes and items | 23 enabled tomes plus 3 disabled; 87 item records, 86 in the ordinary pool. |
| Enemies and bosses | 53 records, including stage pool entries, minibosses, special fights, final boss phases, and 2 test enemies. |
| Quests and shop | 117 enabled general quests, 22 hat quests, 112 skin quests, 13 disabled quest records, and 8 shop upgrades. |
| Challenges | 55 enabled challenges split across the 7 available map and tier combinations. |

Forest opens first, with Fox and Sir Oofie as starters. CL4NK's Forest Tier 1 clear quest and purchase lead to the Forest Tier 2 stage transition that unlocks Desert. The Desert Tier 2 grave and statue encounter as Calcium unlocks Graveyard. A normal stage boss, an inter-stage portal, final swarm, and the final boss arena are distinct parts of the route. The Forest-only title's terminal portal is the resolution for that standalone slice.

The same step writes `.tools/vita-offline/content_tables.h`, a local-only header of `#define` constants for every character's health, shield, speed and pickup modifiers and every weapon's base stats. The offline build includes it and fails with a hint if it is missing, so Sir Oofie and the Sword read their numbers from the pinned data instead of hand-copied literals. The Forest-only title and benchmarks do not include it. The compiler rejects a character modifier whose type it does not understand rather than guessing.

Run `uv run pytest tests/test_vita_offline_content.py` to check deterministic output, source rejection, ID validation, and preservation of an existing catalog after an invalid input. The preview consumes the generated C tables; the full JSON catalog remains a reference.

## Playable starter preview

`task vita:offline` validates the local source snapshot and builds `.tools/vita-offline/megabonk-vita-combat.vpk` as `MBVK00009` (Megabonk Offline Preview). The VPK contains the graybox executable, placeholder LiveArea images, and the same bundled open font used by the Forest title. The catalog stays alongside the VPK. The preview writes run records and diagnostic CSVs to `ux0:data/megabonk-vita-offline/`; the desktop build writes run records under `~/.megabonk-vita-offline-progress.*`. These paths are separate from the [Forest-only title](vita-combat.md#playable-forest-graybox), benchmarks, and desktop game saves.

After generating the header with `task vita:offline:content`, run `task vita:offline:desktop` to build and run the SDL2 lifecycle and sprite fixtures. Launch `.tools/offline-desktop/forest-combat` for manual play. Use Cross (Enter) to start, left stick (WASD) to move, right stick (arrow keys) to turn and tilt the camera, Q and R to turn it, Square (E) to interact, Cross (Enter) to jump during a run, and Start (Esc) to return to title. Sir Oofie uses an automatic, short-range, multi-target Sword sweep. The Sword uses its reference base damage and attack timings; sweep radius, health, traversal, and enemies use graybox units and rules.

### Forest progression

Left and right browse Sir Oofie, Fox and CL4NK. Up and down browse tiers. Tier 1 and the two starters are available on a fresh profile. A locked tier or unowned character cannot start a run.

L and R (Q and R on the desktop build) switch between the Forest, Desert and Graveyard maps. Desert is a graybox on the Forest tile grid with a Mummy and Scorpion pool; the stock heightmap generator is not in the preview. The tuning is a ramp chance of 0.97 instead of 0.8 on the same maze (so a layout is as traversable as Forest's) and a sand palette, which each map takes from `map_palette`. It opens once the Desert quest is complete, and Desert Tier 2 and Tier 3 each need the previous Desert tier cleared. A locked map, tier or character cannot start a run, and the screen marks the selection `locked`. Graveyard opens with the Graveyard quest flag. Builds made with `COMBAT_HARNESS=ON` are development builds: every map and tier is selectable and starts without an unlock, and CL4NK starts without being owned. A Desert clear saves its own tier flag and does not set a Forest flag or the CL4NK quest; a defeat before the boss saves no flag. The HUD prefixes the stage counter with `D` on Desert runs, and the end screen names the map.

Desert Tier 2, Stage 1 holds a five-step grave chain, and Graveyard holds four coffins. They are graybox encounters on tiles the start can reach; each needs Square (E) beside it, and only one fight runs at a time. The pinned build's scene objects are the reference: four `InteractableDesertGrave` ghosts (Ghost, GhostGreater, GhostPurple, GhostRed) chained by `nextShrine` to an `InteractableSkeletonKingStatue` whose enemy carries Calcium's Dad's stats. The preview runs them in that order, and a spawn-time check found them present for a non-Calcium character, so the chain does not depend on the character. The statue's death handler calls the achievement unlock, and the preview sets `grave_boss_defeated` there, which saves the Graveyard quest flag. The achievement name in that call is `a_graveyard`, read from the pinned build's string-literal table through the call's literal slot (measured), so the Graveyard unlock is a statue kill with no character check.

Graveyard is one 16-minute stage. Ghosts spawn first; Greater Ghosts join at minute 8, Purple at 11 and Red at 14, following the stage timeline's swarm events. Each of the four coffins (`InteractableCoffin`, `numCoffins` 4) starts a miniboss fight from the Graveyard miniboss pool (Calcium's Dad and Ghostham), and each defeated miniboss grants one crypt key. With four keys the boss shrine opens and the stage boss spawns at the Tier 3 boss scale; the serialized boss room spawns `GhostKingData`. Defeating it saves `GRAVEYARD_CLEAR` and opens no portal; a defeat saves no clear. The preview skips the crypt dungeon, the boss room's lamps, shields and lava, and the miniboss timeline events. Enemy health in these fights is preview tuning, not the shipped values.

The stock route, read from native code on the pinned build (measured unless marked): the stage generator builds a Normal crypt dungeon at map generation and starts the run inside it, and leaving it through an `InteractableCryptLeave` returns to the map and shows the key objective. The four coffin keys (`EItem` 81) are counted by `InteractableCrypt`; with at least four, interacting with the `DungeonDoor` starts a timed boss-type dungeon, and leaving that dungeon through its `InteractableCryptLeave` activates the `GraveyardBossRoom` and teleports the player into it. The boss room spawns `GhostKingData` through `EnemyManager.SpawnBoss` once its spawn time passes. Its four `BossLamp` objects each add one to a lit count when a player charges them and take one away when one goes out on its own; the boss's armor is 0.99, 0.95, 0.80, 0.60 and 0.0 for 0 to 4 lit lamps, and the shield display shows the unlit count. Damage from a named source other than the lamps sets `hasUsedDamageOtherThanLamps`. The room's fields show a boss death opening the metal gate and the leave door after a delay (structure only; the delays were not read). Not read: each lamp's charge time and its random-out window (serialized, private), the lava and pillar timings, and the dungeon's time limit.

1. In Forest Tier 1, approach the boss shrine and press Square (E). Defeating the boss completes CL4NK's quest and starts the grace period before the final swarm. There is no portal. End the run by dying after the boss kill to record the Tier 1 clear and open Tier 2.
2. On the character screen press Triangle (B) to claim the quest's 2 silver once. Build up 14 silver for the purchase. The preview credits one silver on the first kill and then on the first kill after each 60 seconds of play, shortened by Silver Gain. These credits are banked on defeat. The preview simplifies the stock flying silver pickup and does not model the full quest or shop economy.
3. Browse to CL4NK and press Square (E) to buy him for 14 silver. Once owned, select Forest Tier 2 and confirm with Cross (Enter). CL4NK starts with a Revolver and a shield scaled to the preview's health units. He uses the preview's shared aimed-at-enemies projectile system; his stock passive and full weapon effects remain open.
4. Summon and defeat the Stage 1 boss. Press Square (E) near the opened portal to enter Stage 2. The run keeps its character, level, XP, health, shield, kills, silver and upgrade state while regenerating the map and resetting stage-local enemies, drops and boss state. Arriving as CL4NK completes the Desert quest.

The pinned Windows player marks a tier victory on its last stage boss event; the game-over handler records completion. The CL4NK quest has its own Forest Stage 1 boss trigger. The shipped character asset links that quest and the Revolver, and its serialized price of 8 is multiplied by 1.75 in the shipped purchase logic. Quest rewards are claimed separately from the purchase. The [Windows runtime portal checks](development.md#custom-tier-cap) confirm the Tier 1 no-portal rule and Tier 2 Stage 1 portal; the Tier 2 Stage 2 boss opens no portal. Native `LoadNextStage` stores the live inventory, including XP, health and owned equipment, and player spawn obtains it again. Exact stock shield and HP values immediately after portal arrival have not been measured in a live transition. The Forest-only title still uses its separate terminal portal. The preview's boss health and encounters are graybox tuning. The Tier 3 final-boss route is reconstructed from the wiki and OpenBonk hints; the shipped activation of the final-boss portal has not been observed on a played run.

Tier 3 plays as three consecutive stages. On the last stage the final-boss interact point is usable the moment the stage loads, with no stage boss to defeat first. It uses the graybox shrine prompt `Square: Summon boss`. Interacting generates another Forest layout for the final arena, skips the ordinary openers, and spawns a single boss at ten times the base stage-boss health. The arena has no final swarm or regular spawns, and the HUD marks the stage `FINAL`. Defeating that boss opens the victory exit, and taking the exit records the Tier 3 clear flag on the run record.

A controller run in patched Vita3K verified the full route on `MBVK00009`: CL4NK defeated the Stage 1 and Stage 2 bosses, took both portals, used the Stage 3 entrance on arrival, and beat the final boss. The victory exit showed `Square: Enter portal` and led to `RUN COMPLETE` at level 4 with 59 defeated. After a clean shutdown and relaunch of the isolated portable profile, character selection still showed three clears, up from two in the starting save. The checksummed save record retained the Tier 3 clear flag and both save slots were byte-identical across relaunch. This establishes the preview's route and save behavior in Vita3K; stock Tier 3 portal timing and physical Vita behavior remain unverified.

The offline preview keeps its checksummed two-slot save at the same isolated paths. It reads original aggregate-only records without assigning old clears to specific tiers. Extended records persist tier clears, silver, quest flags and ownership, including purchases made without ending another run. The Tony Forest title still reads and writes its original records.

`task vita:offline:desktop` exercises the menu gates, boss and portal events, one-time quest claim and purchase, and reloading progression beside a seeded Forest-only save. It runs `test_desktop --sprite` with the SDL dummy video and software renderer. That mode renders an embedded 2x2 fixture through `MEGABONK_SPRITE` on a raised Forest cell and checks each texel quadrant and the graybox fallback. The manifest fixture renders distinct synthetic PNGs for each mapped slot and checks graybox rendering when a slot is absent or its file is missing, corrupt, or fully transparent. `uv run pytest tests/test_vita_offline_play.py` checks the preview weapons and Stage 2 carry-over. Fox's Firestaff starting weapon still comes from the catalog's wiki table and has not been confirmed against the shipped player. Additional maps, characters, quests, full item and weapon interactions, and audio remain open.

### Verifying the route

A claim that a tier, a stage transition or the final-boss route works needs a played route: a run from the character screen on normal controller input (the emulator's control-socket buttons count, harness commands do not), with the game's own `assisted` flag still `false` at the end. The `vita` MCP server's `play_route` in `played` mode produces that evidence and fails with cause `assisted` otherwise. Tier 2 and Tier 3, the Stage 3 entrance and the final boss are verified this way, and a locked tier or character is reported as locked, not worked around.

The [Vita harness](development.md#vita-harness) is for framing and regression checks: reaching a terrain feature to capture it, starting a later stage to recheck a fixed bug, or confirming a fixture's expectation without replaying the stages before it. Output from it, including `play_route` in `assisted` mode, is labeled assisted wherever it is reported, and it does not count as a played route or replace one. Runs that use it are made on a scratch profile, because `load-level` bypasses the unlock checks and saves progress as a played run does.

## Camera

The offline preview (`MBVK00009`) draws the pinned PC build's third-person gameplay camera. The forest, combat and profile builds and the benchmark keep the orthographic view and its fixtures, so the perspective path is gated on `COMBAT_OFFLINE` outside the benchmark.

### PC reference

The model comes from live `query_objects` reads of the `Camera` and `PlayerCamera` objects, checked against the native code of `PlayerCamera.GetCameraPosition`, `PlayerCamera.PlayerCam` and `PlayerInput.ManualRotation` on the pinned GameAssembly, with rest readings in Forest, Desert and Graveyard:

- The camera is perspective with a vertical field of view of 85 degrees, near plane 0.2 and far plane 800. At 960 by 544 that is a horizontal field of view of 116.6 degrees.
- The view direction is Euler(pitch, yaw, 0) from the player's camera rotation. Pitch is clamped to -40 to 75 degrees and starts at 0 on a run start (a harness teleport sets 20). Yaw is free, so the view follows the player's facing.
- The look-at point is the player's head, 2.43 PC units above the player origin (readings 2.42 to 2.45), and it sits at the screen center. The eye is the head minus the forward vector times the follow distance.
- The follow distance is 11 + (90 - fov) / 5 + 15 * clamp(run seconds / 1320, 0, 1.5): 12 at the start of a run, 14.9 at 4:12 and 27 at 22 minutes. The run timer is not reset between stages.
- A sphere cast of radius 1 pulls the camera in against terrain. The settings profiles read field of view 85 and camera distance 0.

The final arena has no map-specific camera term in the code, so its camera is treated as the same model; it was not observed on the PC, because the PC reaches that arena only through a played Tier 3 and the harness cannot lift the tier cap. The 0.5 zoom-out flag is not observed and not modeled.

### Vita camera

`vita/combat/camera.c` implements the model and `vita/combat/test_camera.c` pins it, run by `tests/test_vita_camera.py`:

- The eye poses of four measured PC readings (Graveyard rest, Desert rest at yaw 244.75, Forest at pitch 20 and Forest at yaw 90) match within 0.05 to 0.2 PC units, and the follow distance matches the formula within 0.01.
- The player's head projects to the screen center within half a pixel for every yaw and pitch tested, and the horizontal and vertical fields of view are 116.6 and 85 degrees.
- A point behind the near plane is rejected, and the ground ahead of the player projects up the screen.

The Vita world is smaller than the PC's, so positions scale by the player's height: 2.9 PC units per Vita world unit. The coordinate frames are mirrored in z (Vita (x, y, z) is PC (x, y, -z)) and yaw is identical, so yaw 0 looks toward -z, up the old screen. Pitch starts at 20 degrees on every run start.

The right stick is the look stick (desktop arrow keys): X turns the view and Y tilts it, with stick up looking up, at 120 and 90 degrees per second at full deflection. L and R also turn the camera at 120 degrees per second (desktop Q and R), and the stick and the shoulder buttons add together up to that rate. Pitch is clamped to -40 to 75 degrees, the PC range, and the head stays at the screen center at every pitch. The yaw and pitch live in the view, not in the simulation: the view stores pitch as an offset from the 20 degree start value, so a zeroed view starts at 20. The move stick is rotated by the yaw before the simulation tick, which is the identity at yaw 0. Yaw and pitch both reset when a run starts, and a harness teleport resets the pitch, as the game's own teleport sets it to 20.

The right stick no longer aims. The weapons that fire along the aim vector, Sir Oofie's sword swing and Tony's hit scan, aim at the nearest live enemy within their own reach (the swing distance plus its radius, and 13 world units), the lowest enemy slot on a tie. With no enemy in reach the aim vector the simulation holds is the last nonzero move direction in world space. The dagger weapons keep their own nearest-target rule, and the benchmark keeps the stick aim. The PC's opt-in manual aim for the sniper is not modeled. Movement, hitboxes, ranges and spawning are unchanged by the camera, and `test_forest_play.c` compares a run with and without tilt input.

The ground and forest walls are clipped against the near plane, boxes keep their six vertices per face, and billboards sort far to near. A sprite draws as a camera-facing quad scaled by its projected depth.

### Jump

Cross jumps during a run, the PC's south face button (A on a gamepad); desktop Enter. The PC's default gamepad map also binds jump to the right bumper and slide to B and the left bumper, but the preview keeps L and R as camera turns. A press counts only while a run is in play, so the Cross press that starts a run or confirms a level-up does not jump, and a press made in the air is refused because the base character has no extra jumps.

The player has a feet height and a vertical speed in the simulation. On the ground the height follows the terrain surface, ramps included, and a jump lands exactly on the surface under the player when it comes down. Aiming, enemy contact, spawning and enemy movement do not read the height. The player's own horizontal movement does: see [Falling](#falling). The harness `state` reply reports the height beside the position.

The stock values, read from the pinned build's native code and live Linux reads: a jump adds an impulse of 1.5 times plus 0.5 times the jump force (mass times the JumpHeight stat), which on flat ground is a velocity change of twice JumpHeight; gravity is 19.62 m/s^2 plus 11 m/s^2 of extra gravity per tick, 30.62 in total; the fixed step is 0.02 s. The base JumpHeight stat is 7.0 in the shipped code (`PlayerStatsNew.GetBaseValue`), so Tony's total is 10, which the twice-JumpHeight rule turns into a 20 m/s launch and an apex of about 6.5 PC units. `GetJumpForce` has no character-specific branch: it is the rigidbody mass times the JumpHeight stat, times 1.4 only while underwater. A live run once peaked at about 7.8 PC units, but items and level-ups raise the stat, so the preview follows the shipped code rather than that run. The launch speed is per character, twice (7 plus the character's JumpHeight bonus) in PC units per second: Sir Oofie 14, Fox 16, CL4NK 18 and Tony 20. Scaled at 2.9 PC units per world unit and 60 ticks per second, the preview launches Sir Oofie at 0.0805 per tick, Fox at 0.0920, CL4NK at 0.1034 and Tony at 0.1149, with 0.002933 per tick squared of gravity for all of them; the apex runs from about 1.1 world units for Sir Oofie to 2.25 for Tony.

The jump buffer, coyote time, the jump-ready delay and the air-control formula are not determined. The preview has no buffer and no coyote time, one jump per landing, and ground control speed in the air. A terrace rise is 4 world units, so a PC-accurate jump cannot clear a terrace wall; ridges are still climbed through ramp tiles.

### Falling

The player's horizontal move follows the same cell-edge rule as enemies, with one change: a step into a neighboring cell is also allowed when the surface on the far side of the shared edge lies below the player's feet. Walking off a raised cell or ridge edge therefore carries the player over, the ordinary gravity and landing from [Jump](#jump) take over, and the feet land on the lower surface. A neighbor that is higher than the feet still blocks, so a terrace wall stays a wall (a jump apex of about 2.25 world units does not clear a 4 unit rise), and a jump from a ledge toward a lower cell lands there. A run that never meets a drop is unchanged, and enemies keep the old rule.

The stock game applies fall damage in `PlayerHealth.OnPlayerLanded`. With J the character's JumpHeight stat (base 7 plus the character's bonus) and R its FallDamageReduction, a landing at speed `v` in PC units per second does no damage below `J + 30`, and otherwise costs `base - trunc(R * base)` damage points, where `base = 10 + trunc(80 * (v - (J + 30)) / (J + 140))`. Damage is capped so the player keeps at least 1 hit point, so a fall alone cannot kill. A landing on a slope is exempt, the hit cooldown refuses it, and the invulnerable state ignores it. All of this was read from the pinned build's native code and checked against the three earlier Calcium measurements.

The preview takes the speed from the vertical velocity at the landing tick (60 ticks per second, 2.9 PC units per world unit) and converts damage points to the preview's hit counts at 6 hits per 100 points, rounded to the nearest hit. The shield absorbs hits first, health never drops below 1, and a damaging fall starts a 9 tick hit cooldown, the PC's 0.15 s. Sir Oofie has no JumpHeight or FallDamageReduction bonus (threshold 37, no reduction), Fox adds 1 JumpHeight, and CL4NK adds 2 JumpHeight and halves the damage; the values come from the content catalog. A one terrace drop of 4 world units lands at about 27 PC units per second and costs nothing; the generated layouts reach 8 terraces, so a fall off a high ridge does cost hits.

The Forest map edge needs no rule of its own. On the stock Forest the stages build no perimeter wall tiles (`mapEdgeFillType` None); instead a collider box around the grid stops a walking or jumping player at the grid boundary on all four sides, and the ground runs right up to it with no drop at the perimeter. A body that does end up outside falls with no horizontal contact until the game returns it to its last grounded position, with no damage and no death. The preview keeps the grid boundary as a wall for every move, so a player cannot leave and there is no out-of-bounds outcome to record; the harness teleport refuses a target outside the map. The blocking collider was identified by its bounds rather than by disabling it, the wall height is known only to be at least about 58 PC units, and the corners were not tested.

The stock Desert edge differs: its terrain is a `ProceduralMesh` collider about 960 units square (extents 480) with no perimeter wall in the data (`WorldCollider`, `MapEdge` and a non-trigger water box at height 6 exist, and none stopped a teleported body). On the PC, ground held out to about 481 units on the east and north edges (measured at three points); a body placed beyond it fell with no horizontal contact at 540 and 600 units, passed the water box, and was returned to its last grounded position every 2 to 3 seconds with player health unchanged over repeated returns (measured with the player vulnerable). Whether a walking player is stopped before the terrain edge was not tested (the virtual stick did not move the player), so Desert's walking edge and its corners are estimated. The preview's Desert graybox keeps the Forest grid boundary as a wall, which is a deliberate simplification.

Armor and evasion are not applied to fall damage, which is an estimate: the stock `Damage` path was not decoded past the shield and cooldown gate.

### Differences from the PC

- Pitch is mouse-controlled on the PC and starts at 0; the preview starts at 20, the angle the game's own teleport uses, and the right stick adjusts it within the PC clamp. Camera distance is not adjustable and follows the PC formula.
- The right stick does not aim in the preview. Auto aim picks the nearest enemy in each weapon's reach, which is a simplification of the PC's targeting rules; the sniper's manual aim is not modeled.
- The terrain sphere cast is not modeled, so the camera can sit inside a wall that the PC would pull it in front of.
- The 2.9 unit scale is a presentation estimate; on-screen actor size is a separate matter from camera pose.
- Desert and Graveyard are graybox slices on the Forest tile grid, so their Vita framing against the PC maps and the second Tier 3 route cannot be verified.
- The shipped final arena was not observed on the PC.
- Frame cost on hardware is unmeasured; the projection runs on the CPU for at most about ten thousand vertices a frame.

### Verifying the camera

Run `uv run pytest tests/test_vita_camera.py` for the model and `task vita:offline:desktop` for the SDL2 fixtures, which check where the player, enemies, projectiles and portals land on screen at yaw 0 and at yaw 90, that a yawed stick-up moves the player toward the camera's up, that the right stick tilts within -40 to 75 with the head centered, that run start resets the view, that aim follows the move direction, and that tilt input leaves the simulation unchanged.

In Vita3K, build `COMBAT_HARNESS=ON bash vita/build.sh vita offline <dir>`, install it into a dedicated portable profile, and play on controller input as in [Verifying the route](#verifying-the-route). The Forest rest framing is compared with `pc-forest-rest-initial` and `pc-forest-pitch20` by the projection fixtures, not pixel for pixel: the PC captures are 1512 by 982 at run times 0:04 and 4:12, the preview starts at pitch 20 and at 0:00, so the follow distance and pitch differ. Check that the player stays at the screen center and the horizon sits near the vertical middle, that holding the right stick up or down tilts the view and stops at the limits, that holding L or R or pushing the right stick sideways swings the view and that stick-up afterward moves the player away from the camera. The Tier 3 final arena is reached with `play_route` in `assisted` mode, which is labeled assisted and shows framing only; the scripted played route currently loses in the opening swarm on both the orthographic and the perspective build, so played arrival at the final arena is open.

### Actor scale

On-screen actor size is a presentation table, `vita/combat/actor_scale.c`, separate from hitboxes, ranges, spawning and movement, which do not read it. Heights are multiples of the player sprite's height (1.35 world units, the player and skateboard together). Forest numbers come from pinned-build frames at 2560 by 1440 read by eye; the Desert and Graveyard numbers come from 1152 by 720 frames of the same build (Steam build 21750826) taken with `run.py spawn-enemy` (see "Spawning a chosen enemy" in [development.md](development.md)). A height fraction of the viewport does not depend on the aspect ratio, so the two frame sizes compare directly. Pixel heights are good to about 15 percent, so the fixture tolerance is 20 percent.

How the PC numbers were taken. Ordinary enemies stand beside the frozen player at the same camera depth (forward offset 0.1, sideways 5 to 15 units), so their pixel height divides directly by the player's. Bosses stand 20 to 26 units ahead; their height is the pixel ratio times (follow distance + distance ahead) over the follow distance, with the follow distance 12.2 at run clock 0:17 and the camera pitch near zero. Lil Bark is in every boss frame as a control: it reads 4.2, 4.5 and 4.9 times the player in three frames, so boss numbers carry about 10 percent from that spread on top of the 15 percent reading error. These are resting poses; the earlier walking Lil Bark frame read 5.8 times.

No frame was taken on the Graveyard map itself: the harness load with `--map 8` starts in the crypt with no ghosts, so the Graveyard kinds were spawned on the Forest start and on Desert. Enemy sizes come from each `EnemyData` and its model, not from the map.

| Actor | PC measurement (player heights) | Status | Vita sprite height |
| --- | --- | --- | --- |
| Player, skateboard included | 190 to 250 px at 2560 by 1440 (0.13 to 0.17 of the frame), tracking 1 / follow distance | measured | 1.35 units |
| Fox, default skin, hat tip to boots | 293 px (0.203 of the frame) at run start, staff not counted; about 4.4 PC units tall | measured | 1.13 times the player |
| Goblin (`GoblinStrong`, scale 1.25) | 1.10 at matched depth (earlier Forest frames: 0.95 to 1.1) | measured | 1.0 |
| Mummy (scale 1.25) | 1.04 and 1.1 | measured | 1.05 |
| Skeleton (`SkeletonDusty`, scale 1.25) | 1.06 | measured | not in the preview |
| Scorpion (scale 0.85) | about 1.0 tall; width from the mesh, 0.79 (a frame at unmatched depth showed it wider, 1.7, in another pose) | height estimated, width from the mesh | 1.0 tall, 0.79 wide |
| Ghost (scale 1.0) | 0.58 tall and 1.15 long in the spawn pose; 0.79 tall and 1.27 long in flight (bounding box, matched depth, screen-edge stretch about 1.15 not removed) | measured | 0.68 tall, 1.25 long |
| Greater, Purple, Red ghost (scales 1.15, 1.3, 1.5) | 0.65 and 0.78 tall at spawn for the first two, a flight frame crops the Red one; lengths in step with the scale | Greater and Purple measured at spawn, Red scaled from the family | 0.78, 0.88, 1.02 tall; 1.4, 1.6, 1.9 long |
| Stone Golem and Sand Golem (scale 1.2) | 3.3 (Forest) and 3.6 (Desert) | measured | not in the preview |
| Calcium's Dad (`Miniboss_SkeletonKing`, scale 4) | 4.5 | measured | 3.74 |
| Ghostham (scale 1.3) | 3.0 | measured | 2.5 |
| Scorpion miniboss (scale 1.1) | 5.3 with the tail raised, carapace about 2.7 | measured | not in the preview |
| Lil Bark (scale 1.6) | 4.5 resting (4.2 to 4.9), 5.8 walking | measured | 3.75 |
| Pharaoh1 (Lil' Anubis, scale 5.5) | 5.7 (5.6 and 5.7 in two frames) | measured | 3.75, shared boss kind |
| Ghost King (`GhostKingData`, scale 1.3, override height 13.25) | 4.7 | estimated: the translucent body has no clean top | 3.75, shared boss kind |
| Final-arena boss | the `Ent` model with `EntStage1` stats; origin 10 units above the player's ground at 8 units away, the same offset Lil Bark shows | estimated: the frame never shows the full height | 3.75, shared boss kind |

The three miniboss and boss rows that the preview shares are below the PC numbers on purpose. At the preview's start pitch of 20 a boss as tall as the PC's puts its head above the frame at the PC separation, so the stage boss stays at 3.75 (0.83 of the 4.5 resting reading) and the minibosses take the same 0.83 factor. The fixture requires the shared boss to be at least 0.65 of every measured PC boss (Pharaoh is the tightest at 0.66).

Renderer, skinned-mesh and baked-mesh bounds are padded and unattributed, so none of the heights come from them. The enemy meshes are not readable from the assets: the il2cpp behaviours carry no type tree, and enemies are drawn from baked animations. `EnemyData` `rendererScale` values are usable only as multipliers within one enemy family; the ghost row uses them and the Calcium's Dad row does not, because its model is not the plain skeleton scaled (the 4.0 scale predicted 3.4, the frame read 4.5).

`tests/test_vita_actor_scale.py` runs `vita/combat/test_actor_scale.c`. It projects each size through the camera model at matched depth with the preview's pitch, checks the ghost family heights and the ghost's length (1.25), the Mummy, the Scorpion, and the two minibosses, requires the shared boss to keep 0.65 of every measured PC boss and to stay uncropped (its top 80 px below the frame top) at the Lil Bark frame's follow distance and separation, and requires every graybox box to stay within the old boss box's extent.

The table drives sprites in the offline preview only; the forest, combat and profile builds keep their sizes. In the preview it also sizes graybox boxes, capped at 3.2 units tall and 1.1 half-width (`actor_graybox_size_enemy`), so a miniboss box never reaches the near plane whole. The graybox stage boss keeps the old 3.2 by 1.1 box.

#### Remaining differences

- Ghosts fly horizontally on the PC. The preview draws a camera-facing quad at the table's height and length (0.68 tall and 1.25 long for the plain ghost, the middle of the spawn and flight bounding boxes), so upright ghost art is stretched sideways and ghosts are not drawn in flight orientation. An earlier 2.0 to 2.5 length came from a frame at unknown depth and is superseded.
- The bosses are 3.75 times the player instead of the measured 4.5 (Lil Bark), 5.7 (Pharaoh) and 4.7 (Ghost King); see above. With the rendered Lil Bark sprite in Vita3K (harness-assisted framing), the boss stands grounded with feet at y 230 and horn tips at y 68, about 0.30 of the frame, and stays below the HUD bar as it closes to about 3.5 units. Without a Lil Bark sprite the boss is graybox at the old size, and the boss kind is shared by every stage boss and the final arena.
- Fox is drawn from a render of the game's `FoxWizard` model, 0.18 of the frame tall at run start in Vita3K against 0.203 on the PC (about 10 percent under; the PC frame is at pitch 0 and the preview at 20). The PC frame shows a dark skin and a held staff; the render is the default blue skin in the model's bind pose with arms out and no staff. Sir Oofie and CL4NK keep the Tony-sized quad and their existing art, since their PC heights are unmeasured.
- The Mummy, Scorpion, Greater Ghost, Calcium's Dad and Ghostham have rendered art (see the asset table); without it they are graybox boxes, the minibosses capped at 3.2 by 1.1 units.
- The stage and final-arena bosses crop at the top of the frame when they stand on a terrace above the player's. The 3.75 height was chosen for flat ground at the PC separation; on the Forest Tier 3 and final-arena frames at 6 to 12 units the Lil Bark sprite's head leaves the frame. This is accepted as a known difference: fixing it would mean a smaller boss or a different camera pitch, both outside a sizes-only calibration.
- The final-arena boss was measured only through its origin offset; whether the final boss changes with the map or tier is not observed.
- Desert on the PC is not a reliable measuring arena: seeds differ in fog and in how the player's height wobbles, which is why the Scorpion rows are estimates.
- The earlier Fox, Lil Bark and boss framing checks in Vita3K used harness-assisted loads and teleports, which show framing only.

#### Vita3K checks of the calibrated table

Run in the isolated patched profile with a `COMBAT_HARNESS=ON` offline build, real controller input through the control socket, and the harness `state` read after each step.

- **Assisted route with relaunch save evidence (patched Vita3K, isolated profile, fresh save, `COMBAT_HARNESS=ON` build):** the menus, the CL4NK claim and purchase, the character and map pickers and every run start used real controller input; the stage encounters used the harness (`teleport`, `interact`, `kill-enemies`, `invulnerable`), so the route is assisted, not a played clear. Forest Tier 1 (shrine boss, then a death to record the clear: `F1` and the CL4NK quest flag), a farmed run for silver, the quest claim and the 14 silver purchase on the character screen (silver 17 to 3, owned flag), Forest Tier 2 as CL4NK through the Stage 1 portal (Desert quest flag on arrival at Stage 2), the Desert Tier 2 grave chain and statue (Graveyard quest flag on the statue kill), and the Graveyard's four coffins and boss (clear flag saved on the run's end). The checksummed save held the flags `F1`, CL4NK quest, claimed, owned, Desert quest, Graveyard quest and Graveyard clear with 4 runs and 2 clears. After a SIGTERM exit and a relaunch the two save slots were byte-identical, the character screen read the same counts, a Graveyard run started from the pad, and `state` reported `assisted` false. Limits: a harness build makes every map and tier selectable, so this route does not exercise the unlock gates in play (the host fixtures do), Desert Tier 1 was not cleared before Desert Tier 2 for that reason, and the Tier 1 clear needed a death after the boss rather than a survived clock.
- **Played, unassisted (`assisted` false at every sample, no art staged, so graybox):** Forest Tier 1 as Sir Oofie (defeated at 0:23) and as CL4NK (alive at 0:34, the end of the scripted route), Desert Tier 1 and Graveyard Tier 1 as CL4NK (alive at the end of about 20 seconds each). Forest and Desert enemies draw as player-height boxes with the player a 1.35-unit box, so the player reads about 0.20 of the frame at pitch 20 against 0.17 on the PC (inside the 20 percent band). Graveyard ghosts drew as flat slabs about two player heights long (captured before the ghost length changed from 2.0 to 1.25). Level-ups were confirmed with a single Cross press each. Every enemy box sat on the ground and none was cropped.
- **Played with art staged (Graveyard, Sir Oofie, ghost sprites):** the ghost sprites drew grounded as wide, flat shapes at the earlier 2.0 length, which is the sideways stretch of upright ghost art described above.
- **Assisted, Forest Tier 3 through the harness:** each stage's shrine, boss kill and portal, then the final-arena entrance, reached the final arena with its boss. The graybox boss is the old 1.1 by 3.2 box, which fills the view once the boss reaches the player; its walk speed meant the 6-unit PC separation lasted under a second, so no clean separation frame exists without art.
- **Assisted with the harness's `load-level` `map` argument and `interact` `type` `encounter` (isolated profile, no art unless noted):** the Desert boss shrine, all four Graveyard coffin fights (Calcium's Dad as the grey box, Ghostham as the olive box), and the Graveyard boss all start and render. Minibosses draw as graybox boxes capped at 3.2 units tall and 1.1 half-width, so Calcium's Dad's box is about 2.4 player heights against the table's 2.8 and the PC's 4.5, and both minibosses fill much of the view once they reach the player.
- **Assisted with art staged:** the Desert Tier 1 boss draws the Lil Bark sprite grounded and uncropped at the 6-unit separation and reaches the HUD bar as it closes. The Desert grave chain draws the plain ghost and the Red ghost sprites as small flat ellipses at the new 1.25 length, the Greater ghost as a graybox box and the statue boss as a grey box (both captured before their art existed).
- **Assisted with the miniboss art staged:** Ghostham draws grounded and uncropped at its table size with the arms out. Calcium's Dad draws at the right aspect, but the fight walks it up beside the player within a second and its 5-unit sprite crops at the top of the frame at pitch 20 once it is adjacent, the same effect as the boss; a clean far frame of it was not obtained.
- **Assisted with the harness `freeze` verb and the art staged:** a frozen fight holds still for a clean frame. Calcium's Dad stands grounded and uncropped at 5, 8 and 11 units with the crown inside the frame; Ghostham stays uncropped at 6, 9 and 12 units; the Desert pool's Mummies draw as the bandaged art at player height, and the Greater Ghost draws as a stretched black shroud. The Forest Tier 3 stage boss and the final-arena boss draw the Lil Bark sprite but crop at the top of the frame at 6 to 12 units because they stand on a terrace above the player's; a frozen frame of the Desert boss did not capture it. The Scorpion's art was verified only by the desktop fixture, not in a Vita3K frame.
- **Not checked in Vita3K:** per-level Vita-to-PC ratios at documented distances, the final-arena boss at a clean separation (the boss reaches the player within a second), and Pharaoh's or the Ghost King's own look: the preview draws every stage boss with one sprite and one size.

## User-supplied presentation assets

The preview loads optional user-supplied art at startup from `ux0:data/megabonk/art/`. The VPK and art are installed separately. Keep staged manifests and game-derived PNGs under the ignored `.tools/` directory; neither belongs in Git or the VPK.

### Stage the manifest and PNGs

Run the audit from the repository root against your local data checkout. It matches exact filenames and writes `.tools/vita-offline/asset_manifest.json`. The pinned export does not contain the UV metadata needed to extract sprites from an atlas. The following commands stage only the PNGs listed in the manifest:

```sh
export VITA_MEGABONK_DATA_DIR="${VITA_MEGABONK_DATA_DIR:-$HOME/git/megabonk_data}"
task vita:offline:assets
manifest=.tools/vita-offline/asset_manifest.json
stage=$(mktemp -d .tools/vita-offline/asset-stage.XXXXXX)
files="$stage/files.txt"
jq -er '.slots[].file' "$manifest" > "$files" &&
  rsync -a --files-from="$files" "$VITA_MEGABONK_DATA_DIR/src/art/" "$stage/" &&
  cp "$manifest" "$stage/asset_manifest.json" &&
  rm "$files"
```

The manifest is a JSON object with a `slots` array. Each entry needs a `slot` string from the table below and a `file` string giving the case-sensitive path to a standalone PNG relative to `art/`. Use one entry per slot. Slot names and file paths must fit in 63 bytes each, and the loader reads up to 32 entries. Use PNGs with visible pixels; RGBA with a transparent background works for cutout sprites. The loader uses `slots`; `fallbacks` is audit metadata.

Lil Bark, Fox, Calcium's Dad, Ghostham, the Mummy, the Scorpion and the Greater Ghost are rendered from the installed game's models, not from the art export. `task vita:offline:sprites` runs `scripts/render_vita_sprites.py`, which reads the pinned build's `Megabonk_Data` (the game install `scripts/game_paths.py` resolves, or `--data-dir`) with UnityPy and writes `LilBark.png`, `FoxWizard.png`, `CalciumDad.png`, `Ghostham.png`, `Mummy.png`, `Scorpion.png` and `GhostGreater.png`, 256 pixels tall, into `.tools/vita-offline/sprites/`. Copy them into the staging directory, then replace the `character.fox` entry in the staged manifest and add the boss and miniboss entries:

```json
{"slot": "enemy.boss", "file": "LilBark.png"}
{"slot": "character.fox", "file": "FoxWizard.png"}
{"slot": "enemy.skeleton_king", "file": "CalciumDad.png"}
{"slot": "enemy.ghostham", "file": "Ghostham.png"}
{"slot": "enemy.mummy", "file": "Mummy.png"}
{"slot": "enemy.scorpion", "file": "Scorpion.png"}
{"slot": "enemy.ghost_greater", "file": "GhostGreater.png"}
```

Each sprite is an upright, orthographic billboard on a transparent background, with a z-buffer and nearest-neighbor texture sampling, seen from the -Y side of the model, which is its front. UnityPy negates x on export, so +X is on the viewer's right; without that the sprite comes out mirrored. The pinned build's assets are:

| Sprite | Mesh | Texture | Mesh size (Z up) | Width per unit of height |
| --- | --- | --- | --- | --- |
| Lil Bark | `Ent`, `sharedassets1.assets` path id 1900, 2010 vertices | `Ent1`, `sharedassets1.assets` path id 546, 128 by 128, used by `m_ent1` | 13.8 tall, 11.1 wide; 22 units at the stage boss's `rendererScale` of 1.6 | 0.80 |
| Fox | `FoxWizard`, `sharedassets1.assets` path id 1831, 2577 vertices | `Fox_Default`, `sharedassets0.assets` path id 77, 256 by 256, used by `m_fox_default` | 4.4 tall | 0.58 |
| Calcium's Dad (Skeleton King) | the unnamed baked-animation frame mesh `sharedassets1.assets` path id 1793, 1699 vertices (enemies are drawn from baked frames named by their time, so it was found by grouping the frames by vertex count and rendering one per group) | `FBX_SkeletonKing_Color`, `sharedassets1.assets` path id 1308 | 4.5 tall, 1.8 wide; 17.9 units at `rendererScale` 4 | 0.41 |
| Ghostham | `Monke`, `sharedassets1.assets` path id 1488, 1538 vertices | `t_monka_ghost`, `sharedassets1.assets` path id 521 | 4.1 tall, 5.6 wide with the arms out | 1.38 |
| Mummy | the baked-animation frame mesh `sharedassets1.assets` path id 1534, 1470 vertices | `FBX_Mummy_Color`, `sharedassets1.assets` path id 751 | upright, arms down | 0.45 |
| Scorpion | the baked-animation frame mesh `sharedassets1.assets` path id 1713, 1342 vertices, tail raised | `t_scorpion_small`, `sharedassets1.assets` path id 1373 (the regular Scorpion's green; the miniboss and Big Scorpion use the red and purple `FBX_Scorpion_Color` textures, ids 780 and 1238) | front view | 0.79 |
| Greater Ghost | `Ghost`, `sharedassets1.assets` path id 1843, the mesh the whole ghost family shares | `t_ghost_black`, `sharedassets1.assets` path id 687 | upright shroud | 0.36 |

The raw `Ent1.png` texture sheet and `psd_boss.png` skull icon are unsuitable as actor sprites. The current preview shares `enemy.boss` across the stage and final bosses, so a Lil Bark override also appears in the final arena. `tests/test_vita_render_sprites.py` covers the rasterizer on synthetic meshes, and renders the sprites when the game is installed. Calcium's Dad's and Ghostham's art fills the `enemy.skeleton_king` and `enemy.ghostham` slots, which draw at the table's miniboss sizes (the sprite keeps its own aspect). The Mummy, Scorpion and Greater Ghost slots take the rendered art the same way; without it they are graybox boxes. The Greater Ghost's upright shroud is stretched into the ghost quad like the other ghosts.

### Install the preview and art

1. Build with `task vita:offline` using the [pinned vita-runtime checkout](vita-runtime.md#build-and-test), then install `.tools/vita-offline/megabonk-vita-combat.vpk` as `MBVK00009`.
2. **Vita3K:** Close the title. Find `ux0` in the active profile's filesystem. In the [isolated portable setup](vita-runtime.md#combat-with-focus-free-emulator-controls), it is `portable/fs/ux0/` beside the emulator app. Copy the contents of the stage, preserving any relative subdirectories:

   ```sh
   ux0=/path/to/isolated/portable/fs/ux0
   mkdir -p "$ux0/data/megabonk/art"
   rsync -a "$stage/" "$ux0/data/megabonk/art/"
   ```

3. **Vita hardware:** Close the title. In molecularShell or VitaShell, create `megabonk` under `ux0:data/` and `art` inside it. Copy the staged contents over the shell's FTP connection or through VitaShell USB storage if it exposes `ux0:`.
4. Verify that the manifest is directly at `ux0:data/megabonk/art/asset_manifest.json`, and start the title. To see the character, boss, and default ghost sprites in Forest Tier 1, select a character with staged art, summon and defeat Lil Bark at the boss shrine, then survive the grace period until the final swarm. The regular enemies before the swarm use `enemy.normal`.

If the art directory or manifest is absent, or the loader cannot read a `slots` array, the preview runs in graybox. A missing slot, missing or undecodable PNG, fully transparent texture, or failed upload falls back to graybox geometry or HUD text for that slot. Other usable sprites still draw. The boss shrine, weapon attack effects, upgrade and tome text, counters, clock, and interaction prompts keep their existing presentation. Weapon icons are for the HUD.

The desktop fixtures and Vita both decode with the vendored stb_image and upload RGBA pixels. World sprites use the same terrain height as the boxes they replace, including on terraced cells. The renderer submits world geometry, then world billboards with the player sprite last, then the HUD. On desktop, set `MEGABONK_ASSET_DIR` to use a manifest directory. With no manifest directory configured, `MEGABONK_SPRITE` remains available for the single-file player fixture. The desktop build disables SDL text input so the macOS press-and-hold accent menu does not interrupt held WASD movement.
