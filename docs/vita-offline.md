# Vita offline content

The behavioral reference is Megabonk v1.0.69, Windows Steam build `21750826`, depot `3405342`, manifest `446680890915713051`. The local data export is [megabonk_data](https://github.com/pythoninthegrass/megabonk_data) at `093dac234d15b3c7d937a6d33ed4810ea2cc4bc2`. The export identifies itself as v1.0.69 and contains no embedded Steam manifest. The compiler pins the export files by SHA-256 independently of the player's build identity. [OpenBonk](https://github.com/martin2844/OpenBonk) at `5f0d282efdc7d44021d9d50dfb74871a8b8345fd` is a readable gameplay reference; its platform probes and unlock overrides are not stock game behavior.

## Compile the local catalog

With the supported data checkout beside this repository, run `task vita:offline:content`. For another location, set `VITA_MEGABONK_DATA_DIR` to the checkout root. The task reads five JSON files under `src/`. It rejects missing or modified files and only replaces `.tools/vita-offline/content.json` after the full catalog builds. Running it twice from the same inputs produces identical bytes. No game installation, executable, runtime module, art, or save is needed for this step.

The local output indexes data rows by their source IDs and includes quest predicates, known unlock rewards, challenge modifiers, and English localization. It retains disabled rows and item-pool flags so the gameplay implementation can distinguish unused definitions from obtainable content. A missing reward link in this catalog is not proof that a quest pays nothing: some rewards, localization, and event triggers are resolved by game logic. Keep the generated catalog in `.tools/`.

## Progression coverage

| Reference content | Data inventory |
| --- | --- |
| Forest and Desert | Three generated stages each. Tiers 1–3 select one through three stages; the preceding clear opens the next tier. Desert runs on [the stock heightmap terrain](#the-desert-terrain-in-the-preview), with optional sand and water art and a haze sky. |
| Graveyard | One generated 16-minute stage, with Tier 3 enemy scaling and the crypt fight. |
| Characters and weapons | 21 character records and 30 weapon records, including quest-gated and starter content. |
| Tomes and items | 23 enabled tomes plus 3 disabled; 87 item records, 86 in the ordinary pool. |
| Enemies and bosses | 53 records, including stage pool entries, minibosses, special fights, final boss phases, and 2 test enemies. |
| Quests and shop | 117 enabled general quests, 22 hat quests, 112 skin quests, 13 disabled quest records, and 8 shop upgrades. |
| Challenges | 55 enabled challenges split across the 7 available map and tier combinations. |

Forest opens first, with Fox and Sir Oofie as starters. CL4NK's Forest Tier 1 clear quest and purchase lead to the Forest Tier 2 stage transition that unlocks Desert. The Desert Tier 2 grave and statue encounter as Calcium unlocks Graveyard. A normal stage boss, an inter-stage portal, final swarm, and the final boss arena are distinct parts of the route. The Forest-only title's terminal portal is the resolution for that standalone slice.

## Generated C tables

The same step writes two local-only headers beside the catalog. `scripts/vita_content_tables.py` renders them.

`.tools/vita-offline/content_tables.h` holds `#define` constants for the values the preview plays. The offline build includes it and fails with a hint if it is missing.

| Generated values | Read by |
| --- | --- |
| Character health, shield, armor, health regeneration, lifesteal, speed, pickup, luck, evasion, jump height and fall damage reduction | The preview's characters, Tony McZoom included |
| Weapon base stats, projectile and bounce counts, bounce and nearby-enemy flags | The preview's four weapons |
| Weapon upgrade modifiers and tome modifiers | Level-up offers |
| Enemy health, damage, speed, credit cost and spawn delay | Every enemy and boss, except the health of the Forest Stage 1 and 2 bosses |
| Stage lengths, miniboss times and swarm times and durations | The stage clock and timelines |
| Character, weapon and tome prices, unlock quests and enabled flags | [The unlock screen](#unlocks), which multiplies each price by 1.75 |
| Quest stat, target, difficulty, description and reward | [The quest screen](#quest-screen) |

`.tools/vita-offline/content_data.h` holds typed arrays for characters (every stat modifier, Armor included, and the passive's tuning fields), weapons (base stats and every upgrade modifier), tomes, enemies, items, shop entries, encounter effects, stages, timeline events and quests. Modifiers stay as separate (stat, type, value) rows, so Flat and Addition remain distinct. Gameplay reads only the quest rows, the character, weapon and tome gates and the shop rows, for [the menu screens](#quests-and-unlocks). Any other value takes effect only when code applies it. A quest description has its placeholders filled from the export, and each reward carries its display name from the text tables, or its ID split into words when they have none.

A stat name or modifier type the generator does not know fails the build. Adding the name to `IGNORED_MODIFIERS` in the generator drops those rows instead. The list is empty. A modifier type that a character field cannot sum, such as a multiplication on maximum health, also fails the build.

The passive and item tuning fields are the numeric fields of the serialized ability objects, runtime counters included. The catalog holds no formulas, so how a field is applied has to come from the game code. It has no tuning field beyond the stack count for Anvil, Cage Key, Crypt Key, Golden Ring, Overpowered Lamp, Shattered Wisdom or Za Warudo.

### Values written by hand

The catalog does not provide these, so they stay in the C sources:

- Starting weapon per character, player base stats, rarity multipliers, level and slot limits, and the 1.75 purchase multiplier.
- The speed modifiers of the four grave ghosts, which come from the PC scene.
- The Graveyard crypt, lamp and lava values, the summoner constants in [ordinary enemy spawning](#ordinary-enemy-spawning), and the quest claim silver.
- Graybox tuning such as the preview's Stage 1 and Stage 2 boss health, sizes and ranges.
- The pot counts, reward odds and luck gain, the Luck Tome drop chance and the Chaos Tome's 1.4 multiplier.
- The XP curve constants, the crit tiers, the knockback constants and each weapon's `WeaponAttack.projectileSizeMultiplier`, which the export does not hold.
- The attack prefabs' values: the Sword's and Axe's radius, the Axe's 0.25 s hit cooldown and 0.3 s travel time, the Shotgun's 35 degree, 20 unit cone and the `spawnOffset` of the Bone, Bow and Shotgun.

The Desert terrain constants in `vita/combat/desert.c` are also written by hand. The catalog has the map scale, noise settings and height multiplier only in part: it has no height curve and no noise settings for Stage 2.

The Forest-only, combat, profile and benchmark builds do not include the generated headers, so they build without the data checkout. They keep literal copies of Tony McZoom, the Wireless Dagger upgrades and the tomes. `vita/combat/test_content_drift.c` compares those literals with the catalog.

Run `uv run pytest tests/test_vita_offline_content.py` to check deterministic output, source rejection, ID validation, preservation of an existing catalog after an invalid input, and the unknown-modifier rule. `uv run pytest tests/test_vita_offline_play.py` compiles the generated tables and the drift check; it skips without a compiled catalog.

## Playable starter preview

`task vita:offline` validates the local source snapshot and builds `.tools/vita-offline/megabonk-vita-combat.vpk` as `MBVK00009` (Megabonk Offline Preview). The VPK contains the graybox executable, placeholder LiveArea images, and the same bundled open font used by the Forest title. The catalog stays alongside the VPK. The preview writes run records and diagnostic CSVs to `ux0:data/megabonk-vita-offline/`; the desktop build writes run records under `~/.megabonk-vita-offline-progress.*`. These paths are separate from the [Forest-only title](vita-combat.md#playable-forest-graybox), benchmarks, and desktop game saves.

After generating the header with `task vita:offline:content`, run `task vita:offline:desktop` to build and run the SDL2 lifecycle and sprite fixtures. Launch `.tools/offline-desktop/forest-combat` for manual play. Use Cross (Enter) to start, left stick (WASD) to move, right stick (arrow keys) to turn and tilt the camera, Q and R to turn it, Square (E) to interact, Cross (Enter) to jump during a run, and Start (Esc) to [pause](#pausing). On the title screen Start quits the app, and on the character and end screens it returns to the title. Weapons fire on their own; see [Weapons](#weapons).

### Pausing

Start during a run in play opens a panel with **Resume**, selected, and **Quit run**. The d-pad (arrow keys) chooses, Cross (Enter) confirms, and Start (Esc) or Circle (Backspace) resumes. Start does nothing while a level-up, chest or shrine menu is open, as the PC refuses to pause over its own.

While the panel is open no tick or timer advances, the camera and player ignore both sticks, and a jump pressed just before the pause is dropped. The part of a tick already accumulated is kept. A press in the panel does not reach the run: the Cross that resumes is not a jump. `run-metrics.csv` leaves paused frames out of its frame counts and elapsed time.

Quit keeps what the stock game keeps. It adds the run's silver to the saved silver and writes the stat counters and completed quests. It writes no run record: runs, clears, kills and best level on the character screen do not change, the `runs` stat (deaths) does not count, and no tier clear is saved, even after the last boss. A run that ends in defeat or through the exit portal is recorded as before.

The pinned build's behavior was read from its native code, not from a played run (GameAssembly SHA-256 4350A7AE...3D9E). `PauseUi.Exit` loads the main menu without raising the game-over or player-death events, which are what record a death, a character's run and experience, and a map tier completion. `PlayerInventory.AddSilver` adds silver to the progression save at pickup, and `MainMenu.Start` writes the progression and stat files.

A controller check in patched Vita3K (scratch profile, `COMBAT_HARNESS=ON` build, graybox) confirmed that Start left a level-up menu alone, that the tick count held while paused, that Cross, Circle and Start resumed, and that quitting added the run's one silver to the save while the run count stayed 0 and no `runs` stat appeared. The save slots were byte-identical after a relaunch. A run paused for 30 s before quitting recorded 0.8 s of elapsed frame time. The pause has not been run on a physical console.

The preview differs from the PC in these ways:

- The PC asks "Exit run?" before it quits. The preview quits at once.
- The PC's silver is already in its progression save while paused. The preview banks it on quit or at the run's end, so closing the app on the panel loses the run's silver.

### Forest progression

Left and right browse Sir Oofie, Fox and CL4NK. Up and down browse tiers. Tier 1 and the two starters are available on a fresh profile. A locked tier or unowned character cannot start a run, and the screen says what an unowned character still needs.

L and R (Q and R on the desktop build) switch between the Forest, Desert and Graveyard maps. Desert is a graybox of [the stock heightmap terrain](#the-desert-terrain-in-the-preview) with a Mummy and Scorpion [pool](#ordinary-enemy-spawning) and a sand palette, which each map takes from `map_palette`. It opens once the Desert quest is complete, and Desert Tier 2 and Tier 3 each need the previous Desert tier cleared. A locked map, tier or character cannot start a run, and the screen marks the selection `locked`. Graveyard opens once the Graveyard quest is complete. Builds made with `COMBAT_HARNESS=ON` are development builds: every map and tier is selectable and starts without an unlock, and CL4NK starts without being owned; level-up offers still hold only [owned content](#unlocks). A Desert clear saves its own tier flag and does not set a Forest flag or the CL4NK quest; a defeat before the boss saves no flag. The HUD prefixes the stage counter with `D` on Desert runs, and the end screen names the map.

Desert Tier 2, Stage 1 holds a five-step grave chain, and Graveyard holds four coffins. Each encounter needs Square (E) beside it, and only one grave or coffin fight runs at a time. The pinned build's scene objects are the reference: four `InteractableDesertGrave` ghosts (Ghost, GhostGreater, GhostPurple, GhostRed) chained by `nextShrine` to an `InteractableSkeletonKingStatue` whose enemy carries Calcium's Dad's stats. The preview runs them in that order, and a spawn-time check found them present for a non-Calcium character, so the chain does not depend on the character. The statue's death handler calls the achievement unlock, and the preview sets `grave_boss_defeated` there, which completes the Graveyard quest. The achievement name in that call is `a_graveyard`, read from the pinned build's string-literal table through the call's literal slot (measured), so the Graveyard unlock is a statue kill with no character check.

Graveyard is one 16-minute stage. Ghosts spawn first, then a new kind is drawn every 60 s from the [Graveyard enemy pool](#graveyard-enemy-pool) and [bought with credits](#ordinary-enemy-spawning). Four timed swarms spawn alongside the ordinary stream on the outdoor map. The preview starts in a Normal crypt. Follow the corridor through three graybox rooms to the green door and press Square (E) to leave. Outside, each of the four coffins starts a fight. The first through fourth fights use GhostGrave1 through GhostGrave4 in activation order. Each defeated miniboss grants one key. The outdoor DungeonDoor refuses entry until all four are held. In the boss crypt, pass the floor marker to start the hidden timer, then take the green exit to the Ghost King room. Stand by the four lamps to remove the boss's shields. The victory exit opens immediately when the boss dies. The kill writes `GRAVEYARD_CLEAR` and leaving records a completed run. A defeat before the kill saves no clear.

The stock route, read from native code on the pinned build (measured unless marked): the stage generator builds a Normal crypt dungeon at map generation and starts the run inside it, and leaving it through an `InteractableCryptLeave` returns to the map and shows the key objective. The four coffin keys (`EItem` 81) are counted by `InteractableCrypt`; with at least four, interacting with the `DungeonDoor` starts a timed boss-type dungeon, and leaving that dungeon through its `InteractableCryptLeave` activates the `GraveyardBossRoom` and teleports the player into it. The boss room spawns `GhostKingData` through `EnemyManager.SpawnBoss` once its spawn time passes. Its four `BossLamp` objects each add one to a lit count when a player charges them and take one away when one goes out on its own; the boss's armor is 0.99, 0.95, 0.80, 0.60 and 0.0 for 0 to 4 lit lamps, and the shield display shows the unlit count. Damage from a named source other than the lamps sets `hasUsedDamageOtherThanLamps`. The boss spawns 3.0 s after the room activates (`spawnBossAtTime` is the clock plus 3.0, measured; live, the boss was present between 3.0 and 3.6 s after the leave interaction returned). A boss death calls `BossFightOver` (measured): it kills every remaining enemy, opens the leave door at once, starts the room's light fade 0.25 s after the kill (4.0 s long) and opens the metal gate 3.0 s after the kill (`openGateDelay`). `bossDeadGracePeriod` (10.0) is set in the constructor and read nowhere in the class, so it has no effect.

Lamp rules (measured from the `BossLamp` and `GraveyardBossRoom` constructors; none of these fields is serialized, so a scene cannot change them): a lamp charges only while a player stands in its zone, in 3.0 s (`chargeTime`); with nobody charging, progress drains four times as fast, in 0.75 s from full. A lit lamp goes out on its own after a random whole number of seconds from 20 to 75 (`randomDeactivateTimeMin` and `Max`; that 75 itself cannot be drawn is estimated from the call shape, an exclusive upper bound), drawn each time the lamp completes, and the countdown runs only while no player stands in the zone. The zone is a trigger sphere of radius 11 on all four lamps (live `SphereCollider` bounds) and the lamp's own formula adds 0.25, so 11.25 units (measured). The lamps stand on an 84 unit square at the same height, inside a boss room of about 196 by 206 units (`BossRoom` collider extents 98, 32 and 103). In a live run with invulnerability enabled, a lamp charged in about 3.0 to 3.3 s, with about 0.5 s between samples. Two observed go-out countdowns started at 23 and 52 s and counted down at real-time speed. A partial charge fell from 0.59 to zero within one 0.55 s sample, consistent with the fourfold drain rate. A full-to-zero drain, the countdown pause while occupied, and the upper-bound inclusivity were not verified live.

Lava, pillars and the rising objects share one cycle (measured): the first rise starts 30.0 s after the room activates (`lavaInterval`); each of the three moves 13 units up over 4.0 s (`lavaRiseTime`), the rising objects starting at 0 s, the lava at 3.0 s and the pillars at 4.5 s, so the last finishes 8.5 s in. Everything stays up until 25.0 s (`lavaDuration`) after the rise began, then lowers with the lava first, the pillars 2.0 s later and the rising objects 3.5 s later, the last finishing 7.5 s after the lowering began; the next rise starts 30.0 s after that, so the cycle is 62.5 s. The cycle stops for good when the boss dies, and anything still up is lowered. Eased motion is `InOutQuad`. Lava damage is stateful (measured from `Lava.Update` and `Lava.FixedUpdate` on the pinned build). The field initializes to 1, also read live before immersion. After the player stays out for more than 4 s past the next damage timestamp, re-entry resets the field to rounded `1 + clamp(0.05 × maxHp, 0, maxMaxHp)`. Each damage tick multiplies the field by 1.15 before passing it to `PlayerHealth.DamagePlayerExternal` with source `Lava`. The damage interval is 1.0 s.

The dungeon's time limit (measured formula, one live check): the sum of `traverseTime` over every placed piece times 1.2 for a Normal dungeon or 1.0 for the boss dungeon (`extraTime` and `extraTimeBoss`). The start and end pieces count 0; the nine room prefabs count 11, 14, 15, 19, 22, 23, 24, 26 and 28 (Room2, Room6, Room1, Room4, Room7, Room8, Room3, Room9, Room5). The scene's controller places 3 rooms (`minPieces` and `maxPieces` both read 3 live, overriding the constructor's 3 and 5), so a boss dungeon limit is a sum of three room times: 40 to 78 s with distinct rooms, 33 to 84 s if a room can repeat (not checked). The one boss dungeon read live had rooms of 11, 15 and 19, a 45 s limit. There is no countdown on screen: `cryptTimer` runs only after the dungeon timer starts, and when it passes the limit the game spawns one boss-flagged `GhostInvincible` (EEnemy 48, hit points at float max) near the player. Live, a boss-flagged enemy with maximum hit points appeared 44 s after a walk that ended inside the dungeon, which matches 45 s with the timer's start uncertain by a few seconds; the exact start was outside the sample. The timer starts when the player enters the `CryptDetectStart` trigger (measured from `OnTriggerEnter`, which checks the player object and sets `GameManager.isDungeonTimerStarted`). The live scene showed `StartTimerDetection` objects and the flag was still false after the boss dungeon loaded.

The preview uses three distinct draws from the measured room table and the measured time multipliers. Room width and the straight corridor layout are graybox choices. The Normal crypt has no running dungeon timer in this preview. In the timed crypt, the marker spans the first corridor and starts the measured hidden timer on crossing. The invulnerable overtime Ghost appears once after the limit, uses graybox art and the shared contact timing, kills on an unshielded touch, and stays in the crypt when the player leaves. Its spawn offset is a preview choice. The preview rebuilds the outdoor slice on leaving the Normal crypt. Run progression carries through, while live enemies, drops and projectiles are local to each area. Ordinary spawns and timed swarms use the existing schedule in the Normal crypt and outdoors. The timed crypt and the boss room run their own encounters.

The Ghost King arrives after the measured 3.0 s delay. The preview uses the measured armor table, 3.0 s charge, fourfold drain, 11.25 PC unit zone radius and 84 PC unit lamp spacing. The 20 s and 75 s bounds are measured. Treating 75 s as exclusive is estimated, so the preview draws whole seconds from 20 through 74. Lit lamps pause their countdown while occupied. Damage that survives armor accumulates its fraction until a whole point can be applied. The shield readout shows the unlit lamp count. The arena uses a 72 by 72 world-unit square chosen for the graybox grid, equivalent to about 209 by 209 PC units at the existing preview scale.

The central lava pool and the visible pillars and rising props use the measured 30 s first rise, 62.5 s cycle, staggered 4 s motion, 13 PC unit travel and easing described above. The pool's footprint and resting depth are preview choices. The lava has the measured initial value, one-second tick, 1.15 multiplier and re-entry reset rule. The 5% reset term uses the preview character's max HP in PC units and rounds to the nearest integer. The stock `maxMaxHp` cap is omitted. Lava deals that damage in PC points, under the [defensive stats](#defensive-stats). On boss death the preview lowers the hazards, opens the leave door immediately and removes the graybox metal bars after the measured 3.0 s delay.

Known differences include the stock crypt room geometry and room selection rules, the stock Ghost King art and attacks, the Normal timer, and the overtime Ghost's boss presentation and behavior beyond pursuing and touching the player. The pillars and rising props move visually and have no collision or rideable platform behavior. The metal gate is visual. The boss-room light fade, any lamp-only damage tracking or effects, and the stock post-kill hazard lowering choreography are absent. The lava collision uses a rectangular pool and the player's foot height rather than the stock room's collider layout.
In an isolated Vita3K profile, Sir Oofie started from the character menu and walked out of the Normal crypt on controller input with assistance off. The rest of the clear was harness-assisted. The harness moved the player to coffins, lamps and doors, disabled damage and ambient spawns, and defeated encounter enemies and the boss. Controller input tested refusal with three keys, entry with four, crossing the timer marker and taking both remaining exits. The selected rooms gave a 48 s limit, and one overtime Ghost appeared after the timer expired. The shield count stepped from four to zero as the lamps charged. The save contained `GRAVEYARD_CLEAR` before taking the victory exit. After relaunch, both checksummed save slots were byte-identical and the character screen showed one run and one clear. This run used a harness build and an emulator.

1. In Forest Tier 1, approach the boss shrine and press Square (E). Defeating the boss completes CL4NK's quest and starts the grace period before the final swarm. There is no portal. End the run by dying after the boss kill to record the Tier 1 clear and open Tier 2.
2. On the title screen open [Quests](#quest-screen) with Triangle (B) and claim the quest's 2 silver with Cross (Enter). Build up 14 silver for the purchase. Kills pay silver on the [stock timer](#silver-income), and the run banks it when it ends.
3. On the title screen open [Unlocks](#unlocks) with Square (E), move to CL4NK and buy him for 14 silver with Cross (Enter). Once owned, select Forest Tier 2 and confirm with Cross (Enter). CL4NK starts with a Revolver and a 50-point shield that starts empty. The Revolver fires a burst of [straight shots](#weapons).
4. Summon and defeat the Stage 1 boss. Press Square (E) near the opened portal to enter Stage 2. The run keeps its character, level, XP, health, shield, kills, silver and upgrade state while regenerating the map and resetting stage-local enemies, drops and boss state. Arriving as CL4NK completes the Desert quest.

The pinned Windows player marks a tier victory on its last stage boss event; the game-over handler records completion. The CL4NK quest has its own Forest Stage 1 boss trigger. The shipped character asset links that quest and the Revolver, and its serialized price of 8 is multiplied by 1.75 in the shipped purchase logic. Quest rewards are claimed separately from the purchase. The [Windows runtime portal checks](development.md#custom-tier-cap) confirm the Tier 1 no-portal rule and Tier 2 Stage 1 portal; the Tier 2 Stage 2 boss opens no portal. Native `LoadNextStage` stores the live inventory, including XP, health and owned equipment, and player spawn obtains it again. Exact stock shield and HP values immediately after portal arrival have not been measured in a live transition. The Forest-only title still uses its separate terminal portal. Every stage boss and the Forest final arena use shipped health and damage; see [encounter stats](#desert-and-graveyard-encounter-stats). The [stock Tier 3 last stage](#the-tier-3-last-stage) was established from native code and a harness load, not from a played run.

Tier 3 plays as three consecutive stages. On the last stage the final-boss interact point is usable the moment the stage loads, with no stage boss to defeat first. It uses the graybox shrine prompt `Square: Summon boss`. Interacting generates another layout for the final arena, skips the ordinary openers, and spawns a single boss. That boss is the map's Stage 3 boss with its converted stats: Pharaoh3 on Desert and EntStage3 (Bark Vader) on Forest. The arena has no final swarm or regular spawns, and the HUD marks the stage `FINAL`. Defeating that boss opens the victory exit, and taking the exit records the Tier 3 clear flag on the run record.

A controller run in patched Vita3K verified the full route on `MBVK00009`: CL4NK defeated the Stage 1 and Stage 2 bosses, took both portals, used the Stage 3 entrance on arrival, and beat the final boss. The victory exit showed `Square: Enter portal` and led to `RUN COMPLETE` at level 4 with 59 defeated. After a clean shutdown and relaunch of the isolated portable profile, character selection still showed three clears, up from two in the starting save. The checksummed save record retained the Tier 3 clear flag and both save slots were byte-identical across relaunch. This establishes the preview's route and save behavior in Vita3K; stock Tier 3 portal timing and physical Vita behavior remain unverified.

### The save record

The preview saves an `MFR3` record in two slots, `progress3.0` and `progress3.1` under `ux0:data/megabonk-vita-offline/` (on desktop, `~/.megabonk-vita-offline-progress3.0` and `.1`). Each save overwrites the slot that does not hold the latest valid record, so a truncated, corrupt or interrupted write leaves the previous save to load. All integers are little-endian.

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 4 | `MFR3` |
| 4 | 4 | Runs |
| 8 | 4 | Clears, at most the run count |
| 12 | 4 | Kills |
| 16 | 4 | Best level, nonzero once there is a run |
| 20 | 4 | Flags |
| 24 | 4 | Silver |
| 28 | 4 | Sequence, nonzero; the higher of the two slots is the latest |
| 32 | 2 | Entry count, at most 1,024 |
| 34 | 2 | Zero |
| 36 | varies | Entries |
| end | 4 | 32-bit FNV-1a of every byte before it |

An entry is a kind (1 byte), a name length (1 byte, 1 to 31), the name without a terminator and a 4-byte value. An entry whose value is zero is not stored, so a record is 40 bytes without entries and 37,928 bytes at most.

| Kind | Holds | Name | Value |
| --- | --- | --- | --- |
| 1 | Stat counter | Stat name, such as `kills` | IEEE float, as the game's `MyStat.value` is |
| 2 | Quest | Quest ID, such as `a_clank` | Bit 0 completed, bit 1 claimed |
| 3, 4, 5, 6 | Character, weapon, tome, item | Catalog ID | Bit 0 purchased, bit 1 toggled off |
| 7 | Shop upgrade | Catalog ID | Level |

An entry is tied to its content by kind and ID string, never by a catalog row number, so reordering the data export changes nothing. The kind is part of the key because `Silver` is both a tome and a shop upgrade. An entry whose kind or ID this build does not know has no effect on play and is written back unchanged. A renamed ID reads as one entry removed and another added.

The entry cap follows from the pinned catalog: 100 stat names (the union of those the quest rows use and the game's `EMyStat` values), 264 quests (13 of them disabled), 21 characters, 30 weapons, 26 tomes, 87 items and 8 shop upgrades make 536 entries, and the longest name is 28 characters. A full set of them takes 9,825 bytes. Gameplay writes the [quest](#quests) entries, their claimed bit, [purchases](#unlocks) and [shop](#shop) levels; nothing toggles content off yet.

The flag word holds the preview's clears and the Desert grave key:

| Bit | Flag | Bit | Flag |
| --- | --- | --- | --- |
| 0 | Forest Tier 1 clear | 7 | Desert Tier 1 clear |
| 1 | Forest Tier 2 clear | 8 | Desert Tier 2 clear |
| 2 | Legacy: CL4NK quest completed | 9 | Desert Tier 3 clear |
| 3 | Legacy: CL4NK quest claimed | 10 | Desert grave key |
| 4 | Legacy: CL4NK owned | 11 | Legacy: Graveyard quest completed |
| 5 | Legacy: Desert quest completed | 12 | Graveyard clear |
| 6 | Forest Tier 3 clear | 13 to 31 | Unused, preserved |

The five legacy bits are where earlier builds kept the CL4NK and map unlocks. Loading a record moves each set bit into its entry (quest `a_clank`, `a_desert` or `a_graveyard`, or character `Cl4nk`) and clears the bit, so the entries are the only source of truth. An earlier `MFR3` build that reads a save written afterward shows CL4NK, Desert and Graveyard as locked.

#### Older records

Earlier preview builds wrote `progress.0` and `progress.1` as a 24-byte `MFR1` record (runs, clears, kills, best level, checksum) or a 36-byte `MFR2` record (the same four, then flags, silver, sequence and checksum). When neither `MFR3` slot is valid, the latest of these loads: every field keeps its value and position, `MFR1` reads as zero flags and silver with the run count as its sequence, and there are no entries. Old clears are not assigned to tiers.

The old files are only read. An earlier build therefore still finds its own save as it was at the upgrade, and cannot overwrite the `MFR3` slots, but progress made on it afterward does not reach the newer build. A slot in `progress3.0` or `progress3.1` that starts with a higher format number (`MFR4` to `MFR9`) stops this build from saving at all, and the save failure shows on screen. A change to the entry limits or layout needs a new format number.

The Tony Forest title still reads and writes its own `MFR1` records.

### Quests and unlocks

As on the PC, a completed quest has to be claimed for its silver, and the content it opens has to be bought before it appears in a run. The title screen opens both lists: Triangle (B) for Quests, Square (E) for Unlocks. Circle (Backspace) or Start (Esc) returns to the title. A claim or purchase takes effect only once the save record is written; if the write fails, nothing changes and the screen says so.

#### Quest screen

The list holds the [quests the preview records](#quests), ready-to-claim first, then open, then claimed, with the counter beside an open counter quest. Up and down choose, left and right move a page, and Cross (Enter) claims. A claim pays 1, 2, 4 or 8 silver for an Easy, Medium, Hard or Expert quest, once (`ProgressionSaveFile.ClaimAchievement`).

#### Unlocks

Left and right pick Characters, Weapons, Tomes or the [Shop](#shop), up and down choose, and Cross (Enter) buys. The first three tabs work as follows, and a list longer than 14 rows turns to a further page as the cursor passes its end. Each row is locked, priced or owned, and a locked row names its quest. The lists hold only content the preview implements. The rules are the pinned build's: content with no quest is owned from the start; gated content is locked until its quest is completed (`MyAchievements.IsUnlocked` reads the completed set, so claiming is not required to buy); the price is the serialized price times 1.75, rounded half to even (`UnlockableBase.GetPrice`); buying needs that much silver (`ProgressionSaveFile.PurchaseUnlockable`). These come from native code, not from a played PC run.

| Gated content | Quest | Price |
| --- | --- | --- |
| CL4NK | `a_clank` | 14 |
| Revolver | `a_revolver` | 9 |
| Axe | `a_axe` | 9 |
| XP Tome | `a_xpTome` | 12 |
| Armor Tome | `a_armorTome` | 9 |
| Attraction Tome | `a_attractionTome` | 9 |
| Blood Tome | `a_bloodTome` | 9 |
| Chaos Tome | `a_chaosTome` | 35 |
| Duration Tome | `a_durationTome` | 9 |
| Luck Tome | `a_luckTome` | 10 |
| Quantity Tome | `a_quantityTome` | 9 |
| Thorns Tome | `a_thornsTome` | 9 |

A run offers a new [tome](#gated-tomes) only if it is owned. The preview cannot complete `a_thornsTome`, which needs the Aegis, so the Thorns Tome stays locked. A run offers an unowned weapon only if it is owned: the Sword, Firestaff, Bone and Bow from the start, and the Revolver and Axe once bought. The Wireless Dagger and Shotgun are [offered despite their PC locks](#weapons) and have no row. CL4NK brings the Revolver regardless. Toggling owned content off is not implemented.

#### Shop

The Shop tab lists the eight upgrades in the stock order. Cross (Enter) buys a level and Triangle (B) refunds one. Each row shows the level and maximum, the next price, what a refund returns and whether the upgrade's effect is pending; below the list are every level's price, the quest gate and the refund rule of the selected row. A purchase or refund takes effect only once the save record is written.

| Upgrade | Quest gate | Prices by level | Maximum | Refunds | Effect in the preview |
| --- | --- | --- | --- | --- | --- |
| Silver Gain | none | 5, 11, 18, 25, 32, 40, 49, 59, 70, 82, 97, 113, 133, 156, 184, 217, 258, 307, 368, 442 | 20 | no | +2.5% [silver](#silver-income) per level |
| Refresh | `a_refresh` | 8, 15, 24, 33, 43, 55 | 6 | yes | one more [reroll](#level-up-actions) per level |
| Skip | `a_skip` | 8, 15, 24, 33, 43, 55 | 6 | yes | one more [skip](#level-up-actions) per level |
| Banish | `a_banish` | 8, 15, 24, 33, 43, 55 | 6 | yes | one more [banish](#level-up-actions) per level |
| Weapon Slots | `a_weaponSlots`, then `a_weaponSlots2` | 25, 125 | 2 | yes | one more [weapon slot](#weapons) per level |
| Tome Slots | `a_tomeSlots`, then `a_tomeSlots2` | 35, 135 | 2 | yes | one more tome slot per level, from two |
| Boombox | `a_boombox` | 5 | 1 | no | pending: needs music to pick from |
| Toggler | `a_toggler` | 50 | 1 | no | pending: needs content toggling |

The rules come from the pinned build (GameAssembly SHA-256 4350A7AE...3D9E), read from its native code and the serialized `ShopItemData` values in the catalog, not from a played PC run:

- A level costs `price` for the first and `round(price * multiplier^level) + level * increase` after it, halves to even (`ShopItemData.GetLevelPrice`). Shop prices do not take the 1.75 multiplier that character, weapon and tome prices do.
- A refund returns exactly what the last level cost (`ShopItemData.GetRefundPrice`, `ProgressionSaveFile.RefundShopItem`).
- A gate opens when its quest is completed, claimed or not. While it is closed the entry can be neither bought nor refunded.
- Weapon Slots and Tome Slots allow one level for each of their two quests that is completed (`ShopItemData.GetMaxLevel`).
- A shop purchase does not count toward the `unlocksPurchased` quests.

A run starts with as many refreshes, skips and banishes as the upgrade's level, plus one free skip, refresh and banish after 3, 6 and 9 deaths (`PlayerInventory.InitSkipRefreshBanish`). The [level-up screen](#level-up-actions) spends them.

`a_boombox` and `a_toggler` are not among the [quests the preview records](#quests), so those two entries stay locked.

#### Silver income

A kill pays one silver when the silver timer has passed, and sets the next time to 60 seconds divided by the silver rate from then (`MoneyUtility.CheckSilver`, `SpawnSilver`). The rate is the Silver Gain stat, to which the shop upgrade adds 2.5% per level beside the Silver Tome, times:

- the tier: 1.0, 1.1 and 1.2 for Tiers 1 to 3, and 1.2 on Graveyard (`RunConfig.GetSilverMultiplier`);
- during the final swarm, `1 + 7 * min(seconds / 240, 1)`, rounded to two decimals and updated each second (`FinalSwarmSilverUi`; 240 s and 8 are its constructor values).

The timer runs on unpaused time and is not reset by a new stage or run, so the wait left when a run ends still applies to the next one. Menus count toward it; the pause panel and level-up, chest and shrine menus do not. It is not saved, so the first kill after the app starts always pays.

Differences from the PC: the stock silver flies to the player and is banked in the save when picked up, about a second after the kill, while the preview counts it at the kill and banks the total when the run ends or quits. Silver from pots, tumbleweeds and the challenge bonuses is absent.

### Quests

A run raises an event when something that can complete a quest happens, and `quests_apply` checks only the quests tied to that event, right after the tick that raised it. Clock conditions are checked once a second. A completed quest sets bit 0 of its entry. The conditions are the pinned build's `AchievementTracker` handlers. Three quests open content in the preview:

| Quest | Event | Condition | Effect |
| --- | --- | --- | --- |
| `a_clank` | A stage boss dies | Forest, first stage | CL4NK can be bought |
| `a_desert` | A portal leads to the next stage | Forest, arriving at the second stage, as CL4NK | Desert opens |
| `a_graveyard` | The grave chain's statue boss dies | Desert Tier 2 | Graveyard opens |

`a_revolver`, `a_axe` and the [tome quests](#gated-tomes) gate [content to buy](#unlocks). The rest only record completion and pay silver on a claim, because the preview does not yet gate content on them:

| Quest | Event | Condition |
| --- | --- | --- |
| `a_robinette`, `a_chadwell` | A stage boss dies | Forest, second stage or third stage (the final boss) |
| `a_ninja`, `a_vlad` | A stage boss dies | Desert, first or second stage |
| `a_cursedTome` | A stage boss dies | Run time 5 minutes or less |
| `a_holyBook` | A stage boss dies | No damage taken this run, shield damage included |
| `a_speedBoi` | A stage boss dies | 2 or more cursed shrines used on the stage |
| `a_gamerGoggles` | A stage boss dies | Health at 10% or less |
| `a_heroSword` | A stage boss dies | No items held and no charge shrine completed this run; the preview has no powerup pickups |
| `a_bossBuster` | Any stage boss dies | 30 seconds or less since it was summoned |
| `a_tacticalGlasses` | A timeline miniboss dies | 25 seconds or less since it spawned; the preview spawns these on every map |
| `a_aura` | Each second | More than 2 minutes since the last damage in this run |
| `a_ghost`, `a_bob`, `a_soulHarvester` | Each second | Final swarm lasted 1, 2 or 6 minutes |
| `a_suckyMagnet` | A charge shrine completes | As many completed this run as have spawned this run |
| `a_chaosTome` | A charge shrine completes | Third stage, and as many charges without leaving the zone this run as shrines spawned this run |
| `a_scythe` | The crypt boss dies | Graveyard |
| `a_xpTome` | A [pot](#pots) breaks | 20 pots broken this run |
| `a_luckTome` | The [Luck Tome drop](#pots) is used | Always |

Tome and health quests are checked whenever a level or item changes the build:

| Quest | Condition |
| --- | --- |
| `a_turboSocks`, `a_battery` | Agility or Cooldown tome at level 5 |
| `a_turboSkates` | Agility and Cooldown tomes both at level 5 |
| `a_megachad` | Damage tome at level 7 |
| `a_leechingCrystal`, `a_echoShard` | Regen or XP tome at level 8 |
| `a_sniperRifle`, `a_blackHole` | Precision or Knockback tome at level 10 |
| `a_chonkplate` | Maximum health 500 or more |
| `a_durationTome` | Axe at level 10 |

Counter quests read stat totals kept across runs, named as the pinned build's `TrackStats` names them:

| Quest | Stat | Target |
| --- | --- | --- |
| `a_bloodTome`, `a_revolver` | `kills` | 12500, 7500 |
| `a_calcium` | `skeletonKills` | 1000 |
| `a_ogre` | `goblinKills` | 15000 |
| `a_armorTome` | `sirOofieKills` (kills as Sir Oofie) | 5000 |
| `a_sluttyRocket` | `cl4nkKills` (kills as CL4NK) | 15000 |
| `a_energyCore` | `finalBossKills` | 2 |
| `a_idleJuice` | `standingStillKills` (the player did not move on that tick, airborne counts as moving) | 500 |
| `a_poisonFlask` | `minibossScorpionKills` | 3 |
| `a_forbiddenJuice` | `crits` | 100 |
| `a_demonicBlade` | `lifestealHealing` | 350 |
| `a_frostwalker` | `icecubeFreezes` | 1000 |
| `a_amog` | `moldyCheeseProcs` | 50000 |
| `a_aegis` | `damageReductionArmorAsKnight` (damage armor removed from hits on Sir Oofie) | 500 |
| `a_key` | `chestsBought` (free chests do not count) | 25 |
| `a_attractionTome` | `shrineSucc` (magnet shrines used) | 8 |
| `a_cursedDoll` | `runs` (despite the name, deaths) | 10 |
| `a_quantityTome` | `projectilesFired` (sword swings and daggers) | 5000 |
| `a_axe`, `a_brassKnuckles`, `a_dexecutioner` | `swordKills` (kills by the Sword's own hit) | 2000, 5000, 12500 |
| `a_dragonfire` | `fireKills` (kills by the Firestaff's own hit) | 4000 |
| `a_toxicBarrel` | `poisonKills` (kills by a poison tick) | 2000 |

Seven quests complete from the number of completed quests, their own included: `a_refresh` 20, `a_weaponSlots` 25, `a_skip` 30, `a_tomeSlots` 35, `a_banish` 40, `a_weaponSlots2` 45 and `a_tomeSlots2` 55. The preview counts only the general quests it records; the pinned build counts every completed achievement, so it reaches these sooner.

The run holds its counts in memory and adds them to the saved totals when a level-up, chest or shrine menu opens, when the run is paused, when the run ends and when the harness restarts a run. Closing the app drops the counts since the last of those points. Only stats that a quest reads are kept.

The general quests are the catalog quests other than the character skin and hat quests. The preview records 63 of 117. The other 54 need something it does not have, and are never completed:

| Missing | Count | Quests |
| --- | --- | --- |
| Challenge mode | 7 | `a_anvil`, `a_challenges1` to `a_challenges4`, `a_spaceman`, `a_tony` |
| A playable character | 7 | `a_demonicSoul`, `a_bloodyCleaver`, `a_wizardsHat`, `a_quinsMask`, `a_spaceNoodle`, `a_gasMask`, `a_eagleClaw` |
| A weapon (for `a_lightningOrb`, any lightning damage; Glove Lightning's hit has the Neutral element) | 10 | `a_thornsTome`, `a_iceCrystal`, `a_grandmasTonic`, `a_joesDagger`, `a_mines`, `a_sluttyCannon`, `a_birdo`, `a_wirelessDaggers`, `a_demonicBlood`, `a_lightningOrb` |
| A tome | 6 | `a_athena`, `a_cursedGloves`, `a_corruptedSword`, `a_bloodMagic`, `a_dice`, `a_shatteredKnowledge` |
| An item or the microwave | 3 | `a_kevin`, `a_noelle`, `a_poisonGloves` |
| Silver pots, pumpkins or crypt chests | 3 | `a_goldenSneakers`, `a_potSteel`, `a_pumpkin` |
| Hidden objects, NPCs, quest pickups or tumbleweeds | 9 | `a_bananarang`, `a_bandit`, `a_bush`, `a_monke`, `a_snek`, `a_oldMask`, `a_katana`, `a_shotgun`, `a_boombox` |
| An enemy | 3 | `a_dragonsBreath`, `a_cactus`, `a_roberto` |
| Other systems | 4 | `a_wallHugger`, `a_tornado`, `a_skuleg`, `a_bobsLantern` |
| The unlock shop | 1 | `a_toggler` |
| A quest count the preview cannot reach | 1 | `a_dicehead` |

No general quest has a wholly unknown condition. The catalog links no reward to `a_challenges1` to `a_challenges4` or `a_wallHugger`, so what they unlock is unknown.

Sword and fire kills follow the weapon that dealt the hit, whichever character carries it. The Firestaff's place as Fox's starting weapon is not confirmed against the shipped player. The preview's only poison is Moldy Cheese's.

The stage-boss conditions do not run for the Graveyard crypt boss. Whether the pinned build counts that boss as a miniboss for `a_tacticalGlasses` has not been checked. The pinned build does not reset the `a_aura` clock when a run starts, so a run quit without damage carries its time into the next one; the preview counts each run alone.

The pinned build writes completions when the game next pauses (stat counters at most every 5 seconds), when it quits and in the main menu. The preview writes them when a level-up, chest or shrine menu opens, when the pause panel opens or quits and when the run ends. It does not throttle the writes. The Vita gives the preview no hook for closing the app, so closing it, a crash or a power loss drops the completions earned since the last of those points.

`task vita:offline:desktop` exercises the pause panel, quitting, the menu gates, boss and portal events, the quest and unlock screens (claim, purchase, shop refund and a failed save), the silver wait across runs and menus, and reloading progression beside a seeded Forest-only save. It runs `test_desktop --sprite` with the SDL dummy video and software renderer. That mode renders an embedded 2x2 fixture through `MEGABONK_SPRITE` on a raised Forest cell and checks each texel quadrant and the graybox fallback. Runs seed from the clock and any hit on the player can be evaded, so the fixture sets `defense_rng` to a state that rolls 0.999 before each step that must kill the player. The manifest fixture renders distinct synthetic PNGs for each mapped slot and checks graybox rendering when a slot is absent or its file is missing, corrupt, or fully transparent. `uv run pytest tests/test_vita_offline_play.py` checks the preview weapons, Stage 2 carry-over and, in `test_unlocks.c`, the price and state of each category, one-time claims and tome offers. Its `test_shop.c` checks every shop price, gate, cap and refund, the charge counts, the silver rate, persistence across a reload and loading records written before the shop existed. `test_offline_levelup.c` checks the [level-up action](#level-up-actions) prices, charges, rerolls, skips, banishes and an emptied pool, and `task vita:offline:desktop` presses the buttons with the controller mapping. A controller run in patched Vita3K on a scratch profile with a written save bought Silver Gain, Refresh, Weapon Slots and Tome Slots, refunded Refresh, and after a relaunch showed the same levels and silver, refunded and rebought a weapon slot and started a run. A controller run in patched Vita3K on a scratch profile, starting from a written save with `a_clank` completed and 12 silver, claimed the quest, bought CL4NK, and after a relaunch still showed both and started a CL4NK run. `uv run pytest tests/test_vita_offline_save.py` checks the [save record](#the-save-record): round trip across a relaunch, migration from `MFR1` and `MFR2` bytes, truncated, corrupt and interrupted writes, and records from a newer format. Fox's Firestaff starting weapon still comes from the catalog's wiki table and has not been confirmed against the shipped player. Additional maps, characters, quests, full item and weapon interactions, and audio remain open.

### Ordinary enemy spawning

Ordinary enemies are bought with credits, as on the PC. `vita/combat/spawning.c` holds the rules; Forest-only, combat, profile and benchmark builds and the title screen keep the older steady spawn. Everything in the table was read from native code of the pinned build (Steam build 21750826, Windows RVAs). `t` is the stage clock in seconds and `stage` the zero-based stage index.

| Rule | Value | Native source |
| --- | --- | --- |
| Multiplier | `m = 1 + 0.7 * Difficulty + 0.4 * stage`. The tier is not part of it. | `BaseSummoner.GetMultiplier` 0x46CD20, `CombatScaling.GetStageMultiplier` 0x46FF00 |
| Credits per second | `EnemyAmountMultiplier * (1 + 0.5 * t / 60) * m`, times 0.25 while the summoner's own live enemies are at or above the target | `GetBaseCreditsPerSecond` 0x486210 and its uncapped form 0x486180 |
| Target count | `round((5 + 200 * min(t / 600, 1)) * EnemyAmountMultiplier * m)`, half to even. 600 is `MapData.stageDuration` on every map, whatever the stage's own length. | `GetNumTargetEnemies` 0x4862E0 |
| Payment | One lump each second, none while the live limit is reached. A stage starts with 0 credits, so it opens without enemies. | `BaseSummoner.Tick` 0x46D990 |
| Summon interval | `2 * clamp(1 - 0.5 * Difficulty, 0.1, 2)` seconds | `StageSummoner` 0x4864B0 |
| Spending | Buys cards until the credits are 0 or nothing is affordable, at most 200 a cycle and 500 a second. Credits are spent even when no place is found. | `BaseSummoner.SpendCredits` 0x46D740 |
| Cards | Each active kind has a normal card (weight 1) and an elite card (twice the cost, weight 0.04 times `EliteSpawnIncrease`). One is drawn by weight among the affordable cards. | `GenerateCards` 0x46C7D0, `EnemyCard` 0x470C90, `GetRandomCard` 0x46CDD0 |
| Free elites | Any spawn turns elite with chance 0.006, except a kind that cannot be elite (Ghostham) | `Enemy.InitEnemy` 0x4ADB20, `EnemyStats.GetEliteChance` 0x41B440 |
| New kind | Every 60 s, one kind is drawn evenly from the pool and leaves it. It must cost no more than two seconds of credits and its time gate must be strictly under `t`. A draw that falls on a miniboss or swarm is lost. | `AddEnemyToPoolAndPickNewCard` 0x485DB0, `SummonerController.TickTimeline` 0x4883F0, `TryAddNewEnemyCard` 0x488A60 |
| Wave | A newly drawn kind is the only one bought for 30 s | `TryAddNewEnemyCard` 0x488A60 |
| Miniboss event | Ordinary summoning runs at a quarter of its pace for 20 s | `SummonerController.EventMiniboss` 0x487240 |
| Timed swarm | Ordinary summoning stops for the event's length. The swarm spends every 0.5 s and earns `(240 + 65 * stage) * cost * 0.05 * m` a second, until one second before the event ends. That is 12 Goblins a second on Stage 1. | `EventSwarm` 0x4878D0, `SwarmSummoner` 0x4895E0, 0x489420 |
| Stage boss | Its death stops all summoners | `SummonerController.OnBossDied` |

The preview has no Difficulty, EnemyAmountMultiplier or EliteSpawnIncrease stat, so these stay at the PC defaults of 0, 1 and 1 (`PlayerStatsNew.GetBaseValue` 0x445920). Forest Stage 1 has minibosses at 3:00 and 8:00, a Goblin swarm at 4:00 and a GoblinStrong swarm at 7:00, so its new kinds arrive at 1:00, 2:00, 5:00, 6:00 and 9:00.

The pool is every kind whose `maps` flags include the map and whose `minStage` is at most the stage index, less the start card. The Forest pool, with Goblin as the start card, comes from the generated catalog constants. These are base stats; [Forest Tier 1 scales them](#forest-tier-1-enemy-scaling):

| Enemy | Cost | From (s) | HP | Damage | Speed |
| --- | ---: | ---: | ---: | ---: | ---: |
| Goblin, start card | 1 | 0 | 7 | 15 | 5 |
| GoblinStrong | 1.25 | 0 | 15 | 25 | 5.5 |
| Slime | 0.75 | 0 | 6 | 8 | 6.5 |
| Bee | 1 | 0 | 10 | 15 | 6.5 |
| BoomerSpider | 1.5 | 0 | 18 | 30 | 6 |
| Ghoul | 1 | 0 | 9 | 12 | 9 |
| Skeleton | 1 | 0 | 20 | 20 | 5.5 |
| ArmoredSkeleton | 1.5 | 90 | 30 | 25 | 4 |
| Golem | 1.5 | 90 | 20 | 20 | 5 |
| GoblinTank | 2 | 180 | 40 | 30 | 5 |
| MinibossGolem, MinibossPig | 40 | 0 | 250 | 40 | 6 |

The 40-credit minibosses are in the pool but never affordable, so only their events spawn them.

#### Differences from the PC spawner

- The live limit is 240, the preview's enemy capacity. The PC allows 550 (0x419D60).
- Elites are marked and cost double, but have no distinct look. Outside [Forest Tier 1](#forest-tier-1-enemy-scaling) they also have normal stats, and timed-swarm enemies lack the PC's 1.3 times the health and 1.2 times the speed.
- The Desert pool holds only Mummy, the start card, and Scorpion, so Scorpion always arrives at 1:00. ArmoredSkeletonDusty, CactusShooter, MummyAncient, MummyTank, ScorpionMedium, SkeletonDusty, Tumblebone and Wisp are missing, and so are the Desert's timed swarms. Desert enemies keep the preview's own movement speed.
- A third PC summoner (`SpecialSkeletonSummoner`) places one GoldenSkeleton or XpSkeleton every 100 s on every map. The preview has neither.
- Enemies appear by the preview's own placement rule. Where the PC places them has not been compared.
- The new kinds only walk to the player and deal contact damage. MinibossGolem lacks `StoneAttackClose` and `StoneAttackContinous`; MinibossPig lacks `SphereSlam`, `PigMudSplash` and `PigMudSplashPredictive`. The ordinary Forest kinds have no entry in `EnemyData.specialAttacks`. Whether BoomerSpider explodes through other code has not been checked. The Bee flies on the PC and walks here.

#### Comparison with a PC run

Both games played Forest Tier 1 Stage 1 from 0:00 to 10:00 with an idle, harness-protected player, so both runs are assisted. The PC run was a harness-loaded custom Forest level with Tony McZoom (`load levels/example-forest.mblevel.json --seed 1`) on the pinned build; its timer and kill count come from the HUD and its alive count from the mod's performance log. `query-objects Enemy` also returns dead enemies waiting in the object pool, so it cannot count live ones. The preview ran in patched Vita3K (scratch profile, `COMBAT_HARNESS=ON` build, Sir Oofie, graybox, seed 1, timescale 4), before enemies had the [Tier 1 scaling](#forest-tier-1-enemy-scaling), so its live counts are those of a crowd with base health.

Live counts depend mostly on how fast the player kills: the idle PC player killed slowly and the crowd grew past the target count and close to the PC's 550 limit, while the Sword kept the preview's crowd small. The total spawned (kills plus alive) is the better check. The replay column runs the preview's spawning code on the host with the PC run's drawn kinds, alive counts and 550 limit, as the mean of 60 seeds.

| Stage clock | PC alive | PC spawned | Replay spawned | Vita alive |
| --- | ---: | ---: | ---: | ---: |
| 1:00 | 8 | not recorded | | 5 |
| 2:00 | 13 | not recorded | | 9 |
| 3:02 | 45 | 265 | 274 | 12 |
| 4:30, end of the Goblin swarm | 298 | 688 | 704 | 45 |
| 5:30 | 308 | 778 | 804 | 18 |
| 6:30 | 309 | 823 | 845 | 16 |
| 7:30, end of the GoblinStrong swarm | 533 | 1,177 | 1,201 | 57 |
| 9:00 | 443 | 1,284 | 1,315 | 29 |
| 9:58 | 335 | 1,513 | 1,479 | 18 |

The replay stays within 4% of the PC. Both runs opened with Goblins only and had a miniboss at 3:00 and 8:00, a Goblin swarm at 4:00 and a GoblinStrong swarm at 7:00. New kinds arrived at the same five times:

| Draw | PC | Vita |
| --- | --- | --- |
| 1:00 | BoomerSpider | Skeleton |
| 2:00 | Ghoul | ArmoredSkeleton |
| 5:00 | Skeleton | Slime |
| 6:00 | GoblinTank | GoblinTank |
| 9:00 | ArmoredSkeleton | BoomerSpider |

The Vita run had no burst outside the swarms and no stall: enemies were alive in each of its 150 samples, at most 5.2 stage seconds apart, and the count peaked at 57. A player who kills as slowly as the PC's would reach the preview's 240 limit during the first swarm. The PC also showed the special skeletons, an XpSkeleton by 1:43 and a GoldenSkeleton by 3:30.

### Forest Tier 1 enemy scaling

Enemies, minibosses and the stage boss of a Forest Tier 1 run use the PC's Tier 1 numbers. `vita/combat/scaling.c` holds the rules. Forest Tiers 2 and 3, Desert, Graveyard, and the Forest-only, combat, profile and benchmark builds keep their earlier stats.

The formulas were read from native code of the pinned build (Steam build 21750826, Windows RVAs) at Difficulty 0 and stage index 0, which is all a Tier 1 run has in the preview. `t` is the run time in minutes, `MyTime.difficultyTimer`: it counts unpaused play and a boss kill does not move it. `s` is the time in the final swarm in minutes, `MyTime.finalSwarmTimer`, and 0 before it.

| Stat | Value | Native source |
| --- | --- | --- |
| Health, fixed at spawn | `base * 0.8 * (1 + 0.1t + (4^s - 1))` | `EnemyStats.GetHp` 0x41B5E0, `RunConfig.GetEnemyHp` 0x481230, `CombatScaling.GetHpMultiplierAddition` 0x46F6B0 |
| Damage, read at each hit | `base * 0.75 * (1 + 0.028t + (2^s - 1))` | `EnemyStats.GetDamage` 0x41B290, tier factor 0x4811C0, time term 0x46F320 |
| Speed, refreshed while the enemy lives | `base * 0.85 * (1 + 0.025t + min(0.5 * (4^s - 1), 20))` | `EnemyStats.GetSpeed` 0x41BC50, tier factor 0x4812A0, time term 0x46FAB0 |
| Speed cap | 90 units a second. After 12 minutes of final swarm it rises by 6 a minute, up to 250. | `GetMaxSpeed` 0x41BA70, `EnemyStats` static constructor 0x41BFE0 |
| Elite | Health times 10, damage times 1.5 | `GetHp`, `GetDamage` |
| Timeline miniboss | Health times 3 for the first event and 9 for the second (then 20 and 40) | `Enemy.InitEnemy` 0x4ADB20, `SetSummonerMiniboss` 0x4B02B0 |
| Boss Curse | Health of the stage boss and minibosses times `1 + 0.16 * curses` | `EnemyManager.SpawnBoss` 0x41A200 |
| Timed and final swarm | Health times 1.3. Speed times 1.2, after the cap. | `SwarmSummoner` 0x489AB0, `SpendCredits` 0x4895F0, `Enemy.GetSpeed` 0x4AD770 |
| Stage boss | No factor of its own at stage index 0. The 2.5 and 5 belong to stage indexes 1 and 2. | `GetHp` |

The rates are set in the `CombatScaling` static constructor (0x4700F0). The preview rounds health up to a whole point. The PC keeps the fraction, but whole-point hits need the same number of hits either way.

The Tier 1 stage boss also walks at its own PC speed (7.0 before scaling) rather than the graybox enemy speed, and the final swarm's ghosts at theirs.

#### Scaling compared with the PC

A harness-loaded custom Forest level (`load levels/example-forest.mblevel.json --map 1 --tier 0 --seed 1`, Tony McZoom) ran on the pinned build with a throwaway profile. The player was protected, the clock was sped up and single enemies were spawned by command, so these runs are assisted.

One run from 0:02 to 11:02 recorded the maximum health and spawn time of 1,398 enemies:

| Group | Largest difference from the formula |
| --- | --- |
| Plain enemies, 595 of 600 | 0.01% |
| Elites | 0.0025% |
| Timed-swarm enemies | 0.0002% |
| Final-swarm enemies, to 1:02 into it | 0.18% |
| Minibosses at 3:00 (780.0) and 8:00 (3,240.2) | 0.01% |

The other five plain enemies are the GoldenSkeleton and XpSkeleton, whose health is 30 plus the player's level.

Health and speed of single enemies were read a few seconds after the spawn, so the check is whether the run time each value implies fits the HUD clock at the reading:

| Enemy | HUD clock | Health, implied spawn | Speed, implied reading |
| --- | --- | --- | --- |
| GoblinTank | 8:23 | 58.726, 8:21 | 5.139, 8:22 |
| Stage boss | 3:13 | 8,795.6, 2:13 | 6.411, 3:06 |
| Stage boss | 8:45 | 13,420.1, 8:38 | 7.251, 8:45 |

The first stage boss reading ran on a sped-up clock, which explains its longer gap.

Contact damage was taken from the player's health, which the harness reads as an integer, so a hit shows as the formula rounded up:

| Enemy | HUD clock | PC | Formula |
| --- | --- | ---: | ---: |
| GoblinTank | 0:22 | 23 | 22.7 |
| GoblinTank | 9:16 | 29 | 28.3 |
| Stage boss | 0:30 | 31 | 30.4 |
| Stage boss | 9:29 | 38 | 38.0 |

Not read live: Goblin contact damage (no Goblin landed a hit), elite damage, the Boss Curse factor, the 90 speed cap and its rise, and the third and fourth miniboss factors, which a Tier 1 run does not reach. These rest on the native code alone.

#### Scaling in Vita3K

A `COMBAT_HARNESS=ON` build in patched Vita3K (scratch profile, graybox, Sir Oofie, seed 1, timescale 4) played Forest Tier 1 through the stage boss. The run was assisted: the harness made the player invulnerable, moved it in circles to collect XP, took the first upgrade of every level-up, placed two GoblinTanks and summoned the boss. Ordinary weapon hits did all the damage.

- GoblinTank: 22.8 damage and speed 4.30 at 0:22, then 49 health, 25.7 damage and speed 4.79 at 5:03.
- The boss spawned at 5:33 with 11,202 health, 34.7 damage and speed 6.79. It died at 10:53, 52 seconds into the final swarm, when it dealt more than 61.
- The run reached level 38 with Sword 12 and Firestaff 8, and left its gold, chests and altars unused.

With no upgrades taken, the same boss still had about 7,800 health two minutes into the final swarm. The protected player means neither run shows whether a real player survives the fight. Nothing was tuned for it.

### Graveyard enemy pool

A harness custom-level run and a stock menu-started Graveyard Tier 1 run use the same pool, and neither is Ghost only. Measured live on the pinned build (Steam build 21750826, offline, original DLL): both runs read `MapController.currentStage` as `StageGraveyard` with `startEnemies` [16] (Ghost), `checkNewEnemyInterval` 60 and `stageTime` 960, in the crypt and after leaving it, and the harness load only picks `mapData.stages[stageIndex]` without touching the timeline or the pool. The stock run was started through the game's own character and map screens (Graveyard Tier 1 on a profile that already had it unlocked; the run reports no loaded custom level), then the first crypt was left with `interact --type InteractableCryptLeave --force`. `kill-enemies` names every enemy `Enemy1(Clone)`; the kind is `Enemy.enemyData.enemyName`, read with `query-objects Enemy --fields enemyData --depth 2`.

The pool rule (measured from native code, `StageSummoner` constructor 0x486830, `AddEnemyToPoolAndPickNewCard` 0x485DB0, `SummonerController.TryAddNewEnemyCard` 0x488A60): the summoner's pool is every `EnemyData` whose `maps` flags include the current map and whose `minStage` is at most the stage index, plus the timeline's `startEnemies`. Each 60 s card draw keeps the pool entries whose `creditCost` fits the summoner's credit budget and whose `canSpawnAfterTime` is below the stage clock, and picks one at random. The comparison clock is the same float `TickTimeline` compares with `stageTime`, so `canSpawnAfterTime` is in seconds of stage time. The budget and the full draw rule are in [ordinary enemy spawning](#ordinary-enemy-spawning).

| Enemy (EEnemy) | `maps` | `creditCost` | `canSpawnAfterTime` (s) | `hp` | `speed` |
| --- | --- | --- | --- | --- | --- |
| Ghost (16), start card | 8 | 1 | 0 | 10 | 6 |
| Zombie (41) | 8 | 1 | 0 | 12 | 6.5 |
| Head (42) | 8 | 1 | 0 | 12 | 7 |
| Skeleton (0) | 9 | 1 | 0 | 20 | 5.5 |
| Ghoul (6) | 9 | 1 | 0 | 9 | 9 |
| SkeletonArmored (3) | 9 | 1.5 | 90 | 30 | 4 |
| GhostGreater (17) | 8 | 1.5 | 180 | 20 | 7 |
| GhostPurple (40) | 8 | 1.5 | 420 | 40 | 8 |
| GhostRed (39) | 8 | 1.5 | 720 | 100 | 10 |
| Miniboss_Ghostham (49), Miniboss_SkeletonKing (50) | 8 | 40 | 0 | 320 | 6.5 and 8 |

`maps` 9 is Forest and Graveyard together. All values are live `EnemyData` reads (measured). `SkeletonGold` and `SkeletonXp` have `maps` 0 and `minStage` -1, so they are not in the pool; they appeared once each (a Gold in the harness run, an Xp in the stock run) from the [special skeleton summoner](#ordinary-enemy-spawning).

Observed kinds (live `Enemy.enemyData`, 14 to 16 s apart; the run clock is anchored by HUD frames, and clock times between anchors are estimated by interpolation, with level-up pauses making the rate uneven). Stock run: Ghost only from the start to about 1:20 on the run clock (up to 14 alive), Zombie joined at about 1:30 (Ghost 6, Zombie 8), then Ghost and Zombie mixed, SkeletonArmored from about 2:20 (after its 90 s gate), and by 3:18 the live set was Ghost 18, SkeletonArmored 13, Zombie 8. Harness run: Ghost only for the first samples, then Head (11 of 13 alive) in place of Zombie. The random first draw therefore differs between runs; the drawn kinds are from the table either way. The earlier report of zombies and skeletons with no ghost was not reproduced: Ghost was present in every sample of both runs until the pool had drawn other kinds, and it stayed present in the stock run through minute 3. Evidence is in the ignored `.tools/evidence/graveyard-pool/`.

The timeline's events, read live from the stock run's `StageData` (matching the recorded copy, whose JSON stored only the list type name): miniboss events at minutes 3, 7, 10 and 13 draw from `minibosses` [50, 49] (Calcium's Dad, Ghostham); swarm events last 30 s each and carry one kind, Ghost at minute 4, GreaterGhost at 8, GhostPurple at 11 and GhostRed at 14.

The Vita preview starts with the Ghost card and follows the [shared spawn rules](#ordinary-enemy-spawning) outdoors. The Normal crypt earns no credits on the PC; the preview keeps 20 opening enemies there and adds one a second up to 60 alive, rotating through the kinds drawn so far.

Ordinary and timed swarm enemies use the table's health, damage and movement speed. Movement divides shipped speed by 2.9 PC units per world unit and 60 ticks per second. The five ordinary enemy sizes use the [fixed-camera Graveyard height measurements](#actor-scale). All five accept local sprite overrides under `enemy.zombie`, `enemy.head`, `enemy.skeleton`, `enemy.ghoul`, and `enemy.skeleton_armored` and have distinct graybox appearances when art is absent.

Each of the four timed swarms adds one enemy per second for 30 seconds alongside ordinary spawns. The PC pauses ordinary spawning and buys the swarm with credits, as the preview does on Forest. The coffin fights, scripted minibosses and end-of-stage swarm have separate rules.

### Desert and Graveyard encounter stats

The reference is Steam build 21750826 (Windows GameAssembly SHA-256 `4350a7ae25ba7aec35677c213fdceabbb638676bb00ab59131d7d9c37b6e3d9e`) and its pinned data catalog. The table gives serialized base stats confirmed through live `EnemyData` reads. The Desert grave speed modifiers came from the live scene.

| Encounter | PC HP | PC damage | PC speed (units/s) |
| --- | ---: | ---: | ---: |
| Desert graves, Ghost / Greater / Purple / Red (16 / 17 / 40 / 39) | 10 / 20 / 40 / 100 | 10 / 13 / 20 / 30 | 6 × 1.5 / 7 × 1.3 / 8 × 1.15 / 10 × 1.0 |
| Desert statue and Graveyard timeline Calcium's Dad (50) | 320 | 40 | 8 |
| Coffin fights, GhostGrave1–4 (44–47) | 1,100 / 2,250 / 5,500 / 9,000 | 20 / 25 / 30 / 35 | 7 each |
| Desert timeline sand Golem and miniboss Scorpion | 250 each | 40 / 35 | 6 / 7 |
| Graveyard timeline Ghostham (49) | 320 | 45 | 6.5 |
| Pharaoh1–3 | 8,000 each | 40 each | 7 / 7 / 3 |
| EntStage3, Forest final arena (21) | 10,000 | 22 | 3 |
| Ghost King | 500,000 | 40 | 10 |

`InteractableCoffin.GetEnemyData` (Windows RVA `0x4C7280`) selects IDs 44–47 by the shared fight index. The preview uses its four existing ghost appearances for those variants. The four grave ghosts have a measured scene size multiplier of 2.5 and the statue has a renderer scale of 4. Preview sizes follow the calibrated actor table below. Runtime HP and damage multipliers from stock tier, difficulty, elapsed time and specials are unverified for these encounters. The preview applies the base data and uses graybox pursuit and contact timing. Pharaoh1 and Pharaoh2 are the Desert Stage 1 and Stage 2 shrine bosses. Pharaoh3 is the Desert [final-arena boss](#the-tier-3-last-stage), and EntStage3 is the Forest one. The Graveyard stage asset names Ent1 as its generic timeline boss. The playable crypt route summons Ghost King through the boss room instead.

Health and damage for these fights are in PC units, covered next.

### Health and damage units

The preview counts health, shield and damage in PC points. Outside [Forest Tier 1](#forest-tier-1-enemy-scaling), enemies and bosses spawn with their `EnemyData` health and hit for their `EnemyData` damage. The weapons deal their catalog damage, so nothing converts between scales at run time. A character starts at full health (Sir Oofie 150, Fox 100, CL4NK 40) with an empty shield.

Forest and Desert ordinary enemies come from their [pools](#ordinary-enemy-spawning), Graveyard its own [enemy pool](#graveyard-enemy-pool), and the final swarm the ghost kinds, at their base health outside Forest Tier 1. The Graveyard overtime ghost is `GhostInvincible` (`EEnemy` 48, which the pinned build's crypt overtime spawns), whose table damage is 2,147,483,647: a touch kills unless evasion or a shield stops it.

Contact damage follows the pinned build's cadence. The timers count 60 Hz ticks, and they stop with the run while a menu is open.

| Rule | Preview | Pinned build | Native source |
| --- | --- | --- | --- |
| Each touching enemy attacks on its own cooldown. It starts at the attempt, so a refused or evaded hit still uses it, and leaving contact or reusing the enemy's slot does not reset it. | 18 ticks | 0.3 s | `MyPlayer..ctor`, `MyPlayer.OnCollisionStay` |
| A hit that lands opens a shared window. Only enemy hits open it (one a shield absorbs included, an evaded one not), and it refuses every source, lava and falls included, before any roll, item or shield. | Refused on the hit's tick and the next two (0.05 s) | `damageCooldown` is set to 0.15 s and refuses while above 0.1 s | `PlayerHealth.Damage`, `CanTakeDamage` |
| A contact hit that lands blocks all contact. Enemies touching in the hit's own step still attack, are refused and start their cooldowns; later ones cost nothing until the block ends. | 11 ticks (0.183 s) | 0.15 s, which lasts 0.18 s in play | `MyPlayer.OnDamage`, `FixedUpdate` |

The block is longer in play than its constant because the PC restores the collision on a 0.02 s physics step and the contact callback follows one step later; a measurement on the pinned build found 0.18 s after 572 of 585 damaging hits and 0.08 to 0.16 s after the rest. The preview keeps the measured value, 1.9% over it. 0.3 s is exactly 18 ticks, against a measured shortest repeat of 0.303 s. The 0.15 s and 0.1 s window values are exactly 9 and 6 ticks, but the PC window opens after three physics steps (0.06 s) and the preview's after 0.05 s. A dense crowd on the pinned build landed 5.5 hits a second; the preview's block allows at most 5.45.

The pinned build also pushes the player away on each damaging hit, which the preview does not do, so a crowd stays on the preview's player longer. Forest-only, combat, profile and benchmark builds keep one contact hit a second for the whole player.

Before the Tier 1 scaling, a run in patched Vita3K (scratch profile, `COMBAT_HARNESS=ON` build, graybox) left Sir Oofie standing on the Forest start while the goblins closed in: health first fell by two hits 15 ticks apart, and the run ended in defeat at tick 895. The cadence has not been run on a physical console.

### Defensive stats

The formulas come from the pinned build's GameAssembly. The method names give the place to check each one.

| Stat | Rule | Native source |
| --- | --- | --- |
| Base values | Max health 100, health regeneration 10 per minute, evasion 0.01, shield, armor and lifesteal 0. A stat is `(base + flat) * (1 + addition) * multiplication`. | `PlayerStatsNew.GetBaseValue`, `UpdateStat` |
| Armor | `v / (v + 0.75) * 0.999`. A hit is `max(1, (1 - armor) * damage)`. Sir Oofie's 0.15 gives 16.65%. | `CheckFinalValue`, `DamageUtility.GetPlayerDamage` |
| Evasion | `v / (v + 1) * 0.999`. A hit is blocked when a random roll is at or under it. | `CheckFinalValue`, `PlayerHealth.CheckEvade` |
| Damage | A shield holding anything takes the whole hit and the excess is lost. Otherwise health is `max(0, health - hit)` truncated to a whole number. | `PlayerHealth.Damage` |
| Shield recharge | Starts 6 s after the run starts or after the last hit that was not evaded, at `max(2.5 * regeneration, 25)` per second up to the Shield stat. | `PlayerHealth.Tick`, `UpdateRegenValues` |
| Regeneration | One point every `60 / regeneration` seconds. A change to the stat restarts the interval. | `PlayerHealth.Tick`, `UpdateRegenValues` |
| Max health | The stat plus, after a level-up, a flat bonus equal to the PC level, which is one less than the level the preview shows. A gain is healed. | `PlayerHealth.OnLevelUp`, `UpdateMaxValues` |
| Lifesteal | Each enemy hit restores the whole part of the stat, plus one on a roll of the fraction, on the next tick. No preview character or offered tome has any. | `PlayerHealth.OnEnemyDamaged` |
| Lava | Skips evasion; armor and shield apply. | `Lava.FixedUpdate` |
| Falling | Armor, evasion and shield apply, and the fall alone never takes the last health point. | `PlayerHealth.OnPlayerLanded` |

The Health, Shield, Evasion and Regeneration tomes change these stats. A shield tome raises the ceiling only; the recharge fills it.

### Weapons

A run has two weapon slots, or four with two levels of the [shop's](#shop) Weapon Slots upgrade (`InventoryUtility.GetNumAvailableWeaponSlots`). While a slot is free, level-up offers include owned weapons the run does not hold, marked `NEW`. A new weapon takes the next slot and keeps its own cooldown, and its upgrades change that weapon only. With more than one weapon, the HUD lists them with their levels at the bottom left; the top line still names the character's starting weapon.

A volley fires `max(1, weapon projectiles + player projectiles)` shots, except that the Shotgun always fires two. With a `burstTime`, one leaves every `max(burstTime / count, minBurstInterval) / attack speed` seconds; without one (Axe and Bow), they all leave on the same step. The next volley comes `endCooldown / attack speed` after the last interval, counted from the start of the volley (`WeaponUtility.GetAttackQuantity`, `GetBurstInterval`, `GetWeaponCooldown`, `WeaponInventory.Tick`). Hits use the [offensive stats](#offensive-stats).

| Weapon | Preview behavior | Pinned build source |
| --- | --- | --- |
| Sword | Each swing hits every enemy once within 5.25 PC units, times size, of a point 2.5 units toward the nearest enemy. | `ProjectileMelee.TryInit`, `CheckZone` |
| Firestaff | A fireball flies at the target and explodes on the first enemy it touches: 5 PC units times size, full damage to the enemy struck and 0.75 to the others. It applies no Burn. | `ProjectileExploding.TryInit`, `CheckCollision`, `Hitscan` |
| Revolver | A burst of straight shots, each aimed once when it leaves. A shot stops on its first enemy unless bounces are added. A shot with no enemy in range is skipped. | `ProjectileBasic.TryInit`, `WeaponAttack.SpawnProjectile` |
| Wireless Dagger | Homes on its target and bounces to another enemy. A shot with no enemy in range is skipped. | `ProjectileBluetooth.TryInit`, `StepMovement`, `HitTarget` |
| Bone | A straight shot that ricochets: one bounce, plus upgrades. After a hit it picks a target as a later shot does, which can be the enemy it just struck; it then flies through, as no enemy is hit twice in a row. It lives 3 s (cap 10). A shot with no enemy in range is skipped. | `ProjectileBasic.TryInit`, `FindMovementDirection`, `ProjectileBase.HitEnemy` |
| Bow | The first arrow picks a target within the arrow's stopping distance and the rest fan around that direction, plus or minus `min(2.5 * count, 357.5)` degrees. With no target the whole volley is lost. Speed is the weapon's plus `0.25 * size` and falls to zero over the 0.5 s duration (cap 1). Arrows pierce, hitting each enemy once and at most 100 plus bounce upgrades; they never ricochet. | `ProjectileArrow.TryInit`, `MyFixedUpdate`, `WeaponUtility.GetArrowSpeed` |
| Axe | No target: axes fan plus or minus `min(12 * count, 348)` degrees around the facing, ease out over 0.3 s to `1.1 * radius + 3.4` PC units and stay for the 0.82 s duration (cap 8). The radius is 3.2 times size. Each checks every 0.25 s, so it hits an enemy repeatedly; the axes covering one enemy on the same step make one hit multiplied by their number. Projectile speed and bounces do nothing. | `ProjectileAxe.TryInit`, `MyUpdate`, `CheckDamage`, `TryPopDamage` |
| Shotgun | Two instant blasts a volley, each a 35 degree cone 20 PC units long times size, aimed at an enemy within 20 units or along the facing. Damage is full to a fifth of the length and falls to zero at the end, with at least 1 dealt. Each projectile past the first adds a quarter of the damage instead of a blast. Duration and projectile speed do nothing. | `ProjectileShotgun.GetAttackDir`, `CheckZone`, `PreInit`, `WeaponUtility.GetAttackQuantity` |

All four of the Bone, Bow, Axe and Shotgun are Neutral and apply no status effect. Proc coefficients are 1, 1, 0.7 and 1.

Every weapon except the Sword and Axe picks its enemy as described in [target selection](#target-selection).

The Burn conclusion comes from static analysis of the pinned build (Steam build 21750826), not from a run: the Firestaff's projectile calls only the damage functions, no weapon path other than the Aura, laser and poison flask reaches `Enemy.AddDebuff`, and the stock description reads "Shoots fireballs that explode on impact".

The preview differs from the pinned build as follows:

- The Wireless Dagger is offered from the start. The PC locks it behind a quest that needs the Lightning Staff, which the preview lacks.
- The Shotgun is offered from the start. The PC's quest is a 5% chance from each tumbleweed interacted with on the second Desert stage (`AchievementTracker.OnInteracted`), and the preview has no tumbleweeds.
- The facing is the last direction moved, without the turn the PC's character model makes. A run or stage starts facing away from the camera. It is not saved.
- The Sword turns to the nearest enemy; the PC swings the way the character faces.
- Targeting differs in the ways listed under [target selection](#target-selection).
- Shots pass through terrain and walls, so a fireball only explodes on an enemy. An enemy's hit allowance is 0.4 world units, which is the whole hit radius of a Bone or arrow. The Axe and Shotgun use their PC sizes against an enemy's position, as the Sword does.
- The final arena does not lengthen weapon range.
- At most 128 shots are in flight across all weapons. A shot that finds the array full is dropped; the shots already flying are unaffected. The PC pools 250.

On the host (Apple M4 Max, `-O2`), `test_offline_weapon_stress.c` runs two sets of four weapons against 240 enemies for 3,600 ticks with 0, 8, 40 and 200 extra projectiles. With up to 40 extra, at most 94 shots were in flight and the array never filled; with 200, the Axe, Bone and Bow set filled it on about a third of the ticks. A simulation tick averaged at most 0.04 ms and the worst was about 1.3 ms. This is no measure of frame time or of the Vita.

A run in patched Vita3K (scratch profile, `COMBAT_HARNESS=ON` build, graybox) started Sir Oofie from the character screen, took the Wireless Dagger from a level-up with controller input, and showed both weapons listed, the Sword's ring and Dagger shots in flight. The harness made the player invulnerable and moved them to open ground, so the run is assisted.

A second pair of runs, on a scratch profile with a written save (Axe owned, four weapon slots), took the Axe, Bone, Bow and Shotgun from level-ups with controller input and showed axes, bones, arrows and the Shotgun's blast rings. The harness loaded the runs, made the player invulnerable, killed enemies and used Magnet shrines to reach the level-ups, so they are assisted. The weapons have not been run on a physical console.

#### Target selection

These rules come from the native code of the pinned build (Steam build 21750826). The obstruction mask and the heights were read from the running game, except the stage boss's center.

`EnemyTargeting.GetEnemy` (0x41CA60) picks the target of each shot from its index in the volley, counted from 0. Index 0 is always scored. A later shot is random when `floor((index + 1) * 0.75)` is greater than `floor(index * 0.75)`, which is three in four of them; the rest are scored. The 0.75 is the default of the game's `random_enemy_targeting` setting, and the default of `enemy_targeting_mode` is the scored rule rather than the closest enemy.

The scored rule (`GetSmartEnemy`, 0x41D200) gives each living enemy in range the sum of these terms and takes the highest. Distances are three-dimensional, in PC units, from the projectile's start to the enemy's center.

| Term | Value |
| --- | --- |
| Facing | `0.2 * max(0, dot)`, where `dot` compares the direction to the enemy with the way the player model faces |
| Distance | `1 / (1 + distance)` |
| Close and not ahead | 2, when `dot` is under 0.2 and the distance is under 6 |
| Boss | 0.5 for a stage boss, miniboss, final boss or special encounter enemy (`Enemy.IsBoss`, 0x4AEA50) |

- An enemy less than about 0.03 units away is skipped.
- Only a strictly higher score replaces the current pick, so a tie goes to the enemy checked first.
- A candidate is dropped when a ray to it hits the game's projectile obstruction layers, Ground and Object.

A random pick (`GetRandomEnemy`, 0x41CEC0) starts at a random enemy in range and takes the first one that is in sight.

| Weapon | Target on the PC and in the preview |
| --- | --- |
| Firestaff, Revolver, Wireless Dagger, Bone | By the shot's index |
| Bow, Shotgun | Scored, once for the volley or blast |
| Revolver and Bone after a hit | As shot index 1, which is random; the enemy just struck can be picked again |
| Wireless Dagger after a hit | As shot index 1, leaving out the enemy just struck |
| Axe | None; it fans around the facing |
| Sword | None on the PC, which swings the way the character faces; the nearest enemy in the preview |

With no enemy in range and in sight, the shot is skipped, except that the Shotgun fires along the facing.

The preview keeps these differences:

- The Sword still turns to the nearest enemy, because its facing is a separate change.
- Range is measured to an enemy's center on the ground plane. The PC tests colliders, so it reaches slightly farther.
- A tie goes to the lowest enemy slot. The PC's order is that of its physics query, which the preview has no equivalent of.
- Only terrain hides an enemy, because the preview's props have no collision. The line is sampled at 47 points.
- Heights above the ground are constants: 2.925 PC units for a shot's start, 2.7 for an enemy's center (measured on the GoblinTank; other ordinary enemies vary from about 1.4 to 4.7) and 8.7 for a stage boss's (half its measured height). The Shotgun's start is 0.4 lower on the PC.
- The horizontal offset of a shot's start from the player is left out of the score.
- Being in sight affects only the choice. Shots still pass through terrain.

`test_offline_targeting.c` covers each rule. In patched Vita3K (`COMBAT_HARNESS=ON` build, graybox, scratch profile), Fox stood at (24.6, 15.6) on flat Forest ground facing -z, with four GoblinTanks placed by the harness and ordinary spawns off. In both trials the first fireball struck the enemy ahead, and the three nearer ones kept full health. These are the positions at placement; the scores use the preview's heights.

| GoblinTank | Distance (world units) | Score | Health after the first hit |
| --- | --- | --- | --- |
| (30.2, 15.3) | 5.61 | 0.069 | 33 |
| (30.4, 14.0) | 6.02 | 0.107 | 33 |
| (31.5, 15.3) | 6.91 | 0.056 | 33 |
| (24.6, 8.5), ahead | 7.10 | 0.246 | 23 |

### Offensive stats

These formulas also come from the pinned build. A weapon stat is `(weapon base + flat) * (1 + addition)` from the weapon's own upgrades, and the player stat comes from the character and tomes.

| Stat | Rule | Native source |
| --- | --- | --- |
| Crit chance | Player (base 0.01) plus weapon (for example Revolver 0.05). Each whole 100% is a tier and the remainder is a roll for one more. Tier 0 is no crit, tier 1 multiplies by 2 and tier `n` above that by `(n / 2)^2 + n + 1`. | `WeaponUtility`, `DamageUtility.GetCritDamageMultiplier` |
| Crit damage | A critical hit is `damage * (player crit damage (base 1) + weapon crit damage) * tier multiplier`. Each enemy hit rolls on its own. | `WeaponUtility.GetDamageContainer` |
| Size | Weapon times player, capped at `maxSizeMultiplier` when that is above 1 (Wireless Dagger 3.5, Revolver 4). The Sword's reach and radius scale by it. A projectile's hit radius scales by `1 + (size - 1) * projectileSizeMultiplier`, which is 0.15 for the Firestaff and 1 for the others. | `WeaponUtility`, `ProjectileBase.Set`, `WeaponAttack.GetSize` |
| Duration | Weapon times player, capped at the weapon's `maxDuration`. It sets how long a projectile lives. The Axe's upgrades, the Duration Tome, the Chaos Tome and the shrines raise it. | `WeaponUtility`, `ProjectileBase.Set` |
| Projectiles | Weapon count plus the player's, truncated, at least 1. | `WeaponUtility` |
| Knockback strength | Weapon times player, less the enemy's `knockbackResistance`, at most 5, or 2.25 for bosses and minibosses. | `EnemyStats.GetKnockbackResistance`, `EnemyMovementRb.Knockback` |
| Knockback motion | Each unit of strength adds 10 PC units a second, away from the player for the Sword, Axe and Shotgun and along the flight for a projectile. The velocity lerps to zero at 2.5 a second and stops at 1 unit a second. A boss or miniboss takes another push only while its knockback speed squared is at most its speed squared plus 2.25 squared. | `EnemyMovementRb.Init`, `Knockback`, `MyFixedUpdate` |

The Precision, Knockback and Size tomes change these stats, and each weapon offers the upgrades its catalog entry lists. Damage is still rounded to whole health points, at least 1; the PC keeps fractions.

### Character passives

Each playable character's passive sets one flat player stat to its per-level value times the PC level, replacing the value from the level before (`PassiveAbility.SetStat`). The PC level starts at 0 and counts every level the collected XP pays, including levels whose menu has not opened yet, so a level-up menu already rolls with the new value. The per-level values come from the generated tables.

| Character | Passive | Per level | Effect | Native source |
| --- | --- | --- | --- | --- |
| Sir Oofie | Reinforced | 0.01 | Armor, before diminishing returns | `PassiveAbilityReinforced.OnLevelup` |
| Fox | RngBlessing | 0.015 | Luck, which shifts upgrade rarity | `PassiveAbilityRngBlessing.OnLevelup` |
| CL4NK | CritHappens | 0.01 | Crit chance | `PassiveAbilityCritHappens.OnLevelup` |

### XP and levels

`XpUtility.Init` builds a table of total XP per PC level: level 1 is 7, and each later level `i` adds `i^1.065 * 1.065 * 5 + 5` to a running float sum, which is rounded half to even. `PlayerXp` starts at level 0 and the preview shows that as level 1, so the cost of leaving preview level `L` is `table[L] - table[L - 1]`.

| Preview level | 1 | 2 | 3 | 4 | 5 | 10 | 14 | 20 | 30 | 50 | 100 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| XP to the next | 7 | 16 | 22 | 29 | 34 | 67 | 93 | 135 | 205 | 348 | 724 |

Each enemy drops 1 XP, its `EnemyData` value. Surplus XP carries over, and as on the PC (`EncounterWindows.OnLevelUp`) each level gained opens its own upgrade menu before the run resumes. A kill while all 240 drop slots are taken banks its XP, which is paid with the next pickup or boss collect-all. Banked and uncollected XP are lost on a stage change. Collected XP is multiplied by the XP gain stat, clamped to 0 through 10, and the fraction carries to the next pickup (`PlayerXp.AddXp`); the XP Tome, the Time Bracelet, the shrines and the Chaos Tome raise it.

At the preview's spawn pace a run gains few levels. In the host build, with a player who stands still, cannot die, receives every drop and takes the offer that does the most damage, a 600 s stage gives 573 to 619 kills and reaches level 13 or 14.

### Level-up actions

A level-up menu can reroll its offers, skip the level's upgrade or banish one offer from the run. The run starts with the charges the [shop](#shop) describes, and no other source adds to them. Down past the last offer reaches the buttons, Left and Right choose one and Cross (Enter) uses it. Each button shows the charges left and the gold price.

The rules come from the pinned build (GameAssembly SHA-256 4350A7AE...3D9E), read from its native code, not from a played PC run:

- Each use takes one charge and its price in gold. The first use of an action in a run is free and use `n` after it costs `5 * 2^(n-1) + 15(n-1)`: 5, 25, 50, 85, 140. Each action counts its own uses (`LevelupScreen.GetShopToolPrice`).
- An action with no charge left, or too little gold, does nothing. Its button is hidden in a run that never had a charge and stays on the screen at zero (`RefreshUtilityButtons`).
- Reroll draws the offers, rarities and modifiers again, independently of the previous draw, so any of them can repeat (`UpgradePicker.ShuffleUpgrades`, `InventoryUtility.GetRandomUpgrades`).
- Skip closes the menu with no upgrade and grants nothing else. The level is already gained.
- Banish, then an offer, removes that weapon or tome for the rest of the run and closes the menu with no upgrade. Circle (Backspace) leaves banish mode. A weapon or tome already held cannot be banished: the menu says so, spends nothing and leaves banish mode (`UpgradePicker.SelectUpgrade`, `RunUnlockables.BanishUpgradable`). The next run offers it again.
- A menu with fewer candidates than places shows fewer. With no candidate left, the level is gained without a menu (`EncounterWindows.OnLevelUp`).

Controller bindings: the pinned build has no dedicated action for the three buttons (`MyInputManager`); they are pressed with the UI submit action, and UI cancel leaves banish mode. Which physical buttons those are, and the order of the three buttons on the PC screen, have not been established. Cross, Circle and the order Reroll, Skip, Banish are the preview's choices.

The PC also has refresh and skip on the Moai and banish in the chest window; both are pending here ([Moai](#pressed-shrines), [chests](#gold-and-chests)). The stat shrines have none of the three on either.

A controller run in patched Vita3K (scratch profile with a written save holding two levels each of Refresh, Skip and Banish, `COMBAT_HARNESS=ON` build, graybox, invulnerable) rerolled for free, was refused banishing the held Sword, banished the Agility Tome, skipped a level, paid 5 gold for a second reroll and was refused a third with no charge left. It did not draw enough later offers to show that a banished entry stays away; the host fixtures check that. The actions have not been run on a physical console.

### Gated tomes

The values are the pinned build's `TomeData` modifiers, read from the generated tables. Rarity scales them as it does the other tomes. Stat cards for Armor, Evasion, Lifesteal, crit and Luck read as percentages.

| Tome | Stat, per Common level | Quest condition |
| --- | --- | --- |
| Armor | Armor +12% | 5000 kills as Sir Oofie |
| Attraction | Pickup Range, +0.75 Addition | 8 magnet shrines used |
| Blood | Lifesteal +10% | 12500 kills |
| Chaos | One random stat | Third stage, as many charges without leaving the zone as shrines spawned |
| Duration | Duration, +0.15 Addition | Axe at level 10 |
| Luck | Luck +8% | The Luck Tome drop is used |
| Quantity | +1 projectile | 5000 projectiles fired |
| Thorns | Thorns +15 | 250 Aegis blocks |
| XP | XP Gain, as before | 20 pots broken in one run |

Chaos takes its stat when the level is chosen, not when it is offered (`TomeUtility.CheckSpecialTomes`). It draws one [charge shrine](#charge-shrines) offer, leaving out Jump Height, multiplies it by 1.4 and by the level's rarity, and adds it permanently. The preview draws from 22 of the PC's 27 stats, for the same reason as its shrines.

There is no Cursed Tome: its stat is Difficulty, which the preview does not have. Its quest, `a_cursedTome`, is still recorded.

### Pots

Forest and Desert stages place 40 small pots and 15 big ones (`RandomObjectPlacer.GenerateInteractables`, `MapData.randomObjects`). Graveyard's own list has silver pots and pumpkins instead, and the preview places nothing there or in the final-boss arena. Square beside a pot breaks it, and it pays one of three things (`InteractablePot.Interact`):

| Chance | Reward | Big pot |
| --- | --- | --- |
| 45% | XP: 7.5% of the XP to the next level, rounded, plus 3, thrown as at most 10 equal orbs | Doubled before the split |
| 45% | Gold: three tenths of the next chest's price, at most 1000, times the gold gain stat | Doubled |
| 10% | Health: a pickup that heals 33% of maximum, truncated | Same |

XP orbs fly to the player whatever the pickup range: they start at 20 PC units a second away, ease to 50 toward the player at 2.5 a second and are collected within half a unit (`Pickup.StartFollowingPlayer`, `Update`, `FixedUpdate`). The health drop is thrown up as an orb that lands about 1.57 s later (mass 1, impulse 15, gravity 19.62) and leaves a pickup ready 0.2 s after that (`PickupOrb`). The pickup is taken within 4 PC units, even at full health, and does not grow with the pickup range (`Pickup.OnTriggerStay`). Both are lost at a stage change. Gold is credited at once, as on the PC.

Every pot also adds permanent luck of `(stage * 0.5 + 0.5) * 0.005`, the stage counted from 0, and half as much again for a big pot.

Until `a_luckTome` is completed, each kill has a 0.01% chance, once a run, to drop the quest object (`EffectManager.TrySpawnLuckQuest`). Using it completes the quest. The preview leaves it behind when the stage changes.

Where the preview differs: pots sit at random spots on the preview's own maps by the chests' placement rule, the health pickup lands at the pot without the orb's sideways drift or its flight being drawn, XP orbs fly flat, and there are no silver pots or pumpkins. The harness `state` reply reports `pots`, `brokenPots`, `nextPot` and `healthPickups`, and `interact` with a `type` of `pot` breaks one in reach.

A run in patched Vita3K on a scratch profile with a written save (`a_quantityTome` completed, 20 silver; later six reroll charges added), a `COMBAT_HARNESS=ON` build, graybox and invulnerability, bought the Quantity Tome, broke 53 pots with harness teleports and interactions, which completed `a_xpTome`, and was offered and took the Quantity Tome. A later run of the same kind showed an XP orb by the player and a health pickup at its pot, which was taken on walking up to it. It has not been run on a physical console.

### Gold and chests

Every enemy is worth 1 gold (`Enemy.GetMoney`), paid at the kill and multiplied by the gold gain stat, which the Golden Tome raises. The total keeps its fraction and the HUD shows it rounded down (`PlayerInventory.ChangeGold`). Gold, held items and the count of bought chests last for the run and carry through portals.

Each stage places 46 chests, or 69 on Graveyard (`SpawnInteractables.SpawnChests` and the map's `numChestsMultiplier`). One in twenty is free. A paid chest costs `30 * 1.22^n + 35n`, rounded half to even, where `n` is the number of paid chests already bought (`MoneyUtility.GetChestPrice`). Past 10, 20 and 30 bought chests the price also adds 300, 550 and 1200 for each chest beyond that count; past 40 and 50 it adds 2400 and 4500 for each chest beyond 30, as the native code does.

| Chest | 1st | 2nd | 3rd | 11th | 12th | 22nd |
| --- | --- | --- | --- | --- | --- | --- |
| Price | 30 | 72 | 115 | 569 | 952 | 6538 |

Opening a chest pauses the run and offers one item, which can be taken or left; the price is paid either way. The rarity weights are 70 common, 15 rare, 6 epic and 1.5 legendary, each multiplied by `1.5^(-(3 - rank) * 1.5 * ln(1 + luck))`, where rank runs from 0 for common to 3 for legendary (`Rarity.GetItemRarity`). The item is then picked evenly inside the rarity (`ItemUtility.GetRandomItemFromRarity`). The pool is what a fresh save can find: enabled items in the item pool with no unlock requirement. An item at its maximum, such as two Overpowered Lamps, leaves it. In the host simulation described under [XP and levels](#xp-and-levels), a 600 s stage earns about 600 gold, enough for five chests.

The preview differs from the PC in these ways:

- Chests sit at random reachable spots on the preview's own maps, at least 8 world units from the portal and the start. The preview maps are smaller than the PC's, so chests are denser.
- A chest opens within 2.5 world units and 2 units of height.
- The PC can turn a legendary roll into a Golden Ring according to a save statistic the preview does not keep.

On the Vita, Square opens a chest, Cross takes the item and Triangle leaves it; the desktop build uses E, Enter and B.

Pending: the PC chest window also has a banish button, which the preview's chest does not have.

### Items

A chest offers all 35 items a fresh save can find. Each copy stacks as the item's class in the pinned build does. Beacon and Wrench act on [charge shrines](#charge-shrines).

The stat items (Beacon and Wrench are under [charge shrines](#charge-shrines)):

| Item | Per copy | Notes |
| --- | --- | --- |
| Backpack | +1 projectile | |
| Beefy Ring | +10 max health; +0.002 damage per point of max health | The health is sampled once a second. |
| Beer | +0.2 damage, -0.05 max health | Both are Additions, so the health cost includes the level bonus. |
| Clover | +0.1 luck | |
| Credit Card (Green) | +0.1 chest price; +0.02 luck banked per chest opened | Only chests opened while it is held count. |
| Credit Card (Red) | +0.025 damage banked per chest opened | As above. |
| Feathers | +0.15 jump height, +1 jump in the air | An air jump first cancels any fall speed. The speed boost on each jump is **not applied**, because the preview's movement has no momentum. |
| Giant Fork | +0.15 crit chance; on a crit, a 0.14 roll (times the proc coefficient) to multiply it by 4, plus 0.15 per further copy | |
| Gym Sauce | +0.1 damage | |
| Medkit | +45 health regeneration | |
| Oats | +25 max health | |
| Scarf | +0.5 damage while off the ground | |
| Slippery Ring | +0.15 evasion | |
| Spiky Shield | +0.1 armor; Thorns of 200 per point of undiminished armor | Armor is sampled once a second. |
| Time Bracelet | +0.08 XP gain | |

Thorns answers an enemy hit that was not evaded, before the damage lands (`PlayerHealth.Retaliate`). The attacker takes the whole part of the stat, times the damage stat, with the player's crit chance, crit damage and Giant Fork.

The triggered items. `n` is the number held, distances are PC units, base damage is 8 plus the PC level, and "item damage" takes the damage stat, crit, Giant Fork and Phantom Shroud's strike like any other hit.

| Item | Trigger | Effect |
| --- | --- | --- |
| Borgar | A kill within 35 units, chance 0.02 + 0.01 per further copy | Leaves a burger for 30 s; walking over it heals the larger of 2n + 8 and 8% of maximum health. |
| Bonker | A hit, chance 0.02 + 0.015 per further copy | Bonks for 20 (+10 per further copy) times the hit. The first four bonks of a tick also repeat the hit on everything within n + 6 units (at most 10). |
| Campfire | 0.6 s within 1.75 units of one spot | +1100n health regeneration until the player leaves. |
| Cowards Cloak | Taking damage | +0.05n move speed always; each of up to 2 stacks multiplies it by a further 0.3 for 0.5n + 2 s. |
| Electric Plug | Every damage call, evaded or not | Item damage of 0.8 base (proc 0.5) to 6 + 4 per further copy enemies within 4 times size + 12 units. |
| Glove Blood | A hit, 9 s after it last caught anything | Item damage of 3.15 base within 10 units, a bloodmark of n stacks, and 7.5% of maximum health healed per enemy. |
| Glove Lightning | A hit on a living enemy, 10 s rest | Item damage of 3 base and a 3 s stun within 8 units. |
| Glove Power | A hit, chance 0.08n / (0.08n + 0.5) | Item damage of 1.25 base and a heavy knockback within 5n + 10 units; rests 3.2 - 0.2n s, held to 0.2 to 1.5. |
| Golden Glove | A kill | 0.15n more gold, the whole part certain and the rest a roll. |
| Golden Shield | Taking damage, at most every 0.1 s | (6 + a fifth of the level, at most 20) gold a copy, set when the item is picked up, at the gold stat. |
| Ice Cube | A hit, chance 0.2n / (0.2n + 0.5) | An ice hit of 0.4n times the damage, which freezes for 3 s on a 0.4n / (0.4n + 0.6) roll. |
| Mirror | An enemy hit, once every 8 - n s (at least 4) | Takes the hit, returns 1 + 0.25n times it (times the damage stat) in a 60 degree cone 10 times size long, and gives 0.5 s of immunity. |
| Moldy Cheese | A hit | 0.4n poison stacks, the whole part certain; each stack deals the damage stat (at least 1) every 0.5 s for 5 s. |
| Overpowered Lamp | A hit | The on-hit items run once more a copy. |
| Phantom Shroud | An evasion | +0.05n evasion always. For min(3 + 0.5 per further copy, 6) s: +0.5 (+0.15 per further copy) move speed, and +0.5 damage and +0.25 attack speed a stack up to 4n. The next hit is multiplied by 2 + 0.5 per further copy. |
| Spicy Meatball | A hit, chance 0.25, at most 50 a tick | 0.65 of the hit to everything within size times (n + 3) units (1 to 8). |
| Unstable Transfusion | A hit, chance 0.35n | A second roll decides the stacks. A bloodmark stack deals 0.75 base times the damage stat after 5 s, or at once when the total would finish the enemy. |
| Za Warudo | Dying | Spent: full health and 15 s of stopped time, in which enemies hold still and the player takes no damage. |

Chances marked "a hit" are multiplied by the attack's proc coefficient: the weapon's own, 1 for Thorns and Mirror, 0.5 for Electric Plug, and 0 for every other item's damage, so items do not set each other off beyond those. Debuffs tick on a shared half-second clock and the Duration stat lengthens them. An enemy takes at most 15 stuns or freezes, fading to none between 20 and 50 minutes of the final swarm. Overtime ghosts take no debuff.

Where the preview stands in for something the build takes from scene data:

- A burger is picked up at the same reach as an enemy's contact, and Campfire needs no flat ground.
- Stunned and frozen enemies still hurt on contact.
- The proc items answer a hit in a fixed order, not the order they were picked up.
- Bosses can be stunned, frozen, poisoned and marked; no boss immunity was found in the debuff path.

The remaining 52 catalog items need an unlock or are not in the normal pool, so a fresh save never meets them:

- Stat or rule changes: Anvil, Battery, Boss Buster, Brass Knuckles, Chonkplate (needs overheal), Forbidden Juice, Gamer Goggles, Gas Mask (needs overheal and poison), Idle Juice, Key, Leeching Crystal, Pot, Tactical Glasses, Turbo Skates, Turbo Socks and Wizard's Hat.
- Triggered: Bloody Cleaver, Bob (Dead), Bob's Lantern, Cactus, Cursed Doll, Demon Blade, Demonic Blood, Demonic Soul, Dragonfire, Eagle Claw, Echo Shard, Energy Core, Ghost, Glove Poison, Golden Sneakers, Grandma's Secret Tonic, Holy Book, Ice Crystal, Joe's Dagger, Kevin, Lightning Orb, Quin's Mask, Shattered Knowledge, Slutty Cannon, Snek, Soul Harvester, Speed Boi, Sucky Magnet and Toxic Barrel.
- Unsatisfiable: Skuleg and Glove Curse (Difficulty), Old Mask (elite spawn chance), Pumpkin (pumpkins), and the Cage Key, Crypt Key and Golden Ring, which have no effect of their own.

### Charge shrines

Each stage places 15 charge shrines, or 22 on Graveyard: the scene's `RandomObjectPlacer` amount times the map's `numShrinesPotsAndOtherMultiplier`, rounded half to even (`RandomObjectPlacer.RandomObjectSpawner`). Graveyard's are placed on the map outside the crypt. The final-boss arena has none.

Standing within 12.5 PC units of a shrine charges it in 5 s. Away from it the charge drains four times as fast (`ChargeShrine.Update`). The radius is the prefab's trigger sphere, and the time comes from the constructor, as the prefab serializes neither it nor the golden chance. Half a second after it fills, the run pauses on three different stats, one of which must be taken (`ChargeShrine.Reward`, `EncounterData.GetOffers`). A shrine pays once.

Each offer draws a rarity with the same luck-weighted roll as an upgrade and multiplies the stat's base value by 1, 1.2, 1.4, 1.6 or 2 from Common to Legendary, rounded to three decimals (`EncounterUtility`). A shrine is golden with chance 0.008, and all three of its offers are Legendary.

| Stat | Common value | Stat | Common value |
| --- | --- | --- | --- |
| Max Health | +15 | Attack Speed | +6% |
| Health Regen | +20 | Projectiles | +1 |
| Shield | +5 | Lifesteal | +6% |
| Thorns | +5 | Crit Chance | +5% |
| Armor | +5% | Crit Damage | +10% |
| Evasion | +5% | Knockback | +10% |
| Size | +8% | Move Speed | +8% |
| Duration | +8% | Jump Height | +10% |
| Projectile Speed | +10% | Pickup Range | +20% |
| Damage | +12% | Luck | +5% |
| Gold Gain | +7.5% | XP Gain | +7.5% |
| Extra Jumps | +1 | | |

The build's pool has five more stats that the preview has no system for, so it does not offer them: elite damage, Difficulty, elite spawn increase, powerup multiplier and powerup chance. The others are therefore offered somewhat more often than on the PC.

- Wrench: each copy shortens the charge by 4% of 5 s, to no less than 0.2 s, and raises every offered value by 7.5% (`ItemWrench`).
- Beacon: each copy adds two shrines to the stages placed afterwards, before the map's multiplier. A shrine completed while a Beacon is held heals a player within 2n + 8 PC units for 2.5n% of maximum health every half second (`ItemBeacon`, `HealingZone`). A shrine completed without one never heals.

Where the preview differs:

- Shrines sit at random reachable spots on the preview's own maps, at least 10 PC units from each other and from chests, and 8 world units from the portal and the start.
- The player's own collider is not added to the zone's radius.
- There is room for 64 shrines, which 13 Beacons reach on Graveyard.

A shrine is a pillar, gold if it is golden, over a charge bar at the bottom of the screen; once spent it is a stump, green while it heals. The harness `state` reply reports the shrine count, the next uncharged shrine's position, the highest charge and the offers, and `dismiss-levelup` picks one.

### Pressed shrines

The other shrines pay when Square is pressed beside one, and each pays once. Each stage draws 14 of them, or 28 on Graveyard (`SpawnInteractables.SpawnShrines`: 14 times the map's `numShrinesMultiplier`), each draw picking evenly among the map's `MapData.shrines` prefabs. Greed shrines are placed separately by the scene's `RandomObjectPlacer`: 8, or 12 on Graveyard.

| Shrine | Maps | Expected a stage | Reward on the PC | Preview |
| --- | --- | --- | --- | --- |
| Magnet | all | 2.8 or 3.5 (Graveyard 4.7 or 5.6) | Picks up all XP on the ground | Applied |
| Moai | all | 2.8 or 3.5 (Graveyard 4.7 or 5.6) | One of two items | Applied |
| Balance | Graveyard | 4.7 or 5.6 | One of two Rare trades: one stat doubled, another halved | Applied |
| Cursed | all | 0 or 2.8 (Graveyard 0 or 4.7) | One more stage boss | Forest and Desert only |
| Challenge | all | 2.8 or 3.5 (Graveyard 4.7 or 5.6) | A free chest after a wave of enemies, half of the time elites | Missing: the challenge health factors (7, or 15 for elites) and the shrine's own credit-card summoner |
| Greed | all | 8 (Graveyard 12) | 5% Difficulty, and gold of a tenth of the chest price or at least 25 | Missing: Difficulty |

Where two figures are given, the first is after more than two finished runs and the second is up to then, when the Cursed shrine is not in the draw. Shady Guy is one of the prefabs too and takes the same share as each of these; it is not a shrine and the preview does not have it. A draw of a shrine the preview cannot place leaves nothing, so the others keep their stock numbers.

- Moai: two different items, each rolled like a chest's but at half the player's luck (`InventoryUtility.GetRandomItemsMoai` with no Moai luck set, which nothing in the build sets). One must be taken. Pending: the PC screen also has refresh and skip buttons, which the preview's Moai does not have.
- Balance: two trades over four different stats, one stat of each multiplied by 2 and the other by 0.5 (`EncounterUtility.GetBalanceShrineOffers`). One must be taken. The stats are the charge shrine's without Projectiles and Extra Jumps, less the same ones the preview has no system for.
- Cursed: each one used adds a stage boss when the boss is summoned, 7 PC units in a random direction from the one before (`InteractableShrineCursed`, `SummonerController.SpawnStageBoss`). The portal opens and the XP is collected when the last one falls. The curse ends with the stage. The finished runs counted are those in the preview's save.
- Graveyard's boss is fought in the crypt rather than summoned at a stage boss spawner, and whether a curse reaches it was not established, so the preview places no Cursed shrine there.

Shrines sit at random reachable spots by the charge shrines' placement rule, and are used from the same distance as a chest is opened, 2.5 world units; the PC player's interaction reach was not read. Each is a short post, blue for Magnet, gray for Moai, purple for Balance and red for Cursed, and a stump once used. The harness `state` reply reports the curse count, the shrine count and the next unused shrine, `interact` with a `type` of `magnet`, `moai`, `balance` or `cursed` uses one in reach, and `dismiss-levelup` takes an offer.

### Not scaled

- Only [Forest Tier 1](#forest-tier-1-enemy-scaling) scales enemies. In Forest Tiers 2 and 3, Desert and Graveyard, enemy health, damage and speed take no tier, stage, elapsed-time or Difficulty multiplier, and bosses take no boss or final-boss multiplier.
- In Forest Tiers 2 and 3 the Stage 1 and Stage 2 bosses walk at the graybox enemy speed, not their PC speed.
- Of the items, only the [35 a fresh save can use](#items) are applied. Passives of characters the preview cannot play are absent. Overheal, damage reduction and Aegis are absent.
- Knockback resistance takes no time or Difficulty addition.
- Contact timing is the preview's, as above.

### The Tier 3 last stage

On the pinned build the last stage of a map has no stage-boss shrine. `MapController.IsLastStage` compares the stage index with the number of stages, and both map generators (`MapGenerationController.GenerateMap` for Desert's procedural mesh, `GenerateTileObjects.Generate` for tile maps) place the final spawner there instead of the ordinary one; Graveyard takes its own branch with its boss crypt. The ordinary shrine, `InteractableBossSpawner`, is the only caller of `SummonerController.SpawnStageBoss`. The final spawner, `InteractableBossSpawnerFinal` (prompt `Fight Final Boss`), has no precondition: interacting calls `MapController.LoadFinalStage`, which leaves the current stage in place while it loads the arena. The arena's cinematic calls `FinalFightController.SpawnBoss`, which spawns `currentStage.stageTimeline.boss` with the `StageBoss` and `FinalBoss` flags. On Desert that is `StageDesert3`'s boss, Pharaoh3. On Forest it is `StageForest3`'s boss, `EntStage3` (EEnemy 21, shown as Bark Vader), not the Stage 1 Lil Bark. The preview's final arenas fight those two bosses.

A harness load with the [development stage override](development.md#commands) on Desert stage index 2 showed `currentStage` `StageDesert3`, a `BossSpawnerFinal(Clone)`, and after interacting with it one enemy with `EnemyData` `Pharaoh3` (8,000 HP, 40 damage, speed 3) and flags 36. This was an assisted load on a throwaway profile with the custom-level tier capped to Tier 1, so it shows which boss the arena spawns and is not a played Tier 3. The live boss had 4,672,675 maximum HP. `EnemyStats.GetHp` multiplies boss health by 2.5 at stage index 1 and by 5 at stage index 2, on top of run, stat and elapsed-time factors; the preview applies none of these.

The same load on Forest stage index 2 showed `currentStage` `StageForest3`, a `BossSpawnerFinal(Clone)` and no placed `BossSpawner(Clone)`. Interacting spawned `EntStage3` (10,000 HP, 22 damage, speed 3) with flags 36 and 5,840,881 live maximum HP. The live maximum includes the runtime factors and is not a base value. This was also an assisted load, on a copy of the game prefix with its saves removed.

The Forest arena boss walks slower than the Stage 1 and Stage 2 bosses. Its contact deals 22. In the host build, with the boss held in range, no upgrades and no interruptions, the kill takes Sir Oofie 1,130 s, CL4NK 788 s and Fox 1,490 s. The Desert bosses (8,000 HP) take Sir Oofie 904 s, CL4NK 628 s and Fox 1,193 s on the same terms, and the Ghost King (500,000 HP, armor held at zero) takes 15.6, 10.9 and 20.6 hours. Upgrades carried into a fight shorten these.

The preview's arena is a generated graybox layout and its boss appears at the portal position without the cinematic, pylons, orbs or weapon stealing. Clear flags follow from the final boss's death and the victory exit.

### Miniboss timeline

| Stage | Stage clock | Stage pool |
| --- | --- | --- |
| Forest 1 | 3:00, 8:00 | Stone Golem, Pig |
| Forest 2 | 2:00, 7:00 | Stone Golem, Pig |
| Forest 3 | 1:30, 5:00 | Stone Golem, Pig |
| Desert 1 | 3:00, 8:00 | Sand Golem, miniboss Scorpion |
| Desert 2 | 2:00, 7:00 | Sand Golem, miniboss Scorpion |
| Desert 3 | 1:30, 5:00 | Sand Golem, miniboss Scorpion |
| Graveyard | 3:00, 7:00, 10:00, 13:00 | Calcium's Dad, Ghostham |

The pinned catalog supplies the event times. The Windows `SummonerController.EventMiniboss` at `0x487240` draws and removes a kind from its cached pool, refilling from `StageTimeline.minibosses` when empty. Several Desert event records contain Forest enemy lists. The native miniboss path reads the stage pool. Vita uses a separate seeded draw and spawns one enemy per event for the single-player preview. A suppressed harness spawn or a full enemy array consumes the event. The Graveyard stage clock runs in the Normal crypt and outdoors. The timed crypt and boss room run their own encounters, including the overtime Ghost. Timeline kills never grant coffin keys or set a stage clear flag.

### Encounter placement

A harness capture on the pinned PC build (Desert Tier 2, Stage 1, requested seed 495261) measured the four grave transforms at x = −113.5, −108.5, −104 and −99.5, all at y = 40 and z = 269.77. The statue was at (−82.73, 40, 251.52), about 24.8 PC units from the last grave. The live shrine clone was at (185.54, 9.32, −245.54). The preview places the graves and the statue at those x and z coordinates on the heightfield, converted at the preview scale, and stands each on the surface under it. When a seed's terrain cuts the row or the statue off from the center, the preview moves that group, with its spacing unchanged, to the nearest ground that can be walked to; the PC is not known to do this. The interaction radius is 1.5 world units so neighboring graves remain distinct. The stock y of 40 and whatever scene feature hosts the chain on the PC are not reproduced.

On the same PC build, Graveyard Tier 1 seed 1 had four live `CoffinTile(Clone)` centers at (−360, −40, 160), (−120, −20, 0), (280, 60, −320) and (−120, −20, −240). The PC capture shows the coffin centered inside a fenced tile. The Vita coffins also use four distinct reachable tile centers, away from the start and DungeonDoor. Tile selection, elevation, and the marker's exact spawn offset remain preview choices. The PC miniboss event uses the player-relative spawn search with movement-direction bias. Vita uses its existing connected-tile spawn search from the player's current cell. Exact PC spawn distances and offsets have not been verified. Transform captures are local under ignored `.tools/` paths.

### Verifying the route

In a patched Vita3K run on a fresh, isolated profile, controller input selected Sir Oofie, started Graveyard and walked out of the Normal crypt with assistance off. With harness positioning and combat assistance, controller input exercised the three-key refusal, entry with four keys, crossing the timer trigger and taking the timed-crypt and victory exits. The four coffin ghosts had 1,210, 2,475, 6,050 and 9,900 preview HP in the weapon-relative units that build used. One overtime Ghost appeared after the 69 s limit, and the four charged lamps brought armor from 99% to zero. The harness defeated Ghost King at 550,000 HP in the same units. The kill wrote `GRAVEYARD_CLEAR`, and both checksummed slots matched byte for byte after relaunch with one run and one clear.

The Forest Tier 3 final arena was checked as an assisted run on a fresh, isolated profile: a harness load at stage index 2, kills, teleports and a controller Square at both interactions. CL4NK found the arena boss at 4,970 of 5,000 HP (weapon-relative units) after its first revolver hits, one contact cost 1 of the old health points, and the victory exit saved the Forest Tier 3 clear flag, which was still set after relaunch. A played Forest Tier 3 is unverified: 18 played attempts across the three characters were all defeated before the final stage.

The Desert sample used a harness-loaded Tier 2 Stage 1, harness teleports and kills, and controller interactions. All five fights resolved in order, the statue saved the Graveyard quest flag, and the Desert shrine spawned its stage boss at 8,800 HP (weapon-relative units). Host fixtures cover the miniboss clock boundaries. These are emulator and host checks.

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

The final arena has no map-specific camera term in the code, so it is treated as the same model. It was not observed on the PC: a harness load [reaches the arena](#the-tier-3-last-stage), but the player died before a frame was captured. The 0.5 zoom-out flag is not observed and not modeled.

### Vita camera

`vita/combat/camera.c` implements the model and `vita/combat/test_camera.c` pins it, run by `tests/test_vita_camera.py`:

- The eye poses of four measured PC readings (Graveyard rest, Desert rest at yaw 244.75, Forest at pitch 20 and Forest at yaw 90) match within 0.05 to 0.2 PC units, and the follow distance matches the formula within 0.01.
- The player's head projects to the screen center within half a pixel for every yaw and pitch tested, and the horizontal and vertical fields of view are 116.6 and 85 degrees.
- A point behind the near plane is rejected, and the ground ahead of the player projects up the screen.

The Vita world is smaller than the PC's, so positions scale by the player's height: 2.9 PC units per Vita world unit. The coordinate frames are mirrored in z (Vita (x, y, z) is PC (x, y, -z)) and yaw is identical, so yaw 0 looks toward -z, up the old screen. Pitch starts at 20 degrees on every run start.

The right stick is the look stick (desktop arrow keys): X turns the view and Y tilts it, with stick up looking up, at 120 and 90 degrees per second at full deflection. L and R also turn the camera at 120 degrees per second (desktop Q and R), and the stick and the shoulder buttons add together up to that rate. Pitch is clamped to -40 to 75 degrees, the PC range, and the head stays at the screen center at every pitch. The yaw and pitch live in the view, not in the simulation: the view stores pitch as an offset from the 20 degree start value, so a zeroed view starts at 20. The move stick is rotated by the yaw before the simulation tick, which is the identity at yaw 0. Yaw and pitch both reset when a run starts, and a harness teleport resets the pitch, as the game's own teleport sets it to 20.

The right stick no longer aims. The Sword swing and Tony's hit scan fire along the aim vector, which turns to the nearest live enemy within their own reach (the swing distance plus its radius, and 13 world units), the lowest enemy slot on a tie. With no enemy in reach the aim vector the simulation holds is the last nonzero move direction in world space. The other weapons [pick their own targets](#target-selection), and the benchmark keeps the stick aim. The PC's opt-in manual aim for the sniper is not modeled. Movement, hitboxes, ranges and spawning are unchanged by the camera, and `test_forest_play.c` compares a run with and without tilt input.

The ground and forest walls are clipped against the near plane, boxes keep their six vertices per face, and billboards sort far to near. A sprite draws as a camera-facing quad scaled by its projected depth.

### Jump

Cross jumps during a run, the PC's south face button (A on a gamepad); desktop Enter. The PC's default gamepad map also binds jump to the right bumper and slide to B and the left bumper, but the preview keeps L and R as camera turns. A press counts only while a run is in play, so the Cross press that starts a run or confirms a level-up does not jump, and a press made in the air is refused because the base character has no extra jumps.

The player has a feet height and a vertical speed in the simulation. On the ground the height follows the terrain surface, ramps included, and a jump lands exactly on the surface under the player when it comes down. Enemy contact, spawning and enemy movement do not read the height. [Target selection](#target-selection) does, to tell which enemies the ground hides. The player's own horizontal movement does: see [Falling](#falling). The harness `state` reply reports the height beside the position.

The stock values, read from the pinned build's native code and live Linux reads: a jump adds an impulse of 1.5 times plus 0.5 times the jump force (mass times the JumpHeight stat), which on flat ground is a velocity change of twice JumpHeight; gravity is 19.62 m/s^2 plus 11 m/s^2 of extra gravity per tick, 30.62 in total; the fixed step is 0.02 s. The base JumpHeight stat is 7.0 in the shipped code (`PlayerStatsNew.GetBaseValue`), so Tony's total is 10, which the twice-JumpHeight rule turns into a 20 m/s launch and an apex of about 6.5 PC units. `GetJumpForce` has no character-specific branch: it is the rigidbody mass times the JumpHeight stat, times 1.4 only while underwater. A live run once peaked at about 7.8 PC units, but items and level-ups raise the stat, so the preview follows the shipped code rather than that run. The launch speed is per character, twice (7 plus the character's JumpHeight bonus) in PC units per second: Sir Oofie 14, Fox 16, CL4NK 18 and Tony 20. Scaled at 2.9 PC units per world unit and 60 ticks per second, the preview launches Sir Oofie at 0.0805 per tick, Fox at 0.0920, CL4NK at 0.1034 and Tony at 0.1149, with 0.002933 per tick squared of gravity for all of them; the apex runs from about 1.1 world units for Sir Oofie to 2.25 for Tony.

The jump buffer, coyote time, the jump-ready delay and the air-control formula are not determined. The preview has no buffer and no coyote time, one jump per landing, and ground control speed in the air. A terrace rise is 4 world units, so a PC-accurate jump cannot clear a terrace wall; ridges are still climbed through ramp tiles.

### Falling

The player's horizontal move follows the same cell-edge rule as enemies, with one change: a step into a neighboring cell is also allowed when the surface on the far side of the shared edge lies below the player's feet. Walking off a raised cell or ridge edge therefore carries the player over, the ordinary gravity and landing from [Jump](#jump) take over, and the feet land on the lower surface. A neighbor that is higher than the feet still blocks, so a terrace wall stays a wall (a jump apex of about 2.25 world units does not clear a 4 unit rise), and a jump from a ledge toward a lower cell lands there. A run that never meets a drop is unchanged, and enemies keep the old rule.

The stock game applies fall damage in `PlayerHealth.OnPlayerLanded`. With J the character's JumpHeight stat (base 7 plus the character's bonus) and R its FallDamageReduction, a landing at speed `v` in PC units per second does no damage below `J + 30`, and otherwise costs `base - trunc(R * base)` damage points, where `base = 10 + trunc(80 * (v - (J + 30)) / (J + 140))`. Damage is capped so the player keeps at least 1 hit point, so a fall alone cannot kill. A landing on a slope is exempt, the hit window refuses it, and the invulnerable state ignores it. All of this was read from the pinned build's native code and checked against the three earlier Calcium measurements.

The preview takes the speed from the vertical velocity at the landing tick (60 ticks per second, 2.9 PC units per world unit) and deals the damage points as PC damage under the [defensive stats](#defensive-stats). A fall is not an enemy hit, so it opens no [hit window](#health-and-damage-units). Sir Oofie has no JumpHeight or FallDamageReduction bonus (threshold 37, no reduction), Fox adds 1 JumpHeight, and CL4NK adds 2 JumpHeight and halves the damage; the values come from the content catalog. A one terrace drop of 4 world units lands at about 27 PC units per second and costs nothing; the generated layouts reach 8 terraces, so a fall off a high ridge does cost hits.

The Forest map edge needs no rule of its own. On the stock Forest the stages build no perimeter wall tiles (`mapEdgeFillType` None); instead a collider box around the grid stops a walking or jumping player at the grid boundary on all four sides, and the ground runs right up to it with no drop at the perimeter. A body that does end up outside falls with no horizontal contact until the game returns it to its last grounded position, with no damage and no death. The preview keeps the grid boundary as a wall for every move, so a player cannot leave and there is no out-of-bounds outcome to record; the harness teleport refuses a target outside the map. The blocking collider was identified by its bounds rather than by disabling it, the wall height is known only to be at least about 58 PC units, and the corners were not tested.

The stock Desert edge differs: its terrain is a `ProceduralMesh` collider 960 times the stage scale units square (extents 480 at stage 1's scale of 1.0, 528 at 1.1 and 576 at 1.2, from the live `MeshCollider` bounds of all three stages) with no perimeter wall in the data (`WorldCollider` at 1.2 times the terrain extents, `MapEdge` and a non-trigger water box at height 6 exist, and none stopped a teleported or a walking body). Walking, measured with a virtual stick, the player invulnerable and the default terrain seed: on stage 1 the ground ended at about 481 on the east, north and south edges and at about -482 on the west edge, and on stage 3 at about 577 (stage 2 was read from its collider bounds). On the west edge a steep rise near x -430 to -455 stopped the walk at z of -200, -10 and 200 (a terrain slope, not a wall; this seed only), so the west edge was walked at z 350. Past the edge there is no wall: the body keeps its horizontal velocity, falls, and is returned to its last grounded position, a few units inside the edge, about 2 s after leaving the ground (the samples were 0.5 s apart), then walks off again while the stick is held; health did not change. The corners are square: the ground ends at the same limit on each axis with no rounding, so a diagonal walk falls off whichever coordinate passes it first. Ground height just inside the edge ran from 13 to 44 units on the sampled lines. A stage 2 walk reached roughly x 469 on an eastward line and stopped on terrain. The other attempted lines also ended inside the collider, so the stage 2 ground edge remains unmeasured by walking. The preview follows this on Desert; see [the preview's Desert terrain](#the-desert-terrain-in-the-preview).

The stock Desert surface is generated from a height curve (measured: native code on the pinned build and the live assets). `MapGenerator.GenerateMap` scales the terrain mesh to (4s, 8s, 4s), with `s` the stage's `proceduralMapScale` (1.0, 1.1, 1.2), builds a 241 by 241 vertex grid (`mapChunkSize` 241, 240 cells) with vertices at x = column - 120 and z = 120 - row, and sets each vertex height to `heightCurve.Evaluate(noise) * heightMultiplier`. The world is therefore 960 s units on a side and a vertex height is curve times 11 times 8 s. The noise is Sebastian Lague's generator: a `ConsistentRandom` seeded with the run's map seed draws one offset in [-100000, 100000) per octave (the asset's own `seed` field, 257, is not read, and `offset` is 0); each octave samples Unity's `PerlinNoise` at `p * frequency + octaveOffset` with p = (cell - 120.5) / `noiseScale`, adds `(perlin * 2 - 1) * amplitude`, multiplies amplitude by `persistance` and frequency by `lacunarity`, and the finished map is rescaled by its own minimum and maximum to 0 to 1. The `blend` term (0.02 times `blendStrength`, 0) drops out on every Desert asset. `TerrainDesert` has `useFalloff` false, so the falloff map (v cubed over v cubed plus (2.2 - 2.2 v) cubed, with v the larger of the two normalized distances from the center) is never applied on Desert; `uniformScale` is 1. Noise scale, octaves, persistance and lacunarity per stage are in the table in [runtime-map-structure.md](runtime-map-structure.md). The curve (`TerrainDesert.heightCurve`, Hermite tangents, weighted mode 0, both wrap modes ClampForever) has four keys, as time, value, in-tangent and out-tangent: (0.001260, 0.000966, 1.8899, 1.8899), (0.07179, 0.10134, 0.11407, 0.11407), (0.33453, 0.11087, 0.11798, 0.11798) and (0.83125, 0.57267, -0.005949, -0.005949). Its output runs from 0.00097 to 0.5727, so the asset's `minHeight` and `maxHeight` read 0.0106 and 6.299, and the mesh's relief tops out at 50.4, 55.4 and 60.5 units on stages 1 to 3. Unity's `PerlinNoise` is engine code, not game code: on the pinned build (native code of `UnityPlayer.dll`, measured) it is Ken Perlin's improved 2D noise of the absolute values of its arguments, with the reference permutation table, returned as (noise + 0.69) / 1.483.

The preview reproduces this surface (`vita/combat/desert.c`). Against PC captures of the noise grid and mesh vertices on all three stages for three seeds, one of them not used while the code was being fitted, the noise grids match exactly and the vertex heights differ by at most 0.00027 PC units (mean 0.00015). The accepted tolerance is 0.001 PC units, under 0.001 percent of the terrain's relief and far below anything the preview moves or draws by; the remaining difference is probably the rounding of the four curve keys (estimate). The captures are game data and stay local; `tests/test_vita_desert.py` compares against them when present and skips otherwise. Capture them with the [terrain seed switch](development.md#commands).

### The Desert terrain in the preview

A Desert run generates the heightfield from its run seed and stage, so each stage has its stock scale. One preview world unit is 2.9 PC units, the origin is the map center, and preview z is the negated PC z. The player starts at the center. Forest keeps its tile grid.

| Behavior | Rule in the preview | Basis |
| --- | --- | --- |
| Walking | A step onto higher ground steeper than 45 degrees is refused; lower ground and jumps are never refused. | `PlayerMovement.maxSlopeAngle` is 45 (measured, live read). Refusing the whole step is an estimate of the stock response. |
| Staying grounded | A grounded player follows a descent of up to 1.5 times the step length, and falls past anything steeper. | Preview choice. |
| Fall damage | The stock formula; exempt when the landing ground is more than 1 degree from level. | `PlayerHealth.OnPlayerLanded` exempts a player on a ramp, and collision contacts over 1 degree set that flag (measured, native code). |
| Edge | No wall at 480 s PC units from the center. A player past it falls and returns to the last grounded position 2 s after leaving the ground, with no damage. | Measured, above; the 2 s is approximate. |
| Enemies | Walk straight at the player over any slope and are held inside the edge. | Preview choice; stock Desert pathing is not measured. |
| Spawns | On a 9 unit circle around the player, mirrored back across the player where the edge cuts it. | Preview choice. |
| Boss shrine | A seeded spot 30 to 60 units from the center, reachable and at most 15 degrees steep. | Preview choice; the PC places it elsewhere on the map. |
| Encounters | Stock x and z, moved only as far as needed to reach them. | See [encounter placement](#encounter-placement). |
| Camera | Pulled toward the player's head when ground is between them, with a 1 PC unit clearance. | Stands in for the PC's sphere cast; the clearance is an estimate. |

The mesh is drawn in blocks of 16 by 16 cells: every vertex next to the player, then every second, fourth and eighth with distance, with block edges joined so no gap opens. Without the optional surface atlas, cells are shaded by slope. With it, the terrain renderer samples `SandNew` from the pinned PC game's `m_1_TerrainDesert` material. Where the mesh dips below PC height 6, the render triangles meet a flat surface colored from `WaterDesert`. Terrain collision and movement follow the original heightfield.

The preview uses three sand repeats per terrain block, approximating the PC material's recorded base scale of 0.04. It uses the same sand across stages, with an opaque, static water color and no PC triplanar side-rock blend, ripples, transparency, or foam. Water covers low parts of the rendered mesh inside the map. Sprites draw after the ground, so hills can still fail to hide billboards behind them.

To add the surface, [stage your art manifest](#stage-the-manifest-and-pngs), then run `uv run python scripts/stage_vita_desert_surface.py "$stage"` before copying the directory to `ux0:data/megabonk/art/`. Use `--data-dir` to point the script at a different `Megabonk_Data` directory. It adds `DesertSurface.png` and replaces the `surface.desert` entry in the staged manifest. Keep the stage in `.tools/`; the VPK does not include the derived image.

In patched Vita3K, assisted Desert Tier 1 Stage 1 captures at seed `424242` showed textured sand at spawn and water filling the basin at preview position `(-28.97, 77.24)`. The same shoreline pose without the atlas showed the original slope shading. Each sampled frame used one textured surface batch: 8,952 vertices at spawn and 11,979 at the shoreline, including 1,248 water vertices. The atlas took 768 KiB of resident texture memory in the guest. These are surface submissions, separate from the [billboard budget](#sprite-draw-budget); hardware is unmeasured.

Frame times come from the run's own `run-metrics.csv` in Vita3K (isolated profile, `COMBAT_HARNESS=ON` build, harness-loaded and invulnerable, so assisted), with the player walking and the camera turning and tilting. Each row is about 90 s; at most 60 enemies were live, under the [handheld benchmark](vita-combat.md)'s 96. Vita3K timing says nothing about hardware timing, which is unmeasured, as is the time the Vita takes to generate a map.

| Run | p95 ms | p99 ms | Max ms | Intervals over 33.3 ms |
| --- | --- | --- | --- | --- |
| Forest, Tier 3 Stage 3, for comparison | 23.4 | 24.8 | 137.8 | 5 of 5,534 |
| Desert Tier 1, Stage 1 | 24.3 | 24.9 | 35.3 | 2 of 5,444 |
| Desert Tier 2, Stage 1 | 24.4 | 25.0 | 38.7 | 5 of 5,594 |
| Desert Tier 2, Stage 2 | 24.3 | 24.9 | 134.2 | 5 of 5,549 |
| Desert Tier 3, Stage 1 | 24.3 | 24.9 | 520.9 | 2 of 5,519 |
| Desert Tier 3, Stage 2 | 24.4 | 25.0 | 47.9 | 6 of 5,429 |
| Desert Tier 3, Stage 3 | 24.5 | 25.0 | 48.4 | 8 of 5,594 |
| Desert Tier 3, Stage 3, 7 minutes | 24.3 | 24.9 | 57.2 | 26 of 25,274 |

Every Desert p95 is under the benchmark's 33.3 ms limit. The single long intervals also occur in the Forest run; their cause was not traced.

#### Desert bushes, cacti, and trees

To add scenery, run `uv run python scripts/stage_vita_desert_scenery.py "$stage"` after [staging the art manifest](#stage-the-manifest-and-pngs). It reads the local installed game (`--data-dir` overrides `Megabonk_Data`), renders five 128-pixel-tall cutouts, and adds or replaces their `deco.desert_*` entries. The sand and water atlas is optional and staged separately. Copy the art directory to `ux0:data/megabonk/art/`; keep the generated files under `.tools/` on the authoring machine and out of the VPK.

| Manifest slot | Stock mesh and texture in `sharedassets1.assets` |
| --- | --- |
| `deco.desert_bush` | `Bush` (1864), `FBX_Bush_Color` (1133) from `m_bush` |
| `deco.desert_cactus_1` | `Cactus1` (1892), `Cactus` (1032) from `m_cactus` |
| `deco.desert_cactus_2` | `Cactus2` (1825), same texture |
| `deco.desert_tree_1` | `DesertTree1` (1817), `FBX_DesertTrees_Color` (1415) from `m_desertTrees` |
| `deco.desert_tree_2` | `DesertTree2` (1469), same texture |

Two complete PC transform snapshots each contain 300 bush, 120 cactus and 15 tree clones. The groups include 55/65 and 61/59 of cactus variants 1/2, and 6/9 and 9/6 of tree variants 1/2. All 435 clone names and positions match exactly in a resample of the first run; none match exactly across the two runs. Both stage records identify `StageDesert1`, including the run whose capture filename says `desert3`. Their effective seeds are unconfirmed. The known-seed PC captures for stages 1–3 contain terrain grids, so they cannot establish prop placement across seeds or stages.

The PC's `StageData.randomMapObjects` records request 300 bushes and 120 cacti in all three stages, with 15 trees in Stages 1–2 and 50 in Stage 3. They also list small rocks (seven variants, 60 requested in Stages 1–2 and 100 in Stage 3), fallen logs, houses, and landmarks. The preview omits those groups, the tumbleweed that appears in the snapshots, and pieces authored into the PC scene.

The preview uses the configured bush, cactus, and tree counts and samples their stock size ranges (0.75–1.5×, 0.8–4×, and 0.5–2.5× respectively). It samples the current heightfield with a separate deterministic random stream keyed by the preview map seed and stage, selects cactus and tree variants with equal odds, and skips water, the map margin, and a small clearing around spawn. Stock coordinates, scale draws, orientation, and shader lighting have not been matched. Props are presentation-only and do not affect movement, combat, or collision. If a file is missing, its props are omitted and the rest of the scene is still playable. The existing billboard queue rejects props behind the near plane or wholly outside the viewport and sorts the rest back-to-front with actors.

In a patched Vita3K scratch profile (Vulkan, 1×, Apple M4 Max, macOS 15.8.3), assisted runs showed cacti, bushes, and trees at spawn and across the shoreline and later-stage dunes. A second profile without art drew the original slope shading at the same shoreline and the player could still move. The debug harness's `state.desertRender` counts the previous rendered frame's world billboard submissions (excluding HUD) and separates sand and water vertices. All submitted billboards in these samples were scenery; actors used graybox geometry.

| Sample | World billboards | Terrain vertices | Water vertices | Surface submission |
| --- | ---: | ---: | ---: | --- |
| Tier 1 Stage 1 spawn, seed `424242` | 168 | 8,952 | 0 | 1 textured batch |
| Tier 1 Stage 1 shoreline `(-28.97, 77.24)`, seed `424242` | 268 | 10,731 | 1,248 | 1 shared textured batch |
| Tier 3 Stage 3 densest of eight camera samples at `(0, -100)`, stage seed `1074874845` | 187 | 8,841 | 3 | 1 shared textured batch |
| Tier 1 Stage 1 shoreline without art | 0 | 11,208 | 0 | Part of the untextured world batch |

The highest sampled count was 268 of the [7,829-sprite emulator budget](#sprite-draw-budget) (3.4%). The five scenery textures took 1.25 MiB of guest CDRAM, separate from the 768 KiB terrain/water atlas. These are submission counts and texture allocations; hardware frame cost is unmeasured.

### Differences from the PC

- Pitch is mouse-controlled on the PC and starts at 0; the preview starts at 20, the angle the game's own teleport uses, and the right stick adjusts it within the PC clamp. Camera distance is not adjustable and follows the PC formula.
- The right stick does not aim in the preview. Weapons aim by the PC's [target selection](#target-selection), except for the Sword, which turns to the nearest enemy; the sniper's manual aim is not modeled.
- The terrain sphere cast is modeled only on Desert, as a ray with clearance; on Forest and Graveyard the camera can sit inside a wall that the PC would pull it in front of.
- The 2.9 unit scale is a presentation estimate; on-screen actor size is a separate matter from camera pose.
- Desert uses its generated heightfield and optional scenery; Graveyard is a graybox slice on the Forest tile grid. Their framing has not been matched against the PC maps.
- The shipped final arena's appearance and camera were not observed on the PC.
- Frame cost on hardware is unmeasured; the projection runs on the CPU for at most about ten thousand vertices a frame.

### Verifying the camera

Run `uv run pytest tests/test_vita_camera.py` for the model and `task vita:offline:desktop` for the SDL2 fixtures, which check where the player, enemies, projectiles and portals land on screen at yaw 0 and at yaw 90, that a yawed stick-up moves the player toward the camera's up, that the right stick tilts within -40 to 75 with the head centered, that run start resets the view, that aim follows the move direction, and that tilt input leaves the simulation unchanged.

In Vita3K, build `COMBAT_HARNESS=ON bash vita/build.sh vita offline <dir>`, install it into a dedicated portable profile, and play on controller input as in [Verifying the route](#verifying-the-route). The Forest rest framing is compared with `pc-forest-rest-initial` and `pc-forest-pitch20` by the projection fixtures, not pixel for pixel: the PC captures are 1512 by 982 at run times 0:04 and 4:12, the preview starts at pitch 20 and at 0:00, so the follow distance and pitch differ. Check that the player stays at the screen center and the horizon sits near the vertical middle, that holding the right stick up or down tilts the view and stops at the limits, that holding L or R or pushing the right stick sideways swings the view and that stick-up afterward moves the player away from the camera. The Tier 3 final arena is reached with `play_route` in `assisted` mode, which is labeled assisted and shows framing only; the scripted played route currently loses in the opening swarm on both the orthographic and the perspective build, so played arrival at the final arena is open.

### Actor scale

On-screen actor size is a presentation table, `vita/combat/actor_scale.c`, separate from hitboxes, ranges, spawning and movement, which do not read it. Heights are multiples of the player sprite's height (1.35 world units, the player and skateboard together). Forest numbers come from pinned-build frames at 2560 by 1440 read by eye; the Desert and Graveyard numbers come from 1152 by 720 frames of the same build (Steam build 21750826) taken with `run.py spawn-enemy` (see "Spawning a chosen enemy" in [development.md](development.md)). A height fraction of the viewport does not depend on the aspect ratio, so the two frame sizes compare directly. Pixel heights are good to about 15 percent, so the fixture tolerance is 20 percent.

How the PC numbers were taken. Ordinary enemies stand beside the frozen player at the same camera depth (forward offset 0.1, sideways 5 to 15 units), so their pixel height divides directly by the player's. Bosses stand 20 to 26 units ahead; their height is the pixel ratio times (follow distance + distance ahead) over the follow distance, with the follow distance 12.2 at run clock 0:17 and the camera pitch near zero. Lil Bark is in every boss frame as a control: it reads 4.2, 4.5 and 4.9 times the player in three frames, so boss numbers carry about 10 percent from that spread on top of the 15 percent reading error. These are resting poses; the earlier walking Lil Bark frame read 5.8 times.

Graveyard framing and actor scale were also captured on the PC map itself outside the first crypt, on Tier 1 with seed 1. With the harness map override (`load --map 8`), enable invulnerability and use `interact --type InteractableCryptLeave --force`. Let the transition finish before freezing the gameplay camera. The crypt door fills the center behind Tony, with the tall map walls visible to either side. Tony and his skateboard occupied about 0.19 of the 720 px frame in the two actor samples.

With waves off, the harness placed enemies 5 units to either side at Tony's starting height and 0.1 units ahead along the camera heading. Play resumed briefly for the spawn animations before each capture, so actor depth is approximate. In the frame with both ordinary enemies, Tony measured about 140 px, Graveyard's `Skeleton` about 117 px (0.84 player heights) and `Zombie` about 128 px (0.91). The `SkeletonDusty` row below describes a different enemy asset. In a second camera heading beside the crypt, the flying `Ghost` measured about 120 px against a 135 px Tony (0.89), within the 20 percent fixture tolerance of the earlier 0.79 flight reading. The raw PNGs and placement replies are local under `.tools/evidence/graveyard-actor-scale/`.

A second Graveyard capture used a fixed, level camera 16 units from Tony and one enemy at a time, 5 units to either side and 0.1 units ahead. The table gives approximate screen heights from the first fully drawn frames on both sides, including the skateboard for Tony and the tongue for Head. Spawn and walking poses introduce variation, so the values describe the captured silhouettes.

| Graveyard actor | PC height relative to Tony | Vita sprite height relative to player |
| --- | --- | --- |
| Zombie | about 1.25 | 1.25 |
| Head | about 0.9 to 1.0 | 0.95 |
| Skeleton | about 1.15 to 1.2 | 1.18 |
| Ghoul | about 0.95 to 1.0 | 0.98 |
| SkeletonArmored | about 1.25 to 1.35 | 1.30 |

The fixed-view readings put Zombie and Skeleton taller than in the earlier two-enemy frame. The preview uses the fixed-view value for Zombie and the rounded midpoint of each range for the other four. Width scales with height using each actor's existing aspect ratio. The [anchored contact-sheet workflow](development.md#anchored-contact-sheet) describes how to reproduce the comparison.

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
| Stone Golem and Sand Golem (scale 1.2) | 3.3 (Forest) and 3.6 (Desert) | measured | Stone Golem 2.74; the Sand Golem keeps the size of the plain enemy |
| Slime | 0.67 | measured | 0.67 |
| Bee | 0.75, wings included | estimated, the wings blur the outline | 0.75 |
| BoomerSpider | 0.86 | measured | 0.86 |
| Golem | 1.5 | measured | 1.5 |
| GoblinTank | 1.84 | measured | 1.84 |
| Pig (`MinibossPig`) | 2.5 | measured | 2.08 |
| Calcium's Dad (`Miniboss_SkeletonKing`, scale 4) | 4.5 | measured | 3.74 |
| Ghostham (scale 1.3) | 3.0 | measured | 2.5 |
| Scorpion miniboss (scale 1.1) | 5.3 with the tail raised, carapace about 2.7 | measured | reuses the preview Scorpion sprite |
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
- The final-arena boss was measured only through its origin offset. It is the [map's Stage 3 boss](#the-tier-3-last-stage) on Desert and Forest, and the preview draws it at the shared boss size; the size of EntStage3 (`rendererScale` 2.3) on the PC has not been measured.
- Desert on the PC is not a reliable measuring arena: seeds differ in fog and in how the player's height wobbles, which is why the Scorpion rows are estimates.
- The earlier Fox, Lil Bark and boss framing checks in Vita3K used harness-assisted loads and teleports, which show framing only.

#### Vita3K checks of the calibrated table

Run in the isolated patched profile with a `COMBAT_HARNESS=ON` offline build, real controller input through the control socket, and the harness `state` read after each step.

- **Assisted route with relaunch save evidence (patched Vita3K, isolated profile, fresh save, `COMBAT_HARNESS=ON` build):** the menus, the CL4NK claim and purchase, the character and map pickers and every run start used real controller input; the stage encounters used the harness (`teleport`, `interact`, `kill-enemies`, `invulnerable`), so the route is assisted, not a played clear. Forest Tier 1 (shrine boss, then a death to record the clear: `F1` and the CL4NK quest flag), a farmed run for silver, the quest claim and the 14 silver purchase on the character screen (silver 17 to 3, owned flag), Forest Tier 2 as CL4NK through the Stage 1 portal (Desert quest flag on arrival at Stage 2), the Desert Tier 2 grave chain and statue (Graveyard quest flag on the statue kill), and the earlier Graveyard shrine slice's four coffins and boss (clear flag saved on the run's end). The checksummed save held the flags `F1`, CL4NK quest, claimed, owned, Desert quest, Graveyard quest and Graveyard clear with 4 runs and 2 clears. After a SIGTERM exit and a relaunch the two save slots were byte-identical, the character screen read the same counts, a Graveyard run started from the pad, and `state` reported `assisted` false. Limits: a harness build makes every map and tier selectable, so this route does not exercise the unlock gates in play (the host fixtures do), Desert Tier 1 was not cleared before Desert Tier 2 for that reason, and the Tier 1 clear needed a death after the boss rather than a survived clock.
- **Played, unassisted (`assisted` false at every sample, no art staged, so graybox):** Forest Tier 1 as Sir Oofie (defeated at 0:23) and as CL4NK (alive at 0:34, the end of the scripted route), Desert Tier 1 and Graveyard Tier 1 as CL4NK (alive at the end of about 20 seconds each). Forest and Desert enemies draw as player-height boxes with the player a 1.35-unit box, so the player reads about 0.20 of the frame at pitch 20 against 0.17 on the PC (inside the 20 percent band). Graveyard ghosts drew as flat slabs about two player heights long (captured before the ghost length changed from 2.0 to 1.25). Level-ups were confirmed with a single Cross press each. Every enemy box sat on the ground and none was cropped.
- **Played with art staged (Graveyard, Sir Oofie, ghost sprites):** the ghost sprites drew grounded as wide, flat shapes at the earlier 2.0 length, which is the sideways stretch of upright ghost art described above.
- **Assisted, Forest Tier 3 through the harness:** each stage's shrine, boss kill and portal, then the final-arena entrance, reached the final arena with its boss. The graybox boss is the old 1.1 by 3.2 box, which fills the view once the boss reaches the player; its walk speed meant the 6-unit PC separation lasted under a second, so no clean separation frame exists without art.
- **Assisted with the harness's `load-level` `map` argument and `interact` `type` `encounter` (isolated profile, no art unless noted):** the Desert boss shrine, all four Graveyard coffin fights (Calcium's Dad as the gray box, Ghostham as the olive box), and the Graveyard boss all start and render. Minibosses draw as graybox boxes capped at 3.2 units tall and 1.1 half-width, so Calcium's Dad's box is about 2.4 player heights against the table's 2.8 and the PC's 4.5, and both minibosses fill much of the view once they reach the player.
- **Assisted with art staged:** the Desert Tier 1 boss draws the Lil Bark sprite grounded and uncropped at the 6-unit separation and reaches the HUD bar as it closes. The Desert grave chain draws the plain ghost and the Red ghost sprites as small flat ellipses at the new 1.25 length, the Greater ghost as a graybox box and the statue boss as a gray box (both captured before their art existed).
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

The manifest is a JSON object with a `slots` array. Each entry needs a `slot` string from the table below and a `file` string giving the case-sensitive path to a standalone PNG relative to `art/`. Use one entry per slot. Slot names and file paths must fit in 63 bytes each, and the loader reads up to 256 entries (see [sprite memory](#sprite-memory)). Use PNGs with visible pixels; RGBA with a transparent background works for cutout sprites. The loader uses `slots`; `fallbacks` is audit metadata.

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

### Sprite memory

The preview keeps only the sprites the current map and character can draw. It reads the manifest, releases the JSON, and then decodes, uploads and frees one PNG at a time, so at most one decoded image is held. The swap happens before the frame's drawing scene starts, after the GPU has finished with the old textures.

| Resident for | Slots |
| --- | --- |
| Every map | `enemy.boss`, the four ghosts, `drop.xp`, `projectile.dagger`, `portal.normal`, `portal.final` |
| Forest only | `enemy.normal`, `enemy.slime`, `enemy.bee`, `enemy.boomer_spider`, `enemy.golem`, `enemy.goblin_tank`, `enemy.miniboss_golem`, `enemy.miniboss_pig`, `deco.tree` |
| Forest and Graveyard | `enemy.skeleton`, `enemy.ghoul`, `enemy.skeleton_armored` |
| Desert only | `enemy.mummy`, `enemy.scorpion`, `surface.desert`, the five `deco.desert_*` slots; `enemy.skeleton_king` is shared with Graveyard |
| Graveyard only | `enemy.zombie`, `enemy.head`, `enemy.ghostham` |
| Loadout | the character and, for characters with weapon art, its weapon |

Stage portals and the final arena stay on the same map, so nothing is reloaded. A new run with another character or map releases what no longer applies and loads the rest. The title screen uses the Forest set with Tony. A harness `spawn-enemy` of a kind from another map draws it in graybox. Each swap logs `sprite: N of M resident` with the texture bytes, plus one `sprite: graybox for <slot>` line per missing slot once any sprite has loaded.

The table holds 256 entries. The planned 230-slot art set below leaves room for the six optional Desert surface and scenery slots:

| Group | Count |
| --- | ---: |
| Characters | 21 |
| Weapons | 30 |
| Tomes | 26 |
| Items | 87 |
| Enemies | 53 |
| Shop | 8 |
| World | 5 |

The heap is 8 MiB (`_newlib_heap_size_user`). The preview held 237,568 bytes of it without sprite pixels in a short Vita3K run, which leaves 8,151,040 for loading. Textures live in CDRAM. An application has 112 MiB by default, and libvita2d holds three 2 MiB display buffers and a 256 KiB font atlas, which leaves 110,886,912 bytes. libvita2d allocates one block per texture, rounded up to 256 KiB, so a 256 by 256 RGBA sprite costs 262,144 bytes and all 230 would cost 60,293,120. Loading the 230 synthetic sprites at that size peaked at 751,827 bytes of heap in the host fixture.

To check an art directory against both budgets, build and run the host fixture. It fails on more than 256 entries, any file that would fall back to graybox, or either budget:

```sh
python3 vita/combat/sprite_fixture.py --planned .tools/vita-offline/planned-art
cc -std=c11 -DCOMBAT_DESKTOP -DCOMBAT_OFFLINE -Ivita/combat -Dmalloc=test_malloc -Drealloc=test_realloc -Dfree=test_free -include vita/combat/test_alloc.h -c vita/combat/asset_loader.c -o .tools/vita-offline/asset_loader.o
cc -std=c11 -DCOMBAT_DESKTOP -DCOMBAT_OFFLINE -Ivita/combat -Dmalloc=test_malloc -Drealloc=test_realloc -Dfree=test_free -include vita/combat/test_alloc.h -c vita/combat/sprite_assets.c -o .tools/vita-offline/sprite_assets.o
cc -std=c11 -DCOMBAT_DESKTOP -DCOMBAT_OFFLINE -Ivita/combat vita/combat/test_sprite_budget.c vita/combat/test_alloc.c .tools/vita-offline/asset_loader.o .tools/vita-offline/sprite_assets.o -lm -o .tools/vita-offline/test_sprite_budget
.tools/vita-offline/test_sprite_budget "$stage"
```

The counted heap is what the fixture's allocator sees; it does not include allocator overhead or the font's glyph cache. CDRAM use is computed from the allocation rule, because Vita3K reports a constant free size.

### Sprite draw budget

**The working budget is 7,829 textured sprites in one frame, measured in an emulator only. Hardware is unmeasured, and a Vita GPU should be expected to manage far fewer.** The figure says nothing about fill rate or draw cost on a console.

The limit reached is memory, not frame time. libvita2d serves each textured quad from a 2 MiB per-frame pool, 96 bytes at a time. The preview reserves its scene vertices from the same pool, about 1.28 MB, and the figure also leaves 64 KiB for the HUD. libvita2d does not check for a full pool before writing a sprite's vertices, so a frame must stay under the budget. Actor billboards and HUD text come out of the same pool.

60 fps was not lost at any count up to the budget, at either size:

| Scene | Sprites | Size | Median frame | p95 frame | Time to queue the sprites |
| --- | ---: | ---: | ---: | ---: | ---: |
| Title | 0 | 32 px | 16.6 ms | 20.3 ms | 0 ms |
| Title | 2,048 | 32 px | 16.6 ms | 20.7 ms | 3.3 ms |
| Title | 7,829 | 32 px | 16.6 ms | 22.8 ms | 9.8 ms |
| Title | 7,829 | 192 px | 16.6 ms | 22.3 ms | 9.7 ms |
| Forest | 7,829 | 32 px | 16.6 ms | 23.4 ms | 9.6 ms |
| Forest | 7,829 | 192 px | 16.6 ms | 24.2 ms | 9.5 ms |

Conditions:

- Patched Vita3K with its Vulkan renderer on an Apple M4 Max with macOS 15.8, a fresh profile, 1x resolution, double-buffer memory mapping and surface sync disabled. Other processes on the host were busy, with a load average of 7 to 10.
- Each step records 3 s after 0.5 s of warm-up. A step counts as losing 60 fps when more than 5% of its frame intervals exceed 25 ms with v-sync on, or 16.667 ms with it off.
- Sprites are synthetic 256 by 256 RGBA round cutouts, 8 textures, drawn at 32 and 192 px and spread over the screen, so large sprites overlap heavily.
- The title figures are three launches per mode. The Forest figures are one launch per mode, about a minute into a graybox run without user art.

V-sync could not be disabled. With the guest's vblank wait and the emulator's `v-sync` setting both off, the host still presents in FIFO mode: idle frames arrive in bursts with an 8.3 ms median and a p95 of 16 ms. These results therefore only show where 60 fps is lost. Above about 4,096 sprites the guest CPU became the limit in that mode, with a 12 ms median frame at 7,829.

To repeat the measurement, build the probe, which installs beside the preview as `MBVK00010`:

```sh
COMBAT_SPRITE_PROBE=ON bash vita/build.sh vita offline .tools/sprite-probe/build/probe
```

It reads `ux0:data/megabonk-vita-offline/probe.cfg`, one `key=value` per line, and writes `probe.log` and `probe.csv` beside it. Summarize the CSV files with `uv run python vita/combat/sprite_probe_report.py`.

| Key | Default | Meaning |
| --- | --- | --- |
| `mode` | sweep | `burst` draws `count` sprites from `start_frame` on instead of climbing the counts |
| `scene` | title | `forest` measures over a live run with the player kept alive |
| `vsync` | 1 | 0 skips the guest's vblank wait |
| `count`, `start_frame` | 230, 0 | burst size and first frame |
| `size` | 32 | burst sprite side in pixels |
| `textures`, `textured` | 8, 1 | texture count; `textured=0` draws flat rectangles |
| `ring_kib` | 0 | GXM VDM ring size; 0 keeps libvita2d's 128 KiB |

### First-frames crash in Vita3K

Patched Vita3K crashes when the very first frame of the preview draws a few hundred sprites. It depends on how much that frame draws compared with the size of the GXM VDM ring buffer, which Vita3K uses to hold its queued render commands:

| VDM ring | Sprites | First drawn on frame | Result |
| --- | ---: | ---: | --- |
| 128 KiB | 100 | 0 | runs |
| 128 KiB | 230 | 0 | crashes |
| 128 KiB | 230 | 3 | runs |
| 128 KiB | 7,829 | 300 | runs |
| 64 KiB | 100 | 0 | crashes |
| 1 MiB | 230 | 0 | runs |
| 1 MiB | 3,000 | 0 | crashes |

With the default ring the emulator faults in `VKContext::check_for_macroblock_change` with a null render target, so a draw ran on a context whose scene was never set up. With the other ring sizes it faults in `cmd_handle_set_state`.

The probe also crashes with no user art staged, so decoding and uploading art is not needed. An earlier build that loaded every sprite at startup did not crash in four launches, which is unexplained. The following were also ruled out: textures (flat rectangles also crash), the number of textures (one is enough), loading the sprites before the first frame, vertex pool exhaustion, asynchronous pipeline compilation and memory mapping.

TODO: the emulator defect behind the crash is unidentified. Overrunning the command ring while the render thread is busy with the first scene is a hypothesis, which does not explain why later frames that exceed the ring by far render normally. No console has been tried. Until this is settled, keep the first frame's draw count low.

### Install the preview and art

1. Build with `task vita:offline` using the [pinned vita-runtime checkout](vita-runtime.md#build-and-test), then install `.tools/vita-offline/megabonk-vita-combat.vpk` as `MBVK00009`.
2. **Vita3K:** Close the title. Find `ux0` in the active profile's filesystem. In the [isolated portable setup](vita-runtime.md#combat-with-focus-free-emulator-controls), it is `portable/fs/ux0/` beside the emulator app. Copy the contents of the stage, preserving any relative subdirectories:

   ```sh
   ux0=/path/to/isolated/portable/fs/ux0
   mkdir -p "$ux0/data/megabonk/art"
   rsync -a "$stage/" "$ux0/data/megabonk/art/"
   ```

3. **Vita hardware:** Close the title. In molecularShell or VitaShell, create `megabonk` under `ux0:data/` and `art` inside it. Copy the staged contents over the shell's FTP connection or through VitaShell USB storage if it exposes `ux0:`.
4. Verify that the manifest is directly at `ux0:data/megabonk/art/asset_manifest.json`, and start the title. To see the character, boss, and default ghost sprites in Forest Tier 1, select a character with staged art, summon and defeat Lil Bark at the boss shrine, then survive the grace period until the final swarm. Goblins use `enemy.normal`; the other Forest kinds have their own slots.

If the art directory or manifest is absent, or the loader cannot read a `slots` array, the preview runs in graybox. A missing slot, missing or undecodable PNG, fully transparent texture, or failed upload falls back to graybox geometry or HUD text for that slot. Other usable sprites still draw. The boss shrine, weapon attack effects, upgrade and tome text, counters, clock, and interaction prompts keep their existing presentation. Weapon icons are for the HUD.

The desktop fixtures and Vita both decode with the vendored stb_image and upload RGBA pixels. World sprites use the same terrain height as the boxes they replace, including on terraced cells. The renderer submits world geometry, then world billboards with the player sprite last, then the HUD. On desktop, set `MEGABONK_ASSET_DIR` to use a manifest directory. With no manifest directory configured, `MEGABONK_SPRITE` remains available for the single-file player fixture. The desktop build disables SDL text input so the macOS press-and-hold accent menu does not interrupt held WASD movement.
