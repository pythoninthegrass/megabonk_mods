---
id: TASK-084.05.44
title: Add the PC harness setup commands to the Vita preview and vita_mcp
status: In Progress
assignee: []
created_date: '2027-01-02T02:00:58Z'
updated_date: '2027-01-02T02:01:14Z'
labels:
  - ps-vita
  - vita-delivery
  - dev-harness
dependencies: []
references:
  - TASK-091
  - TASK-084.05.41
  - TASK-094.03
documentation:
  - docs/vita-runtime.md
  - docs/development.md
parent_task_id: TASK-084.05
priority: high
type: feature
ordinal: 1000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Vita checks lose most of their time to setup: farming gold and XP, hoping for a given offer, waiting for a stage clock. Add the PC harness commands that remove that, plus three the PC lacks, to the Vita preview and to `vita_mcp`. This is the first task of the Forest Tier 1 slice; TASK-084.05.41 and TASK-094.03 use it.

**Decided, do not reopen**
- Keep the file queue. TASK-091 (other transports) is not part of this; transport has not been the bottleneck.
- Reuse PC names and fields, not PC code: the PC handlers call Unity. Each command is a new C handler plus a Python tool.
- Offline build only. In the Forest-only build each new command answers `unsupported: needs the offline build`.
- Everything new in C sits under `COMBAT_HARNESS`, which `vita/build.sh` checks is absent from shipping VPKs.
- A fixed seed already works (`load`), so add nothing for it.
- Not wanted: `query_objects`, `perf` profiling, `silver`, editor, UI, camera, music and lighting tools, or a jump-to-time command (`timescale` covers it).

**Where the code goes**
- Handlers and the `COMMANDS` table: `vita/combat/harness.c`. Follow `handle_kill_enemies` for argument checks, `require_live_run`, `write_assisted` and error text.
- Anything needing static functions in `vita/combat/combat.c` becomes a `combat_harness_*` function beside `combat_harness_kill_enemy`, declared in `combat.h`.
- Limits: a command is at most 512 bytes and a result 2,048 (`harness.h`). `state` is already large, so do not add to it.
- `vita_mcp` (separate repository, sibling checkout): `build_*` functions in `src/vita_mcp/harness.py`, tools in `src/vita_mcp/server.py`, tests in `tests/test_harness.py`, docs in `docs/harness.md`.

**Commands.** All need a live, unpaused run. A command that changes the run sets `harness.assisted`; a read does not. Bad input is refused and changes nothing. Every result also carries `assisted`.

| Command and fields | Behavior | Result |
| --- | --- | --- |
| `gold` `amount`? | Read, or set `game->gold` directly so quest and earned-gold counters do not move. Integer 0 to 16777216 (exact in a float). No `max`. | `before`, `after` |
| `item` `name`, `amount`? | Name matches `loot_item(i)->name` with `names_match`. Integer 0 to 99. Raise with `combat_grant_item`; lower by setting `items[]` and calling `combat_refresh_items(game, true)`. | `item`, `before`, `after` |
| `xp` `amount` | 1 to 1000000, before the XP multiplier. Call `combat_gain_xp`, then `open_menu_if_due`, so the normal level-up menu opens. Play phase only. | `amount`, `level`, `menuOpen` |
| `set-offer` `name`, `slot`?, `rarity`? | Changes the window already open. Level-up: replace offer `slot` (default 0) with the named upgrade (`upgrade_name`), built by the `build_offer` code in `upgrades.c`. `rarity` is common to legendary, default common, and is refused for an upgrade not yet owned. Refuse an upgrade at max level, one `may_join` rejects, or one already in another slot. Chest: set `offered_item`; `slot` and `rarity` are refused. Shrines and no window: refused. | `window`, `slot`, `name`, `rarity` |
| `dismiss-offers` `choice`? or `skip`? | `choice` does what `dismiss-levelup` does; share that code. With neither, close without a reward: a level-up still gains its level and spends no charge, a chest item is left, a shrine gives nothing. `skip` is level-up only and uses `combat_skip`, so it needs a charge. | `windowWasOpen`, `window`, `action`, `closed`, `reason` |
| `spawn-enemy` `name`, `distance`?, `count`?, `lateral`? | Name is a `CONTENT_ENEMIES` id such as `Goblin` or `GoblinStrong`. Place ahead along `view->yaw`, in Vita world units like `teleport`: distance default 3.5, above 0 to 30; lateral within 30; count 1 to 20, spaced 1.4 apart. Use `set_run_enemy` with the kind's normal HP. Works while `spawns` is off, as on the PC. Skip spots the map refuses and report the number placed. Refuse stage bosses (use the shrine) and kinds the preview lacks. | `name`, `requested`, `spawned`, `enemies` (`id`, `position`, at most 8) |
| `damage` `amount`, `nonlethal`? | 1 to 99, `nonlethal` default true (keeps 1 HP). Takes health, not shield, with no attacker and no evasion. Respect `invulnerable` and the hit window, and report that as `blocked`. Share the tail of `damage_player` (hurt time, triggers, defeat) instead of copying it. | `requestedDamage`, `actualDamage`, `healthBefore`, `healthAfter`, `blocked`, `reason` |
| `timescale` `value` | Integer 1 to 10. Stored in `CombatHarness`, where 0 means 1, so a new run resets it. `advance_frame` in `main.c` multiplies the elapsed time it adds to `accumulator`; the simulation still runs whole 60 Hz ticks, so a seed gives the same run. | `value` |
| `enemies` `name`?, `limit`? | Read only. Nearest first, limit 1 to 8, default 8. HP, contact damage and speed are the values the tick uses, in PC units, so scaling work can read them back. | `total`, `truncated`, `enemies` (`id`, `name`, `position`, `distance`, `hp`, `damage`, `speed`) |

Keep one table from `CombatEnemyKind` to content id for `spawn-enemy` and `enemies`, so TASK-084.05.41 adds its new kinds in one place. Leave the older names in `state.enemyKinds` alone.

**In `vita_mcp`**: tools `gold`, `item`, `xp`, `set_offer`, `dismiss_offers`, `spawn_enemy`, `damage`, `timescale` and `enemies`, with the same `variant` and `timeout` arguments as the others. Also fix `load`: it refuses `map`, but the game already accepts 1 (Forest), 2 (Desert) and 8 (Graveyard).

**Working on it**
- C tests are in `vita/combat/test_harness.c`, run by `uv run pytest tests/test_vita_offline_play.py` (needs `task vita:offline:content` once).
- Build with `COMBAT_HARNESS=ON bash vita/build.sh vita offline .tools/vita-offline-harness`. Use the patched Vita3K and a scratch profile as `docs/vita-runtime.md` describes, never a profile with real saves.
- `.mcp.json` installs `vita_mcp` from its published main branch, so new tools do not appear in an agent session until that repository is pushed. Before then, test them from the local checkout.
- Commit in each repository separately. Do not push or merge either without the owner's approval.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Host tests in vita/combat/test_harness.c, written red first, cover success, refusal and bad input for gold, item, xp, set-offer, dismiss-offers, spawn-enemy, damage, timescale and enemies, and pass under ASan and UBSan
- [ ] #2 A test shows a seeded run reaches the same state at timescale 1 and at a higher timescale after the same number of ticks
- [ ] #3 Every result fits the 2,048-byte limit, including enemies and spawn-enemy at their largest
- [ ] #4 Reads leave the assisted flag alone, and commands that change the run set it
- [ ] #5 vita_mcp exposes the nine new tools and load accepts map 1, 2 and 8, with tests, and task test and task lint pass there
- [ ] #6 Default and shipping VPKs still pass the harness leak check, and the Forest-only build answers the new commands as unsupported
- [ ] #7 On patched Vita3K with a scratch profile, each new command is run once through vita_mcp and its result recorded here
- [ ] #8 docs/vita-runtime.md and docs/harness.md in vita_mcp describe the commands and where they differ from the PC
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
