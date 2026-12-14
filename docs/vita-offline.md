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

Run `uv run pytest tests/test_vita_offline_content.py` to check deterministic output, source rejection, ID validation, and preservation of an existing catalog after an invalid input. This checks the local content build; the catalog is not yet consumed by the playable title.

## Playable starter preview

`task vita:offline` validates the local source snapshot and builds `.tools/vita-offline/megabonk-vita-combat.vpk` as `MBVK00009` (Megabonk Offline Preview). The VPK contains the graybox executable, placeholder LiveArea images, and the same bundled open font used by the Forest title. The catalog stays alongside the VPK. The preview writes run records and diagnostic CSVs to `ux0:data/megabonk-vita-offline/`; the desktop build writes run records under `~/.megabonk-vita-offline-progress.*`. These paths are separate from the [Forest-only title](vita-combat.md#playable-forest-graybox), benchmarks, and desktop game saves.

Run `task vita:offline:desktop` for the SDL2 lifecycle fixture or launch `.tools/offline-desktop/forest-combat` for manual play. Use Cross (Enter) to start, left stick (WASD) to move, right stick (arrow keys) to aim, Square (E) to interact, and Start (Esc) to return to title. Sir Oofie uses an automatic, short-range, multi-target Sword sweep. The Sword uses its reference base damage and attack timings; sweep radius, health, traversal, and enemies use graybox units and rules.

The Tier 1 boss starts the grace period and then the final swarm. There is no exit portal at this tier; the preview records the clear when the run ends in defeat. This follows the [observed Tier 1 portal rule](development.md#custom-tier-cap), while the Forest-only title still uses its terminal portal. The desktop lifecycle check covers title and character screens, generated terrain traversal, a controlled boss kill, final swarm, defeat and retry, and reloading isolated run records beside a seeded Forest-only save. `uv run pytest tests/test_vita_offline_play.py` checks Sword attack timing and near versus out-of-range hits.

An isolated Vita3K run using normal controller input verified boot, Sir Oofie selection, Forest movement, boss summoning, upgrade confirmation, and normal defeat. The run ended at level 5 with 24 defeated; a clean relaunch showed one run, zero clears, and best level 5. The save was byte-identical after relaunch. The boss kill and post-boss clear were verified by the controlled desktop fixture.

The character screen cycles between the two starters with left and right. Fox starts with the Firestaff, a straight-flying single-target bolt that homes on the nearest enemy within its spawn range, and gets his Luck and Evasion modifiers from the catalog. His starting weapon is not in the exported character rows; it comes from the wiki table in the data checkout and is not confirmed against the shipped game. The Firestaff's level-up modifiers come from the weapon's upgrade list in the catalog. Tomes and levelling are shared with Sir Oofie, and Fox's offers never include the other starter's weapon. Desktop checks cover the catalog constants, a Firestaff hit, the offer pool and the selection screen; An isolated Vita3K run with normal controls showed the Fox selection screen and the Firestaff in the HUD, and Fox defeated 4 enemies before dying at 0:07 with 6 health. Start returned to the title. Fox's level-up offers and his saved run record have not been checked in the emulator.

The character screen also selects Forest Tier 1, 2 or 3 with up and down. A tier plays that many consecutive Forest stages, each on a freshly generated map. Stage timers run 10:00, 9:00 and 8:00, and the stage boss has 1x, 2.5x and 5x the first stage's health. A stage boss opens the exit portal only while later stages remain in the tier; the tier's last boss opens none and the run records a clear when it ends in defeat after the final swarm. Taking the portal keeps level, experience, kills, health and every owned weapon and tome. This follows the tier rules in the [map wiki](https://github.com/pythoninthegrass/megabonk_data) and the [observed Tier 1 portal rule](development.md#custom-tier-cap); a played Tier 2 run of the shipped game confirmed that rule for two stages: the stage 1 boss opened a portal to stage 2, the stage 2 boss opened none, the final-boss spawner never became active, and the run continued in the final swarm. Tier 1 has no final boss either. The final boss appears only on Tier 3, from a final-boss portal on its last stage, and the preview does not implement it yet. Tier 3 end-of-tier timing and carry-over of health between stages are not confirmed against the shipped game. The graybox keeps its own stage geometry, enemy health and boss moves. A run record counts a clear only when the tier's final boss falls, and it does not yet record which tier was cleared.

The preview has two playable characters and Forest stages only. Stock stage transitions, the shop and quest state, additional maps and the remaining 19 characters, full item and weapon interactions, and audio still need implementation.
