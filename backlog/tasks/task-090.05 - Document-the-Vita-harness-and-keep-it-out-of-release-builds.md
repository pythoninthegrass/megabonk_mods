---
id: TASK-090.05
title: Document the Vita harness and keep it out of release builds
status: Done
assignee: []
created_date: '2026-12-16T18:35:38Z'
updated_date: '2026-12-16T21:34:53Z'
labels:
  - ps-vita
  - dev-harness
dependencies:
  - TASK-090.01
parent_task_id: TASK-090
ordinal: 390000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A debug command path in a game that ships as a VPK is a risk if it leaks into a release, and the assisted versus played distinction only holds if people can find it in the docs. This pins both down.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 A build check inspects release and shipping VPK variants and fails when harness symbols or the command directory path are present; it passes on current release builds.
- [x] #2 The development guide documents enabling the Vita harness, the profile layout, the command list with PC parity status, and the assisted versus played evidence rule.
- [x] #3 The offline guide's verification procedure refers to the harness for framing and regression checks and keeps the requirement for a played route on normal input.
- [x] #4 task check and the offline desktop fixtures pass.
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
Research findings
- The Vita SDK is installed on this box, so real forest and offline VPKs can be built. `vita-make-fself -c` zlib-compresses the SELF segments, so a plain strings scan of the VPK's eboot.bin finds nothing even in a COMBAT_HARNESS=ON build. A raw scan would pass a leaking release; the check has to decode the SELF.
- SELF layout (confirmed against real builds): header at 0 (`SCE\0`), ELF header copy at the u64 at offset 56 (elf_offset), segment info table at the u64 at offset 88, one 32-byte entry per ELF program header (offset, length, compression 2=zlib 1=raw, encryption). Decompressed segments of the harness build contain `ux0:data/<app>/harness`; the default build has none.
- Outside harness.c, harness_json.c and test_harness.c, the word `harness` appears only inside `#ifdef COMBAT_HARNESS` blocks and the build.sh flag, so the string is a reliable discriminator. No naming change needed.
- The only VPK-producing path is vita/build.sh; there is no separate packaging or shipping task. `vita:forest` and `vita:offline` are the user-facing release candidates.

Decisions
1. Scope: the check runs on every VPK build.sh produces (all variants), not only forest and offline. The harness flag is refused elsewhere, so this is a stricter, uniform rule with no variant list to keep in step.
2. What is inspected: every zip member's raw bytes, plus the decompressed segments of any SELF member (eboot.bin). Forbidden, case-insensitive: `harness` (covers COMBAT_HARNESS, the `ux0:data/<app>/harness` path and unstripped symbol names from harness.c and harness_json.c) and the harness-only command verbs `kill-enemies`, `dismiss-levelup`, `load-level` (catches a renamed directory). The same scan accepts a bare ELF/VELF/SELF path, so unstripped build products can be checked too. No nm dependency: symbol names are plain strings in an ELF.
3. Fail closed: an eboot.bin that is not a parseable SELF, or a segment that cannot be decompressed, is a failure, never a pass.
4. Where it runs: scripts/check_vita_release.py (pure Python stdlib, no SDK). build.sh runs it on the scratch VPK before moving it into place, skipped when COMBAT_HARNESS is on. Hermetic tests in tests/test_check_vita_release.py fabricate SELF-in-VPK artifacts (so `task check` needs no SDK). One SDK-gated test builds real forest VPKs with and without COMBAT_HARNESS=ON and skips when the SDK or pinned runtime is absent.
5. Desktop builds are not used as a stand-in: they are Mach-O/ELF with no SELF wrapper and the check targets the VPK. Docs will say the real VPK check needs the SDK and that task check exercises only the fabricated format.

Steps
1. Tests first (hermetic): clean fabricated VPK passes; harness path in compressed segment fails; harness string in raw zip member fails; uncompressed SELF segment fails; unparseable eboot fails closed; bare ELF with harness symbol fails; CLI exit codes and messages. Run red (module missing).
2. SDK-gated test with real builds. Run red.
3. Implement script, wire into build.sh. Run green.
4. Docs: docs/development.md Vita harness section (enable, profile layout, command list with PC parity, assisted vs played, links to runtime doc and vita_mcp docs); docs/vita-offline.md verification wording; docs/vita-runtime.md one sentence pointing at the release check. markdownlint each.
5. Verify: task check, pytest of both test files, task vita:offline:content then vita:offline:desktop, real forest and offline VPK builds pass the check, harness builds fail it.
6. Ask before commit; PII grep; commits: code+tests+docs, then task file.
<!-- SECTION:PLAN:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
Plan correction: the SELF header's elf_offset field is at byte 64 (not 56); the segment table offset is at 88, as planned.

Tests first: tests/test_check_vita_release.py written before scripts/check_vita_release.py; first run failed with ModuleNotFoundError (module absent). After implementing, the 16 hermetic tests passed; the SDK-gated real-build test initially failed on my own assertion (it expected the full path in a message, but messages name the matched term), fixed in the test, not the check.

Dropped a planned test that overrode the check script through an env var: that seam would also be a bypass for the check. build.sh wiring was verified by hand instead: a copy of build.sh with the skip removed, run with COMBAT_HARNESS=ON, exited 1 with 'found harness' and left no VPK in the build directory.

Real builds (Vita SDK present on this box): default forest, offline, smoke, orbit-gxm and combat VPKs build and pass the check inside build.sh. COMBAT_HARNESS=ON forest and offline VPKs fail it (harness, kill-enemies, dismiss-levelup, load-level found in eboot.bin segment 0). Raw strings on the same eboot.bin find nothing, confirming the SELF decode is required.

Verification: task vita:offline:content then task vita:offline:desktop exit 0; uv run pytest tests/test_vita_offline_play.py tests/test_check_vita_release.py 22 passed (the SDK-gated test ran); task check exit 0 (3455 passed, 1 skipped, 1 xfailed; markdownlint, ruff, deno clean).
<!-- SECTION:NOTES:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
Added scripts/check_vita_release.py, run by vita/build.sh on every VPK except a COMBAT_HARNESS=ON build; it decodes the SELF (vita-make-fself -c compresses segments, so a raw strings scan misses the harness) and fails on `harness`, `kill-enemies`, `dismiss-levelup` and `load-level` in segments, other VPK members and member names, failing closed on an unparseable eboot.bin. Evidence: real forest, offline, smoke, orbit-gxm and combat VPKs pass; COMBAT_HARNESS=ON forest and offline VPKs fail; a build.sh copy without the skip exits 1 and writes no VPK (checked by hand). tests/test_check_vita_release.py has 16 hermetic tests plus one SDK-gated real-build test (skips without the SDK). Docs: development.md "Vita harness" (enabling, profile layout, PC parity table, assisted vs played, release check), vita-offline.md "Verifying the route", vita-runtime.md pointer. task check exit 0; task vita:offline:desktop exit 0; 22 pytest passed on the two Vita test files. Limits: the "no Vita equivalent" parity rows carry no reason beyond the runtime doc; desktop builds are not a stand-in for the VPK check. Commit af470de.
<!-- SECTION:FINAL_SUMMARY:END -->
