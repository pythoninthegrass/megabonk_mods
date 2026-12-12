# Killing Floor 1 Mountain Pass

Notes for building a level from KF-MountainPass, the Killing Floor 1 map by Kevin "DrGuppy" Butt that ships in the Killing Floor 1 base game as `Maps/KF-MountainPass.rom` (36.9 MB, sha256 `d1cdbf58a2ba8fe2de7b222fa2836fe25956adee3143e820200a659a0be5bff6`, one of 39 `.rom` maps). It is an Unreal Engine 2 package (version 128/29, game id 200001). Nothing extracted from the map is committed; all of it stays under the gitignored `.tools/kf1/`.

## Why not the Killing Floor 2 version

The first attempt used the Killing Floor 2 rework (Steam Workshop item 857015700, consumer app 232090, package `KF-MountainPass_zfix`), because it is the version players know. It was abandoned for these reasons:

- **Static meshes cannot be read.** The workshop map is an Unreal Engine 3 package (file version 871, licensee version 1117, 2,433 names, 38,672 exports, 1,721 imports). umodel lists every export but fails on the first `StaticMesh3` with `RawArray item size mismatch: expected 12, serialized 12`, in both the 2022 Linux release and a build from the UEViewer source (commit `a0bfb46`, February 2024). Its game table lists only the original Killing Floor, so Killing Floor 2 is an unsupported game and the static mesh layout differs from the stock reader by a few bytes. umodel does not export BSP or actor placements in any case, so a custom reader would have been needed for all of the geometry and the actor transforms.
- **The editor route is expensive and unconfirmed.** The Killing Floor 2 SDK (app 232150) is a 166 MB add-on with no content of its own; it installs into the base game's folder, and the base game (app 232090) is 95 GB. Whether the editor would open the map is unknown. The file ships in `BrewedPC/` and Tripwire's upload tool brews maps, which suggests a cooked package the editor refuses, but the header shows the cooked flag (`0x8`, package flags `0x20024001`) clear and editor-only imports (`EditorResources`, `MapTemplates`, `MaterialTemplates`, `TechArtTests`) still present. That evidence conflicts, and the only way to settle it was the 95 GB install.
- **Most of the data is in other packages.** The map imports from about 140 stock Killing Floor 2 packages (`ENV_*_MESH`, `ENV_*_TEX`, `ENV_*_MAT`, `FX_*`, `Engine*`, `KFGame`), so the meshes and textures would also need extracting from the game depot.

The workshop item itself downloads anonymously (`workshop_download_item 232090 857015700` with steamcmd, about 158 MB; sha256 of the package `6c0cb4f1f76aba5910ce75c24db07f1823efb741a74eea1be28bf452494e31b8`). `scripts/kf2_package_info.py <package> [--imports]` prints a UE3 package header and its import list, and is what produced the numbers above.

The Killing Floor 1 original avoids all of this: it is the same author's map, it is an official part of the base game, the engine is Unreal Engine 2 (which umodel supports), the install is 6 GB, and the Killing Floor SDK's `UCC.exe` can export a whole level headlessly.

## Playthrough reference footage

`tools/videos/KF2_Mountain_Pass.webm` (1,346,697,421 bytes, sha256 `bade7b0330b38447180287296ab0837be21b92879f1eee17ee8ba10cbe972d42`, 2560x1440, 60 fps VP9 with Opus audio, 16:25) is one complete Killing Floor 2 survival run of the Mountain Pass rework. The T3D, brush and umodel exports say what the map contains but never how it reads while moving through it, so this footage is the oracle for the terrain silhouette, where the road, buildings and treelines sit, and the direction waves come from. The KF2 rework is Tripwire's Unreal Engine 3 rebuild, not the KF1 map: meshes, materials, lighting and vegetation are its own. Use the frames for layout, scale and pacing, and the KF1 export for anything built.

Frames are extracted in the same manner as `tools/thps_warehouse_frames/`, as an untriaged dump for a later agent to decide what to keep: 910 frames at 1 fps with `-q:v 2` at native 2560x1440, covering video time 00:20 to 15:30, `tools/kf2_mountain_pass_frames/frame_0001.jpg` to `frame_0910.jpg`. Both the frames and the video are gitignored. Regenerate with:

```sh
ffmpeg -ss 00:00:20 -to 00:15:30 -i tools/videos/KF2_Mountain_Pass.webm -vf fps=1 -q:v 2 tools/kf2_mountain_pass_frames/frame_%04d.jpg
```

- Frame N is the source frame at video time 20.483 + (N-1) seconds: the extraction lands 29 frames after the requested start, so `frame_0455.jpg` is 07:54.48 rather than 07:54.00. The offset was measured by MD5-matching extracted frames to the source's own frame timestamps at six points across the run, and is constant. A video time T lands in frame `round(T - 20.483) + 1`.
- The window is a single run. `frame_0001` still carries the loadout selection overlay and `frame_0910` is the VICTORY screen after the final boss, so every frame is in-level; there is no facecam, letterbox or black frame (the smallest frame is 73 KB).
- The HUD is fixed in every frame: Trader distance and wave counter top left, XP and health/armor bottom left, ammo, cash and inventory bottom right, weapon-pickup banners top center. Ignore all of it when reading geometry.
- The frames have been triaged. Contact sheets of 30 frames each were read for area coverage, then every frame cited below was re-read at full resolution. No frames were deleted: the dump is still complete, and the triage produced the index in [Reading the footage](#reading-the-footage) rather than a curated subset. Frames not cited there are unverified.
- The run is a solo `Survival - Suicidal` game of four waves plus a boss, on the map the score overlay names `kf-mountainpass_zfix` (`frame_0729`, in-game clock 11:31), which is the same package as `KF-MountainPass_zfix` in [Why not the Killing Floor 2 version](#why-not-the-killing-floor-2-version). The top-left HUD box shows the wave as `n/4` and beside it either the zombies left in the wave (`frame_0027` shows 32) or the inter-wave countdown (`frame_0116` shows 0:56), so the large number is not a wave index.
- Full-screen shop, inventory, score and loadout overlays hide all geometry. Re-read at full resolution and confirmed are `f0153` and `f0340` (the `INVENTORY` / `PURCHASE GEAR` shop, whose top-center header also reads `WAVE n/4`), `f0729` (the score overlay) and `f0905` (the loadout wheel). Contact sheets show further shop and overlay screens around `f0149`-`f0158`, `f0340`-`f0347`, `f0529`-`f0538`, `f0734`, `f0756`-`f0759` and `f0771`-`f0772`, none of them re-read frame by frame.
- The footage is overcast and hazy. The KF1 level title is `KF-MountainPass_Day` and the map package ships a `GUP-MountainSky.tga`, so the KF1 sky and lighting may read brighter than this run; do not copy the KF2 mood without checking the KF1 sky and layer textures.

## Getting the game and tools

Killing Floor (Steam app 1250, 6 GB installed, 3.4 GB download) installs from a logged-in Steam client. The KF1 dedicated-server depots (app 215350) need a license, so an anonymous steamcmd download fails with `missing license for depot`. The Killing Floor SDK (app 1260, 19 MB) is a tool that installs into the game folder and adds `KFEd.exe` and `UCC.exe` to `System/`.

## Console commands in the original game

The in-game console opens with the grave key (`Tilde` in `User.ini`) and takes Unreal Engine 2 commands. Cheats are off until `enablecheats` has been entered; after that `god` toggles invulnerability, so a player standing in a wave is not killed. `stat all` prints the engine statistics as three long columns of small text; `stat fps` and `stat render` answer `unrecognized command` in this build, so a frame rate has to come from outside the game (see [Killing Floor 1 oracle](development.md#killing-floor-1-oracle)).

Confirmed in the running game: `enablecheats`, then `god`, `killzeds`, `ghost`, `walk`, `shot` and `stat all`. `killzeds` kills every specimen on the map once; it does not stop the wave from spawning more. `ghost` prints `You feel ethereal` and gives a fly-through camera, and `walk` returns to normal movement; both are listed on the Tripwire wiki's [Console Commands (Killing Floor)](https://wiki.tripwireinteractive.com/index.php/Console_Commands_(Killing_Floor)) page. `shot` prints nothing to the console and writes an uncompressed BMP at the window size (1280 by 800 here) to `ScreenShots/Shot00000.bmp` in the game folder, beside `System/` and not inside it, with the number counting up.

A frame taken by typing `shot` carries the open console panel and the HUD, because the console is still drawn when the capture happens. For a clean frame close the console with the grave key and press `F9`, which `User.ini` already binds to `shot`. `set HUD bHideHUD True` hides the HUD on the running game (health, ammo, cash, timer and the `Trader` readout); both were checked by reading the saved BMPs. The first-person weapon and the red guide trail toward the Trader are in the world and stay in the frame. `ToggleScreenShotMode` did nothing.

`teleport` (a cheat, so after `enablecheats`) works by aiming first: it moves the player to the spot the crosshair is on, so it hops around the map but cannot be given coordinates. `showdebug` draws a block of debug text for the player over the whole picture, so it can be read from a saved `shot`. The lines that give the pose are `Location: x,y,z Rotation pitch,yaw,roll` (in Unreal units; the rotation is 65,536 units per turn and only the yaw is non-zero on the pawn), the controller line's `viewpitch N` (the view pitch, where 64931 is 605 units below level, about 3 degrees down) and `EyeHeight 44.00`; it also names the nearest `Anchor` (`KF-MountainPass.PlayerStart4` in the first frame) and the base the player stands on (`TerrainInfo1`, the terrain). Setting a pose again from coordinates has not been worked out: `teleport` only accepts an aimed spot. `F5` is bound to `ToggleFreeCam` and `F4` to `ToggleBehindView`; neither has been tried.

To record a pose, stand still with `set HUD bHideHUD True` applied, run `showdebug`, close the console and press `F9` for a coordinates frame, run `showdebug` again to turn it off, and press `F9` for a clean frame at the same spot. The two BMPs are consecutive `ShotNNNNN` files.

`killzeds` clears the current enemies; the next spawn can repopulate the map. For a clean scripted capture, use the [pose capture mutator](#scripted-pose-capture-with-a-mutator), which sets the game's spawn suppression flag.

## Scripted pose capture with a mutator

Reading a pose off `showdebug` and pressing `F9` needs someone at the keyboard, and injecting those keystrokes into the Wine window is fragile: a `System Events` script that mistimes the frontmost app types into whatever else is focused. `KFOracleCapture` is a UE2 mutator that does the same work inside the game, so a pose list replays with no OS-level input at all: it hides the HUD, places the pawn, issues the console `shot` itself and logs what the engine ended up with.

| Piece | Role |
| --- | --- |
| `scripts/kf1_oracle/Classes/KFOracleCapture.uc` | the mutator (canonical source) |
| `scripts/kf1_oracle/build.sh` (`task kf1:oracle-build`) | compiles it with the SDK's `UCC.exe make` under Wine into `System/KFOracle.u` |
| `scripts/kf1_oracle/capture.sh` (`task kf1:oracle-capture`) | renders the ini, launches the game, waits for the run, converts BMP to PNG |
| `scripts/kf1_oracle.py` | the offline half: pose schema and loader, log parser, verified pose table, BMP to PNG, ini renderer, Unreal-to-port conversion |
| `tests/test_kf1_oracle.py` (`task kf1:oracle-test`) | tests for the offline half |
| `.tools/kf1/oracle/poses.json` | the pose list, gitignored because the coordinates come from the game |

```sh
task kf1:oracle-build
task kf1:oracle-capture
task kf1:oracle-verify
```

Pass a different pose list after `task kf1:oracle-capture --`. Set `KF1_ORACLE_OUT` to keep a replay and its log apart from earlier captures.

It loads as `?Mutator=KFOracle.KFOracleCapture` on the map URL. The build script backs up `KillingFloor.ini` before registering `EditPackages=KFOracle`; the capture script sets `ServerPackages=KFOracle` in a temporary copy. Poses arrive through `config(KFOracle)`: one `Poses=(Id="spawn",Loc=(X=..,Y=..,Z=..),Yaw=..,ViewPitch=..)` line per pose in `System/KFOracle.ini`, which `scripts/kf1_oracle.py:render_config_ini` writes from `poses.json`.

The mutator hides the HUD and first-person weapon and enables `ghost` so floor collision and gravity do not move the pawn during placement. It sets the pawn and controller pose, waits for the game to render the view, calls `shot`, and logs a `POSE` line:

```text
LogKFOracle: POSE id=spawn shot=Shot00000.bmp req=1208.55,-1708.98,974.5,-40944,0 act=1208.55,-1708.98,974.5,-40944,0
```

`req` is what the pose list asked for and `act` is the pawn location and controller rotation at screenshot time. `FRAME` records the eye offset, pawn yaw, wave state, and live monster count. The stock `showdebug` display gets its location and body rotation from the pawn and its `viewpitch` from the controller's pitch.

`task kf1:oracle-verify` prints one JSON row per requested pose and exits nonzero if a pose is absent or outside one Unreal unit or one rotation unit. The position uses `world_point()` in `scripts/kf1_mountain_pass.py`: Unreal `(X,Y,Z)` maps to Megabonk `(Y,Z,X) × 0.0385`. `port.camera_position` adds the measured first-person eye offset before conversion. The forward and up vectors use the logged controller rotation; for the Megabonk `camera` command use Euler `[-viewPitch × 360/65536, yaw × 360/65536, 0]` in degrees.

Use the KF1 export to locate candidate poses and the resulting KF1 frames to confirm what the camera sees. The KF2 footage below provides layout references, but cannot establish KF1 coordinates, floor height, or whether a candidate lands inside a brush.

What cost time to find:

- A server-side mutator has no local player. `Level.GetLocalPlayerController()` is `simulated`, so it answers `None` from the server, and on a listen server the human's server-side controller also has `Player == None` because `Player` is set client-side only. The working test while walking `Level.ControllerList` is `PlayerController(C) != None && C.Pawn != None`: bots are `AIController` and spectators have no pawn.
- `ucc make` silently skips a package whose `.u` already exists, so an edited `.uc` looks like it did not compile. `build.sh` deletes `System/KFOracle.u` before running make.
- UE2 has no `Actor.GetClass()`; concatenating an object into a string yields `Class.Instance`.
- `foreach DynamicActors(class'Actor', A)` with `A.Destroy()` inside the loop silently killed the entire `Timer` body: the ticks stopped logging and the mutator looked dead while the game ran fine. Actor removal belongs in `CheckReplacement`, where returning `false` makes the engine remove the actor.
- `shot` honors `ShotCount` from `User.ini`. The capture script starts above any existing BMP in `ScreenShots`, checks the new files against the logged names, and moves the captured BMPs to `bmp/`. Their PNG copies go to `shots/` in the same output directory.
- The engine reads `viewpitch` back as an unsigned rotator, so a requested -1274 logs `view_pitch=64262`. The comparison folds both sides through `signed_rotator` before applying the tolerance, or every downward-looking pose fails.
- Framing is the slow part, not the plumbing. Candidates picked from the KF2 footage landed inside a covered vehicle tunnel, against a bare wooden wall, and on a highway where the footage has a lake. What worked: census the export for landmark static meshes (`GUP-ViewpointPlatform`, `GUP-CamperTrailer`, `TraderDividerOuterModelASE`, the `House_Ledge` clusters) to find where the KF1 map actually has a subject, then hold the Megabonk camera at the converted pose and iterate the framing there, where a try costs seconds, before spending a Wine launch on it.

`KFGameType.bDisableZedSpawning` skips `AddSquad()` in the game's wave timer. The mutator also rejects `ZombieVolume` and `KFMonster` on the engine's relevance pass. For runtime evidence, look for `wave=True monsters=0` in a `FRAME` row; an empty startup frame alone does not establish that later spawns were suppressed.

`KF1_ORACLE_ATTEMPTS`, `KF1_ORACLE_PRELOG_TIMEOUT`, `KF1_ORACLE_LOAD_TIMEOUT` and `KF1_ORACLE_DONE_TIMEOUT` tune the retry windows. `KF1_GAME`, `MEGABONK_WINE` and `KF1_PREFIX` name the game tree, Wine binary and prefix. See [Scripted pose capture under Wine](development.md#scripted-pose-capture-under-wine) for the renderer and game log.

### The six reference poses

`.tools/kf1/oracle/poses.json` holds the six landmark poses; `task kf1:oracle-capture` replays them and `task kf1:oracle-verify` gates the result. Coordinates are Unreal units in `KF-MountainPass.rom`, yaw and view pitch in rotators (65536 per turn), and the location is the pawn's feet: the mutator adds the 44-unit eye height itself.

| Pose | Location | Yaw | View pitch | What it frames |
| --- | --- | --- | --- | --- |
| `spawn` | 1208.55, -1708.98, 974.50 | -40944 | 0 | the wrecked helicopter and its smoke against the treeline |
| `road` | 4245, 1686, 514 | 14041 | -1274 | the highway with the drainage-pipe rack against the netted rock face, the lorry and the wrecks |
| `exterior` | -4350, 2500, 200 | 32768 | 0 | the corrugated-iron shed, its bare tree, and the guardrail and firs of the compound behind it |
| `interior` | 5076, 3484, 79 | -113 | 0 | the bunker corridor with its steam pipes, wall ribs and one fluorescent strip |
| `trader` | 4450, -3350, 420 | 0 | -800 | the timber cabin beside the `ShopVolume` at (4816, -3464), the `Edith trail` sign and the boulder pass |
| `lake` | -2750, 4700, 60 | 32768 | 0 | the plank boardwalk with its post-and-rail balustrade, lamp post, picnic table and camper van |

The `lake` pose is KF1's viewpoint boardwalk, not a lake; see [Where the footage and the KF1 export disagree](#where-the-footage-and-the-kf1-export-disagree). A capture that satisfies all six keeps its frames, log, `verified-poses.json` and the port renders together in one output directory; `.tools/kf1/oracle/replay-final/` is the current one.

### Comparing the port at the captured poses

Load the Mountain Pass level with the `kf1` pack installed, freeze play, hide the HUD, and hold the camera at each `port.camera_position` and verified rotation. The same-pose renders compare layout and framing; the two games use different lighting, field of view, and aspect ratios.

Take these renders with **editor mode off**: while the editor is open, `EditorMode.Fly` re-applies its own free-fly pose every frame and the harness `camera` command appears to do nothing. Turn enemy spawns off, and teleport the pawn away from the pose before shooting, or the first-person weapon fills the frame at a pose that coincides with the player start. `teleport` refuses to park the pawn below the kill floor at `y = -72`, so move it horizontally rather than dropping it out of sight.

Reproduce the port side and the numbers with:

```sh
# the pack, with the zone's fog, key sun and ambient floor bound on and keyed backgrounds baked
uv run scripts/kf1_mountain_pass.py prepare --csg
task kf1:pack && task kf1:install

# the port side of the six poses; relaunch lands in editor mode, so the capture script turns it off first
uv run scripts/run.py relaunch .tools/kf1/kf1-mountain-pass.mblevel.json
uv run scripts/run.py material-dump MountainPass | rg -o '"shaders": \{[^}]*\}'   # must read "MegabonkLevels/KF1 Surface": 219
uv run scripts/kf1_lighting.py --poses .tools/kf1/oracle/replay-final/verified-poses.json \
  --shots .tools/kf1/lighting/port-shots > .tools/kf1/lighting/capture.sh
sh .tools/kf1/lighting/capture.sh

# the measurement, each side inside its own real viewport. A capture needs a camera record
# (`<frame>.camera.json` beside it) before it can be compared; --record-cameras writes the set for
# a capture dir whose frames are already on disk
uv run scripts/kf1_lighting.py --record-cameras --compare .tools/kf1/oracle \
  --port .tools/kf1/lighting/port-shots --fov 73.74 --port-fov 85.0
uv run scripts/kf1_lighting.py --compare .tools/kf1/oracle \
  --port .tools/kf1/lighting/port-shots --out .tools/kf1/lighting/measurements.json
```

`--poses` prints the harness lines rather than running them: editor off, spawns off, HUD off, the pawn parked at
`(400, 20, 400)`, then one `camera`/`screenshot` pair per pose, aimed by the `forward` vector the original's own
read-back produced. Omit `--port` to measure the accepted capture in `replay-final/port/` instead of a fresh set.

Both sides of every pair come from the accepted capture in `.tools/kf1/oracle/replay-final/`: `shots/Shot000NN.png` is the original and `port/<id>.png` the port at the same position and rotation. Read them side by side before acting on any one of them; `pairs/<id>.jpg` holds the six composites and `crops/` the enlarged center and upper regions. The port renders 1512x982 against the original's active 2084x775 inside a 2560x1440 file, and at the same position the original sees wider than the port, so content near a port frame edge can be a crop rather than an absence: at `road` the lorry's trailer runs off the port's right edge where the original has all of it. Flat areas can signal a missing texture, a blend-mode mismatch, or a geometry overlap. The fins over the tarmac, for example, have the same silhouette before and after terrain texturing: their change from flat green to rock brown identifies them as terrain.

The two cameras do not draw the same rays, so a shared fraction of frame height is not a shared view, and neither field of view can be read off a config file. The port's `Camera.fieldOfView` reads 85 on the **vertical** axis, live off the running game; nothing in `src/` sets a field of view, so the level inherits the component default. The original's `DesiredFOV=85.000000` in `User.ini` is authored on the **horizontal** axis: `bUseTrueWideScreenFOV=True` means the value is the wide-screen horizontal field, and what the game keeps fixed across aspects is the vertical field, `2·atan(tan(85/2)/(4/3))` = **73.74 degrees**.

That 73.74 is measured, not inferred from the ini. Sharp edges in an original frame are predicted at `2560·tan(θ) / (2·tan(hFOV/2))` pixels from the frame center for a candidate horizontal field, and matched against the port frame's own detected edges; the score peaks at 73.5 to 74.0 vertical on all twelve frames of both the 2.69 and the 1.60 aspect, while 85 vertical and the 37.6 that a held-horizontal 85 would give on the 2.69 aspect both score near zero. The two aspects then agree on where a pose's ridge lines fall to within 1 to 6 percent, which is what a held vertical field predicts; a held horizontal field would put them 1.6 times further out on the wide frame. The `DesiredFOV=90.000000` that sits under `[WinDrv.WindowsClient]` in the same file, against `DefaultFOV=90.000000` and `MinDesiredFOV=1.000000`, is the value the client reports while playing and is not the field the frames were drawn with.

So the sampler compares rays, and every capture carries the camera that drew it. `<frame>.camera.json` beside a PNG records the side, the field of view, the axis it was authored on, the aspect of the active viewport, that viewport's box inside the file, the camera pitch, and where the record came from; `--compare` refuses a frame without one, because a comparison whose camera is guessed is a comparison whose bands are guessed. A ray maps to a pixel through the pinhole relation the frames are actually drawn with, `column = 0.5 + tan(azimuth) / (2·tan(hFOV/2))` and `row = 0.5 − tan(elevation − pitch) / (2·tan(vFOV/2))`, with `tan(hFOV/2) = tan(vFOV/2) × aspect`; sampling linearly in angle instead would put rows where no rectilinear frame puts them. The three bands of a pose are thirds of the elevation range that every side can see, over the azimuth window that every side can see, and a band that would leave one side's frame is an error naming that side rather than a quietly clamped sample. At pitch zero both games see −36.9 to +36.9 degrees of elevation, so the port's extra 5.6 degrees above and below simply goes unused; `road` at pitch −7.0 shares −43.9 to +29.9 and `trader` at −4.4 shares −41.3 to +32.5. Horizontally the original's 127.3 degrees is the widest, the port's 109.3 the middle, and the Wine client's 100.4 the narrowest, so with all three sides in a comparison the shared azimuth window is the client's ±50.2 degrees.

The six-pose material comparison is under `.tools/kf1/oracle/replay-slots-before/` and `replay-slots-after/`. The before directory also has pixel diffs against `replay-terrain/`; the after directory pairs the rebuilt port with the original. At `spawn` the wreck has its markings and metal panels; at `lake` the boardwalk deck and rails have wood grain; and at `road` the flat leaf cards on the shoulder resolve to scattered leaves. Static, brush, and terrain positions, UVs, and indices match the pre-recovery document, as do collision and the generated level placements. Some gray areas remain visible where modulated decals still draw their backing color or where the BSP still lacks a texture.

The targeted native comparisons are under `.tools/kf1/oracle/replay-slot-props/` and `replay-slot-office/`, each with the verified poses and `prop-comparison.jpg`. Compare `road_ground_leaves` for the shoulder's leaf cards, `foundry_high_voltage_west` for the Foundry warning sign, and `office_detritus` and `office_sink` for the paper scraps and the stained sinks. They show the same surface details in both games. The surrounding geometry, light, and framing still differ.

The layered-terrain capture lives beside it in `.tools/kf1/oracle/replay-terrain/`, with the same layout and the oracle frames copied in: `CAPTURE.md` there records the build, the harness calls and what the frames settle. It is the same poses and the same originals as `replay-final`, so the two differ only in what the port draws: `road` shows rock on the cliff and gravel at the shoulder, and `trader` shows dirt on the path, gravel lower right, grass on the shoulders and rock up the boulder, which is where the earlier capture showed one flat mid-green.

### Source material behavior

The converter reads UE2 `.props.txt` alongside UEViewer's `.mat` and `.tga` exports. It also looks in `source-audit/grouped/` under the working directory for exact package/group sidecars. `FinalBlend`, `Shader`, `Combiner`, and texture modifiers lead to their source inputs; the outer blend and cull flags take precedence over those of an inner material. A missing or cyclic branch can use its named `FallbackMaterial` or UEViewer's exported diffuse. A material still missing its diffuse uses the existing fallback color. The Unity KF1 shader uses the separate opacity texture's alpha when supplied, applies explicit alpha tests before blending, and uses the self-illumination mask to mix the emissive texture over the diffuse.

UEViewer can export a texture's image without its `Texture` flags. To read those, first run `prepare` to list the used materials. Build the SDK commandlet with `task kf1:oracle-build`, then run the following from the repository root with `KF1_GAME`, `KF1_PREFIX`, and `MEGABONK_WINE` set to the same install, prefix, and executable used by the SDK build. The commandlet reads the source packages and takes qualified object names as arguments. Keep its output as `native-materials.log` beside `mesh.json` and run `prepare` again. Without metadata, the converter retains the legacy static-texture cutout heuristic.

UCC wants the commandlet's class name, so the argument is `KFOracle.KFSurfaceAuditCommandlet`; the shorter `KFOracle.KFSurfaceAudit` answers `Commandlet ... not found`. Every class under `scripts/kf1_oracle/Classes/` compiles into one package, so a `KFOracle.u` built before a class was added silently lacks it and `task kf1:oracle-build` is the fix. The log reaches the level only when `prepare` reads it, so a `mesh.json` older than the log still carries the heuristic. `tests/test_kf1_pack.py::test_the_native_alpha_flags_reach_the_exported_materials` fails when the shipped materials disagree with the log.

```sh
work="$PWD/.tools/kf1"
{
  jq -r '.materials[].name // empty | select(length > 0)' "$work/mesh.json"
  printf '%s\n' 'KillingFloorLabTextures.Statics.LightFlicker' 'WyreStatics.Forest.WyreMiddleFoliage'
} | sort -u | (
  cd "$KF1_GAME/System"
  WINEPREFIX="$KF1_PREFIX" xargs -n 10 "$MEGABONK_WINE" UCC.exe KFOracle.KFSurfaceAuditCommandlet
) > "$work/native-materials.log"
uv run scripts/kf1_mountain_pass.py prepare --csg
```

Each `TEXTURE` line carries the name then `bMasked`, `bAlphaTexture` and `bTwoSided` in that order. `bTwoSided` drives the cull mode, since `Kf1MountainPassPack` sets `_Cull` from the material's `doubleSided`: applying the log made 66 materials one-sided, the sky dome and the mountain rock among them. That is safe only because the exported winding is consistent, which the geometry itself confirms: the dome and the fog shells face their interior, where the viewer sits, and the rock and props face outward.

| Surface | Original chain and expected behavior |
| --- | --- |
| Grass and trees | `GUP-GrassLOD` → `GUP-MountainGrass`, and the fir cards → `Tree_C_BranchVariant` or `GUP-TW-FirBranchDead`. Native flags: `bMasked=True`, `bAlphaTexture=False`, `bTwoSided=True`. The masked leaf edges should show the scene behind them from either side. The `WyreMiddleFoliage` terrain decoration has separate `WyreMiddleFoliage_shdr` and `FoliageB_shdr` slots; its density-map scatter is generated separately; see [Decoration layers](#decoration-layers). |
| Fences and vehicle glass | `GUP-ChainLinkFence` and `GUP-GlassBloody` have `bMasked=False`, `bAlphaTexture=True`, `bTwoSided=True`. The chain-link openings and bloody glass use alpha blending. `WireMeshFence` has both alpha flags set and is one-sided; the preview uses the explicit mask. |
| Horizon haze | `GUP-MountainFogRing2` has `bMasked=False`, `bAlphaTexture=True`, `bTwoSided=False`, so the sky-zone rings and the two in-world valley sheets blend their alpha with depth writes off. Read as a cutout instead, the sheets drew their whole quad opaque, and the sky-zone ring's opaque band hid the mountain range that sits behind the horizon. `GUP-GravelRocksScattered` blends for the same reason; `GUP-MountainFogring` and `GUP-MountainFogRing2` are the same texture under two names. |
| Keyed cards | `LevelSpecificSMT.Outdoor_Items.woodlogpile`, `Foundry_T.Signs.High_Voltage` and `Foundry_T.Grunge.Grunge_Decal_2` carry a flat border color over most of the map (black, black and mid gray 127) while their exported alpha channel keeps almost every texel opaque. UE2 dropped those texels with the mask, so the port drops them too. See "Why keyed sheets drew black" for how the key is found and baked. |
| Wreck and opaque props | `kf_generic_t.MerlinHC3DestroyedExteriorDiffuse` has texture alpha down to 40 out of 255; `KillingFloorTextures.Vehicles.KFTWBusTex` has alpha down to 0. Neither has an opacity flag, and both are one-sided. That alpha must leave the surfaces solid. |
| Grunge decals | `Foundry_T.Grunge.Grunge_[123]_SHDR` → `Grunge_Decal_[123]`. `OB_Modulate`, `ZWrite=False`, `AlphaTest=False`, `TwoSided=False`: a decal modulates its backing surface rather than painting it gray. |
| Broken glass | `FBGlass` (`FB_Translucent`, alpha test at 13, no depth write, one-sided) → `BrokenGlassShader`, with `Broken_Glass` supplying opacity and `BrokenGlass_env_cmb` supplying diffuse. The preview uses the exported broken-glass texture and omits its environment layer. |
| Swamp | `GUP-WaterSwamp_Shader` reads `GUP-WaterSwampMask` as opacity and `GUP-WaterSwamp_Combiner` for color. The combiner joins `GUP-WaterSwamp_OSC` → `GUP-WaterSwamp` with `GUP-WaterSwamp_EnvMap_Mask`, which includes an environment map and a stream combiner. The preview blends the water texture with the separate opacity input. The Windows KF1 `UTexOscillator::GetMatrix` uses `sin(2π × (frac(time × rate) + phase)) × amplitude`, where `frac` takes the fractional part. Here the U motion has a 10-second period and a 0.01 UV amplitude; the V amplitude is zero. The environment reflection and stream mix are not reproduced. |
| Lab light | `LabLightShader` uses `LabLightSelfIllum` as both self-illumination and its mask. The `LightFlicker` skin override on two `LabTubLight2` placements is a looping `MaterialSequence` with `LabLightShader` and `LabTubeLightOff`, each an `MSA_ShowMaterial` frame of 0.005 seconds. The preview has static self-illumination; it does not play that sequence. |

The Unity 2023.2.22f1 material preview is under `.tools/kf1/material-preview/`. `pose-comparison.jpg` compares the six accepted camera poses; the wreck skin stays solid, the fir cards have cutout edges, and the chain-link openings show through. `frames-final/surface-cards.png` isolates the shipped grass, fence, lab glow, water, wreck, grunge, and glass textures on quads against a flat backdrop. The wreck atlas is solid across the quad, and the grunge modulates the backdrop. The two water phase frames use the same opacity input and show the texture shifting at the U oscillator's quarter cycle. The editor preview uses its own background and camera framing; it does not measure lighting parity.

TODO: the sky still falls short of the original in its warmth, not its brightness. At `lake` the haze band under the ridge now matches (see [The horizon veil that rode on the camera](#the-horizon-veil-that-rode-on-the-camera)), but the original's haze is warm where the port's is neutral: it measures r−g ≈ +23 against the port's +2, and inside its clouds the sun's own glow reaches RGB 245, 181, 107 where the port's brightest sky pixel is near 147. `Kf1Surface.shader` fogs each zone linearly in distance toward one color and multiplies the dome by one sky tint, so it can neither brighten toward the horizon nor warm toward the sun. Open: whether that warmth is the sun's halo, distance fog colored by the sky zone's own `DistanceFogColor` (RGB 121, 114, 83, which the pack already binds for sky pieces but the shader ignores while `_Kf1Lighting` is 0), or the `Sunlight` beam color the level declares, and which of those the shader should grow.

### Why keyed sheets drew black

Branch cards, the `WireMeshFence` grilles and the grunge sheets rendered as flat black rectangles, and anything behind them disappeared. The same symptom had appeared on the THPS warehouse's hanging chains, so the shape of the bug was known: the sheet's keyed background was being painted instead of discarded. Two separate faults caused it, and the first is easy to misdiagnose.

**The texture import threw the alpha away.** Unity's `TextureImporter` defaults `alphaSource` to `None`, which makes the imported texture sample a constant 1 for alpha regardless of its file. The KF1 shader has always cut masked surfaces with `clip(result.a - _Cutoff)`, and with alpha pinned at 1 that test never discarded a texel, so every MASK surface drew its keyed background over the world. umodel leaves the key sitting in the RGB of those sheets: all six branch and fence textures are 32 bpp TGAs whose alpha bits are 0 over the whole file, and their keyed texels measure RGB 1,1,1 with alpha 0 in the source. Adding a `clip` to the shader changes nothing while the import is broken, which is what sent the first attempt down a dead end. The fix is in `Kf1MountainPassPack.LoadTexture`: import with `alphaSource = FromInput` and `alphaIsTransparency` for every surface that cuts with its alpha, whether it arrives as a key or through the existing blend flags, decided by `UsesAlpha`.

**Three sheets have no alpha to import.** `woodlogpile`, `High_Voltage` and `Grunge_Decal_2` keep every texel opaque in the alpha channel and carry their key only in the RGB, so the key has to be baked into a transparency before Unity sees the file. `color_key()` decides a texture is keyed by measuring the file: it must be a MASK material with fewer than a quarter of its texels already under the cutoff, and it must carry one flat color, within 12 of itself per channel, across at least 8% of the map and at least 90% of its border ring. The border test is what keeps the wreck's and bus's genuinely dark interior texels solid. `keyed_texture()` then writes a transparent-background PNG under `.tools/kf1/keyed/` named `<base>-<rrggbb>.png`, and the builder imports that instead of the TGA. The bake is in Python rather than in the builder because the pack build runs in batch mode with no asset-postprocessor hook that could decode umodel's run-length TGAs, the same constraint that made the THPS pack bake its keyed PNGs.

**A blended sheet whose alpha does cut gets one more rule.** A `MODULATE` sheet has no `SrcAlpha` blend to thin its black texels, so it would paint the framebuffer black wherever the alpha says it is solid. `alpha_coverage()` reports whether a blended sheet's alpha actually cuts, and only `FBGlass` and `Grunge_2_SHDR` do; the builder gives those a 0.5 cut while leaving the sheets that genuinely fade untouched.

**The fir card lost its shader settings at export.** The original `WyreMiddleFoliage_shdr` and `FoliageB_shdr` both declare `OutputBlending=OB_Masked`, as recovered with `UCC.exe batchexport ../Textures/WyreTex.utx Shader t3d <output>`. Their diffuse textures have usable alpha but are not themselves flagged as masked. The decoration slots keep the qualified shader names, and the converter supplies the original blend mode when the shader export is absent or omits blending. It uses the authored texture fallback for `WyreMiddleFoliage_shdr` and the direct diffuse for `FoliageB_shdr`. The existing Unity import path preserves the TGA alpha and clips at the default reference of 128/255.

`uv run scripts/kf1_alpha_census.py .tools/kf1/mesh.json` reports the declared mode, mean alpha, and share of texels below 128 for the whole diffuse texture and its border. The two fir textures have 82.6% and 50.9% of texels below the cutoff, rising to 94.4% and 100% at their borders. Other opaque textures can also carry low alpha, so the census does not promote anything: the two fir shaders' authored blend modes drive the change.

The six live frames in `.tools/kf1/lighting/kf1shader-fir-mask/` show the cutout restored: at `trader` the rectangular background disappears and ground shows between the branches. In the crop `(60, 710)` to `(520, 982)` the share below luma 25 drops from 22.36% to 1.15%. At `exterior` the rectangular card behind the left guardrail disappears; the textured dark patches at the right edge remain. The `trader` lower band's port/native luma ratio rises from 1.035 to 1.063 as ground replaces black pixels. The other five lower bands move by at most 0.002, and the lake deck crop's mean luma changes by 0.002 on a 0–255 scale.

Six MASK textures keep more than 10% of their texels opaque and near black (`MerlinHC3DestroyedExteriorDiffuse` at 46%, `CivCarTex` and `KFTWBusTex` at about 21%, `Woodboxes` and `GUP-GravelRocksScattered` near 14%). Those are painted shading, not a key: the color is not flat across a border, so the border rule correctly refuses them and they stay opaque.

`tests/test_kf1_mountain_pass.py` covers the key rule and the blended-sheet coverage; `tests/test_kf1_pack.py::test_the_builder_imports_alpha_for_every_surface_that_cuts_with_it` covers the import.

### Why the ground washed toward the fog color

The first frames under the KF1 shader showed the open ground as one flat gray-green, with none of the dirt, grass and gravel structure the terrain layers carry. Each terrain layer is its own pass with its splat weight in the vertex color, and the passes sum (`Blend One One`), so the lit diffuse is weighted but the fog was not: every pass lerped toward the whole fog color, which adds the fog once per layer covering a pixel. The shader's `_Kf1FogWeighted` switch scales the fog color by the vertex weight on those passes, and the converter marks every terrain layer, the opaque base included, with `weightedFog` so each pass carries fog in proportion to its own weight. Every other surface leaves the switch off. Where the ground and a full-weight layer overlap their weights sum past one, so those samples take the fog more than once and sit toward the fog color; that is part of why freeing the base from starvation lifted the port's matched `spawn` ground band to 2.13x the native, and separating the fog weight from the albedo weight is the lever if it ever reads as haze rather than light.

The controlled comparison is the same pack, build and six poses before and after only that change (`kf1shader-before-fog/` and `kf1shader-after-fog/`). At the shared elevation and azimuth bands the port's ground band fell from 2.24x the native to 1.62x at `spawn` lower, from 1.54x to 1.43x at `exterior` lower and from 1.08x to 0.90x at `trader` lower, and the gray wash became visible dirt, grass and gravel. The sheet measure says the same thing directly: within 8 of the zone fog color RGB 67, 65, 62, before the change 56.9% of `spawn`'s matched lower band was that one flat color, against the original's 0.0%, and afterwards 0.4%; at `trader` 31.3% fell to 7.4% against an original 0.0%, and at `exterior` 23.6% to 18.0% against 1.1%. Sky and non-terrain rows did not move. Those ground bands have moved again since that capture: with the base layer restored to its own coverage `spawn` lower reads 2.13, and [the table above](#which-reference-frame-to-compare-brightness-against) attributes the difference to the missing lightmass bake rather than to the fog term.

The first screenshot taken after a level load can carry the load fade: the first `spawn` shot after `editor off` had its top 4% and bottom 6% darkened (kept as `spawn-first-shot-banded.png`), and a shot right after a relaunch shows the loading screen. Check the frame's first and last rows against the middle before measuring, and re-shoot a banded pose.

### Which reference frame to compare brightness against

Whole-file means are not a brightness baseline. The native 2560x1440 BMPs carry a 2084x775 game viewport at the upper left and black padding for the rest, so the means below put the native frames far darker than the game ever rendered; they establish neither a Wine multiplier nor a port exposure target.

| pose | Wine | native guest | port |
| --- | --- | --- | --- |
| `spawn` | 47.5 | 20.6 | 70.0 |
| `road` | 75.9 | 33.3 | 73.8 |
| `exterior` | 70.6 | 30.9 | 85.8 |
| `interior` | 45.3 | 22.1 | 69.0 |
| `trader` | 59.4 | 25.7 | 58.9 |
| `lake` | 78.6 | 34.4 | 83.4 |

The Wine and native columns are the capture files as they stand; the port column is that build's whole-frame mean over the six poses in `kf1shader-weights/`, and unlike the other two it carries no padding, so it is directly comparable to its own viewport numbers.

Measuring inside each side's own active viewport, over the elevation and azimuth bands both cameras can see, tells the opposite story about Wine and a sharper one about the port:

```sh
uv run scripts/kf1_lighting.py --compare .tools/kf1/oracle --port .tools/kf1/lighting/kf1shader-weights \
  --wine .tools/kf1/oracle/replay-final/shots --out .tools/kf1/lighting/kf1shader-weights.measurements.json
```

Each row's `deg` column is the shared elevation band the row samples; the azimuth window is `+/-50.2` degrees everywhere, set by the Wine client's narrower horizontal field.

| pose | band | deg | native luma | Wine x | port x | native mean RGB | port mean RGB |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `spawn` | upper | 12.3..36.9 | 0.269 | 0.95 | 1.26 | 0.282, 0.270, 0.233 | 0.350, 0.345, 0.267 |
| `spawn` | middle | -12.3..12.3 | 0.140 | 1.19 | 1.46 | 0.156, 0.138, 0.107 | 0.213, 0.208, 0.156 |
| `spawn` | lower | -36.9..-12.3 | 0.120 | 1.11 | 2.13 | 0.136, 0.119, 0.088 | 0.283, 0.257, 0.192 |
| `road` | upper | 5.3..29.9 | 0.323 | 1.06 | 1.07 | 0.346, 0.323, 0.264 | 0.362, 0.351, 0.276 |
| `road` | middle | -19.3..5.3 | 0.277 | 1.04 | 0.92 | 0.325, 0.269, 0.198 | 0.273, 0.254, 0.219 |
| `road` | lower | -43.9..-19.3 | 0.257 | 1.02 | 0.96 | 0.305, 0.247, 0.176 | 0.258, 0.247, 0.224 |
| `exterior` | upper | 12.3..36.9 | 0.394 | 1.01 | 1.12 | 0.420, 0.393, 0.330 | 0.471, 0.448, 0.333 |
| `exterior` | middle | -12.3..12.3 | 0.240 | 0.97 | 1.11 | 0.267, 0.235, 0.195 | 0.299, 0.262, 0.214 |
| `exterior` | lower | -36.9..-12.3 | 0.173 | 1.09 | 1.60 | 0.199, 0.168, 0.134 | 0.296, 0.276, 0.242 |
| `interior` | upper | 12.3..36.9 | 0.202 | 0.85 | 1.23 | 0.247, 0.190, 0.147 | 0.260, 0.248, 0.215 |
| `interior` | middle | -12.3..12.3 | 0.176 | 0.97 | 1.66 | 0.208, 0.168, 0.136 | 0.304, 0.292, 0.268 |
| `interior` | lower | -36.9..-12.3 | 0.193 | 0.98 | 1.46 | 0.239, 0.181, 0.139 | 0.290, 0.281, 0.264 |
| `trader` | upper | 7.9..32.5 | 0.266 | 0.90 | 0.93 | 0.288, 0.265, 0.211 | 0.262, 0.251, 0.198 |
| `trader` | middle | -16.7..7.9 | 0.227 | 0.96 | 0.90 | 0.282, 0.216, 0.140 | 0.221, 0.205, 0.166 |
| `trader` | lower | -41.3..-16.7 | 0.236 | 1.01 | 1.02 | 0.308, 0.220, 0.127 | 0.261, 0.238, 0.194 |
| `lake` | upper | 12.3..36.9 | 0.419 | 0.99 | 1.10 | 0.446, 0.418, 0.350 | 0.494, 0.469, 0.346 |
| `lake` | middle | -12.3..12.3 | 0.314 | 1.00 | 1.04 | 0.340, 0.310, 0.263 | 0.372, 0.319, 0.247 |
| `lake` | lower | -36.9..-12.3 | 0.185 | 1.06 | 1.10 | 0.222, 0.177, 0.129 | 0.221, 0.203, 0.166 |

Those are the port's frames from the build before the [quad visibility filter](#which-quads-the-terrain-is-allowed-to-draw), six poses shot in one fresh directory with editor mode off (`kf1shader-weights/` under `.tools/kf1/lighting/`); [Outstanding differences by view under the KF1 shader](#outstanding-differences-by-view-under-the-kf1-shader) carries the same bands re-measured after it. Capturing the same build twice reproduces every one of the 18 port/native ratios to within 0.003, so a row that moves between directories is a render change and not capture noise. Over the 18 bands the port's luma sits at rmse 0.290 in log space, with 12 inside 25% of the original; the geometric mean of the 12 non-sky bands is 1.235, the six ground bands alone 1.325 and the six middle bands 1.152.

That is worse in aggregate than the rmse 0.243, 12 inside 25% and 12 non-sky geometric mean 1.172 the same poses measured on the build before the terrain weight contract was fixed (`kf1shader-sunglow/`), and the reason matters more than the number: part of that earlier agreement was earned by the bug this fix removed. The base layer was painting at a median weight of 2, so the ground contributed almost nothing to the band means and the exposure constants had almost no ground to be wrong about. With the base at its own coverage the ground bands read 0.96 to 2.13, and three of them are far outside the rest (`spawn` 2.13, `exterior` 1.60, `interior` middle 1.66 and lower 1.46) while the other three sit at 0.96 to 1.10. The wide three are the three whose ground UE2 darkens with its lightmass bake, which has no export path: sampled as a 3x7 grid over the matched `spawn` ground band, the original's column means run 28, 28, 28, 29, 31, 33, 38, its right-hand columns the brightest, a baked shadow pool under the wreck, while the port's run 66, 66, 64, 66, 61, 65, 70 with no such structure. Dropping those four bands, each of which has a named absence rather than an exposure error, the non-sky bands sit at 1.054.

The residuals stay structured by what is missing rather than by scale, so the constants (`AMBIENT_FLOOR` 0.50, `SUN_SCALE` 0.40, `SUN_FILL` 0.5) are still not individually identified by this set: band means cannot separate the ambient floor from the sun term, and `SUN_FILL` only shows through foliage. What they now say is that the ground is over-exposed, not under-exposed, which is the opposite of what the frozen tables implied and is the number the fog decision has to start from. The sky bands moved little (`road` 1.07, `exterior` 1.12, `lake` 1.10, `trader` 0.93) because the terrain fix cannot reach them. `interior` upper also moved, 1.10 to 1.23, and 12.8% of that pose's pixels changed; the weights contract does not reach a bunker ceiling, so that band is recorded as unexplained rather than folded into the explanation, and the capture straddles the anchor slope filter as well. Separately from lighting, fixing the keyed-alpha import (see "Why keyed sheets drew black") took the flat black rectangles out of the same bands: the branch and shrub cards that painted their keyed background now cut it, which is visible in the `interior`, `lake` and `trader` frames rather than in a band mean. What the port still lacks is the original's warm cast: native ground reads R > G > B (`trader` lower 0.308, 0.220, 0.127) where the port is near gray (0.261, 0.238, 0.194), because the bake's tint is not in the export and the sun's saturation 50 is applied at 0.40 strength.

- The Wine capture tracks the native guest within 3% at every band of five poses, and 0.81 to 0.99 at `interior`, where the console panel and its own exposure are in the frame. Wine is therefore usable for brightness at matched regions; the native frames under `guest-native/png/` remain the reference because they are the game's own GPU output.
- Before the sky dome, the sky bands were a hue failure more than a brightness failure. Over the shared elevation band the four poses with open sky land within 12% of the native luma (`road` 0.99, `exterior` 0.90, `trader` 0.93, `lake` 0.88) while the mean color is cyan: `exterior` RGB 0.06, 0.46, 0.58 against the original's warm 0.42, 0.39, 0.33, and `lake` 0.05, 0.48, 0.61 against 0.45, 0.42, 0.35. The port's flat sky carries roughly the right luminance with the wrong color. That cyan was the stock horizon skirt saturated by the game's built-in fog, not a KF1 setting and not the camera background (see [The cyan horizon band](#the-cyan-horizon-band)).
- The ground bands split on the current build rather than running hot as a group: `spawn` lower at 1.96x, `exterior` lower at 1.60x and `interior` lower at 1.46x, while `road` lower, `trader` lower and `lake` lower sit between 0.96 and 1.03. The wide three are where UE2's lightmass bake darkens the ground, and that bake has no export path, so those areas take the full sun. Sampled as a 3x7 grid over the matched `spawn` ground band, the original's column means run 26 to 40 with its right-hand columns the brightest, a baked shadow pool under the wreck, while the port's run 54 to 67 with no such structure. That band on the current build is not a clean read of ground: since the [quad visibility filter](#which-quads-the-terrain-is-allowed-to-draw) landed, 54.2% of it paints in the flat zone fog color against 0.5% on the capture above and 0.0% in both original frames, so the sheet rather than the terrain is most of what that ratio measures. The grass scatter is not the missing piece any more (see [Decoration layers](#decoration-layers)): the port's ground does carry blades, and in the same band it is *more* green-dominant than the original, the green channel the largest of the three at 16.7% of the port's pixels against 6.4% of the original's, because the original's grass reads dark olive where the port's reads mid green. The gap is light and tint, not coverage.
- A band whose luma matches while its hue does not is a texture or UV difference; a band whose hue matches while its luma does not is lighting. Fog errors show the same way lighting errors do but grow with distance, and geometry errors show as a region whose statistics match nothing because the surface is not there.

The two games' frames alone cannot tell those apart, because a black quad and a missing surface both read as "too dark". `.tools/kf1/lighting/small/rasterize.py` closes that gap: it projects the primitives from `mesh.json` through the same pose the capture used, keeps the nearest surface per pixel with a depth test, and reports which material covers each black pixel plus the texture texel that pixel samples. That is what named the black surfaces as `Tree_C_BranchVariant`, `GUP-TW-FirBranchDead`, `Tree_J_Branch` and `WireMeshFence` rather than a lighting fault, and it is what showed the sampled texels to be RGB 1,1,1 with alpha 0, which no shading model turns into black. Use its `DUMP=` and `DEPTH=` variables to get an ID map for visual comparison; its coverage counts are not trustworthy on their own, since it reaches only about a tenth of the frame and its far plane is a guess.

#### The tone the KF2 footage asks for

Region means against the KF1 native frames say whether a surface is lit right. They cannot say whether the level *looks* like the footage, because the footage is a different level. `scripts/kf1_lighting.py` measures a second, content-independent description: luma percentiles, the share of the band under luma 24 and over 160, and mean saturation, over the world band `(0.18, 0.40, 0.82, 0.85)` of the viewport, which is below the HUD band and above the letterbox. `KF2_TONE_TARGET` is the median of every eighth frame of the walkthrough (`KF2_TONE_STRIDE`), 114 frames, and `tone_score` sums the absolute gaps. Re-deriving it from `tools/kf2_mountain_pass_frames/` reproduces the shipped constant to 0.3 on every statistic, so the target is not stale.

This one band stays a fraction of the viewport while every comparison above is matched rays, and for a reason rather than by omission. Its reference is KF2 footage: a different level, shot by a camera that was never recorded, with no pose record, no FOV and no active viewport box to write a `camera.json` for, so there is no second camera to intersect elevation and azimuth windows with. The band is also what `KF2_TONE_TARGET` is defined in, so re-deriving it in degrees would invalidate the constant it is scored against and every `tone_score` quoted here. What it keeps comparable is content-independence: the same fraction of each frame's own active viewport, which is why it can speak about KF2, KF1 and the port in one table at all.

| statistic | KF2 target | KF1 native | port |
| --- | --- | --- | --- |
| mean luma | 53.1 | 52.6 | 64.0 |
| p5 | 14.6 | 27.5 | 31.8 |
| p50 | 47.3 | 46.6 | 57.1 |
| p95 | 110.0 | 92.4 | 106.8 |
| share under 24 | 13.5% | 1.8% | 0.6% |
| share over 160 | 0.8% | 0.2% | 0.2% |
| saturation | 47.5% | 29.7% | 22.8% |

Each column is the median across its own frames: 114 for KF2, the same six poses for the other two, computed with `tone_profile` so all three are the same statistic. The port's six are `kf1shader-weights/`, the capture the region table above is taken from, which is the build before the quad visibility filter. Scored against the KF2 target, the port is 68.5 and KF1's own frames are 61.4, so most of that distance is the two games differing rather than the port being wrong; 7 points of it is the port's own. The current build scores 69.3, its own median 57.7 and mean 65.2, so the filter moved this statistic by about a luma and a half and the numbers below are worth re-taking once the sheet question is settled.

Against KF1, which is the level being ported, the port is 11.4 luma hot on the mean and 10.5 on the median, and less saturated rather than more: 22.8% against the original's own 29.7%. Its p95 of 106.8 exceeds the 92.4 the original ever reaches, and it has fewer blacks than the original already has (0.6% under luma 24 against 1.8%). The aggregate hides a split worth more than the median:

| pose | p50 native | p50 port | mean native | mean port | sat native | sat port |
| --- | --- | --- | --- | --- | --- | --- |
| `spawn` | 30.1 | 55.5 | 34.0 | 57.5 | 30.4 | 29.5 |
| `road` | 65.2 | 58.8 | 70.2 | 64.3 | 34.7 | 16.1 |
| `exterior` | 41.4 | 59.2 | 48.0 | 65.5 | 24.5 | 19.5 |
| `interior` | 36.9 | 68.7 | 43.2 | 70.3 | 29.0 | 12.4 |
| `trader` | 56.4 | 54.8 | 57.2 | 56.7 | 51.9 | 26.1 |
| `lake` | 51.8 | 51.9 | 63.0 | 63.8 | 28.9 | 26.2 |

Three poses sit at parity or below (`lake` +0.1, `trader` -1.5, `road` -6.5) and three are 18 to 32 luma hot (`interior`, `spawn`, `exterior`). The hot three are the three the region table already indicts for a missing lightmass bake: the shadow pool under the wreck at `spawn`, the shadowing around the shed at `exterior`, and the unoccluded sun under the bunker roof at `interior`. The two poses that lose the most saturation are `road` (34.7 to 16.1) and `trader` (51.9 to 26.1), asphalt and dirt, which is where the bake's missing tint shows up worst. So the aggregate over the six is three poses being over-exposed and three being right, not the whole level being over-exposed.

That table is the reason "raise the brightness toward the KF2 Mountain Pass" cannot be taken at face value. KF2's footage is darker than the port in every low statistic and no brighter in the high ones: its p50 is 47.3 where the port sits at 57.1, and 13.5% of its world band is under luma 24 where the port has 0.6%. KF2's look is built from blacks and chroma, not from exposure, and KF1's own frames sit between the two on exposure while staying near the port on saturation. Lifting the port's exposure moves it away from both references, since the port is already above KF2's mean by 11 luma and above KF1's by 11.

The world fog color is RGB 67, 65, 62, luma 65.3, so a surface the fog has fully claimed cannot go below it, and a flat fog sheet is the first suspect for the port's missing blacks and its flat valley. Measured by color distance rather than a luma window, within eight of each of those three channels, that floor reaches 0.7 to 15.6% of the port's world band on the capture above (`interior` 15.6, `road` 13.1, `exterior` 10.0, `trader` 3.4, `lake` 2.6, `spawn` 0.7) against 0.0 to 2.5% in KF1's own frames, `road` the highest there, and a median of 0.9% across the 114 KF2 frames with a worst of 11.2%. Deleting those pixels changes the port's median by at most 3.9 luma and *raises* the `interior` one, from 68.7 to 75.4, because its fogged pixels are darker than its own mid-tone. On that capture the fog floor is therefore not what holds the level's mid-tone up, and the pixels that do sit on it are desaturated (8.6 to 20.2% mean saturation against 12.9 to 29.6% for the rest of the band), not the vivid ones.

The [quad visibility filter](#which-quads-the-terrain-is-allowed-to-draw) changed that verdict at one pose. On the current build's capture the same measure is 23.1% at `spawn`, up from 0.7%, and 18.4% at `road`, up from 13.1%, and deleting the floor now costs `spawn` 4.9 luma of median and `road` 4.8 rather than changing them by a fraction of one: there, the band's mid-tone is the sheet, not lit ground. See [Which quads the terrain is allowed to draw](#which-quads-the-terrain-is-allowed-to-draw) for what that sheet is and what is still open about it. Away from those two poses the fog's cost stays local and specific, the valley sheets that draw without their glow and the overshooting sky bands, and it has to be paid there; thinning the world fog would take the level's depth and leave the exposure of everything else exactly as it is.

```sh
uv run scripts/run.py kf1-light                 # read the bound key light
uv run scripts/run.py kf1-light 0.5 0.251 0.5   # write ambient, sun strength, shadowed sun fill
```

The verb writes onto the pack's own lit materials and refuses a value outside the range the shader declares, so a sweep needs no rebuild; `kf1_light_probe.cs` reports the material count it touched and the values that reached them.

### The lighting the level asks for

`scripts/kf1_lighting.py` reads the lighting actors out of the exported T3D and reports them in the units and axes the port renders in:

```sh
uv run scripts/kf1_lighting.py .tools/kf1/export/KF-MountainPass.t3d --table
uv run scripts/kf1_lighting.py .tools/kf1/export/KF-MountainPass.t3d --json .tools/kf1/lighting/lighting.json
```

| Actor | Setting | Value |
| --- | --- | --- |
| `LevelInfo0` | bloom | contrast 4.0, blur multiplier 0.75, ratio 0.30, minimum 0.30, maximum 0.40 |
| `LevelInfo0` | color correction | `bNoKFColorCorrection=True` |
| the eleven `ZoneInfo` | distance fog | RGB 67, 65, 62 from -77 m to 385 m, identical in every zone, `bDistanceFog=True` |
| the ten terrain `ZoneInfo` | ambient | brightness 2 of 255, vector 0.066961 |
| `ZoneInfo7`, the outdoor zone | ambient | none at all: no `AmbientBrightness`, no `AmbientVector` |
| `SkyZoneInfo1` | distance fog | RGB 121, 114, 83 from 0 to 77 m, ambient hue 30 saturation 200 |
| `Sunlight6` | key sun | hue 29, saturation 50, brightness 160 of 255, pitch -5304, yaw -6760, so direction (-0.527, -0.487, 0.696) |
| `Sunlight7`, `Sunlight8` | fill suns | hue 45, saturation 220, brightness 8 of 255 |
| `Light` actors | static lights | 353 of which 212 lit, largest reach 19.7 m |
| `Emitters_RoadHaze`, `RoadFogEmitters` | haze emitters | 14 each, `KFX.KFSmoke`, plus two ungrouped: 30 in all, opacity 0.01 to 0.3, cull distance 2000 or 3000 units |
| the eleven `ZoneInfo` | fog mode | neither `DistanceFogMode` nor `DistanceFogDensity` is declared for any zone, so the engine default applies, and the frames show fog: the linear band the port already models |
| the eight `ZoneEffect` volumes | post-process | `EFFECT_Forest1`, `EFFECT_WOODEN_SMALLROOM1` and six others from `ROEffects.u`, which umodel does not export. No `bFog`, `FogHeight`, `FogDistance`, `FogMultiplier` or `FogColor` name appears in the export tables of the 19 `.u` packages on the guest, so these are bloom volumes and not fog |
| `StaticMeshActor287` | sky dome | `HemispheresSM.BasicHEM.krasnyi_HEM` skinned `KF-MountainPass.GUP-MountainSky`, glow 32 of 255 |
| `StaticMeshActor3406/3407` | horizon haze rings | `Hedgehog_fogring2` skinned `GUP-MountainFogRing2`, glow 170 of 255 |
| `StaticMeshActor3216/3229` | horizon silhouette | `GUP-OuterTrees` and `GUP-OuterHill`, cull distance 6000 units |
| `StaticMeshActor2026/2027` | valley floor fog | two `Hedgehog_fogring2` sheets in `ZoneInfo7` at Unreal Z -1839, glow 150 of 255 |

Two of these explain the measured ground and sky differences. KF1 bakes its outdoor light: the zone the player stands in asks for no ambient light at all, and the `Sunlight` actors feed the lightmass bake rather than drawing in real time, so the port, which has no lightmap, is drawing the diffuse textures at full strength where the original draws them lit to about half. And outdoor surfaces carry at least 17% of the fog color at any distance, because `DistanceFogStart` is negative, rising to full fog by 385 m: that is the "early morning fog" of the level description, and it is what flattens the original's ground toward warm gray while the port keeps its full texture saturation.

The port applies the linear zone band as authored: `saturate((distance - start) / (end - start))` against `_Kf1FogRange` of -77 and 385 m and RGB 67, 65, 62. At `lake`, use the recorded native 2084×775 viewport and 73.74-degree vertical field of view. Over azimuth -38 to -12 degrees and elevation -2 to -1 degrees, the native veil averages RGB 98.00, 97.00, 91.85 with channel standard deviations of 0.00, 0.00, and 0.35. When the port's size gate left the lower ring out of the backdrop, the same rays averaged 173.70, 121.12, 88.83, with standard deviations of 40.30, 16.87, and 11.48. Earlier measurements used a different ray projection (see [Which quads the terrain is allowed to draw](#which-quads-the-terrain-is-allowed-to-draw)). Lower bands include terrain and the boardwalk, so their means cannot directly measure the veil's color or alpha.

With the exported terrain visibility applied, 70 of 70 sampled rays in the upper band miss the world-space rings and reach the port's sky dome. In the next band, -4.5 to -3 degrees, 61 of 70 rays intersect `StaticMeshActor2026` in front of the dome. This is a mesh intersection count; the transparent ring can still show the backdrop through its alpha ramp.

Repeated captures on the native Direct3D guest held the `lake` pose fixed. Setting all four rings' `AmbientGlow` to zero left the upper veil at the repeated baseline's RGB 98.00, 97.00, 91.85. Raising `ZoneInfo7`'s fog red channel from 67 to 150 also left the upper band unchanged; the deck's red mean rose from 57.00 to 82.12, and the -7.5 to -6 degree band's red mean rose from 76.98 to 113.80. Disabling that zone's distance fog again left the upper veil unchanged, while dropping the deck's RGB to 46.10, 30.30, 16.28. The upper veil is separate from the outdoor distance fog, and adding emission to the two world rings cannot account for it.

The native sky zone does affect the veil. Shrinking and hiding its five backdrop actors flattened the open sky and the upper veil to RGB 92, 86, 63. Shrinking and hiding only `StaticMeshActor3407` dropped the upper veil from RGB 98, 97, 92 to 4, 4, 3 while leaving the sampled deck and pier pixels identical. Hiding the dome removed the clouds but left that veil intact, and hiding the other ring did not change the band. Raising `SkyZoneInfo1`'s fog red channel from 121 to 230 moved the upper veil's red mean from 98 to 101, and the open-sky band's red mean from 122.97 to 184.93. Disabling that fog moved the upper veil to RGB 97, 95, 91: approximately twice the ring's texture at RGB 49, 48, 46.

The converter preserves each static mesh actor's authored `AmbientGlow` byte in `mesh.json`: 150 on each world ring, 170 on each sky-zone ring, and 32 on the dome. Material deduplication includes that byte, so differently lit actors can share a texture without sharing the same material settings. The pack builder normalizes it to `_Kf1AmbientGlow`; the shader does not yet use it in fragment shading. A material's independent `SelfIllumination` texture still reaches the shader as `_EmissionTex` behind `_HasEmission`.

The five sky-zone pieces and the two valley fog sheets are in `mesh.json`. UE2 draws the sky zone with the viewer at its own origin, Unreal (16894, -2048, -48), applying only the view rotation. The converter makes that origin relative to the camera for the dome and `StaticMeshActor3407`; the lower ring bypasses the [size gate](#the-horizon-veil-that-rode-on-the-camera). The `KF1 Surface` shader puts both pieces on the far plane with depth writes off so the world draws over them. The ring draws after the dome using its exported alpha ramp and the measured diffuse gain. The dome keeps its warm tint and sun band. Both use the authored sky-zone fog (RGB 121, 114, 83, 0 to 77 m). The two `ZoneInfo7` valley sheets stay at their world positions and use the authored world fog without the sun term.

With just the sky ring restored, the port's upper band was RGB 98.87, 96.33, 92.10, averaging 0.67 RGB units of absolute error per channel across 3,255 matched rays. The lower half of the veil stayed too dark where the world sheets blended over the backdrop. Native captures with each layer removed independently let us estimate the world sheet's foreground color before blending. In the lower two bands it was about RGB 95, 94, 90 with outdoor fog disabled and 97, 95, 91 with the authored fog. Raising the authored red byte from 67 to 150 raised the foreground red to about 150 without moving green or blue. The port approximates this with 4× linear diffuse on the fog sheets and 2.2× linear fog color on the world sheets. The original fog values and distance range still feed the same shader inputs; the ordinary surfaces use a gain of one.

With both layers calibrated, over the rays where removing the native ring changed the average channel by more than five RGB units, the four veil bands average 0.68, 0.59, 5.17, and 5.19 RGB units of error per channel, down from 36.60, 30.74, 23.27, and 26.66. In the two deeper bands, 171 of 2,002 and 117 of 1,290 native veil rays intersect the port's `GUP-ViewpointPlatform` (`StaticMeshActor2421`). Excluding the platform intersections gives 0.53 and 0.38 RGB units of error in those bands. The deck and pier samples change by 0.47 and 0.49 RGB units on average between port captures. Across the six poses, the `lake` middle-band luma ratio moves from 1.12 to 1.07 and the `exterior` middle band from 1.13 to 1.09; the broader `lake` lower band moves from 1.05 to 1.16 as the backdrop brightens between foreground surfaces.

#### What the port reproduces, setting by setting

`scripts/kf1_lighting.py` reads the table above out of the T3D and writes `.tools/kf1/lighting.json`; `task kf1:pack` runs it and `Kf1MountainPassPack.BindLighting` binds the result onto the KF1 shader only.

Nothing in that path reaches another map: the shader, the materials and their uniforms all live inside the `kf1` AssetBundle, the level that does not declare the pack never loads it, and no mod code touches `RenderSettings.fog`, `fogColor` or `skybox`. Confirm it in the running game with `uv run scripts/run.py shader-report` on a stock level, which lists no `MegabonkLevels/KF1 Surface` material among the scene's shaders.

Whether the pack's own shader is what the GPU actually runs is a separate question, and `ShaderRemap` nearly answered it wrong. The mod rewrites a pack material's shader to the game's toon surface unless the authoring name is one it leaves alone, and `MegabonkLevels/KF1 Surface` was not on that list, so every KF1 material reached the frame as `MK/Toon/Built-in/Standard/Simple + Outline` with its `_Kf1*` uniforms dropped. The bound fog, sun and ambient were therefore inert, and the ratios in the table below were measured on the toon path: what moved them was `RecalculateNormals` and the keyed-alpha import, not the lighting. `ShaderRemap.PackShaderNames` now names both pack shaders, which `KeepsKf1SurfaceShader` pins. The check on a running level is `uv run scripts/run.py material-dump MountainPass`: its `shaders` map has to read `"MegabonkLevels/KF1 Surface": 219`, and it reads `"MK/Toon/..."` the moment a shader is missing from the leave-alone list.

Lighting the surfaces for real changes the look of the level, because the toon shader's wrapped diffuse and light cel are gone and the port's Lambert term is the only shading left. The constants below were fitted on toon-rendered frames. Re-shot under the KF1 shader on the current build (see "Which reference frame to compare brightness against"), the twelve non-sky regions sit at a geometric mean of 1.20 against the original and the eight of them without a named absence at 1.04, so the constants are not wrong by a scale factor: the four regions that pull the mean up, 1.45 to 1.91, are ground the original's lightmass bake holds down, including a shadow pool at luma 27 to 30 under the wreck that the port has no way to draw. Turning the ambient floor or the sun down to pull those in would take the eight matching rows with them, which is why they stand and the missing bake is what the exposure is waiting on. The numbers in the sun and fill rows that quote the 0.63 to 0.97 and full-strength comparisons are from the toon frames.

| Setting | Original | Port | Evidence or limitation |
| --- | --- | --- | --- |
| World distance fog | RGB 67, 65, 62 from -77 m to 385 m, every zone | `_Kf1FogColor` / `_Kf1FogRange` per material, with its own distance term from `_WorldSpaceCameraPos` | `RenderSettings.fog`, `fogColor` and `renderSettings.fog` are never written, so no other map or the HUD is affected. On the terrain's summed layers the fog color is scaled by the layer's vertex weight (see "Why the ground washed toward the fog color") |
| Sky-zone fog | RGB 121, 114, 83 from 0 to 77 m | the same single term as the world fog, fed the sky-zone band on `sky` materials | sky pieces sit at the camera, so the distance term is their distance from the viewer, as in the original; a world surface standing in the sky zone does not exist |
| Key sun | `Sunlight6` hue 29, saturation 50, brightness 160 of 255, pitch -5304, yaw -6760 | Lambert term `max(dot(n, -beam), 0)` times `_Kf1SunColor` scaled by `SUN_SCALE`, on OPAQUE, MASK and the terrain's ADD layers | unoccluded: the export has no lightmap and the port casts no shadow, so surfaces the bake kept dark still take the sun. The scale is 0.40 rather than the raw 160/255: at full strength the lit faces of `road` and `trader` blow past the original, because the bake also *removed* light where a sun was blocked |
| Sun on back faces | UE2 lightmaps leave them lit by bounced light, which the port has no source for | **Approximated.** A surface turned away from the sun keeps `SUN_FILL = 0.5` of the sun term | two-sided cards such as the pine branches otherwise sit at the ambient floor and read as black silhouettes. With the fill at 0 the `interior`, `trader` and `exterior` middle regions measured 0.63, 0.66 and 0.72; at 0.5 they reach 0.97, 1.03 and 0.96 |
| Fill suns | `Sunlight4`, `Sunlight5`, brightness 8 of 255 | not applied | 8/255 is one quantum of an 8-bit tint, below what the vertex path can carry; measured effect is nil |
| Ambient | terrain zones brightness 2 of 255 with vector 0.066961; the outdoor zone asks for none | `_Kf1Ambient` floor of 0.50 | the T3D numbers are the lightmass floor, not a real ambient: the outdoor zone has no ambient term at all, yet its floor reads 0.13 luma, which is the sun and the baked tint. The floor is fitted to all 18 regions rather than read from the level, and it is the one constant here that is not in the T3D |
| Static lights | 353 `Light`, 212 of them lit, largest reach 19.7 m | not applied | they feed the bake; with no lightmap the port has no channel for a per-light term, and 212 real-time lights is not a budget Megabonk can spend |
| Bloom and color grading | `LevelInfo0` contrast 4.0, blur 0.75, ratio 0.30; `bNoKFColorCorrection=True` | not applied | a KF1-only post pass does not exist, and the game's own volumes would grade every other map |
| Road haze | 28 emitter sheets at opacity 0.1 and 0.05 | not applied | the `DecoLayers` foliage is now scattered (see [Decoration layers](#decoration-layers)); the haze sheets are still absent |
| Sky dome and horizon | five sky-zone meshes | the dome and lower haze ring draw camera-relative on the far plane. The dome uses `_Kf1SkyTint` and the sun glow term; the ring uses its own diffuse gain and alpha ramp | the dome tint is fitted to the upper region of the six poses, and the glow's shape and band to the shared sky of the four open poses; see [The sun warmth on the dome](#the-sun-warmth-on-the-dome). The lower ring is the small backdrop confirmed by the native actor toggles |

The Wine frames under `replay-final/shots/` were shot with the console panel visible in two of the six poses; the native guest frames under `guest-native/png/` are the HUD-hidden native renders the numbers above use.

The native frames are 2560x1440, where the Wine capture is 1280x800. UE2 scales horizontal FOV with aspect at a fixed vertical FOV, so an 820-wide composite that crops the 16:10 Wine frame to 16:9 is only approximately the same framing; for a strict comparison shoot both at the same resolution.

- `spawn` agrees on the wreck: the tail boom, the fuselage and the rotor blade lying on the ground all sit where the original has them, and so do the `JCT1993` marking and the roundel, the cable running across the top of frame, and the treeline. The fuselage is now textured, holes and all. What is absent is the fire and the black smoke plume the original burns behind the cab, and the lighting: the wreck reads mottled olive where the original keeps it near silhouette, and the apron carries grass blades but at 1.91 times the original's ground luma, because the bake's shadow pool is not there (see [Which reference frame to compare brightness against](#which-reference-frame-to-compare-brightness-against)).
- `road` agrees on the netted rock face, the timber lean-to with its roof beams, the guardrail with its reflectors, the lane lines and the red lorry. **The stacked drainage-pipe rack is still not there**: the original stacks four pipes against the rock face in the left third of frame under the beams, and the port puts a plank-faced concrete wall in that space. Two brown keyed-vegetation cards stand in the middle of the frame as opaque panels with hard silhouettes rather than as leaves, and the asphalt is cool gray where the original's is warm and hazed.
- `exterior` agrees on the shed's roof, ridge and overhang, on the bare tree behind it, on the firs, and on the height of the guardrail passing behind the walls. The shed's walls are now corrugated and plaster rather than flat gray, though the original's are boarded. The ground around it is gravel-gray where the original's is warm dirt, at 1.51 times its luma. Slivers of red geometry still float in the sky above the ridge, and dark jagged cards sit at the right edge.
- `interior` agrees on the corridor axis, the pipe run, the timber ceiling and its hanging lamps with their light cones, the caged window panels along the right wall, the wall ribs, the crate and barrel stack on the right, and the chest prop on the left. The walls and floor are textured concrete with oil staining, not flat plaster. Two things separate it: the corridor is open at the far end, where the original's continues dark, so trees and sky show through at the end of the run; and every surface is lit flat at 1.45 to 1.50 times the original, warm brown falling to shadow there, gray and evenly bright here, because the sun is unoccluded under the roof and the bake's tint is not in the export.
- `trader` agrees on the cabin with its lit doorway on the left, the `Edith Trail` sign on its post, the boulder face, and the two logs lying on the ground. The ground is the port's neutral gray where the original's is warm orange-brown dirt, its saturation 26.1 against the original's 51.9 in this capture. The [fir card cutout fix](#why-keyed-sheets-drew-black) clears the solid black card at the lower left.
- `lake` agrees on the deck's width, the post-and-rail balustrade on both sides, the trash can, the lamp post and the raised viewpoint building, and the deck planking is textured wood rather than flat white. The pale veil over the valley floor is still missing. The steep bare wall the port used to present on those rays, with a hard strip of grass along its lip, was terrain the export does not mark: see [Which quads the terrain is allowed to draw](#which-quads-the-terrain-is-allowed-to-draw). The port's sunset is far more saturated than the original's muted sky, 217, 145, 111 against 98, 96, 91 at +1 to 0 degrees, and the red geometry streaks remain in the sky at the right.

#### The sun warmth on the dome

The original's sky is warm on one side only. At `exterior` and `lake` the horizon on the sun's side lifts to saturated orange while the zenith and the side away from the sun stay neutral gray, so a flat tint cannot reproduce it and the warmth has to arrive as a term in the shader. Three candidates were measured against the six poses before one was kept.

| Candidate | Verdict |
| --- | --- |
| the sky zone's own distance fog, RGB 121, 114, 83 from 0 to 77 m | rejected. It is already bound on the sky pieces and it does what the original does not: the dome sits at one distance from the viewer, so the term is uniform and warms the side away from the sun as much as the side facing it, where the original's sky sits near r-g 0. Its color caps the dome near r-g +7, and the original's peak band reaches +39 |
| an HDR sun glow baked into the dome skin | rejected. The warmth is not in `GUP-MountainSky.tga`: its sky rows peak at r-g +4 and 0.009% of them pass a warm threshold, so the skin has nothing to sharpen and a term would have to invent the warmth anyway |
| a sun-direction term from `Sunlight6` | kept, using the beam's bearing rather than the beam |

The measurement that fixed the shape was back-projecting the warmest 2% of each native's sky pixels into a world direction. The four open-sky poses put them at azimuth -35 to -63, which brackets the beam's -52.9, and at elevation +5 to +7, while the beam itself sits at +29.1: the original paints its warmth low, in the sun's bearing, not along the beam. The two indoor poses scatter to azimuths 90 degrees or more away, which is why they are excluded from the fit rather than fitted.

So the term keeps the key light's bearing flattened to the horizon and weights each sky pixel by a Gaussian in how near the horizon it is, opened up by how far the ray faces that bearing:

```hlsl
float3 ray = normalize(i.worldPos - _WorldSpaceCameraPos);
float planar = sqrt(max(dot(ray.xz, ray.xz), 1e-6));
half facing = saturate(dot(ray.xz / planar, _Kf1SunGlowDirection.xz));
float reach = (abs(ray.y) - _Kf1SunGlowBand.x) / max(_Kf1SunGlowBand.y, 1e-2);
half band = exp(-0.5 * min(reach * reach, 40.0));
half glow = band * pow((float)facing, _Kf1SunGlowShape.x) * _Kf1SunGlowShape.y;
result.rgb *= 1 + glow * (_Kf1SunGlow.rgb - 1);
```

The multiply is in linear light: regressing the native's lift against the term's weight per pixel fits with slope 1.69 to 1.78 and r-squared 0.95 to 0.98 in linear channels, against 0.72 to 0.88 for the same term applied to sRGB values. `SUN_GLOW_WARM`, `SUN_GLOW_SHAPE` (azimuth power, amplitude) and `SUN_GLOW_BAND` (center, width in sine of elevation) in `scripts/kf1_lighting.py` are the fitted constants, and the direction is the key light's own azimuth, so the glow cannot drift away from the sun that lights the ground. The color is the median linear ratio of native to dome over the cells nearest the beam, which is what makes it red-dominant; pooling whole-wedge means instead washes it toward blue. An earlier design with a narrow `facing^64` core on top of a broad lobe fitted to weight 0 and was dropped.

Only the sky both games show is scored. The port's own silhouette comes from a capture with the dome tinted red and everything else not, and the native's from its followed horizon per azimuth; the shared sky is the lower of the two, and only pixels inside both are measured. That matters because the frames' camera verticals differ: the port renders 85 degrees vertical and the original 73.74, which is `DesiredFOV=85.000000` on the 4:3 reference aspect with `bUseTrueWideScreenFOV=True` making the 85 the wide-screen horizontal field (see [Which reference frame to compare brightness against](#which-reference-frame-to-compare-brightness-against)). Neither field is what limits the scored sky: at the level poses the original sees up to +36.9 degrees, so the fitted cells reach well inside both frames. What caps them is the native's followed horizon and the luma floor. A luma floor of 10 drops the wedges UE2 never drew, and `interior` and `trader` are guards rather than targets: their warm pixels are lit geometry, the dome paints 0.0% and 0.7% of their frames, and the term adds nothing to the rest. The cells stop at 19 degrees of elevation because an earlier reading of the original's field said it could not see past 18.8; TODO: widen the cell range to the followed horizon and re-fit, since the warmth may extend higher than the band now scored.

| pose | dome | whole-shared-sky r-g, port -> glow (native) |
| --- | --- | --- |
| `spawn` | 35.4% | +0.8 -> +1.1 (+3.5) |
| `road` | 34.6% | +3.1 -> +9.6 (+5.4) |
| `exterior` | 46.5% | +2.8 -> +13.5 (+6.1) |
| `lake` | 47.6% | +2.5 -> +16.2 (+6.6) |

Fitting is per cell, not on any whole-frame mean: azimuth wedges of 20 degrees around the bearing crossed with elevation bands of 0-4, 4-8, 8-12 and 12-19 degrees, scored where both sides show sky. Twenty-four cells survive, weighted by `count**0.5 * (0.5 + 0.5*agreement)`, the worst cell 6.9 rg-points and the mean about 2. A stricter rule that dropped cells disagreeing with their own median by more than 8 rg-points was tried and is wrong as a deletion rule: it deletes the sun's own halo, which is genuine sky, and in doing so inverted the fitted color to blue, so agreement is now reported and weighted rather than used to discard. Whole-patch mean matching is the wrong objective for the same reason, and a mask built from frame smoothness measures the wrong region for a term that lives at the horizon.

The whole-shared-sky mean is context, not the objective, and at the three poses with a real glow it now sits above the original rather than under it. That is one band's fault rather than the term's, and it is the last open number below.

Two checks that the shipped build is what was fitted. A diagnostic build that draws the term's own channels instead of the sky puts the rendered weight within 0.02 of the predictor in the shader's own coordinates at every bin of elevation and facing, which also says the constants on the material are the ones the builder wrote, and rules out the cheapest bug available here: the dome is camera-relative, so two pieces painting one pixel would show at every pose and at every bin, not in two cells. On screen, over the thirteen cells near the beam the mean gap to the original fell from 10.1 rg-points with no term to 6.8. Two of those cells end up past the original, in the band directly above the peak: at `exterior` the 8 to 12 degree band measures +40.7 where the term predicts +18.7 and the original sits at +15.0, and at `lake` +49.6 against a predicted +20.9 and an original +16.0. Both cells are also far brighter than the original, luma 32 against 15 at `exterior`, and the excess r-g tracks that excess brightness, which is what a bloom pass adding a copy of a saturated core looks like. It is not the term: the term is what was fitted, the predictor says +18.7 there, and of the nine other near-beam cells the frame and the model agree to a mean of 1.5 rg-points with a worst of 5.0, so the excess belongs to the core's surroundings rather than to the band as a whole. The alternative reading is that the original's horizon sits higher in those wedges than the followed line, putting dark warm rock into the band the port fills with sky. TODO: re-measure once the valley-floor fog has settled the horizon line, before touching the glow's amplitude again. Holding a pose out of the fit leaves amplitudes of 2.40 to 2.95 against the fitted 2.61, and only the two peak cells clip, 1.6% of pixels at `exterior` and 8.6% at `lake`.

### Outstanding differences by view under the KF1 shader

These are historical captures from `kf1shader-quadvis/`, when the [quad visibility filter](#which-quads-the-terrain-is-allowed-to-draw) still read the bitmap at the wrong stride. Ground and haze measurements from this capture do not describe the corrected mesh. `uv run scripts/kf1_lighting.py --compare .tools/kf1/oracle --port .tools/kf1/lighting/kf1shader-quadvis --out .tools/kf1/lighting/measurements-quadvis.json` reproduces the rows.

| pose | what still differs | deg bands |
| --- | --- | --- |
| `spawn` | the wreck is lit and carries its marking and roundel, and the apron shows dirt, grass blades and gravel rather than a gray wash, but the fire and smoke are absent, and the ground now painting at its own coverage reads 1.96x the original where the original's bake holds a shadow pool there. That ratio is not progress over the table's 2.13: 54.2% of the band is now the flat zone fog color, up from 0.5%, because the quad filter removes the apron's near quads and what lies behind them has no texture at all | middle 1.48, lower 1.96 |
| `road` | rock face and sky luma match and the asphalt reads a little neutral where the original is warm; the sun-side horizon glow is there and runs about 4 rg-points warmer than the original's over the shared sky | middle 0.94, lower 0.96 |
| `exterior` | the shed, bare tree and firs match in shape; the horizon glow is there, its peak band still about 8 rg-points cool while the band directly above it runs 25 over, and red streak geometry still floats in the sky at the left | middle 1.12, lower 1.60 |
| `interior` | walls and floor are textured but read as evenly lit gray concrete where the original is warm brown falling to shadow, because the sun is unoccluded under the roof and the bake's tint is not in the export | middle 1.67, lower 1.46 |
| `trader` | the ground's structure is close to the original's dirt and gravel and both bands sit at parity, but its color is not: saturation 26.1 against the original's 51.9, the port's neutral gray against warm orange-brown | middle 0.91, lower 1.03 |
| `lake` | the haze band under the dome matches, and so does the sun-side peak band within 2 rg-points, but the band directly above it runs 34 over. The lower band sits at parity because it averages the valley's fog sheet with the ground either side of it; the sheet alone over the left wedge is far brighter than the original's veil, 163, 116, 86 against 98, 97, 92 (see [Which quads the terrain is allowed to draw](#which-quads-the-terrain-is-allowed-to-draw)) | middle 1.12, lower 1.03 |

The `deg bands` column is the port/native luma ratio over the same shared elevation thirds as the table in [Which reference frame to compare brightness against](#which-reference-frame-to-compare-brightness-against), so `lower` at `spawn` is -36.9 to -12.3 degrees and `middle` is -12.3 to +12.3, all of them inside the `+/-50.2` degree azimuth window.

The sky bands come from the sky dome, re-shot in `kf1shader-weights/` with editor mode off. Over the shared elevation band the port/native luma is `spawn` 1.26, `road` 1.07, `exterior` 1.12, `interior` 1.23, `trader` 0.93 and `lake` 1.10. The set in the table above re-measures the same six bands as 1.26, 1.07, 1.12, 1.22, 0.93 and 1.10, which is what a filter that only touches terrain should do to the dome. The same poses on the capture from before the terrain weight fix measured 1.26, 1.11, 1.12, 1.10, 0.97 and 1.10. Four of them are the same to two decimals (`spawn`, `exterior`, `trader`, `lake`), which is what bands the terrain fix cannot reach should do; the other two moved (`road` -0.04, `interior` +0.13) and neither is a pure sky band, since each band also carries the bunker ceiling, the cabin roof and the wreck. The cyan era, before the dome at all, measured 1.14, 0.99, 0.90, 1.10, 0.93 and 0.88. The mean color moved from cyan (0.05, 0.48, 0.61 at `lake`) to (0.49, 0.47, 0.35) against the original's (0.45, 0.42, 0.35). `spawn` stays high because the original's smoke plume darkens that band and the port has none, and `interior`'s upper band is the building, not sky. Its jump between the two captures, with no lighting change and 12.8% of that pose's pixels differing, has no mechanism in the weights contract that reaches a bunker ceiling, so it stands unattributed. Under the ridge the haze band matches: at `lake` the shared band from 0 to +10.4 degrees of elevation averages RGB 117, 97, 73 against the original's 96, 88, 75, where it had sat at 68, 64, 48 while four small sky-zone props rode on the camera and at 86, 83, 65 before the sun glow. That overshoot is the 8 to 12 degree band above the peak, in elevation rather than a second fault. See [The horizon veil that rode on the camera](#the-horizon-veil-that-rode-on-the-camera).

Everything in these rows is now re-measured with the [quad visibility filter](#which-quads-the-terrain-is-allowed-to-draw) in place. The `lake` valley veil is the row that moved: the same 81 rays over the left wedge read RGB 163, 116, 86 against the original's 98, 97, 92, where the same build measured 61, 59, 44 while the port was drawing the wall there. Figures for that wedge quoted in [The lighting the level asks for](#the-lighting-the-level-asks-for) and [The horizon veil that rode on the camera](#the-horizon-veil-that-rode-on-the-camera) predate the filter, and the sheet behind the wall is now too bright rather than too dark.

### The cyan horizon band

Every pose carried some cyan at the horizon, brightest at `lake` and `exterior`. Four facts, each from a controlled experiment on the six poses:

- It is `WorldEdgeTop`, one of the two stock arena skirt meshes the game builds around the vanilla map (`m_TerrainForestEdge`, shader `Toon/Lit Tri Planar Normal`, renderer bounds 1205 x 178 x 1241 m centered at (10, 29, 40)). The other is `WorldEdgeBot` at Y -60. Hiding only `WorldEdgeTop` is what takes the band to zero.
- The game's own built-in fog is what makes it cyan. `RenderSettings.fog` is exponential-squared at density 0.007 with color RGB 0, 123, 157; a sampled band pixel is RGB 3, 121, 154. The skirt sits far enough out to saturate, so it renders as a flat sheet of the fog color. KF1 pack geometry is unaffected because `Kf1Surface.shader` does its own zone fog from `lighting.json` (RGB 67, 65, 62) and ignores `RenderSettings.fogColor`.
- The stock sea planes are not involved. `Water` at Y -129 (on the `WarningNew` material) and the four flat quads at Y 6, `Water (1)`, the two `Underwater` and `FloorIsLava` (on `Lava` and `WaterForest`), were all disabled at generation-complete and the six poses re-shot: the frames were unchanged and the cyan share moved by less than 0.01%, so hiding them is a no-op at these poses.
- The camera background is not involved either. The main camera's `clearFlags` is `Skybox`, so its `backgroundColor` RGBA(0.192, 0.302, 0.475) never reaches the screen; forcing a solid magenta clear, and nulling `RenderSettings.skybox` (`Skybox_Forest1`), left the band untouched. Earlier notes here attributed the sky's color to the camera background; that was wrong, and both experiments are what showed it.

The fix is a pack-scoped manifest rule, so a stock map is untouched by construction. `unity/pack-authoring/packs/kf1/manifest.json` sets `"hideStockHorizon": true`; `PackManifest` parses it (`stock_horizon.cs` holds the name match and the roll-up across a level's referenced packs) and `LiveEditPatch.ApplyStockHorizon` switches those renderers off at generation-complete, restoring their prior state on the next generation. Matching is by object name, case-insensitive, with a clone suffix reduced to its base name (`WorldEdgeTop (1)` matches); only `WorldEdgeTop` and `WorldEdgeBot` qualify, so `MapEdge`, `DesertStormFx` and a KF1 mesh named `WorldEdgeTopWall` do not. Disabling the renderer rather than the `GameObject` keeps the skirt's colliders, which the stock arena boundary relies on.

Measured with the cyan classifier (`g > 90 and b > 90 and g - r > 45 and b - r > 45`, sampled at stride 2) over the six poses with editor mode off, re-shot in `kf1shader-no-horizon/` under `.tools/kf1/lighting/`, the share of cyan pixels goes `lake` 7.81% to 0.00%, `exterior` 6.63% to 0.00%, `road` 5.24% to 0.00%, `interior` 2.17% to 0.00%, `spawn` 0.58% to 0.00%, `trader` 0.40% to 0.00%. At `lake` the ray that sample sat on, 15.7 degrees of elevation, goes from RGB 2, 122, 155 to 121, 120, 91, the dome's haze. The matched bands say the sheet was carrying brightness rather than hue: hiding it leaves every shared band where it was at the four poses that do not look at it (`spawn` upper 1.25 before and after, `trader` lower 0.90), while the two that do fall further from the original in the band the sheet occupied, `lake` middle 0.84 to 0.76 and `road` middle 0.89 to 0.83. The flat cyan was lifting the near-horizon luma toward the original's haze while getting its color wrong, and it sat in the middle elevation band, not the upper one: reading it as an upper-third effect is a frame-fraction artifact. Upper-band ratios do not move at all, 1.07 to 1.09 at `lake`. The six-pose fit still needs no refit. A stock `levels/example-forest.mblevel.json` run in the same session keeps both skirt renderers enabled and paints 15.88% cyan, which is the vanilla look. What the hide leaves behind is not the original's haze: under the dome the horizon read as a dark olive band, and that gap is [The horizon veil that rode on the camera](#the-horizon-veil-that-rode-on-the-camera). The green wall at the left edge of `lake` is stock content: the port's own coverage on that side matches the original.

### The horizon veil that rode on the camera

After the stock skirt went away, the port's horizon band at `lake` still measured RGB 50, 45, 30 at eye level against the original's 96 to 100, and it did not move when the camera was lifted 56 m, which rules out anything fixed in the world: the veil was pinned to the eye. `Kf1Surface.shader` draws every node flagged `sky` at `_WorldSpaceCameraPos`, and the level puts more than the dome in the sky zone.

Five actors sit in `SkyZoneInfo1`: the dome `StaticMeshActor287` (`HemispheresSM.BasicHEM.krasnyi_HEM`, 59 m across) and four props of 2 to 4 m, two `Hedgehog_fogring2` haze rings and one each of `GUP-OuterTrees` and `GUP-OuterHill`, all of them parked beside the sky zone origin at `DrawScale3D` 0.005 to 0.05. Every node in that zone was flagged `sky`, so the four props drew as backdrops centered on the camera, meters from the eye. `GUP-MountainFogRing2.tga` is a flat `RGB 49, 48, 46` sheet whose alpha reaches 255 below its top quarter, and the two `GUP-OuterHill` / `OuterTrees` copies carry the same geometry the level uses for the horizon at full size. Four such sheets around the eye is a dark veil over the lower sky, and it is why the band was invariant with camera height.

The first correction gated the flag on size. `SKY_BACKDROP_RADIUS` (10 m) is measured by `mesh_radius` from the scaled vertices because the bounds umodel writes are unreliable: the dome's accessor claims a 10 m box around geometry that spans 172 m. That build left all four small pieces at their authored world positions and kept the dome riding on the camera. Later [native actor toggles](#the-lighting-the-level-asks-for) isolated the lower ring and established its shading, so `StaticMeshActor3407` now bypasses the size gate.

Measured at `lake` with the six poses re-shot in `kf1shader-sky-pebbles/`: over the haze band the original can see, elevation 0 to +10.4 degrees inside the shared azimuth window, the port goes `RGB 68, 64, 48` to `86, 83, 65` against the original's `96, 88, 75`, and the band just below it, -6.3 to +4.2 degrees, goes from luma 48.9 to 63.0 against the original's 76.3. Across all 18 matched bands the total absolute luma error falls 0.829 to 0.769. Three middle bands move materially: `lake` 0.074 to 0.039, `road` 0.047 to 0.026 and `exterior` 0.020 to exact parity, where the frame-fraction sample had read that band as moving the other way because the veil it removed had been compensating for it. `interior` and `spawn` do not move, 0.113 to 0.115 and 0.054 to 0.056, because neither pose is looking at the veil. Cyan stayed at 0.00% in every pose.

Three other explanations were measured and excluded on the way: height fog does not exist in this map (no `FogHeight` keys in the T3D); the port's zone fog already equals `ZoneInfo7` (`DistanceFogColor=(B=62,G=65,R=67)`, start -2000 and end 10000 units, so -77 to 385 m); and the dome's vertical mapping is right, which a pitch sweep at `lake` showed by matching the port's color against the dome texture's rows at each elevation, agreeing above +7 degrees where both are pure sky. `OuterHill` and `OuterTrees` are not the missing range either: the port's range sits where the original puts it, and their sky-zone copies were the 3 m pebbles above.

## Contents of the map

By export class in the package: 1,810 `StaticMeshActor` (and 1,811 `StaticMeshInstance`), 992 BSP `Model` with 992 `Polys`, 256 `TerrainSector`, 462 `Brush`, 70 local `StaticMesh`, 353 `Light`, 12 `PlayerStart`, 157 `ZombieVolume`, 198 `BlockingVolume`, 14 `KFRandomItemSpawn`, 14 `KFAmmoPickup`, 4 `ShopVolume`, 830 `PathNode`, 6,640 `ReachSpec`.

## Exporting the level with UCC

`UCC.exe` splits its own executable path at spaces, so running it from `Program Files (x86)` fails with misleading errors such as `Failed to find object 'Class Any.batchexport'`. Run it through a junction without spaces (`mklink /J C:\KF "<Steam>\steamapps\common\KillingFloor"`):

```sh
cd C:\KF\System
UCC.exe batchexport KF-MountainPass.rom Level t3d <output dir>
```

This writes `myLevel.t3d` (7.2 MB, 138,564 lines, sha256 `87acc038e2e67c6176ea2396b7ffa20ce4bc91f6f27bd99a6546013380c5b02c`); the converter expects it renamed to `.tools/kf1/export/KF-MountainPass.t3d` beside `Terrain_Main.bmp`, and the umodel output under `.tools/kf1/out/`. The file holds every actor and its properties: 1,810 `StaticMeshActor` (`StaticMesh`, `Location`, `Rotation`, `DrawScale3D`, `Skins`), 462 `Brush` actors holding 5,804 polygons, 12 `PlayerStart`, 157 `ZombieVolume`, 198 `BlockingVolume`, 14 `KFRandomItemSpawn`, 14 `KFAmmoPickup`, 4 `ShopVolume`, 24 `Teleporter` and one `TerrainInfo` whose heightmap is `Texture'KF-MountainPass.Terrain_Main'` with its layer textures. The level title is `KF-MountainPass_Day`.

The terrain heightmap is not exported by umodel (it skips the 16-bit format) but UCC writes it: `UCC.exe batchexport KF-MountainPass.rom Texture bmp <dir>` produces `Terrain_Main.bmp`, a 256 by 256, 16 bits per pixel, uncompressed BMP that holds the raw 16-bit height words (values 13,148 to 39,055, flat ground at 32,768; the bottom row comes first). UCC crashes with a general protection fault on a later texture in the same batch, after `Terrain_Main` has been written. The `TerrainInfo` actor has no `Location` and a `DrawScale3D` of 8; the T3D omits the base `TerrainScale`, so the scale was fitted against 917 path node actors, which rest on the ground: the grid is centered on the origin with 64 world units per sample in X and Y, and height is `(value - 32768) / 256 * 64` world units (trimmed regression slope 0.2493 against 0.25 expected, residual standard deviation 4.7 units over 609 nodes, which float about 46 units above the ground).

## Exporting meshes and textures with umodel

The prebuilt Linux release is a 32-bit binary that needs `libpng12` and glibc 2.27, so build umodel from the UEViewer source instead: in an `ubuntu:24.04` container install `git`, `build-essential`, `libsdl2-dev`, `libpng-dev` and `zlib1g-dev`, clone `https://github.com/gildor2/UEViewer.git`, and run `./build.sh`. Run the result in a container with `libsdl2-2.0-0` and `libpng16-16`.

umodel does not recognize the `.rom` extension, so link the map under a `.upk` name in a scratch folder next to the other packages. Copy `StaticMeshes/*.usx` and the `.utx` files named by the T3D skins from the game folder, then run `umodel -path=<scratch> -export -gltf -out=<dir> <package>` once per package. The level places 157 distinct static meshes: 561 placements from the map's own package, and the rest from `VegetationSM`, `KillingFloorStatics`, `KillingFloorLabStatics`, `KillingFloorManorStatics`, `DetailSM`, `Foundry_SM`, `IndustrySM2`, `OfficeStatics`, `PatchStatics`, `HedgehogSM`, `HemispheresSM`, `IndustrySM`, `22Patch` and `LevelSpecificSM`. Exporting those packages and their textures wrote 573 MB of glTF meshes and TGA textures under `<out>/<package>/StaticMesh/<name>.gltf` and `<out>/<package>/Texture/<name>.tga`, and every `StaticMesh='Package.Group.Name'` reference in the T3D resolves to one of those files (0 missing of 157). The map package itself yields its 70 local static meshes, 46 textures and 13 materials. umodel does not export BSP, terrain or actor placements.

### Static mesh material sources

Stock glTF exports keep only the section material's short name and print `dummy_material_N` for a null pointer. That can happen when an imported package was missing during export. For the slot audit, build UEViewer at `a0bfb46` with [`scripts/kf1_umodel_material_sources.patch`](../scripts/kf1_umodel_material_sources.patch) (`git apply --ignore-space-change <patch>` before `./build.sh`). Make all of the KF1 install's `StaticMeshes`, `Textures`, and `System` packages visible to umodel, including `Engine.u`. Export the mesh packages and the packages referenced by actor `Skins` with `umodel -path=<scratch> -export -groups -gltf -out=<out> <package>`. Whole-package export includes loaded material dependencies. Keep the export log: diagnose unresolved material imports before treating a `null` as an authored empty slot.

The patched exporter writes `materials[].extras.ue2Material` as `Package.Group.Object` (or `null`) and `DiffuseSource` in material descriptors alongside umodel's existing short `Diffuse` field. The converter uses the primitive's original section index, applies that actor's `Skins` override first, then follows the selected material's diffuse source. Group-folder files take precedence over older class-folder exports. `prepare` prints the counts and writes `.tools/kf1/static_material_slots.json`, with one row per mesh, slot and effective source, including the number of primitives using it and the selected texture path. `legacy-fallback` means a stock export supplied too little information to identify the material; `unresolved` means the source is known but no diffuse texture could be selected. The report and original exports stay local.

The full export resolves 305 of the 308 fallback primitives: 2,193 of 2,196 static primitives now have a texture. The boardwalk (`GUP-ViewpointPlatform`, section 0) uses `KillingFloorManorTextures.Statics.house_ledge_wood`. The helicopter (`22Patch.ChopperBroken`) takes the two actor skins `kf_generic_t.MerlinHC3DestroyedExteriorDiffuse` and `kf_generic_t.MerlinHC3InteriorDiffuse`. The roadside drainage pipes use `KillingFloorManorTextures.Statics.Sheet_Metal`, the trader's `woodlogpile` uses `LevelSpecificSMT.Outdoor_Items.woodlogpile`, and `OfficeStatics.Detritus` uses `KillingFloorOfficeTextures.Statics.Detritus`.

All 41 `Ground_Leaves` placements use `KillingFloorTextures.Statics.Leaves`; `KillingFloorManorTextures` contains another `Leaves` object. All 45 `Grunge_Plane` instances assigned `Foundry_T.Grunge.Grunge_2_SHDR` or `Grunge_3_SHDR` now bind those shaders' respective `Grunge_Decal_2` and `Grunge_Decal_3` diffuse textures. Their authored `OB_Modulate` and disabled depth write are separate surface behavior; the current pack binds the image without reproducing the modulation. For the three remaining primitives, `LondonCabASE` section 1 is an authored `None` with zero faces (confirmed by `umodel -dump`); two `LabTubLight2` placements override slot 0 with `KillingFloorLabTextures.Statics.LightFlicker`, an Unreal `MaterialSequence` class umodel cannot export. The local source evidence is under `.tools/kf1/source-audit/` (`export-grouped.log`, `cab.log`).

## Terrain layers

`TerrainInfo1` is the level's only terrain actor. Its `TerrainMap` is `Texture'KF-MountainPass.Terrain_Main'` (the heightmap in [Exporting the level with UCC](#exporting-the-level-with-ucc)) and it holds seven terrain layers plus two decoration layers. `uv run scripts/kf1_mountain_pass.py terrain-inventory` reads the actor out of the verified T3D, resolves every package-qualified reference against the umodel export, writes `.tools/kf1/terrain_layers.json` and prints this table:

| slot | role | diffuse | mask | weight channel | diffuse size | mask size | UScale | VScale | units per tile |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | ground | Landscape_T.Soil.earth_1051 | KF-MountainPass.Main_Dirt | constant | 1024x1024 | 256x256 | 2 | 2 | 128 |
| 1 | ground | Landscape_T.Grass.grass_2589 | KF-MountainPass.Main_Grass | alpha | 1024x1024 | 256x256 | 2 | 2 | 128 |
| 2 | ground | KF-MountainPass.GUP-MountainRock | KF-MountainPass.Main_Rock | alpha | 1024x1024 | 256x256 | 2 | 2 | 128 |
| 3 | ground | KF-MountainPass.GUP-GravelRocks | KF-MountainPass.Main_Gravel | alpha | 1024x1024 | 256x256 | 1.5 | 1.5 | 96 |
| 4 | ground | WyreTex.Common.MudGround | KF-MountainPass.Main_Forest | alpha | 1024x1024 | 256x256 | 2 | 2 | 128 |
| 6 | ground | KF-MountainPass.GUP-MountainGrass | KF-MountainPass.Main_DecoGrass | alpha | 1024x256 | 256x256 | 1 | 1 | 64 |
| 7 | mask-as-diffuse | KF-MountainPass.Main_DecoGrass | KF-MountainPass.Main_DecoFoliage | alpha | 256x256 | 256x256 | 1 | 1 | 64 |

`Layers(5)` is absent from the export: the actor jumps from 4 to 6. Nothing is synthesized into it and the slot numbers above are the export's own.

- **UVs.** Every layer's `TerrainMatrix` has `XPlane` and `YPlane` equal to `1 / (64 * UScale)` and `1 / (64 * VScale)`, so the diffuse tiles every `64 * UScale` world units: 128 units for the 2.0 layers, 96 for the gravel's 1.5 and 64 for the two 1.0 layers. `ZPlane` is 4 and `WPlane` is `(W=1, X=1/64, Y=1/64, Z=524272)` in all seven layers, so nothing distinguishes them but `UScale`, `VScale` and their textures.
- **Masks.** The seven `Main_*` textures are 256 by 256, `TEXF_RGBA8`, `TC_Wrap`, `Detail = None`, and their color channels are a flat `(127, 127, 127)` while the alpha channel runs the full 0 to 255. The layer weight is therefore the alpha channel, which `kf1.mask_summary` determines per texture from the exported TGA rather than assumes. Reading color instead would give every layer the same constant half weight, and the map would show no layering at all.
- **Weights are not normalized.** Summed over the seven masks the mean is 2.04 and the maximum 5.3, so a blend may not simply add them; the minimum is 1.0, which is `Main_Dirt`'s constant contribution where no other layer weights. Mean weight and the share of samples above half: `Main_Dirt` 1.000 / 1.000, `Main_Grass` 0.109 / 0.106, `Main_Rock` 0.088 / 0.087, `Main_Gravel` 0.042 / 0.044, `Main_Forest` 0.089 / 0.076, `Main_DecoGrass` 0.529 / 0.535, `Main_DecoFoliage` 0.182 / 0.190. Each mask maps 1:1 onto the 256 by 256 heightmap grid in the heightmap's own orientation: mask cell `(x, y)` is heightmap sample `(x, y)`, with no transpose or flip. `test_the_exported_masks_share_the_heightmaps_row_and_column_order` pins that by correlating each mask with the heightmap's slope under all eight dihedral transforms. In this orientation `Main_Rock` sits on twice the map's mean slope, `Main_Gravel` on a quarter of it, and Grass, Forest and DecoGrass are each flattest at identity; no other transform separates rock from the ground that way. The mean height and slope under each mask, forward differences 64 units apart: rock `-80` units and slope `1.72`, gravel `34` and `0.17`, grass `535` and `0.28`, forest `524` and `0.29`, deco grass `231` and `0.42`, against `101` and `0.68` everywhere. Rock on the steep ground and gravel on the flat is what makes the mapping checkable; the masks draw as coherent regions, not noise.
- **Ground versus decoration.** KF1's `Texture` class carries no ground or decoration flag: every layer texture and every mask is an ordinary `Texture` with `bMasked = false`, `bAlphaTexture = false` and `Detail = None`. The semantics come from how the actor uses them. The five color diffuses (`Landscape_T.Soil.earth_1051`, `Landscape_T.Grass.grass_2589`, `GUP-MountainRock`, `GUP-GravelRocks`, `WyreTex.Common.MudGround`) are `TEXF_DXT1` 1024 by 1024 wrapping color textures used only as layer `Texture`s. The `Main_*` masks are used only as layer `AlphaMap`s and decoration `DensityMap`s, with one exception.
- **Slot 7 is a mask painted as a surface, and the port does not paint it.** Its `Texture` is `KF-MountainPass.Main_DecoGrass`, the same object that is slot 6's `AlphaMap` and `DecoLayers(1)`'s `DensityMap`. That object's color is a flat 127 gray, so wherever `Main_DecoFoliage` weights it (19% of the grid) the layer paints uniform mid-gray. KF1's properties give no intent: every mask here is an ordinary `Texture`, so this is either a deliberate flat tint or a reference to the wrong object. Nothing else in the map paints a flat gray ground, so `paintable_layers` treats a layer whose diffuse names another layer's mask as decoration rather than surface and leaves the slot unpainted; where its weight would have gone, the layers below show through. Whether the original really tints those 19% gray is unconfirmed and worth one oracle frame at a spot `Main_DecoFoliage` covers.
- **Slot 6 is the decoration grass layer itself.** `KF-MountainPass.GUP-MountainGrass` is `TEXF_DXT3`, 1024 by 256, `TC_Clamp` on both axes and `bMasked = true`: a clamped masked strip rather than a tiling ground texture, which fits a grass thicket rather than soil. It is half the map's mean weight, so it dominates the blend, and its background is black: an additive pass adds nothing where the strip is transparent, which is why the pack's texture cache repeating a `TC_Clamp` strip (every material here gets `REPEAT`, not just the layers) only moves where the blades land and does not darken the ground.

### Blending the layers in the port

`prepare` draws the terrain as one submesh per paintable slot, lowest first, in the same order UE2 composites them. Each layer is an ordinary material — its own exported diffuse, wrapping, mipmapped — so the pack importer's per-material texture cache needs nothing special, and there is no layer atlas:

- **Weights.** `terrain_layer_weights` gives the ground slot its own mask and whatever the later slots leave, and works down the later slots giving each `mask * remaining`, where `remaining` is what the slots above it left. Slot order stays load-bearing among the later slots, and a sample no layer paints still falls to the ground. `Main_Dirt` is a constant full coverage in this level, so every one of the base's 65,536 vertices carries weight 255.
- **Why the ground does not give way.** Dividing every sample by the total of its weights, which an earlier version did, starves the base wherever one later slot dominates. `Main_DecoGrass` holds a plateau of 253 over the spawn, so the base fell to 0.008 there: of the base's 65,536 vertices, 41,016 carried a weight under 32 and 9,206 were exactly 0, a median of 2. The ground drew at under 2% albedo, and the additive sheet above it, at a vertex color of its own, added nothing. Leaving the ground alone is safe because the additive passes do not put their weights on screen: a pass contributes `weight * opaque share * mean texture luma`, so `earth_1051` contributes 0.229 mean luma and all five later passes together 0.079, the dominant `GUP-MountainGrass` strip counting only for the 34% of its texels that are not key.
- **What the fix moved.** All 65,536 base vertices now carry weight 255, and the five covering layers keep their weights unchanged to the last digit: the ground was the only slot the old division touched, because the later slots already divided one unit among themselves. At the verified spawn pose, in a ground-only viewport band, mean luma rose from 48.7 to 56.3 and p50 from 48.5 to 54.9. What remains dark there belongs to the wreck's hull, the keyed tree and foliage sheets, and `earth_1051`'s own dark texels, not to a starved terrain pass.
- **Geometry.** The lowest layer's submesh holds every quad the author left visible, with the positions, indices and winding the untextured terrain had for those quads, so the heightmap samples, the combined collision and every grounded anchor are unchanged by the blend. Each later layer welds only the visible cells any corner of which it paints: `Main_Rock` ships 3,943 of the 28,102 drawn quads, `Main_Gravel` 2,785. A cell with no weight at any corner is dropped rather than drawn with a zero-weight vertex, so there is nothing to see through.
- **Tiling.** Each layer's own UV0 comes from its `TerrainMatrix`: `u = worldX * matrix.u`, with `matrix.u` already `1 / (64 * UScale)`, so the diffuse tiles every `64 * UScale` Unreal units. Because the UVs are per submesh, the gravel's 1.5 and the deco grass's 1.0 tile at their own rate next to the 2.0 layers rather than being forced onto one shared channel.
- **Compositing.** A layer's weight rides in its own vertices as `rgba = [w, w, w, 255]` and `MegabonkLevels/Colors Vertex Tint` multiplies the sampled texture by it. The lowest layer's material is `OPAQUE` and writes depth; each layer above it is `ADD`, which the pack importer turns into `Blend One One` with depth write left on. The layer passes therefore sum rather than overwrite, they are order independent because addition is commutative, and equal-depth `ZTest LEqual` lets each of them pass the base surface's depth. What keeps the sum off white is that a pass puts its texture's opaque share and albedo on screen, not its weight.

### Which quads the terrain is allowed to draw

`TerrainInfo1` also holds `QuadVisibilityBitmap(index)=<signed int>`, on 1258 lines with indices 86 to 1701. The export is sparse: an index that is absent is all zeros. Of the `255 x 255 = 65,025` drawable quads, 28,056 are marked. `prepare` applies the mask through `quad_visibility`, which returns `None` when the export carries no bitmap so every quad stays drawn.

The interpretation, measured from the export rather than assumed:

- **Bit order.** Bit 0 of a word is the lowest quad index. Taking bit 31 first shears every region into diagonal combs and drops the mean run of consecutive set bits along the linear order from 20.7 to 14.0, so the low bit is first.
- **Grid order.** Bitmap index `= row * 256 + column`, with row 0 the heightmap's bottom row (the world `y` minimum, the row `read_heightmap` returns first) and column 0 the world `x` minimum. The stride is the heightmap's sample width, one wider than the drawable quad grid. The final sample column and row cannot start a quad and are ignored. The decoder packs the result into a 255-wide grid for the mesh and decoration code.
- **A set bit means drawn.** The inverse reading puts terrain where the original shows haze and haze where the original shows the road.

Reading the bitmap with a 255-bit stride misplaced the match by one more bit on every row. At port coordinates `(-128.07, 37.20, -69.12)`, the drawable quad at row 76, column 99 was omitted even though its bit is set. Collision still held the player up, leaving the background visible through the missing surface. Correcting the stride restores that quad and its neighbors. It also restores 137 of 221 sampled first terrain hits at `spawn`; all 20 sampled first hits on the spurious left-side lake wall remain hidden.

The six corrected captures are in `.tools/kf1/lighting/kf1shader-stride-fix/`. The forest floor renders again at the reported position, and the lake boardwalk still overlooks the open haze wedge. At `spawn`, the share of the matched lower band within 8 RGB of the fog color fell from 54.2% to 0.52%, and its port/native luma ratio rose from 1.96 to 2.14 as the textured ground returned.

The filter is render-only for ground near the drawn area; ground far from it is also removed from collision, see [Undrawn ground beyond the border is a chasm](#undrawn-ground-beyond-the-border-is-a-chasm). `terrain_layer_primitive` skips an unmarked cell in every added layer, and the base layer's indices come from `terrain_visible_indices`, which walks `terrain_mesh`'s own order and winding so the two agree wherever a quad is marked. The base keeps a cell its additive layers fully cover: its weight there is 0 and dropping it would open a hole to whatever is behind, so only the bitmap itself removes base triangles. `terrain_mesh` still takes the whole heightmap, so the shared vertices are unchanged; the collision indices are pruned (see the chasm section below) and the perimeter boxes are built from that pruned collision, see [The perimeter fence follows the collision the player stands on](#the-perimeter-fence-follows-the-collision-the-player-stands-on). The counts below are for the render filter:

The following counts and captures record the original 255-stride filter for comparison with the unfiltered mesh; they predate the stride correction.

| | every quad | marked quads (255-stride build) |
| --- | --- | --- |
| base layer quads | 65,025 | 28,102 |
| `Main_Rock` quads | 8,944 | 3,943 |
| `Main_Gravel` quads | 4,693 | 2,785 |
| decoration cards, after anchor clearance | 22,218 | 8,057 |
| collision triangles | 138,590 | 138,590 |
| `mesh.json` | 65 MB | 52 MB |

The perimeter ring is absent from that comparison on purpose: its count follows the collision that survives the filter rather than the drawn quads, and it is documented in [The perimeter fence follows the collision the player stands on](#the-perimeter-fence-follows-the-collision-the-player-stands-on).

With the filter on, the level JSON is byte-identical to what it is with the filter off: spawn, boss spawner, shrine, power-up and chest placements, the reachable set and the kill floor are untouched. That is what keeps the lake deck and pier standing where the hidden strip of ground runs under them. `EdgeTurnBitmap` (528 words, 3,672 bits) uses the same sparse indexing; the port has no use for it.

Three things beyond the wall it removes, each measured. `.tools/kf1/lighting/small/quad-march.py` marches every pose's rays against the exported heightmap twice, once with every quad drawable and once with only the marked ones, sampling every fourth pixel and marching to 30,000 units, and reports over the lower two-thirds of the frame the share of rays that reach terrain at all and the altitude of that first hit:

| pose | rays reaching terrain, every quad | rays reaching terrain, marked quads | median first-hit altitude |
| --- | --- | --- | --- |
| `spawn` | 66.3% | 60.7% | 950 to 954 |
| `road` | 90.9% | 49.3% | 443 to 448 |
| `exterior` | 65.5% | 58.4% | 0 to 4 |
| `interior` | 20.5% | 67.2% | 329 to 1008 |
| `trader` | 95.8% | 95.8% | 308 to 308 |
| `lake` | 65.9% | 33.9% | 0 to -5 |

Every first hit in the middle column is on a marked quad, at all six poses, which is the march's own check that it agrees with the bitmap. `interior` is where the filter uncovers terrain rather than removing it: the low ground that filled the doorway seen from inside the bunker is unmarked, and the marked mountainside behind it is what the original shows there. `trader` loses no ray's only terrain hit. At `road` the drop is the unmarked bank beside the tarmac, and the tan cluster of dead-branch cards that stood on it in the capture from before the filter goes with it.

On the first visibility-filter build, removing the terrain wall exposed the warm sky dome in the upper haze wedge at `lake`. The historical sampler (`.tools/kf1/lighting/small/veil-wedge.py`) measured RGB 61, 59, 44 with the wall and 163, 116, 86 with the dome exposed, against the original's 98, 97, 92. [The lighting the level asks for](#the-lighting-the-level-asks-for) describes the later matched-camera measurements and the native ring that covers the dome in that band.

The port's camera also samples ground the original never showed, but only just. Both sides now record their camera, and both are read on the vertical axis: the port's capture is 1512x982 at `Camera.fieldOfView` 85, and the original's active viewport is 2084x775 with `DesiredFOV=85.000000` as its wide-screen *horizontal* field, which is 73.74 vertical and held there across aspects. So the port looks down to 42.5 degrees below its axis at the level poses where the original stops at 36.87, and the two frames disagree about what is there in port rows 893 to 982, about a tenth of the frame height rather than the third a frame-fraction reading implied. `.tools/kf1/lighting/small/fog-band.py` measures the share of pixels inside the fog sheet's color (RGB 67, 65, 62 plus or minus 8) above and below that ray, from the camera records. Above the line the filter moves little at four poses: `exterior` 4.38% to 4.53%, `interior` 18.58% to 18.51%, `trader` 3.83% to 3.61% and `lake` 2.30% to 1.97%; `road` rises 8.64% to 10.54%, the near bank beside the tarmac being unmarked. At `spawn` it does not move little: 0.72% of the rows above that ray were the sheet color before the filter and 17.73% are now, and 91.52% of the rows below it are. Over the matched lower band, which stops at the ray the original can see, the same measure reads 0.5% before the filter and 54.2% after it, against 0.0% in both original frames, so most of what that band's 1.96x measures is sheet rather than ground. The exposed pixels are near flat: three quarters of them sit on RGB 64, 62, 59, 65, 63, 60 or 63, 61, 58, a shade under the world fog color and neutral where the fog color is warm-neutral, which is what a surface the fog has almost fully claimed looks like. Whether what the filter uncovers there is the valley's fog sheet geometry, the sky dome's fogged lower skirt, or terrain the zone fog has fully claimed is not settled from the frame alone, and `rasterize.py` with `DUMP=` at that pose is the check that names it. Nothing below row 893 can be confirmed or denied by a matched band, since no oracle frame looks that far down, and collision still covers it, so the player still walks it. At `trader` the same band gains roughly 41,000 pixels below luma 25, and they are not holes to the void: enlarged, the shapes are dead-branch and shrub decoration cards drawn black, the keyed-sheet fault [Why keyed sheets drew black](#why-keyed-sheets-drew-black) documents, which had been covered by grass cards standing on now-hidden quads. The same black cards are already visible at the frame corners of `exterior` in the capture from before the filter.

### Undrawn ground beyond the border is a chasm

The heightmap collision covers every quad, so before this the player and the game's own spawns could rest on ground the terrain never draws: the hat-frog egg floated at `(7.61, -21.29, -281.99)` in a seeded run and at `(-268.36, 0.0, -259.68)` and `(122.03, 0.0, 29.06)` in unseeded ones, and the player stood on nothing visible at `(254, 2, 31)`. Keeping the level's own placements off that ground does not stop the game spawning there.

`walkable_terrain_indices` prunes the terrain's collision indices in `unpack_map`, before the brush collision is appended. A quad keeps its collision when it is within `BORDER_MARGIN` of a drawn quad, measured with the same quad-to-quad gap `beyond_dark_border` uses, and loses it otherwise; with no bitmap in the export every quad keeps it. The margin preserves the terrain under the two trader-building vendor spots (7.4 and 4.9 units from drawn ground). The rendered mesh and the shared vertices are unchanged, and the perimeter boxes are rebuilt from the pruned result, so the fence stands where the ground the game still has ends. The missing terrain collision lets the player fall, but other live colliders can still catch them outside the map.

A second pass, `drop_unreachable_terrain`, removes undrawn quads the player cannot walk to. It builds the walkable reach from the first `PlayerStart` over the margin-pruned terrain plus the brush collision, then `reachable_terrain_indices` drops every undrawn quad whose center the reach reports `unreachable`. Drawn quads stay whether or not they are reachable, and so do undrawn quads with no standing floor (steep faces), which keep acting as walls for the ground beside them. This is what removes the margin strips cut off from the playable area: the game's hat-frog egg rested on one at `(-105.51, -21.29, -265.57)`, within the margin but unreachable from the spawn, on a ledge above a drop. Reachable undrawn ground, such as the road and the trader-building vendor spots, keeps its collision.

`make_level` reads the pruned collision, so the floor, reachability and steepness checks see the same ground the game has. `buried` still reads the heightmap, which only matters for spots on kept ground. On the current export, on the additive-face build, the terrain collision falls from 415,770 to 219,708 indices (brush collision included in both) and the level keeps its 46 chests and 15 shrine spots; the only skip reason that changes is a `KFRandomItemSpawn` that now reports no floor instead of a floor 26.6 units from it. The installed pack's `--csg` build holds 223,092 indices after the third pass below.

### Undrawn ground above the drawn ground is an invisible wall

Two live reports named ground the player could not see. A block stopped him at `(95, 2, 165)` with nothing drawn there, and the chest on the barricade at `(100, 2, 172)` was unreachable because an invisible wall wrapped the barricade on the plaza side. Both are the same fault, and it is not the perimeter ring: no `ArenaBoundary` box is anywhere near either column.

The walls are terrain collision. At `(106, 168)` the collision triangle corners `(105.952, 19.26, 170.016)`, `(108.416, 19.529, 170.016)` and `(108.416, 16.237, 167.552)` sit exactly on the heightmap lattice, so they are terrain, and no drawn primitive in the pack has a vertex near `(106, 168)` above `y = 5`. The same measure at `(95, 167)` puts the drawn surface at 0.08 and the collision at 16.66, and at `(100, 166)` 0.08 against 18.65. Those quads are marked hidden in `QuadVisibilityBitmap`, so nothing renders them, and they survive both passes above: `walkable_terrain_indices` keeps anything within `BORDER_MARGIN` of a drawn quad, and `drop_unreachable_terrain` finds them reachable because a player standing on the slab top is standing on them. They are the mountainside rising behind the plaza, where the bitmap stops the terrain short of the crest the brushes draw over it.

`drop_hidden_walls` runs between those two passes and drops an undrawn quad whose face tops out more than `WALL_CLEARANCE` (1.0 Megabonk units, under the 2.0-unit rise a 45-degree slope covers in one 2-unit cell) above the drawn ground under its centroid. The drawn ground is every triangle the pack draws, from `drawn_triangles`, which skips the sky entry: `geometry.floor_height` looks straight down from the quad's own top, so only a surface below it counts. Faces are indexed by the plan cells they cover (`plan_shelves`); a face wider than 16 cells is checked against every quad rather than stored per cell. Two cases keep their collision on purpose:

- An undrawn quad with **nothing drawn beneath it** stays. That is the border collar and the chasm walls, the ground [Undrawn ground beyond the border is a chasm](#undrawn-ground-beyond-the-border-is-a-chasm) keeps as walls for the drawn ground beside it.
- An undrawn quad **within `WALL_CLEARANCE` of the drawn surface** stays, whether it floats above it or is buried under it. The collar the player walks out onto before the fence stops him is undrawn and level with the mountain flank, and a face a step high is a step, not a wall.

On the installed pack's `--csg` build that removes 1,708 quads, taking the combined collision from 233,340 to 223,092 indices (77,780 to 74,364 triangles). At the reported columns the collision no longer stands above the drawn surface anywhere: the drawn top, the collision top before the pass and the collision top after it read 1.232 / 16.661 / 1.232 at `(95, 165)`, 1.232 / 17.922 / 1.232 at `(95, 167)`, 0.077 / 18.653 / 0.0 at `(100, 166)`, 0.0 / 19.529 / 0.0 at `(106, 168)`, and 0.0 / 19.260 / 0.0 at `(103, 169)`. `tests/test_kf1_mountain_pass.py` asserts that agreement at those columns on the installed `mesh.json`, over a fixture that raises half a terrain over a brush floor.

The ring moves where the slabs were, which is the point of building it from the collision: 1,116 boxes become 1,168, with 531 placements appearing and 477 disappearing as runs split and merge along the new edge rather than because the map shrank. The clearest effect is the west chasm at `(-286, -34, 87)`, where the ledges the player rested on sideways were undrawn collision; the 28 collision triangles between `x -288` and `-284`, `z 74` and `98` fall to the 4 chasm walls at `y -33.3` and `-35.7`, so the player who walks there now drops past the kill floor instead of standing on nothing at `y` about `-34`. What remains there is the drawn shelf at `(-288, -38.7, 90)` and the ring, which still spans `x -305` to `-270`; where the fence should stand once the undrawn ledge is gone, and whether a player who does reach the drawn shelf should be recovered rather than killed, are open, see [What the ring has to catch](#what-the-ring-has-to-catch).

Dropping those faces costs walking ground too, because some of them were the floor of a route rather than only a wall. The flood of standing cells reachable from the player spawn covers 45,059 cells before the pass and 44,629 after: 441 cells lost, 11 gained where a removed face had been blocking a doorway. Every lost one is ground the player could only reach by crossing an undrawn slab, and none of the level's 71 authored shrine, power-up and interactable positions lies among them. `tests/test_kf1_mountain_pass.py` asserts that directly: each authored spot must read `reachable` from the spawn over drawn ground alone, with the hat-frog egg's dark-border point `(7.61, -21.29, -281.99)` as the control that must not.

### The perimeter fence follows the collision the player stands on

The pack's invisible `ArenaBoundary` boxes are the only thing between the player and the dark border. The runtime kill floor cannot do that job: it is authored at `y = -200` and clamped eight units above the stock catch floor at `y = -80`, so it arms at `y = -72`, while every recorded rest outside the map sits above that, between `y = -41` and `y = -70`.

`walls()` builds the ring from the collision the game actually loads, at the collision grid's own resolution:

- `geometry.perimeter` reads `collision_triangles(collision)`, the same triangle list the `MeshCollider` is built from, after both pruning passes. It used to read the whole heightmap, so the ring stood on the heightmap's rim while walkable ground ended far inside it: at `(-111, 38, 250)` the perimeter box started at `z = 311`, 61 units beyond the opening the player walked out through, and on the approach through `(4, -19, -284)` there was no box within 31 units horizontally. The player crossed the pruned ground, fell past the border and landed on the hidden stock Forest skirt `WorldEdgeTop`, whose renderer is off and whose collider is not.
- `cell` is `geometry.CELL_SIZE` (2.0), the grid the reachability checks use. A box per stretch of the fenced edge is what lets the ring turn corners; a coarse grid merges runs and leaves the cells between their ends unsealed.
- The fence mask is every cell with a floor at all, which is `perimeter`'s default 90-degree slope: 54,139 cells. Fencing the 45-degree walking mask instead, 48,242 cells and 1,770 boxes, is the mistake the live check caught. The recorded west approach `(-222, -11, 0)` is a steep collar cell, solid but too steep to walk, so it lies outside the walking mask and the ring stood between the player and the middle of the map: he started outside it, slid down the collar to `(-253.89, -66.06, 3.53)` without ever grounding, and only the game's own out-of-bounds recovery stopped him, returning him from `y = -68.46`. That ring leaves 4,014 outward steps off the collision's own edge open; the collision-edge ring leaves none.
- `bottom=kf1.KILL_FLOOR_Y` drops every box's foot to `-200` instead of leaving it at the ground beside it, and the top is the tallest collision vertex plus `WALL_HEADROOM`, `y = 1053.97`. Every one of the 1,116 boxes spans that whole height. A short box at the last flat cell is a wall the player slides under on the way down a collar face; a box that reaches from below the kill floor to above the highest ground is not.

Growing the mask outward instead of dropping the foot to a fixed floor is the other tempting shortcut, and it fails the same way. One cell of growth stands the ring a cell outside the walking ground and leaves an unfenced moat of pruned-but-solid collision inside the wall, so the player walks into the moat and falls off it within the fence.

What the ring does not do is narrow the map. No box covers the center of a walking cell or the midpoint between two of them at the player's 0.5 capsule radius, and flooding the walking cells from the spawn with every box in place reaches 47,220 cells, the same 47,220 the un-walled flood reaches, so no box cuts off ground the player could walk to before. The interior hole on the bridge side at `(101.106, 17.326, 226.056)` is an opening the fence deliberately leaves: it is a hole inside the mask rather than the map's edge, and the walk from `(96, 58, 201)` onto it is one of the level's own routes. `tests/test_kf1_mountain_pass.py` asserts both halves on the installed `mesh.json`, since a ring built over a different triangle list than the collider's is exactly the bug that escaped.

Verified in game on the installed pack: the six recorded approaches and the bridge-side route, walking and on the hoverboard, fourteen runs. Every run stays inside the standable mask and settles against the fence instead of carrying on outward, moving at most 2.56 units after the key is released, and no run reports `WorldEdgeTop` as its supporting surface; where a supporting surface is reported it is `MountainPass(Clone)`. The nearest any run comes to its recorded outside rest is 11.9 units, on the west route, where the fence stands beyond the undrawn collar the next paragraph describes. Evidence under `.tools/evidence/kf1-perimeter/fixed-<mode>-<route>.json`, and the input method the runs need is in [Checking spots in the running game](#checking-spots-in-the-running-game).

Fencing the collision rather than the drawn terrain means the ring is not quite the edge of the drawn map. `walkable_terrain_indices` keeps every quad within `BORDER_MARGIN` of a drawn one, and 8,177 of the cells it keeps, before `drop_unreachable_terrain` takes out the cut-off ones, have no marked terrain quad at all: `terrain_layer_primitive` skips an unmarked cell in every layer, so the terrain draws nothing there. The west approach `(-222, -11, 0)` is a marked quad; the collar below it, cells `(-115, 1)` through `(-120, 2)`, is not, and the player walks out onto it before the fence stops him at `(-238.40, -39.22, 6.40)`. What he stands on there is the level's own mountain geometry rather than terrain, and the border haze begins a few units past the wall, so the ring holds him on the mountain's outer flank instead of over it. Fencing the marked mask instead puts the wall behind that collar and reproduces the original escape, so narrowing the walkable edge belongs to the collision pruning and not the ring. Matching the border's look to whatever the player can still stand on inside it, and recovering a player who reaches it, is a separate task.

### What the ring has to catch

Recorded escapes, kept as the repro set: each of these walked or hoverboarded off the map on a pack whose ring stood on the heightmap rim.

Live drops on the pack before the ring followed the collision separate the perimeter walls from the supporting surfaces. The drop starts are feet coordinates; the observed positions are player body pivots. `WorldEdgeTop` is the hidden stock Forest skirt, whose renderer is disabled and whose collider is still enabled.

| Drop start `(x, y, z)` | Observed position `(x, y, z)` | Supporting collider or outcome |
| --- | --- | --- |
| West `(-340, 80, 0)` | `(-318.17, 7.93, 14.24)` | Rested on `WorldEdgeTop` outside the playable map. |
| East `(340, 80, 0)` | `(326.36, 5.96, 1.24)` | Rested on `WorldEdgeTop` outside the playable map. |
| Negative Z `(0, 80, -340)` | First contact `(3.01, -46.36, -312.80)` | Touched `WorldEdgeTop`, then fell farther without settling. Tony McZoom settled on a separate drop near `(1.79, -41.30, -321.21)`. |
| Positive Z `(0, 80, 340)` | `(-7.13, -44.70, 329.86)` | Rested on `WorldEdgeTop` outside the playable map. |
| Former invisible floor `(4, -19, -284)` | Descended in place below `y = -65` | Stayed airborne and returned to its starting height before falling again. |
| Missing wall `(-111, 38, 250)` | `(-112.24, 37.37, 250.04)` | Rested on Mountain Pass terrain. |

Walking and hoverboarding from inside the arena reached unsupported ground on all four sampled routes. Representative walking body positions past support were `(-249.47, -43.62, 6.81)` west, `(210.02, -48.81, 14.20)` east, `(0, -30.18, -246.16)` toward negative Z, and `(-17.58, -46.33, 251.67)` toward positive Z. Walking outward from the missing-wall point reached `(-123.91, -22.91, 300.33)` in the chasm. An outward approach from `(4, 1, -220)` reached `(4.77, -26.31, -251.24)` in the chasm on the same route as the former invisible-floor repro.

The authored kill floor is `y = -200`, but the runtime clamps it eight units above the stock catch floor at `y = -80`, so the watcher arms at `y = -72`. The observed skirt rests are above that threshold, and the lowest sampled player position was `y = -70.45` on the negative-Z drop. Outside the skirt, the test drop at `(680, 80, 680)` repeatedly fell and snapped back up without a `KillFloor` death in the log, so a body that clears the fence is not reliably recovered by the kill floor either.

### Decoration layers

| slot | mesh | density map | scale | density | fadeout | align |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | WyreStatics.Forest.WyreMiddleFoliage | KF-MountainPass.Main_DecoFoliage | 0.2-0.3 xyz | 0.04-0.09 | 3000 | yes |
| 1 | KF-MountainPass.GUP-GrassLOD | KF-MountainPass.Main_DecoGrass | 0.8-1.0 xy, 0.5-1.0 z | 0.5-0.75 | 3000 | yes |

`DecoLayerOffset` is -4. The inventory resolves both meshes and both density maps; `GUP-GrassLOD` came with the map package and `WyreMiddleFoliage` is recovered from `WyreStatics.usx`. Its two shader slots are `Static.WyreMiddleFoliage_shdr` and `Statics.FoliageB_shdr`, whose diffuse textures are `WyreTex.Static.WyreFoliageTex` and `WyreTex.Statics.FoliageBTex`, both exported. Note the two adjacent group names, `Static` and `Statics`: resolution goes through `package/group/object`, never the bare object name, which is also what keeps `Landscape_T.Soil.*` and `Landscape_T.Grass.*` apart.

Both layers also set `MaxPerQuad=1`, `AlignToTerrain=1` and no `RandomYaw`, `Seed`, `ScaleMap`, `ColorMap` or `DisregardTerrainLighting`, so every card keeps yaw 0 and is lit by the quad it stands on.

#### How the port scatters them

`deco_instances` visits each 64-unit heightmap quad. A quad's chance of holding an instance is its density-map weight times a density drawn inside the layer's `DensityMultiplier` range, and the count is capped at `MaxPerQuad`, so with `MaxPerQuad=1` a quad holds zero or one card. A weight of zero never produces an instance. The position is uniform inside the quad, the height and normal come from the same triangle split `terrain_mesh` draws (diagonal between the quad's top-right and bottom-left samples), the card sits `DecoLayerOffset` along the normal, and its up axis follows the normal when `AlignToTerrain` is set. Scale is drawn per axis inside the layer's range. The generator is seeded per layer so a rebuild is reproducible. `clear_of_anchors` then drops every instance within 150 Unreal units of the spawn, boss spawner, shrine, power-up and chest positions, and `append_decoration` merges the survivors into one `Decoration` mesh with one primitive per material slot. The fir card keeps its two original shader names and uses their [authored cutout settings](#why-keyed-sheets-drew-black) even when the export only provides diffuse textures. The same scatter unfiltered is 21,500 grass and 770 fir cards, which measured 14 MB of `mesh.json` and about 4.5 MB of the bundle.

The load measurement is the time from the harness `load` command to `KillFloor: armed` on the CrossOver setup, three trials each: 1.9, 2.3 and 2.1 seconds with the scatter against 2.0, 2.0 and 2.3 without it, so the scatter is inside the run-to-run noise.

Unreproduced source behavior:

- UE2's engine code for turning a density map and range into a count is not published. The rule above is built from the property documentation (`DensityMultiplier` is the range of the count per quad, `MaxPerQuad` its cap), and how the original maps the weight and the range onto the chance of a card is a model, not a reading of the source.
- The original's layout comes from the engine's own random generator, which is not reproduced, so the port's cards stand in different spots from the original's even where the coverage matches.
- `FadeoutRadius` (3000 units, Min equal to Max) is not applied: every card draws at any distance, with no camera-distance fade or cull.
- Cards use the pack's ordinary surface lighting rather than the original's per-quad lighting.

Matched-pose comparison (captured in `.tools/kf1/oracle/replay-decoration/`, original left and port right in each `pair-<id>.jpg`):

| pose | original | port |
| --- | --- | --- |
| spawn | tall grass tufts and a fir bush along the path edge and the foreground | grass cover on the same slope and fir bushes at the wreck; the blades are shorter and sparser than the original's foreground tufts |
| road | little visible ground cover on the shoulder | no visible cover on the road shoulder; the cliff and tarmac match in kind |
| trader | grass patch and a fir bush at the shed foot | the grass tufts and the bush at the same landmark; the original's bush is brighter |
| lake | scrub and grass on the bank right of the pier | scrub and grass at the bank; the cards on the steep slope under the pier read as a flat green wall |
| exterior | low scrub dotting the gravel yard and the verge | scrub on the verge and a bush by the shed; fewer yard tufts than the original |
| interior | no ground cover visible indoors | grass visible beyond the wall tops only |

### Recovering the layer textures

The map package exports with the level (see [Exporting meshes and textures with umodel](#exporting-meshes-and-textures-with-umodel)); the five third-party textures below do not, and neither does the decoration mesh from `WyreStatics`. Run these on the box that holds the KF1 install and the source-built umodel, from `.tools/kf1`, with the packages under `game/` and the export tree in `out/`:

```sh
# textures: -groups writes <package>/<Group>/<object>.tga, which the group-qualified names need
./umodel-kf1.sh -export -groups -out=/out /game/Textures/Landscape_T.utx earth_1051 Texture
./umodel-kf1.sh -export -groups -out=/out /game/Textures/Landscape_T.utx grass_2589 Texture
./umodel-kf1.sh -export -groups -out=/out /game/Textures/WyreTex.utx MudGround Texture
./umodel-kf1.sh -export -groups -out=/out /game/Textures/WyreTex.utx WyreFoliageTex Texture
./umodel-kf1.sh -export -groups -out=/out /game/Textures/WyreTex.utx FoliageBTex Texture
# the decoration mesh
./umodel-kf1.sh -export -groups -out=/out -gltf /game/StaticMeshes/WyreStatics.usx WyreMiddleFoliage StaticMesh
# umodel runs as root inside the container, so hand the new trees back to the user
docker run --rm -v "$PWD/out:/out" ubuntu:24.04 chown -R "$(id -u):$(id -g)" /out/Landscape_T /out/WyreTex /out/WyreStatics
```

The container writes outside the mounted directory unless `-out=/out` is passed, and without `-groups` it flattens every texture into `<package>/Texture/`, where `Landscape_T.Soil.earth_1051` and a same-named object in another group would overwrite each other. `umodel -dump <package> <object> Texture` prints the UE2 properties quoted above (`Format`, `USize`, `VSize`, `UClampMode`, `VClampMode`, `bMasked`, `Detail`) without needing `UCC.exe`, and `-list <package>` shows each object's index and name. Then copy the new trees to the authoring box and check them:

```sh
rsync -a <box>:git/megabonk_mods/.tools/kf1/out/{Landscape_T,WyreTex,WyreStatics} .tools/kf1/out/
uv run scripts/kf1_mountain_pass.py terrain-inventory
```

The inventory needs every object the actor names: the four third-party textures, the map-local rock, gravel, grass and the seven `Main_*` masks, and both decoration meshes. Anything missing fails with its qualified name, for example `Landscape_T.Soil.earth_1051 is not exported under .../out`, rather than substituting gray. Only the heightmap is exempt, because umodel cannot read its `TEXF_G16` format and `UCC.exe` writes it instead.

## The BSP

The T3D exports construction brushes rather than the compiled BSP mesh. Counting explicit actor-level `CsgOper` values gives 367 additive brushes (2,431 polygons), 94 subtractive brushes (566 polygons) and one brush without an operation. Vertices are brush-local: subtract `PrePivot`, add `Location`, then convert the axes and scale. The approximate pass triangulates each polygon in vertex order, groups faces by their `Texture` reference and appends the same triangles to collision. It adds 4,784 triangles across 345 brushes, leaves every room sealed and every doorway bricked, and is what `prepare` writes without `--csg`.

### Ordered subtraction

`prepare --csg` builds the brush world with booleans instead, in `scripts/kf1_bsp.py` on `manifold3d` and `numpy`. Brushes are folded in T3D actor order, the order UE2's compiler uses: an additive brush joins the solid geometry it touches, and a subtractive brush removes volume from the solid geometry that already exists, so a subtraction that arrives before the geometry it would cut has no effect. Order matters in both directions. `Brush10`, the one world-size subtractive brush (30,720 by 30,720 by 18,368 units, under `ZoneInfo7`), is the first brush in the file: nothing exists for it to cut, so the faithful pass folds it away. It must be a no-op rather than a deletion, and skipping world-size subtractives as a class would have dropped real cuts too.

Each brush becomes a watertight solid first: polygons are triangulated in vertex order, their winding corrected against the exported `Normal`, and the triangle soup's corners are welded to four decimals so shared vertices make a manifold. Overlapping brushes are unioned into components, which is what drops the faces hidden inside another brush; touching brushes are unioned as well, so a wall sitting on a floor shares one skin rather than stacking two coplanar ones. Each component then loses the volume of every subtractive brush that overlaps it. The component's skin is matched back to the polygon it came from by plane and outline, preferring an additive face over a subtractive one on the same plane: a surface that was there before the cut keeps its own texture, and only the surfaces the cut created take the cutter's texture, which is what gives a carved room its wall material and a doorway its jambs and lintel. A triangle that matches no source plane falls back to the nearest face and is counted in the reported estimate; 32 of 7,736 triangles on this export needed it.

The fold reports 7,736 skin triangles, of which 1,236 come from subtractive polygons, so the carved surfaces are the bulk of the difference from the approximate pass's 4,784. Cut surfaces are their own meshes named after the brush that cut them, which is why the compiled map has 424 brush meshes rather than 345. `prepare --csg` takes about eight seconds against five for the approximate pass.

Fallback is per brush, never all-or-nothing: a brush whose polygons do not enclose a volume, or whose boolean any component refuses, is reported in `Compiled.uncarved` or `Compiled.cutters` and keeps the approximate fan triangulation for the render mesh while the rest of the map is compiled. This export has 38 uncarved additive brushes and no dropped cutters. The uncarved list is the 17 single-sheet zone portals, the three all-black solids below, and 18 open shells, mostly thin slabs and the `Brush561` to `Brush566` group, whose exported rings leave the box open. The wiring that keeps that list in the map is pinned by `test_a_brush_the_boolean_cannot_close_still_renders_beside_the_compiled_skin`: an open brush still reaches the render mesh and collision as its own shell while a closed brush beside it arrives as compiled triangles.

In the running game the carved room around `Brush9` (about 128 to 143 by -182 to -161 units) reads as a concrete corridor with a single clean floor in the compiled map, where the approximate map shows terrain-green floor and stacked slabs through the same corridor. A player dropped into it settles on the floor (y 2.16 after a drop from 7.9) instead of falling to the kill floor. The compiled `kf1` bundle is 112,121,397 bytes for windows and 112,074,290 for linux.

### What ordered subtraction buys in game

Fourteen enclosed brush rooms, picked by the largest floor area in each 4-unit cell of the compiled mesh and kept at least three cells apart, were probed with a natural fall from four units above the room's own floor. The floor heights come from the mesh, so the probe measures whether the shipped collider agrees with it.

| Probe (x, z) | Floor | Compiled | Approximate |
| --- | --- | --- | --- |
| -154, -50 | 7.39 | 7.40 | 10.97 |
| 74, 182 | 6.16 | 6.16 | 10.83 |
| -178, -34 | 0.31 | 0.31 | 1.70 |
| -154, -10 | 16.02 | 16.10 | 16.11 |
| -150, -62 | 7.39 | 7.40 | 11.20 |
| -158, -26 | 11.09 | 11.09 | 16.02 |
| -174, -70 | 1.85 | 1.85 | 1.85 |
| 70, 210 | 0.31 | 0.31 | -5.67 |
| 74, 170 | 6.16 | 6.16 | -4.90 |
| 98, -186 | 0.62 | 0.62 | 0.62 |
| -142, -42 | 7.39 | 7.40 | 11.18 |
| 138, -158 | 0.62 | 0.62 | 0.24 |
| -134, -62 | 11.82 | 16.93 | 16.93 |
| 138, 174 | 0.31 | 0.31 | -6.17 |

The compiled map rests the player on the carved floor in thirteen of them, to within 0.08 units and typically 0.01. The exception is `-134, -62`: the cell's largest floor is the room's lower level and the drop point sits inside the slab above it, so the probe measures that slab. The approximate map agrees in four rows only. Six park the player on an internal slab 1.4 to 4.9 units above the room's floor, where the compiled union has removed the volume, and four let the player through it, the worst 6.5 units below a floor and one (the room at `74, 170`) 11 units below.

`camera` frames of the same four poses under each build are `.tools/evidence/ac3-02-carved-<room>.png` beside `ac3-02-approximate-<room>.png` for `R3`, `R8`, `R12` and `R14`. The `R12` corridor is a solid textured face under the approximate map and an open corridor under the compiled one; the `R8` room is open to the terrain under the approximate map, with the floor mesh still under the grass.

Enclosure is checked against the collider rather than by eye, because an unlit ceiling and no ceiling both read as black. A ray straight up from inside each probed room meets a downward-facing collision triangle: y 9.09 twice inside the `Brush9` corridor (135.5 by -171.5 and by -166), 9.36 in the `Brush27` corridor at `R12`, and 8.31 in the `R10` room, over floors of 2.16, 0.62 and 0.62. The rooms the port frames as open above are capped in the shipped collider.

Neither build times differently in game: three loads of the compiled level reach `KillFloor: armed` in 1.83 to 2.06 s, the same range as the approximate build, so the extra 2,952 skin triangles cost nothing measurable against the pack load. The converter step that produces them rose from about 5 s to about 8 s. `prepare --csg` is deterministic: `mesh.json` and the level JSON from two runs compare byte-identical, so a rebuild is only a rebuild.

### The five all-black solids

Ordered subtraction settles what the five all-black solids are, which the additive pass could not. `Brush173`, `Brush186` and `Brush245` never enclose a volume: their six exported polygons do not close, so `manifold3d` reports `Error.NotManifold` and no boolean can be run on them. They are sheets, which is consistent with their outlines spanning the valley and crossing the road, and rendering them would paint uncarved walls across playable space. `Brush23` and `Brush39` do close, the fold keeps all 12 triangles of each, no later subtractive brush overlaps them, and each contributes its whole volume (1,786,511,360 and 486,064,128 cubic units) to the union built without it, so nothing is buried and no face is hidden by a neighbor. In UE2 terms that is an invisible solid volume: `Engine.BlackTexture` surfaces with the actor's default solid flags, the shape of a blocking volume.

Both passes keep all five out of the render mesh and collision. `Brush23` (3,856 to 6,416 by 256 to 896, height -128 to 1,280) and `Brush39` (-3,584 to -2,432 by 1,024 to 2,144, height -128 to 928) are the two that might block movement in the shipped map, and whether they do is unverified: it needs a KF1 install to walk up to them. If KF1 does stop the player there, the fix is collision with no render mesh, not a black box in the valley.

`Engine.BlackTexture` is a surface material, not a collision flag. There are 142 mixed-material additive brushes; dropping a whole brush for one black face would remove walls and floors. The 22 entirely black additive brushes fall into two groups:

- **17 zone portals.** Each is a single sheet with actor `PolyFlags=67108873` (`0x04000009`: portal, not solid, invisible). In a top-down render of terrain, props and brush faces these appear as short cross-sections at the buildings. They belong in neither the render mesh nor collision.
- **Five solids.** These have six faces and no portal flag. `Brush173` and `Brush186` span most of the valley length; their outlines cover terrain and cross the road. `Brush245` is a building-sized box intersected by later subtractive brushes. `Brush23` and `Brush39` are smaller closed solids. The overlay establishes that these are construction volumes rather than portal sheets; it does not establish which of their faces survive in the compiled map. The additive pass omits all five instead of creating uncarved walls or floors across playable space. Reevaluate them after ordered subtraction.

UVs come from the polygon's local `Origin`, `TextureU` and `TextureV` and the dimensions of the exported TGA. When a shader exports a diffuse texture, the converter uses that texture. A brush texture named `Package.Group.Name` is read from `out/<Package>/<Group>/<Name>.tga` (the layout `umodel -groups` writes) before `out/<Package>/Texture/<Name>.tga`. `Engine.BlackTexture` is intentionally black. A missing texture leaves the material named but untextured. The standalone mesh JSON references textures relative to `.tools/kf1/`.

These road and facade references are direct texture objects from the original `.utx` packages. The map's import table identifies `Architecture_T.utx` and `Architecture_T2.utx`; both ship in the full KF1 Steam install. Their texture exports also refer to optional detail textures (`Detailtextures_T.Detail_DH_035` and `Detailtextures_T.Detail_003` respectively); the port uses the original base diffuse.

| Package file | Object within the package | TGA size |
| --- | --- | --- |
| `Architecture_T.utx` | `Rooftops.concreteroof` | 1024×1024 |
| `Architecture_T2.utx` | `Plaster.Stucco_1480_colored` | 1024×1024 |
| `KillingFloorLabTextures.utx` | `LabCommon.Door_Inset` | 256×1024 |
| `KillingFloorTextures.utx` | `LondonCommon.ConcreteFloor` | 1024×1024 |
| `KillingFloorTextures.utx` | `LondonCommon.LondonStreetTarmac` | 512×1024 |
| `KillingFloorTextures.utx` | `LondonCommon.PaintFleckedWindow` | 1024×1024 |
| `Landscape_T.utx` | `Soil.earth_1051` | 1024×1024 |

Export each with `umodel -path=<scratch> -export -groups -out=<dir> <package> <object-name> Texture`, where `<object-name>` is the final component of the object path. Copy the resulting group folders into `.tools/kf1/out/`, run `prepare --csg`, then rebuild and install the pack. The two Architecture textures restore diffuse to 462 roof and 90 stucco faces on additive brushes. Tarmac and `Door_Inset` are non-square, so their horizontal and vertical texture coordinates must be divided by different dimensions.

The six matched views in `.tools/kf1/oracle/replay-brush-after/` show the asphalt grain between the road markings, the concrete under the roadside structure, and the recovered facade behind the boardwalk. `road-and-lake.jpg` puts the native game, the static-slot build and the brush-texture build side by side. The roof and stucco materials are the only changed brush bindings; brush indices, vertices, collision and generated placements compare exactly. The tarmac fins still obscure part of the road, and the remaining gray decal backgrounds require the original blend mode.

## Layout

The terrain is a bowl about 12,000 units across. The 12 `PlayerStart` actors form a ring near the center around (0, -1,500), the 157 `ZombieVolume` actors ring the valley edge and the 4 `ShopVolume` actors sit at the sides.

## Reading the footage

Everything from here to [Where the footage and the KF1 export disagree](#where-the-footage-and-the-kf1-export-disagree) is the KF2 rebuild, read from the playthrough frames. It records how the valley reads and what sits where; it is not a spec, and the KF1 export above is what gets built. Frame numbers are `tools/kf2_mountain_pass_frames/frame_NNNN.jpg` shortened to `f0NNNN`. A frame named individually was re-read at full resolution. A range was read at contact-sheet scale only: it means the feature recurs across that stretch, and any single frame inside it is unverified. Several claims that looked solid at contact-sheet scale did not survive full resolution, and they are called out where that happened so nobody re-adds them.

### Scale

The frames cannot give heights, so heights come from the export and the footage only gives a sense of scale.

- The one metric in the frames is the HUD's top-left `TRADER` readout: the straight-line distance to the Trader Pod in meters. Across the frames read at full resolution it runs from 5 m inside the pod (`f0736`) to 147 m deep in the brick building (`f0027`), with open ground in between (`f0525` 13, `f0168` 17, `f0744` 21, `f0486` 22, `f0357` 30, `f0519` 34, `f0132` 52, `f0378` 54, `f0322` 56, `f0331` 61, `f0060` 92, `f0891` 98, `f0628` 103, `f0003` 114).
- The HUD gives a bound on KF2 distances, not a survey of KF1: the pod relocates between waves and the two maps differ. The KF1 bowl spans about 12,000 Unreal units, or 462 Megabonk units. Megabonk units are not meters.
- The terrain grid spacing is 64 Unreal units (2.464 Megabonk units). The heightmap's raw range of 13,148 to 39,055 gives 6,477 Unreal units of relief, about 249 Megabonk units.
- Where a prop height is quoted below it is a ratio against the player, taken as 1.8 m, and the player is only visible in third person at the end of the run (`f0905`, in a `POLICE` vest), so every such number is rough.

## Terrain and the valley

The playable area is one enclosed valley bowl: a road and building complex on the valley floor, open grassy pine hillsides climbing off it, and a rocky ridge enclosing the whole thing.

- The spawn is a grassy pine clearing on a slope, with worn dirt in the grass and a tan building visible through the trees downslope (`f0003`). This is where `WAVE INCOMING` fires at the start (`f0001`-`f0006`).
- From the clearing the ground drops to the road and rises behind it to a rock ledge; descending that ledge onto the highway is the run's best single overview, with the road winding away below, a metal guardrail and a streetlamp, and the hazy lake and mountain ring beyond (`f0132`).
- The hillsides are grass over rock, with large rounded weathered boulder outcrops rather than sheer faces (`f0116`, `f0132`). Green grass on the upper slopes, dry yellow grass on the valley floor (`f0144`, `f0519`).
- One area is a burned pine stand: blackened silhouetted trees with glowing embers in the trunks, ash-white ground cover and yellow dead grass (`f0091`). This is the only bleached ground in the run.
- There is no snow. Ground that reads white at thumbnail scale is haze, ash or a transient whiteout: `f0896` is white-flooded where `f0891` a few seconds earlier shows green grass in the same place, and `f0116` is green grass under a pale hazy sky.

## The road, its tunnels and its bridges

An asphalt two-lane road is the spine of the valley floor, the only paved surface the run shows, and the built complex sits along it.

- The road's reference shot: two parallel yellow center lines and solid yellow edge lines, the rectangular tunnel portal ahead, a dark SUV with a roof rack on the verge, a green dumpster, a red hatchback, a bent-arm streetlamp, a low X-braced metal railing, and a brick perimeter wall topped with spiked anti-climb fence against the rock cliff (`f0015`).
- W-beam metal guardrail runs along the road edges (`f0132`, `f0241`), with wooden rail fencing on the verge at the lay-by (`f0628`).
- Tall tan concrete retaining walls hold the road against the cliffs, and their crests carry large boulders and panels of fence (`f0013`, `f0015`). Hay bales are only verified stacked at the road edge at the tunnel end (`f0891`); the hay-bale-topped walls logged from contact sheets do not exist, see [Unresolved](#unresolved).
- The road runs through a rectangular concrete tunnel portal set in a tan wall built into a rock cliff (`f0013`, `f0015`), and through a wider box-section underpass: square tan columns, low concrete median blocks with lit base strips, an internal ramp, and parked and wrecked cars inside (`f0357`, `f0382`). Both openings are rectangular; neither is arched.
- Large cylindrical outfall pipes are set in a tan retaining wall above a concrete drainage flume: a stepped concrete channel with metal handrails running alongside the road between rock outcrops (`f0053`-`f0065`, best `f0060`).
- Where the road crosses the drain it has a black metal bridge railing with an X-truss pattern, beside a brick boundary wall topped with spiked anti-climb fence (`f0744`).
- A tall tan concrete wall carrying the tunnel portal and a small lit doorway closes the built end of the road, with boulders above it and the rock cliff behind (`f0015`, `f0891`).
- The road's other end is a lay-by against a tan cliff: a low flat-roof building, a shipping container, a streetlamp, parked and wrecked cars and picnic tables on the verge, all in one view at 103 m (`f0628`).

## Buildings and interiors

Two built groups: a brick complex against the hillsides, and the wooden lake complex.

The brick complex, entered from the road side:

- A sunken concrete terrace or plaza with low retaining walls, steps and ramps sits at the base of the brick buildings (`f0331`).
- Interiors are brick and painted brick with bare concrete floors and ceiling fluorescent tubes: corridors, gray steel double doors, and wooden stairs with yellow nosing strips (`f0027`, `f0021`-`f0052`).
- Signage is stenciled and neon, and mixes French and English: a red neon `<SORTIE>` exit sign over a doorway (`f0027`, `f0736`), a `STOP CLONING` stencil whose `O` is a red bullseye (`f0351`), a red-and-black `DANGER HIGH VOLTAGE KEEP OUT` board and a `NO SMOKING` board reading "violators are subject to termination" on the stairwell brick (`f0031`, `f0042`). The contact-sheet reading of the second sign as `NO DISCARDING` was wrong.
- Room details: a red-and-white striped fire-equipment cabinet (`f0351`), stacked wooden pallets against a wall (`f0031`), scattered newspapers on the floor (`f0027`), red light wash on ceilings, and a small tiled room holding a red flesh mass (`f0157`, contact-sheet only).
- A cyan-glowing trader unit stands inside the brick complex, set against the brick in an open court (`f0031`), so the complex holds its own shop point as well as the pod sites outside it.
- Doors are weldable KF2 doors, which is why an `[E] TAP OPEN/CLOSE, HOLD EQUIP WELDER` prompt appears (`f0351`).

The lake complex, on the valley floor:

- A raised wooden boardwalk and observation-deck network over a hazy lake: plank walkways, post-and-rail balustrades, stairs, with mountains beyond (`f0168`); picnic tables, a lamppost and a graffiti'd shed appear across the surrounding stretch (`f0160`-`f0196`).
- The Trader's outdoor vendor spot is next to it: a rusty two-tone VW camper van, a red-and-white striped patio umbrella, bistro chairs and a cafe table on dry grass against a graffiti'd brick wall (`f0144`).

Small outbuildings sit at the base of the cliffs: a brick-and-corrugated storage shed with a lit interior and a concrete threshold ramp, a yellow hatchback beside it (`f0525`), and a dark corrugated shed nearby (`f0526`, contact-sheet only).

## Walls, fences and gates

- A brick perimeter wall runs along the highway, with chain-link and spiked anti-climb fencing above it in places (`f0013`, `f0015`, `f0744`).
- Fence panels also stand on the crest of the tan road retaining wall, and anti-climb fence caps the cliff-side wall at the lay-by (`f0015`, `f0628`).
- The only gates are the weldable steel doors in the brick complex, not gates in the fence line (`f0351`).

## Vegetation

- Conifers throughout: tall spruce or fir on the slopes and scattered specimens on the valley floor (`f0003`, `f0322`, `f0628`).
- Grass is the ground cover everywhere the road and buildings are not, green on the slopes and dry yellow on the floor (`f0116`, `f0519`).
- One burned stand of blackened pines (`f0091`).
- At least one deciduous tree among the conifers, at the cliff-base shed (`f0525`).
- Fallen logs lie on the forest floor and across the hillsides above the road (`f0502`-`f0510`, `f0701`-`f0702`, unverified at full resolution).

## Vehicles, debris and camp props

The road is dressed as a disaster scene rather than a clean highway.

- A landmark cluster on the grass beside the road: a rearing-horse equestrian statue on a tall stone pedestal, a white `SAMU de PARIS` / `MEDECIN` ambulance with a blue lightbar, a police car, and a tan-camo six-wheeled armored personnel carrier (`f0378`, `f0466`).
- Parked and abandoned vehicles: police cars with blue lights (`f0382`, `f0276`-`f0291`), a box truck or box trailer (`f0017`-`f0019`, `f0382`), sedans and hatchbacks, a pickup at the tunnel mouth (`f0891`).
- Wreck clusters: burned-out sedans and an overturned white cylindrical tanker trailer with a red stripe, among pines on a slope (`f0486`, `f0482`-`f0491`); a red hatchback on a concrete pad at the bridge (`f0744`); a green hatchback on the verge at the lay-by (`f0628`); a red car wreck at the tunnel portal (`f0013`).
- Camp props on the grass near the cliff base: a plank bonfire built inside a ring of large boulders, giving off black smoke, with two wooden picnic tables beside it and the yellow hatchback beyond (`f0519`).
- Green waste dumpsters by the road and at the built end (`f0013`, `f0015`, `f0718`-`f0750`).
- A crashed aircraft lies on the pine hillside: a dark fuselage with its tail fin among the trees, beside a worn dirt footpath (`f0322`).
- A crashed plane, a statue and an ambulance together mean the valley reads as a disaster site, not empty wilderness; the prop density along the road is what makes the map read as a pass rather than a field.

## Trader spots

KF2 drops the Trader Pod at a different site each wave, and four distinct ones appear, which is the closest the footage comes to corroborating the export's 4 `ShopVolume` actors:

- A rocky hilltop overlook above the lake: a weathered dark rock ledge with grass, hazy peaks beyond, the pod marked by a teal beacon beam (`f0116`, `f0124`). Chain-link fence is reported across this stretch (`f0116`-`f0150`) but not confirmed at full resolution.
- The outdoor vendor spot with the VW van and umbrella (`f0144`).
- An enclosed pod interior: gray block-wall corridors with glowing cyan guide lights, concrete counters and benches, red-lit doorways, a blue glowing trader door unit and a red neon `<SORTIE>` over the exit (`f0730`-`f0739`, `f0752`-`f0760`, best `f0736` and `f0729`).
- The low flat-roof building at the road's lay-by, its trader door glowing cyan (`f0628`).

Two further indoor cyan `USE TRADER` wall kiosks are reported at contact-sheet scale (`f0339`, `f0527`), alongside the verified unit at `f0031`.

## Map edges

The valley reads as closed on every side, which is what keeps a wave from running off the map:

- A hazy ring of mountains and ridgelines sits behind everything at eye level from the high ground (`f0116`, `f0132`, `f0628`).
- A lake fills one side of the valley floor, with the boardwalk complex out over it (`f0168`, `f0132`).
- Tan rock cliffs pinch the road into passes, and fencing closes those passes (`f0013`, `f0628`, `f0744`).
- Nothing in the run shows a visible wall or skybox seam; the edges read as terrain and haze rather than geometry.

## Waves, spawns and the boss

One run, four waves then the boss, with the wave counter read directly from the HUD:

- Wave 1 of 4: `f0027` (32 left, in the brick interior), `f0091` (7 left, burned stand), `f0116` (0:56 inter-wave timer at the overlook).
- Wave 2 of 4: `f0322` (0:39, plane hillside), `f0351` (0:10, `STOP CLONING` room).
- Wave 3 of 4: `f0519` (0:50, bonfire camp).
- Wave 4 of 4: `f0628` (32 left, the lay-by), `f0729` (score overlay open, `WAVE 4/4`).
- Boss wave: the intro card names `The Patriarch`, "once a brilliant scientist, until he became his own greatest creation" (`f0793`), the HUD reads `WAVE FINAL / BOSS` with his health bar top-center (`f0891`), and the `VICTORY` banner is up by `f0896` and still up at `f0905`, persisting to the last frame `f0910`.
- The boss fight is on the open highway at the tunnel-portal end, around the rectangular portal, the hay bales, the boulders and the parked vehicles (`f0796`-`f0891`, best `f0891`). It is not an enclosed arena, and no gated fight space exists anywhere in the run.
- Waves arrive across open ground from every direction rather than through fixed corridors: enemies come up the hillside to the player (`f0071`-`f0083`) and out along the road, consistent with the 157 `ZombieVolume` actors ringing the valley edge, though the footage cannot verify that count or their positions.

## KF2 look

Treat all of this as KF2's look, not KF1's, per the caveat in [Playthrough reference footage](#playthrough-reference-footage).

- Warm low sun, either dawn or dusk, with the valley filled by a strong ground haze that flattens distance and turns the far mountains into flat silhouettes.
- Pale, nearly white overcast sky on the high ground; the sky carries almost no shape and is not a reliable reference for the KF1 sky.
- Palette is muted tan and ochre rock, desaturated green grass, dry yellow grass on the floor, gray concrete, red brick, dark green conifers. The only saturated notes are the red neon and the cyan Trader beacon.
- Textures are worn and stained throughout: graffiti on brick, wood and trailers, rust on vehicles, blood and scorch on floors.
- Signage mixes French and English: `SAMU de PARIS`, `MEDECIN` and `SORTIE` sit alongside `STOP CLONING`, `NO SMOKING` and `DANGER HIGH VOLTAGE KEEP OUT`, so the valley reads as a French or Swiss alpine pass. KF1 gives no such signal and the KF1 build should not import it.

## Where the footage and the KF1 export disagree

The KF1 export is authoritative and the footage loses every argument here; the disagreements are recorded rather than resolved.

- Far-south brushes. The export has an additive-brush group at Y about -10,000 to -12,000, far south of the terrain, and brush Y reaches -12,288. Nothing in a full 16-minute run leaves the bowl, so the footage neither shows nor contradicts that group. It stays in the export as out-of-bounds or filler geometry and should not be rebuilt from a frame.
- Brush X and Y range. Brushes span X -5,856 to 9,536 and Y -12,288 to 4,032, an asymmetric extent, while the frames show one enclosed bowl with no second district off to one side. The frames cannot see underground or indoors systematically, so the export's range stands.
- Spawn. The export has 12 `PlayerStart` actors in a ring near (0, -1,500); KF2 has a single spawn point in the pine clearing (`f0003`). The footage shows one spawn because one player spawned once, so it cannot confirm or deny the ring. Build the ring from the export.
- Enemy spawns and shops. The footage corroborates the shape of the export's intent (waves from the valley rim, four trader sites) without confirming either count.
- The `BlackTexture` brushes. The footage gives no evidence about the `BlackTexture` brushes; their classification comes from the KF1 export (see [The BSP](#the-bsp)).
- The lake. KF1 Mountain Pass has no lake. The export has no `bWaterZone` on any of its 11 `ZoneInfo` actors, no water texture beyond the `25Tex.Common.WaterSplash` particle, and one stream mesh: `GUP-Stream` at (-2580, -228, -8). The boardwalk the footage shows is KF1's one `GUP-ViewpointPlatform` at (-3504, 4656, -64), with its `StreeLamp` at (-3970, 4309), its `GUP-PicnicBench` at (-3236, 4328), its `GUP-CamperTrailer` at (-3176, 3720) and the guardrail ends, trash cans and sign poles of the same cluster, and KF1 fills the valley floor below it with fog rather than water. The hazy lake the footage shows out under that boardwalk is a KF2 addition. `lake` in the pose list is this boardwalk.
- The lake's position relative to the road. Both are on the valley floor: the stream sits between the two `ShopVolume` actors at (-1336, -3432, 192) and (-4896, 2436, 192), and the boardwalk sits at the low end of the bowl at (-3504, 4656, -64). Settled by the export's mesh positions, which is what the pose table uses.

## Unresolved

Claims that survived only at contact-sheet scale, so they are recorded as open rather than as fact:

- Whether the road's built end is a warehouse with garage-door openings. `f0241`, `f0261`, `f0296` and `f0300`, logged from contact sheets as showing it, at full resolution show a Siren beside the guardrail, and grassy slopes with boulders. What is verified there is the tall tan retaining wall with the rectangular portal (`f0015`, `f0891`). Resolved by a full-resolution read of `f0235`-`f0300`.
- Whether the road's retaining walls are topped with stacked hay bales. The crests at `f0013` and `f0015` carry boulders and fence panels. Hay bales are verified only at the tunnel end (`f0891`). Resolved by the same full-resolution read.
- Whether chain-link fence runs up the rock cliffs to close the passes, and whether the overlook ridge is fenced. Both are contact-sheet observations only, at `f0116`-`f0150` and around `f0218`. Resolved by reading those frames at full resolution.
- Whether the brick complex is roofed or open to the sky. `f0031` lights a walled brick court with hanging fluorescent tubes under a black void, which could be a ceiling in shadow or open sky at this hour. Resolved by a frame where the sun is on that volume, or by the KF1 brushes for the same rooms.

Open questions:

- Whether the KF1 map has the burned pine stand, the crashed plane, the statue-and-ambulance memorial and the armored personnel carrier, or whether those are KF2 additions. Resolving it needs the KF1 static mesh and skin lists matched to the frames, which is the texture-mapping TODO below. The lake boardwalk was the same kind of question and is settled: see [Where the footage and the KF1 export disagree](#where-the-footage-and-the-kf1-export-disagree).
- Whether the brick complex is one building or several, and how its interior levels stack. The frames show corridors, stairwells and a sunken terrace but never the building from outside as a whole. Resolved by the KF1 brush geometry, which has the wall and floor slabs, or by a second video angle.
- How many trader sites the map actually has. The pod appears at four distinct-looking places, which matches the export's 4 `ShopVolume` actors, but the cyan trader unit inside the brick complex (`f0031`) and the reported wall kiosks (`f0339`, `f0527`) may be a fifth and sixth, or may be decorations at the four. Resolved by comparing pod and kiosk positions with the `ShopVolume` locations once the level is placed.
- Whether those KF2 trader sites sit where the four `ShopVolume` actors are. Comparing them would say whether the KF2 shop spots still match the KF1 shop rooms.
- Whether the trader pod sits on the rocky overlook because that is high ground or because it is a defined shop zone; the frames cannot tell, and it matters for where to put shrine spots. The KF1 `ShopVolume` placements answer it directly.
- The height of the retaining walls and the boardwalk above the ground. No frame gives a clean side elevation against a known reference. Resolved by the heightmap plus the BSP floors once the BSP is rebuilt.
- The fallen logs at `f0502`-`f0510` and `f0701`-`f0702`, and the horizon crane at `f0376` and the overhead girder at `f0428`-`f0429`, which were reported from contact sheets and are uncertain even at that scale. Resolved by a full-resolution read of those ranges.

## Converting the export

`uv run scripts/kf1_mountain_pass.py prepare` checks the T3D hash and writes `.tools/kf1/mesh.json` (terrain, static meshes, additive brush faces, perimeter walls and combined terrain/brush collision) and `.tools/kf1/kf1-mountain-pass.mblevel.json`, the level that loads the map as described in [Previewing the level in game](#previewing-the-level-in-game), in about five seconds. `--csg` swaps the additive brush faces for the boolean skin of [Ordered subtraction](#ordered-subtraction) and takes about eight; that is the map the installed pack holds, so a box rebuilding the bundle runs it with the flag. `verify-export` only checks the hash. `terrain-inventory` writes `.tools/kf1/terrain_layers.json` and prints the table in [Terrain layers](#terrain-layers). The walkable outline, perimeter walls, floor lookup, glTF accessor reader and the `object.place` edit builder live in `scripts/level_geometry.py`, shared with `scripts/conker_colors.py`; the Conker script keeps thin wrappers that bind its own kill floor, pit floor and anchors.

- **Coordinates.** `world_point()` maps Unreal X, Y, Z to Megabonk Z, X, Y without reversing winding. The [KF1 human pawn](https://github.com/InsultingPros/KillingFloor/blob/HEAD/KFMod/Classes/KFHumanPawn.uc) has a standing collision half-height of 50 Unreal units. Matching its full height to the [3.85-unit Megabonk player capsule](thps-warehouse-layout.md) gives 0.0385 Megabonk units per Unreal unit. At the center of the tarmac face on `Brush29` the road is 401 Unreal units above the heightmap, or four standing players high. This measures deck to terrain, not clear headroom under the deck.
- **Rotation.** Rotators are 65536 units per turn, applied as roll about X, then pitch about Y, then yaw about Z. The roll sign is unverified; it only matters for the few tilted props.
- **Meshes.** umodel writes glTF as Y up, meters, with Unreal Y and Z swapped (`ExportGLTF.cpp`, `TransformPosition`), so a vertex returns to Unreal units as `(x, z, y) * 100`. Multiply `DrawScale3D` by the uniform `DrawScale`, then rotate and translate. The axis swap reverses winding. [Static mesh material sources](#static-mesh-material-sources) explains section lookup and actor skin overrides. A texture with cutout alpha supplies its own mask; unresolved static materials carry their glTF fallback color as vertex colors so the vertex-tint shader can display it.
- **Vehicles.** The cars (`London_police_car`, `LanciaStatic1`, `LondonCabASE`), trucks (`ArmyTruck`, `GUP-Lorry1`), `TWBus`, `Ambulance` and `GUP-CamperTrailer` render 1.2 times larger than the common scale (`VEHICLE_SCALE`), applied by `enlarge_vehicles` before the meshes are unpacked. A lorry's cab doors and cargo doors are separate actors, so they move out from their nearest lorry by the same factor and stay attached. At equal depth from the camera, a police car measured 4.39 units against Tony's rendered 3.2 before the change, so the common scale itself was left alone. The broken helicopter keeps the common scale.
- **Terrain.** 256 by 256 samples, 64 units apart, centered on the origin (sample 128 at 0), height `(value - 32768) / 256 * 64`. The 12 `PlayerStart` actors rest 34 to 43 units above this surface, which confirms the fitted scale. Its surface comes from the level's terrain layers rather than a flat tint; see [Blending the layers in the port](#blending-the-layers-in-the-port). It draws only the quads `QuadVisibilityBitmap` marks; see [Which quads the terrain is allowed to draw](#which-quads-the-terrain-is-allowed-to-draw).
- **Anchors.** The first `PlayerStart` is the spawn. The `ZombieVolume` farthest from it that has a floor and is reachable is the boss spawner, which is a stand-in until the boss area is chosen by hand. `ShopVolume` actors become shrine spots, `KFAmmoPickup` actors power-up spots and `KFRandomItemSpawn` actors chests. Every anchor needs a terrain or brush floor within 100 Unreal units.
- **Grounded spots.** Combined collision leaves 1 of 157 zombie volumes, 1 of 14 ammo pickups and 3 of 14 item spawns without a floor in reach. Those anchors are reported and skipped.
- **Walkable spots.** `geometry.walkable_reach` flood fills the same combined collision outward from the spawn's floor, and `make_level` keeps only the anchors that fill reaches, so no shrine, power-up, chest, spawn or boss portal lands in a room the player cannot walk out of. The fill walks 2-unit cells at 8-connectivity and treats each cell column as a stack of standing levels: surfaces within 0.5 units of each other in one column are the same floor, a column holds at most six, and two levels in one column connect when their height difference is within the pawn's 1.925-unit step. A move to a neighboring cell is blocked when a face spanning their shared edge rises more than a step above the higher of the two floors and falls more than a crouch (2.0 units) below the lower one, so a wall closes the move while a low ledge or a rail does not. The low point matters because BSP faces have no thickness: a face that starts below the floor you are standing on is a wall rising out of it, not a step up. Diagonal moves need both orthogonal corridor cells and both corner edges open, and a drop of more than 5 units is not walked off. The seed snaps to the nearest floor column and to the level nearest the authored spawn height. `prepare` prints every anchor it drops with its reason, and the fill adds about a second to the run. In the current map it finds 6 of 157 zombie volumes and 2 of the 4 shop volumes unreachable.
- **Buried spots.** A floor the fill reaches is still no good if the generated terrain covers it, because that terrain, not the BSP, is the surface the player collides with in game: the pack draws the heightmap as its own mesh. `make_level` rejects a spot more than 1 unit under the terrain surface at its XZ and reports it as `buried under the terrain`. This is the case the BSP fill cannot see on its own: the `ShopVolume1` pod floor sits at 6.16 in the collision while the terrain over the same spot is 34.62, so its shrine would have stood 28 units underground. `ShopVolume0` and `ShopVolume3` are the other two losses, both shed roofs about 8 units above the surrounding ground with no stair or doorway brush in the collision to climb them, so nothing reaches their interiors. `ShopVolume4` is the only shop that becomes a shrine spot; the rest of the shrine spots come from the grounded `PathNode` actors, taking the node farthest from the spawn, the boss and every spot already chosen (see [Interactable density](#converting-the-export)).
- **Steep spots.** A floor the walkability fill reaches is no good if the player slides off it, so `make_level` also asks `geometry.floor_slope` for the tilt of the collision face an anchor rests on and rejects anything over 30 degrees, reporting `the face it rests on is too steep to stand on`. The limit comes from dropping the player on 42 faces of known tilt in game: every face of 20 degrees or less held him in place, faces from 22 to 26 held him in most drops, and from 30 degrees most drops slid, the farthest 57 units downhill. Thirty degrees sits above the steepest face any kept anchor rests on, 24 degrees, and below the faces the probes pushed him off. The one anchor the rule removes is `KFAmmoPickup4` at `[169.27, -2.99, -98.51]`, the anchor the drop probe caught: the collision does cover it, with exactly one upward face, but that face is a 35.8 degree brush slope on 2.8 and 4.3 unit edges whose own height changes 0.73 units across the player's 1.2 unit footprint, against 0.53 at the steepest of the kept anchors. Dropped there the player left the spot and came to rest 17 units below it and 5 units east, on the valley floor under the hole. Nothing within 1.5 units of it is flatter, so the spot is skipped rather than nudged. The rule keeps a player in the world rather than at the exact coordinates: after it, all 18 written anchors hold a drop from 20 units above the floor, and the steepest of them, a 23.9 degree shrine floor, still slides the player 6.9 units downhill.
- **Interactable density.** The targets are the base game's `SpawnInteractables` counts per stage, 46 chests (`CHEST_COUNT`) and 14 shrines (`SHRINE_TOTAL`), because Mountain Pass is far larger than the Warehouse budget it started with (9 chests, 8 shrine spots, 2 to 3 extra Charge Shrines). They are starting values for playtesting, not measured optima: change the constants and rerun `prepare`. Shady Guy is a guaranteed kind here (Warehouse and Conker keep the shared `GUARANTEED_SHRINE_KINDS`, so their output is unchanged), so a run holds 5 guaranteed shrines plus 9 Charge Shrines (`extraShrines` and `extraShrinesMax` both 9) for 14 in total, drawn from 15 spots, one more than the run needs. Chests come from the reachable `KFRandomItemSpawn` actors first, then from `PathNode` actors by the same farthest-point rule as the shrines, and each keeps `CHEST_SPACING` (8 units) from every other chest, shrine, power-up, the spawn and the boss spawner; an authored chest too close to one is reported as `too close to another placement`. The level carries 46 chests with this export. The three trader buildings, `VENDOR_COORDINATES` (137, 3, -168), (-157, 18, -9) and (-133, 13, 191), are snapped to the floor under the same checks as every other anchor and written to `vendorSpots`, a pool kept apart from `shrineSpots` so no other shrine kind can stand in a trader building and poke through its roof; a coordinate that fails is reported as `Vendor (x, y, z): <reason>` and appears in neither list. The mod places one Shady Guy on every vendor spot each run, independent of the shrine plan and kind ranges, and gives each a rarity drawn uniformly from Rare, Epic and Legendary out of the same seeded stream as the shrine plan, so a run holds up to three vendor Shady Guys plus the guaranteed one from the shrine budget. The 15 shrine spots now exclude the vendors, so the filler loop counts only `shrineSpots`. The level sets `randomizePlacementsEachRun`, because the mod otherwise seeds its shrine and power-up placement streams from the level's unset `seed` and every run repeats the same layout; with it the streams are re-rolled each run, so the power-ups and shrines vary within their spot lists. All three pass on this export, so none is skipped.
- **Dark border.** The terrain draws only the quads its `QuadVisibilityBitmap` marks, and collision is removed from quads more than `BORDER_MARGIN` from any drawn one (see [Undrawn ground beyond the border is a chasm](#undrawn-ground-beyond-the-border-is-a-chasm)), so the player can walk only the margin beyond the drawn area. A spot more than `BORDER_MARGIN` (10 units, tunable) from every drawn quad is reported as `beyond the dark border` and dropped, for shrines, vendors, power-ups and chests alike. The margin is what keeps two trader buildings: (137, -168) and (-157, -9) stand on undrawn quads 7.4 and 4.9 units from drawn ground, while the invisible-floor egg point (4, -284) is 44.6 units out. No placement on this export lies within 54 units of that point. The border is measured from drawn quads, not from the heightmap edge, so it does not by itself prove a spot is not over a drop; the floor, buried, reachability and steepness checks do that.
- **Level fields.** Only fields the Conker level already writes are used: the placeholder one-cell `grid` that a from-scratch level requires, plus the `packs` entry and the `bundle:kf1/MountainPass` placement that load the map; see [Previewing the level in game](#previewing-the-level-in-game). The level also sets `pitRecoveryDamage`, which is what turns pit recovery on for the run, at the same 15 the Conker Colors level uses, and `pitRecoveryInland`, which returns the player past the lip instead of onto it; see [Pit recovery returns a player inland of the lip](#pit-recovery-returns-a-player-inland-of-the-lip).

### Pit recovery returns a player inland of the lip

A player who drops into a pit is returned by the kill floor watcher rather than killed, because returning him costs 15 health instead of ending the run. Without `pitRecoveryDamage` the watcher kills anyone below the floor outright, and a body that comes to rest on a pit ledge above it is simply stuck there.

The return point is not the spot he last grounded. That spot is the lip he fell over, so returning him there drops him back into the hole. With `pitRecoveryInland` set, `PitRecovery.InlandRecoveryTarget` instead heads from the fall point through the last safe feet point and tries candidates past that point at decreasing distances (`OvershootDistances`, 12, 8 and 4 units), asking a delegate whether standing ground exists at each one and taking the first that does; when no candidate has ground it returns the authored spawn. Falling to the east of the safe point therefore puts the candidates to its west, and the other way around. A fall straight down from the safe point (under half a unit of horizontal travel) has no usable heading and goes to the spawn.

The delegate is a downward raycast from well above the candidate onto the ground layer, the same probe style the watcher already uses for its support check, and it judges a candidate by the same two values that check uses: at least 2 units above the kill floor, with a surface normal at least 0.7 up. The choice of point lives in a pure function that takes no Unity types, so the heading, the overshoot order and the spawn fallback are covered by `tests/MegabonkLevels.Tests/kill_floor_tests.cs` without the game.

`pitRecoveryInland` is opt-in so that Conker Colors, and chest recovery on any level, keep returning to the last grounded point verbatim through `PitRecovery.RecoveryTarget`. It requires `pitRecoveryDamage`; see [level-format.md](level-format.md).

What this does not settle is which lip the player fell over when he slid a long way before reaching the floor: the heading is a straight line from where he landed below the floor, so a candidate that reads as "no ground here" falls through to the next distance, and then to the spawn. Whether a player recovered at the west chasm should instead be returned toward the drawn shelf at `(-288, -38.7, 90)` is open, see [What the ring has to catch](#what-the-ring-has-to-catch).

## Previewing the level in game

The game never reads `mesh.json`. Its one terrain mesh, 1,810 static mesh placements and 345 brush meshes live there only until `task kf1:pack` packs them into the `kf1` AssetBundle, so the map shows only with that pack installed (`task kf1:install`). The generated level declares `"packs": {"kf1": "1.0.0"}` and starts its `edits` with one `object.place` whose payload places `bundle:kf1/MountainPass` at the origin with unit scale, so it is the file to launch:

```sh
task game:editor -- .tools/kf1/kf1-mountain-pass.mblevel.json
```

`DevHarness: load-level` in `BepInEx/LogOutput.log` names the file that actually loaded. `kf1.bundle_placement_edit` builds the placement and `kf1.make_level` writes both additions; `tests/test_kf1_mountain_pass.py` pins them, so no second level file has to be carried between boxes.

### Checking spots in the running game

The harness cannot drive the player. Its `key` and `mouse` verbs inject editor input only, the game's own movement is Rewired, and Rewired reads OS-level input, which `scripts/run.py menu drive` supplies on Linux. On macOS the same input arrives by posting `CGEventCreateKeyboardEvent` to the Wine process id with a two-unit `CGEventSetIntegerValueField` flag, which `menu` does not do; a small Swift helper is enough. Two things make or break it: the Wine window has to be frontmost, because Wine drops key events for an unfocused window, so post a `CGEventCreateMouseEvent` click into the client area first and confirm the frontmost process is `wine` rather than the console; and a key held across runs sticks, so release each keycode again after the run and again after a relaunch. Movement keys are relative to the camera, so park the camera with `camera <x> <y+8> <z-12> --rot 20 0 0` to make the four keys the world axes. What the harness does reach is a drop probe: `teleport` above the spot, `dismiss_offers` so a shrine window is not pausing the run, then poll `state`. A good spot settles with its feet within about two units of the authored floor; a spot the terrain covers leaves the player standing on the terrain 15 to 17 units above where the item would sit. Subtract 1.925 from the reported Y, the distance between the player body's transform and its feet (`TeleportTarget.PlayerBodyOffsetY`), before comparing with the authored floor. Drop from four or five units above the floor rather than placing the player on it: teleporting the body into a brush lets the character controller push it out, and a probe seated inside geometry reads about one unit high, which a natural fall does not. A probe that never falls is ambiguous until the offers are dismissed: what looks like a player embedded in rock can be a paused run. Editor mode has to be off, since a frozen run never falls.

Measured on the current level, all 18 written shrine and power-up spots hold a drop from 20 units above their authored floor: every one ends grounded and none falls away from the spot. None but the two shrines named below ends more than about two units from the authored floor. Two shrines, `[60.4, 11.30, 40.2]` and `[-199.7, 16.91, -47.3]`, stop 8.6 and 6.9 units above it with no drift, so something above the authored floor is holding the player there; see [TODO](#todo). The two sealed pods stand too, which is what makes them a reachability problem rather than a physics one: teleported onto the `ShopVolume0` and `ShopVolume3` roofs the player is supported, and it is the walk out that the fill says does not exist. The buried `ShopVolume1` pod does not: dropped there the player stops 12 units under the terrain surface and stays. The one `KFAmmoPickup` spot at `[169.27, -2.99, -98.51]` fell 21.6 units in game to feet `-24.62` before the steep-spot rule under [Converting the export](#converting-the-export) began skipping it.

### The kf1 pack

The `kf1` bundle holds the whole map as the single asset `MountainPass`. `unity/pack-authoring/Assets/Editor/Kf1MountainPassPack.cs` builds it from `.tools/kf1/mesh.json` with `PackBuilder.cs` and `Kf1Surface.shader`, and `unity/pack-authoring/packs/kf1/manifest.json` is its manifest. Texture paths in `mesh.json` are relative to `.tools/kf1`; the umodel export described in [Recovering the layer textures](#recovering-the-layer-textures) has to be on the building box too.

The id is `kf1`, the `1` recording that every mesh, texture and terrain mask in it comes from KF1's `KF-MountainPass` package. Killing Floor 2 playthrough frames are reference images for the look pass only; no KF2 asset is in the pack, and none could be. It was `kf1preview` until the first install, a name from the throwaway script that produced the first bundle. The id is baked into every saved level that places the map: the `packs` map keys on it and each placement's payload carries `bundle:kf1/MountainPass`, so a level saved under the old id logs `pack 'kf1preview' is not installed` and renders a placeholder cube. Renaming it later means rebuilding the bundle and re-saving or migrating any level shared in between, which is why it changed before the pack was published rather than after.

```sh
task kf1:pack      # on a box with Unity 2023.2.22f1
task kf1:install   # the bundle for this game's runtime, plus the manifest
```

`kf1:pack` needs Unity on the machine that runs it, which is a build-time dependency only ([asset bundles](asset-bundles.md)). `pack:build` resolves the editor from `UNITY_BIN` or `UNITY_EDITOR`, then the Unity Hub CLI, then the Hub's install folders, all for `UNITY_VERSION`; when none of those reach an executable the build stops and names the version it is missing. It builds `windows` and `linux` into `.tools/bundles/<platform>/kf1`, and `kf1:install` picks the one the game's runtime wants: windows under CrossOver and Wine, linux for the native build. One run builds both target platforms, so the editor needs the Windows and Linux build-support modules, `windows-mono`, `linux-mono` and `linux-il2cpp` in the Hub's module ids. The `windows` bundle is the one the game plays on this setup and the one to judge a build by; the `linux` bundle is a byproduct of the same run and is only worth trying if the native player build matters. Every box that builds keeps its own `.tools/kf1` converter outputs current, because the build reads them off disk: `mesh.json` from `prepare` and the `out/` tree from the umodel export, both of which are produced on the box that holds the KF1 install and carried across with the finished bundle. A box that only plays receives the bundle instead.

`kf1:pack` is idempotent. Task gates it on a content checksum of the builder, `PackBuilder.cs`, the shader, the manifest, the converter, `mesh.json` and every `.tga` under `.tools/kf1/out`; a repeat run prints `task: Task "kf1:pack" is up to date` and `--force` rebuilds. The checksums live in `.task/checksum/`, and a build that fails records nothing, so a failing run happens again rather than settling for a stale bundle. `uv run scripts/kf1_mountain_pass.py verify-pack` runs first and names the offender rather than building a pack with holes in it: `material KillingFloorStatics.TruckShader needs texture out/T/TruckOneCanvasDiffuseTGA.tga, which is not under .tools/kf1`. `tests/test_kf1_pack.py` pins the manifest to the pack and asset the level places, pins the builder to the same names, keeps the build local by failing on any ssh or rsync leg, and fails if any source pattern stops matching a file, which would otherwise mean a silent rebuild on every run.

What the build does guarantee is the same result in game, not the same bytes. Two forced builds of unchanged inputs produce bundles with different hashes, because the builder recreates `Assets/Kf1MountainPass/` and Unity re-imports the generated meshes, materials and textures with fresh GUIDs each run; comparing two builds by hash will always look like a change. Compare them in game instead: the committed builder, a rebuild of it, a rebuild after the pack was renamed, and the original hand-built bundle at `.tools/kf1/kf1preview` (the one artifact that keeps the old name, because it predates the rename, and which took its textures through a PNG conversion rather than importing the umodel `.tga` files directly) render the same frame, each pair differing by a mean luma of 0.43 of 255 with under 0.06 percent of pixels differing by more than 15, all of them the animated editor overlay. That comparison has teeth: with the bundle file removed and the manifest left in place, the same camera differs by a mean 52.94 of 255 across 72 percent of pixels, so a pack that renders nothing is not mistaken for a match.

A missing pack does not fail the load, and neither does a pack whose bundle is absent: the placement becomes a placeholder cube either way, so the symptom is the same and only the log tells them apart. With no pack directory at all the line is `Packs: 'bundle:kf1/MountainPass': pack 'kf1' is not installed; using a placeholder`. With the manifest installed but the bundle missing, or holding no such asset, the pack still reports loading, with `0 prefab(s)`, and then `Packs: manifest of 'kf1' lists 'MountainPass' but its bundle does not hold it; not listed in the palette.` followed by `asset not found in its pack; using a placeholder`. Either way the `LiveEdit: spawned` line names the prefab `Missing:bundle:kf1/MountainPass`, which is the quickest way to tell a placeholder from the real map. The second shape is what a bundle transfer that copied only the manifest produces. A box that only plays can be given the bundle with `rsync .tools/bundles/<platform>/kf1` and `task kf1:install` there, the same transfer pattern [gamepadui](gamepadui.md#transfer-thps-content-and-test-the-player-menus) uses for THPS.

What is expected to look unfinished once the map renders: the terrain is one flat untinted surface until the layer masks are blended, some static meshes carry no texture, and BSP faces fall back to their base color.

## TODO

- Try the `linux` bundle against the native player build if that target ever matters; `kf1:pack` produces it as a byproduct and only the `windows` bundle has been played.
- Open the `ShopVolume0` and `ShopVolume3` pods. Their roofs are the only supported surface the compiled map gives them, and KF1's door movers are not in the T3D export, so nothing in the brush world makes a doorway walkable. Either reproduce the movers or leave both spots filtered.
- Two shrines sit higher in game than the floor the converter wrote: `[60.4, 11.30, 40.2]` and `[-199.7, 16.91, -47.3]`, whose drop probes land the player about 7 and 9 units above those floors with no drift. The pack's MeshCollider reaches both, so something above the authored floor is holding the player there and neither its identity nor its source is known. Find out what it is before deciding whether the spots need moving.
- Confirm the roll sign on tilted props.
- Fit the valley haze. The corrected terrain mask still removes the sampled first hits on the spurious left-side lake wall. Re-capture the wedge before fitting the rings, glow, and alpha ramp: the 163, 116, 86 measurement came from the earlier 255-stride build, against 98, 97, 92 in the original. The built materials already carry their authored glow, and the zone fog still has its authored color and range.
- Retake the tone measurements from `kf1shader-stride-fix/`. The `kf1shader-quadvis/` capture sampled through ground that was incorrectly omitted at `spawn`, so its tone-band fog-color share does not measure the corrected apron.
- Decide what to do about the missing lightmass bake. Re-measuring the ground exposure after the `DecoLayers` scatter landed shows the grass was never the gap: over the matched `spawn` ground band the port's ground carries blades and is more green-dominant than the original, the green channel the largest of the three at 16.7% of its pixels against the original's 6.4%. What the port cannot reproduce is baked outdoor shadowing, and it is now the largest remaining exposure error. Sampled as a 3x7 grid over that same band the original's column means run 26 to 40, brightest at its right-hand columns where its bake holds a shadow pool to their left, while the port's run 58 to 74 with no structure; `trader`'s ground matches the original's brightness at parity while carrying 26.1% saturation against 51.9%, so the bake's tint is missing as well as its shading. A cheap candidate is a per-vertex darkening baked from occlusion at convert time, on the same vertex-color channel the terrain weights use; whether that is worth the converter pass, or whether the level should instead carry a handful of authored shadow decals where the original has them, is untried.
- Close the bunker's far end. At `interior` the corridor is open at its far end in the port, so trees and sky show through where the original's run continues dark. The wall or ceiling segment that closes it is either missing from the brush world or culled; which, and whether it is the same gap that leaves that pose's upper region moving between captures, is unconfirmed.
