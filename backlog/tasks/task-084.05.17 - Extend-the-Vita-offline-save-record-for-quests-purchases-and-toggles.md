---
id: TASK-084.05.17
title: Extend the Vita offline save record for quests, purchases and toggles
status: Done
assignee: []
created_date: '2026-12-27T21:21:55Z'
updated_date: '2026-12-29T02:19:26Z'
labels:
  - ps-vita
  - vita-delivery
dependencies: []
documentation:
  - docs/vita-offline.md
parent_task_id: TASK-084.05
priority: high
type: enhancement
ordinal: 411000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
The offline save is a 36-byte MFR2 record with one 32-bit flag word, 13 bits used. It cannot hold quest counters, quest claims, purchases, shop levels or item toggles, which the quest, unlock and shop work needs. Existing player saves must survive.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 The record holds per-stat counters, quest completion and claim sets, purchases, shop levels and toggles for the full catalog
- [x] #2 MFR1 and MFR2 records load without losing progress, and the Forest-only title still reads its own records
- [x] #3 A partial or corrupt write falls back to the previous valid slot
- [x] #4 Host fixtures cover round trip, migration and relaunch
- [x] #5 docs/vita-offline.md describes the record
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
Layout and migration approved. Old playtest saves are disposable, so there is no downgrade mirror.

1. MFR3 record in new slot files (progress3.0/.1). The MFR2/MFR1 files are read for migration and never written, so an older build keeps its own save and cannot touch the new record.
2. Layout: the 32 MFR2 header bytes unchanged, then u16 entry count, u16 zero, entries (u8 kind, u8 name length, name, u32 value), u32 FNV-1a. Entries are keyed by (kind, catalog ID string), never by row index. Unknown entries are kept and rewritten. A valid newer-format record is never overwritten. Capacity 1024 entries, 37,928 bytes maximum; the pinned catalog needs at most 536 entries, 9,825 bytes.
3. Migration copies runs, clears, kills, best level, flags, silver and sequence verbatim with an empty entry table. TASK-084.05.18 derives quest entries from the flags.
4. Failing host fixtures first: round trip, MFR1 and MFR2 migration from literal old bytes, relaunch, truncated and corrupt slots, interrupted write, untouched old files, newer-format record, full table, unknown entries.
5. Only COMBAT_OFFLINE code changes. Compare Forest-only, combat and profile binaries before and after.
6. Run the focused pytest, task vita:offline:desktop, task vita:offline, task check, then a patched Vita3K scratch-profile check, and describe the record in docs/vita-offline.md.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Verification: tests/test_vita_offline_save.py failed first (10 of 13 cases on behavior; the other 3 guard existing MFR1/MFR2 loading) and passes under ASan/UBSan. task vita:offline:desktop, task vita:offline and task check pass (3629 passed, 1 skipped, 1 xfailed). Forest, combat, combat-runtime and profile Vita .velf and .self files are byte-identical to main at 6c928d4.

Patched Vita3K, scratch profile under .tools/save-record, release offline VPK, controller input: a seeded MFR2 save (172 runs, silver 159) loaded, the CL4NK claim and one defeated run wrote progress3.0/.1, and a relaunch showed 173 runs and silver 162. The seeded files and the new slots were unchanged across the relaunch. MFR1 migration is checked on the host only. No physical Vita.
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The offline preview now saves an MFR3 record (scalars plus up to 1024 entries keyed by kind and catalog ID) in progress3.0/.1. MFR1 and MFR2 records load with every field in place and are never written again, so an older build keeps its own save; progress made on an older build after the upgrade is not imported, which the maintainer accepted because existing saves are disposable. A newer-format slot stops saving. No quest tracking, screens or gameplay changes; docs/vita-offline.md describes the record.
<!-- SECTION:FINAL_SUMMARY:END -->
