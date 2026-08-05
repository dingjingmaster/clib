# GLib Core Semantic Subset Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task with verification checkpoints.

**Goal:** Implement the eight work packages in the approved GLib semantic-subset design while preserving clib naming, ABI, errno failures, and existing serialization formats.

**Architecture:** Extend existing `src/core` modules in dependency order. New APIs are additive and use focused helper types where GLib concepts do not map to current clib objects. Each package adds tests before production changes, updates exports/install consumers and module facts, then runs its affected suite before the next package.

**Tech Stack:** ISO C99, CMake 3.20+, existing clib portability layer, bundled PCRE2, platform C runtime/POSIX/Windows APIs, CTest, ASan/UBSan/TSan and Valgrind where available.

## Global Constraints

- Preserve `c_` names, existing public layouts, existing error conventions and existing serialized formats.
- Do not add GLib/GObject/GError ABI, GLib Variant wire compatibility, or unreviewed third-party dependencies.
- Invalid arguments return `-1`/`false` with `errno = EINVAL`; failure outputs remain unchanged unless documented.
- Every new public symbol is added to headers, implementation, exports, independent-header tests and install consumers.
- Use TDD: add a failing test, run it, implement the smallest passing change, then run affected and sanitizer tests.
- Keep each package in a separate commit and update `docs/dev/modules/core.md`, `docs/dev/README.md` and plan status.

---

### Task 1: GVariant advanced API

**Files:**
- Modify: `src/core/variant.h`, `src/core/variant.c`
- Modify: `src/core/variant-builder.h`, `src/core/variant-builder.c`
- Modify: `src/core/variant-iterator.h`, `src/core/variant-iterator.c`
- Modify: `src/core/variant-serialize.h`, `src/core/variant-serialize.c`
- Modify: `src/core/variant-type.h`, `src/core/variant-type.c`
- Modify: `tests/test-variant.c`, `tests/test-variant-builder.c`, `tests/test-variant-iterator.c`, `tests/test-variant-serialize.c`
- Modify: `tests/check-exports.cmake`, relevant CMake test wiring, install consumers and `docs/dev/modules/core.md`

**Interfaces:** Add byte-string/string-vector/object-vector constructors and getters, nested builder `open/close`, explicit format-based get helpers, parsed text constructors with error offsets, raw clib binary access/construction, and normal-form/size/data operations. Define all format strings and ownership in headers.

- [x] Add one failing test for each public family: vector round-trip, nested builder, format mismatch, parse error offset, raw-data round-trip and failure output preservation.
- [x] Run the variant target and confirm the new tests fail for missing symbols/behavior.
- [x] Implement vector storage and validation without changing existing variant node layout or binary format.
- [x] Implement builder frame stack with type checks and atomic end/close failure behavior.
- [x] Implement format parser/getters with bounded recursion and `EINVAL`/`ERANGE` failures.
- [x] Implement textual parser and raw clib-binary view/copy APIs; reject malformed or oversized inputs before allocation.
- [x] Add exports, headers, install consumers and module documentation.
- [x] Run variant static/shared, format-check, ASan/UBSan/TSan targeted tests and Valgrind.
- [x] Update plan/index and commit only Task 1 files.

### Task 2: URI owning object model

**Files:**
- Modify: `src/core/uri.h`, `src/core/uri.c`
- Modify: `tests/test-uri.c`, exports, CMake and install consumers
- Modify: `docs/dev/modules/core.md`, `docs/dev/README.md`

**Interfaces:** Add `CUriObject`, flags, component getters, authority credentials/port, build/join/resolve, escape/unescape and query-parameter iterator. The object owns copied source text; returned component views borrow it.

- [x] Add failing tests for ownership, empty-vs-absent components, authority parsing, relative resolution, query iteration and malformed percent sequences.
- [x] Verify the tests fail before implementation.
- [x] Implement a bounded RFC3986 component scanner and owned source buffer.
- [x] Implement builder/join/resolve with overflow checks and stable escaping rules.
- [x] Implement parameter iterator and all failure-output preservation.
- [x] Add export/install/documentation coverage and run URI static/shared plus sanitizer tests.
- [x] Commit Task 2 independently (commit `aeed9c5`).

### Task 3: Charset/Convert and Channel buffering/watch

**Files:**
- Modify: `src/core/charset.h`, `src/core/charset.c`, add focused portability helpers only if required
- Modify: `src/core/channel.h`, `src/core/channel.c`
- Modify: `src/core/context.h`, `src/core/source.h` only for watch integration contracts
- Modify: `tests/test-charset.c`, `tests/test-channel.c`, `tests/test-source.c`
- Modify: CMake, exports, install consumers, module docs and index

**Interfaces:** Add explicit conversion/fallback APIs for supported encodings, channel buffering/line terminator/close ownership/character/read-to-end APIs, and a non-owning channel watch source integrated with existing Context/Source.

- [x] Add regression tests for buffer modes, custom terminators, character I/O, read-to-end and descriptor ownership.
- [x] Implement channel buffering, line terminators, character/read-to-end operations and explicit charset fallback.
- [x] Implement non-owning channel watch through the existing poll Source.
- [x] Run channel/charset/source static/shared, sanitizer, TSan and Valgrind tests.
- [x] Commit Task 3 independently (commits `0665a06`, `2eddaf6`, `6de137f`).

### Task 4: GLib-style MainContext/Source IDs and convenience APIs

**Files:**
- Modify: `src/core/context.h`, `src/core/context.c`, `src/core/source.h`, `src/core/source.c`, `src/core/main-loop.*`
- Modify: `tests/test-context.c`, `tests/test-source.c`, `tests/test-main-loop.c`
- Modify: exports, CMake, install consumers, module docs and index

**Interfaces:** Add opaque source IDs, global idle/timeout/I/O/child convenience APIs, remove-by-ID operations and explicit idempotent cancellation.

- [x] Add regression tests for ID validation, default Context setup and callback lifetime boundaries.
- [x] Add monotonic nonzero Source IDs and default idle/timeout/periodic/poll/readable/writable/child constructors.
- [x] Preserve object-based cancellation and callback lifetime rules; bare-ID registry removal remains intentionally out of scope for dangling-pointer safety.
- [x] Run context/source/main-loop static/shared, sanitizer and TSan tests.
- [x] Commit Task 4 independently (commits `b017eb6`, `92c4ef7`).

### Task 5: String and Unicode utility completion

**Files:**
- Modify: `src/core/string-util.h`, `src/core/string-util.c`, `src/core/string.h`, `src/core/string.c`
- Modify: `src/core/utf8.h`, `src/core/utf8.c`, `src/core/unicode.h`, `src/core/unicode.c`
- Modify: `tests/test-string.c`, `tests/test-string-util.c`, `tests/test-utf8.c`, `tests/test-unicode.c`
- Modify: exports, CMake, install consumers, module docs and index

**Interfaces:** Add prefix/suffix, split-set, vector join, strip/chomp/chug, ASCII/numeric/escaping utilities, UTF-8 casefold/substrings/validated conversion and UCS-4/UTF-16 helpers. No implicit locale behavior.

- [x] Add regression tests for prefix/suffix, split-set, strip/chug/chomp, ASCII conversion, integer parsing, escaping and UTF conversion.
- [x] Implement allocation-safe string helpers and UTF-8/UTF-16/UCS-4 conversion with invalid-sequence and capacity errors.
- [x] Add exports/docs and run module static/shared, sanitizer and format tests.
- [x] Commit Task 5 independently (commits `43e3d22`, `c10a5c2`, `0cc58d4`).

### Task 6: Container completion and singly-linked list

**Files:**
- Modify: `src/core/array.*`, `src/core/pointer-array.*`, `src/core/tree.*`, `src/core/sequence.*`
- Create: `src/core/slist.h`, `src/core/slist.c` and required public aggregate wiring
- Modify: relevant container tests, CMake, exports, install consumers, module docs and index

**Interfaces:** Add missing ref/null-terminated/clear-func/foreach/take operations, tree node/bound iteration, complete Sequence iterator operations, and an explicit `CSList` API with GLib-like ownership but clib naming.

- [x] Audit existing Array/PointerArray/Tree/Sequence ownership, bounds and iterator operations against the subset.
- [x] Add the explicit `CSList` public wrapper without changing ForwardList semantics.
- [x] Add public header/export/install checks and run container static/shared, sanitizer, TSan and Valgrind tests.
- [x] Commit Task 6 independently (`581947e`).

### Task 7: KeyFile/BookmarkFile error domains and remaining fields

**Files:**
- Modify: `src/core/key-file.*`, `src/core/bookmark-file.*`
- Modify: tests, CMake, exports, install consumers, module docs and index

**Interfaces:** Add stable error-domain/query APIs, remaining GLib-compatible load paths and fields, including portable Unix configuration loading. Preserve current round-trip and atomic-save guarantees.

- [x] Add regression coverage for stable error-domain mappings, data-directory loading, fields/defaults and failure preservation.
- [x] Implement stable clib error-domain enums while retaining errno as the operational error channel.
- [x] Preserve path search, field round-trip, atomic save and failure-without-mutation behavior.
- [x] Run KeyFile/Bookmark static/shared, sanitizer, Valgrind and install/export tests.
- [x] Commit Task 7 independently (`eb45779`).

### Task 8: gettext, structured logging, CTest and stdio wrappers

**Files:**
- Create or modify focused `src/core/gettext.*`, `src/core/stdio.*`, `src/core/test.*` and `src/core/log.*`
- Modify: aggregate headers, CMake, exports, install consumers and relevant tests
- Modify: `docs/dev/modules/core.md`, `docs/dev/README.md`, `docs/dev/233-plan-glib-core-full-alignment.md`

**Interfaces:** Add explicit-locale/domain gettext lookups, structured log fields/writer routing, a small reusable CTest runner/assertion layer, and portable stdio/stat wrappers. APIs are opt-in and do not silently mutate global locale or logging state.

- [x] Add regression coverage for structured fields, test-runner lifecycle and stdio error behavior; reuse existing explicit MO domain loading and Log Router coverage.
- [x] Implement the standalone `CTestRunner` utility without global locale/logging mutation.
- [x] Implement the portable stdio/stat wrapper set and preserve platform errno behavior.
- [x] Run focused static/shared, sanitizer, TSan, Valgrind, format, export and install tests.
- [x] Commit Task 8 independently (commits `31f952a`, `f92d541`).

### Task 9: Full integration and final audit

**Files:**
- Modify: `docs/dev/233-plan-glib-core-full-alignment.md`, `docs/dev/modules/core.md`, `docs/dev/README.md`
- Modify: only tests or build files required by final integration failures

- [x] Run ordinary full CTest: 314/314 passed.
- [x] Run ASan/UBSan and TSan affected suites: 6/6 passed in each configuration.
- [x] Run Valgrind affected tests, format-check, export and install-consumer checks.
- [x] Run `git diff --check`, inspect public symbols and verify no unrelated files changed.
- [x] Record intentional exclusions: GObject/GType, GLib ABI, GError ABI, variant wire compatibility, process-global locale mutation and GIO stacks.
- [x] Commit the final documentation/audit changes.
