---
id: TASK-080.12.07.06
title: >-
  Provide locale-aware text, wide-character and gettext services for the rebuilt
  runtime
status: To Do
assignee: []
created_date: '2026-12-17 02:54'
labels:
  - native-macos
  - arm64
dependencies: []
parent_task_id: TASK-080.12.07
priority: medium
ordinal: 397000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Refused in the linked image: `__ctype_b_loc`, `__ctype_get_mb_cur_max`, the `_l` functions (`__strcoll_l`, `__strxfrm_l`, `__strtod_l`, `__strtof_l`, `strtold_l`, `__strftime_l`, `__wcscoll_l`, `__wcsxfrm_l`, `__wcsftime_l`, `__towlower_l`, `__towupper_l`, `__iswctype_l`, `__wctype_l`, `__nl_langinfo_l`), the locale object functions `__newlocale`, `__duplocale`, `__freelocale`, `__uselocale`, conversions `mbrtowc`, `mbsnrtowcs`, `mbsrtowcs`, `wcrtomb`, `wcsnrtombs`, `iconv`, `iconv_open`, `iconv_close`, and gettext (`gettext`, `dgettext`, `bindtextdomain`, `bind_textdomain_codeset`). The guest sees only the C locale (see `setlocale`/`newlocale` in docs/development.md), which keeps this tractable: glibc's C-locale behavior is fixed and testable.

`__ctype_b_loc` returns a pointer to a table of 384 `unsigned short` class flags in glibc's bit layout, indexable from -128; build it as static data for the C locale rather than binding to the host. Decide, with evidence from the runtime, whether gettext should pass the message through unchanged, and say why; do not assume passthrough is safe without evidence.

Tests first, comparing against the shipped Linux x86-64 behavior where it can run.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 __ctype_b_loc and __ctype_get_mb_cur_max match glibc's C-locale tables and values for all indices from -128 to 255.
- [ ] #2 The _l string and wide-character functions behave as in the glibc C locale, with parity tests for the cases the runtime uses and named aborts for the rest.
- [ ] #3 The multibyte and iconv conversions the runtime reaches are implemented for the encodings it requests, or refused by name with a recorded reason.
- [ ] #4 gettext, dgettext and the bind calls have a decided and documented behavior backed by evidence from the runtime gate.
- [ ] #5 docs/development.md describes the locale model and its limits; task check passes.
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [ ] #1 task check passes
- [ ] #2 Tests written first for testable logic
- [ ] #3 Docs updated
- [ ] #4 Conventional commit with no attribution
<!-- DOD:END -->
