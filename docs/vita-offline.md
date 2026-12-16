# Vita offline content

The behavioral reference is Megabonk v1.0.69, Windows Steam build `21750826`, depot `3405342`, manifest `446680890915713051`. The local data export is [megabonk_data](https://github.com/pythoninthegrass/megabonk_data) at `093dac234d15b3c7d937a6d33ed4810ea2cc4bc2`. The export identifies itself as v1.0.69 and contains no embedded Steam manifest. The compiler pins the export files by SHA-256 independently of the player's build identity. [OpenBonk](https://github.com/martin2844/OpenBonk) at `5f0d282efdc7d44021d9d50dfb74871a8b8345fd` is a readable gameplay reference; its platform probes and unlock overrides are not stock game behavior.

## Compile the local catalog

With the supported data checkout beside this repository, run `task vita:offline:content`. For another location, set `VITA_MEGABONK_DATA_DIR` to the checkout root. The task reads five JSON files under `src/`. It rejects missing or modified files and only replaces `.tools/vita-offline/content.json` after the full catalog builds. Running it twice from the same inputs produces identical bytes. No game installation, executable, runtime module, art, or save is needed for this step.

The local output indexes data rows by their source IDs and includes quest predicates, known unlock rewards, challenge modifiers, and English localization. It retains disabled rows and item-pool flags so the gameplay implementation can distinguish unused definitions from obtainable content. A missing reward link in this catalog is not proof that a quest pays nothing: some rewards, localization, and event triggers are resolved by game logic. Keep the generated catalog in `.tools/`.

## Progression coverage

| Reference content | Data inventory |
| --- | --- |
| Forest and Desert | Three generated stages each. Tiers 1–3 select one through three stages; the preceding clear opens the next tier. |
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

After generating the header with `task vita:offline:content`, run `task vita:offline:desktop` to build and run the SDL2 lifecycle and sprite fixtures. Launch `.tools/offline-desktop/forest-combat` for manual play. Use Cross (Enter) to start, left stick (WASD) to move, right stick (arrow keys) to aim, Square (E) to interact, and Start (Esc) to return to title. Sir Oofie uses an automatic, short-range, multi-target Sword sweep. The Sword uses its reference base damage and attack timings; sweep radius, health, traversal, and enemies use graybox units and rules.

### Forest progression

Left and right browse Sir Oofie, Fox and CL4NK. Up and down browse tiers. Tier 1 and the two starters are available on a fresh profile. A locked tier or unowned character cannot start a run.

1. In Forest Tier 1, approach the boss shrine and press Square (E). Defeating the boss completes CL4NK's quest and starts the grace period before the final swarm. There is no portal. End the run by dying after the boss kill to record the Tier 1 clear and open Tier 2.
2. On the character screen press Triangle (B) to claim the quest's 2 silver once. Build up 14 silver for the purchase. The preview credits one silver on the first kill and then on the first kill after each 60 seconds of play, shortened by Silver Gain. These credits are banked on defeat. The preview simplifies the stock flying silver pickup and does not model the full quest or shop economy.
3. Browse to CL4NK and press Square (E) to buy him for 14 silver. Once owned, select Forest Tier 2 and confirm with Cross (Enter). CL4NK starts with a Revolver and a shield scaled to the preview's health units. He uses the preview's shared aimed-at-enemies projectile system; his stock passive and full weapon effects remain open.
4. Summon and defeat the Stage 1 boss. Press Square (E) near the opened portal to enter Stage 2. The run keeps its character, level, XP, health, shield, kills, silver and upgrade state while regenerating the map and resetting stage-local enemies, drops and boss state. Arriving as CL4NK completes the Desert quest. The Desert map is outside this preview.

The pinned Windows player marks a tier victory on its last stage boss event; the game-over handler records completion. The CL4NK quest has its own Forest Stage 1 boss trigger. The shipped character asset links that quest and the Revolver, and its serialized price of 8 is multiplied by 1.75 in the shipped purchase logic. Quest rewards are claimed separately from the purchase. The [Windows runtime portal checks](development.md#custom-tier-cap) confirm the Tier 1 no-portal rule and Tier 2 Stage 1 portal; the Tier 2 Stage 2 boss opens no portal. Native `LoadNextStage` stores the live inventory, including XP, health and owned equipment, and player spawn obtains it again. Exact stock shield and HP values immediately after portal arrival have not been measured in a live transition. The Forest-only title still uses its separate terminal portal. The preview's boss health and encounters are graybox tuning. The Tier 3 final-boss route is reconstructed from the wiki and OpenBonk hints; the shipped activation of the final-boss portal has not been observed on a played run.

Tier 3 plays as three consecutive stages. On the last stage the final-boss interact point is usable the moment the stage loads, with no stage boss to defeat first. It uses the graybox shrine prompt `Square: Summon boss`. Interacting generates another Forest layout for the final arena, skips the ordinary openers, and spawns a single boss at ten times the base stage-boss health. The arena has no final swarm or regular spawns, and the HUD marks the stage `FINAL`. Defeating that boss opens the victory exit, and taking the exit records the Tier 3 clear flag on the run record.

A controller run in patched Vita3K verified the full route on `MBVK00009`: CL4NK defeated the Stage 1 and Stage 2 bosses, took both portals, used the Stage 3 entrance on arrival, and beat the final boss. The victory exit showed `Square: Enter portal` and led to `RUN COMPLETE` at level 4 with 59 defeated. After a clean shutdown and relaunch of the isolated portable profile, character selection still showed three clears, up from two in the starting save. The checksummed save record retained the Tier 3 clear flag and both save slots were byte-identical across relaunch. This establishes the preview's route and save behavior in Vita3K; stock Tier 3 portal timing and physical Vita behavior remain unverified.

The offline preview keeps its checksummed two-slot save at the same isolated paths. It reads original aggregate-only records without assigning old clears to specific tiers. Extended records persist tier clears, silver, quest flags and ownership, including purchases made without ending another run. The Tony Forest title still reads and writes its original records.

`task vita:offline:desktop` exercises the menu gates, boss and portal events, one-time quest claim and purchase, and reloading progression beside a seeded Forest-only save. It runs `test_desktop --sprite` with the SDL dummy video and software renderer. That mode renders an embedded 2x2 fixture through `MEGABONK_SPRITE` on a raised Forest cell and checks each texel quadrant and the graybox fallback. The manifest fixture renders distinct synthetic PNGs for each mapped slot and checks graybox rendering when a slot is absent or its file is missing, corrupt, or fully transparent. `uv run pytest tests/test_vita_offline_play.py` checks the preview weapons and Stage 2 carry-over. Fox's Firestaff starting weapon still comes from the catalog's wiki table and has not been confirmed against the shipped player. Additional maps, characters, quests, full item and weapon interactions, and audio remain open.

## User-supplied presentation assets

The port uses optional user-supplied PNGs. Copy `asset_manifest.json` and the PNG files it lists to `ux0:data/megabonk/art/`. Each entry in the manifest's `slots` array names a `slot` and a `file` relative to that directory. `task vita:offline:assets` audits the reference art and writes the frozen manifest to `.tools/vita-offline/asset_manifest.json`. The audit matched exact filenames; the pinned export has no UV metadata for extracting atlas sprites. The generated manifest and user art stay local and are excluded from Git and the VPK.

| Rendered kind | Manifest slots | Frozen manifest |
| --- | --- | --- |
| Selected character | `character.fox`, `character.cl4nk`, `character.sir_oofie`, `character.tony` | Fox and CL4NK have art; Sir Oofie and Tony McZoom use graybox. |
| Forest enemies | `enemy.ghost`, `enemy.ghost_purple`, `enemy.ghost_red`, `enemy.ghost_greater`, `enemy.normal` | Default, purple, and red ghosts have art; greater ghosts and the normalized Forest pool use graybox. |
| Stage and final boss | `enemy.boss` | Both use graybox. The [first Forest stage boss](level-format.md#mixed-bosses-and-lava) is Lil Bark (`EEnemy.Ent1`). The export's `Ent1.png`, `Ent2.png`, and `Ent3.png` are model textures, so they cannot be drawn directly as boss billboards. |
| Pickups and projectiles | `drop.xp`, `projectile.dagger` | XP orbs and Wireless Dagger projectiles use graybox. |
| Portals | `portal.normal`, `portal.final` | Both have art. Normal covers stage transitions and the standalone Forest exit; final covers the final arena entrance and victory exit. |
| Trees | `deco.tree` | The trees drawn in the legacy arena have art. |
| Equipped weapon HUD | `weapon.sword`, `weapon.revolver`, `weapon.firestaff` | All three have icons. The weapon name remains visible with or without an icon. |

The loader skips missing and undecodable PNGs. Fully transparent textures and failed uploads also leave the existing graybox or text visible. The boss shrine, weapon attack effects, upgrade and tome text, counters, clock, and interaction prompts keep their existing presentation; the frozen manifest has no slots for them. Weapon icons are for the HUD.

The desktop fixtures and Vita both decode with the vendored stb_image and upload RGBA pixels. World sprites use the same terrain height as the boxes they replace, including on terraced cells. The renderer submits world geometry, then world billboards with the player sprite last, then the HUD. On desktop, set `MEGABONK_ASSET_DIR` to use a manifest directory. With no manifest directory configured, `MEGABONK_SPRITE` remains available for the single-file player fixture. The desktop build disables SDL text input so the macOS press-and-hold accent menu does not interrupt held WASD movement.
