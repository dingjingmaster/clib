# CSequence Implementation Plan

**Goal:** Implement an owning implicit-AVL `CSequence` with opaque iterators,
logarithmic positional operations, allocation-free range moves, stable sorting,
and complete static/shared release integration.

**Architecture:** `sequence.c` owns private nodes with parent links, cached height
and subtree size. Split/join operations support range edits. `sequence-iterator.c`
uses the private representation but exposes only a versioned heap cursor.

**Tech Stack:** ISO C99, CMake 3.20+, CTest, clang-format, clang-tidy, cppcheck,
ASan/UBSan/LSan.

## Global constraints and minimum boundary

- Public API/ABI is independent from GLib and exposes no node handle.
- Use `c_` functions, UpperCamelCase types, `Type* name`, `function (` and wrapped
  multiline Doxygen comments.
- Fallible operations return `0/-1 + errno`; truth queries return bool.
- Successful owning operations transfer ownership; failed allocation leaves inputs
  and sequence unchanged.
- Add only sequence implementation, tests, example, and required build/install/
  aggregate/export/documentation wiring. Do not modify existing containers or add
  dependencies.
- Build and test static and shared libraries; only `C_API` symbols are exported.

## Task 1: Implicit AVL foundation

**Files:** create `src/core/sequence.h`, `src/core/sequence-private.h`,
`src/core/sequence.c`, `tests/test-sequence.c`, `tests/headers/sequence.c`; modify
the necessary root and test CMake lists.

- [x] Write failing tests for construction, append/prepend/insert, indexed get,
  replace, remove/steal, clear, ownership and four AVL rotation shapes.
- [x] Build the new targets and record the missing-interface RED result.
- [x] Implement nodes with parent, left, right, height and subtree size; implement
  rank lookup, rotations, upward rebalancing and transactional insertion.
- [x] Verify deterministic reference-array operations and all AVL invariants under
  dev and sanitizer builds.
- [x] Run format/static checks and commit `[core] 实现 CSequence 基础`.

## Task 2: Opaque iterator

**Files:** create `src/core/sequence-iterator.h/.c`,
`tests/test-sequence-iterator.c`, `tests/headers/sequence-iterator.c`; modify only
the required build and export files.

- [x] Write failing tests for first/last/at, default direction, boundaries,
  position, external invalidation, local insertion, replace, remove and steal.
- [x] Record the missing iterator header/symbol RED result.
- [x] Implement a versioned cursor with predecessor/successor recovery after
  removal and version refresh after iterator-owned mutations.
- [x] Run static/shared, header, C++, dev and sanitizer tests.
- [x] Run exact export and static gates; commit `[core] 实现 CSequence 迭代器`.

## Task 3: Range and ordered operations

**Files:** modify `src/core/sequence.h`, `src/core/sequence-private.h`,
`src/core/sequence.c`, `tests/test-sequence.c`, and exact exports.

- [x] Write failing tests for range removal, same/cross-sequence movement,
  destructor compatibility, swaps, stable sorting, sorted insertion and bounds.
- [x] Record missing-symbol and missing-behavior RED results.
- [x] Implement AVL split/join with no node allocation during moves; make same-
  sequence destination indexes refer to the post-removal sequence.
- [x] Implement stable transactional sort, tree rebuild, lower/upper bounds and
  stable insert-after-equals behavior.
- [x] Run deterministic range/model tests, allocation-failure tests, sanitizers,
  static checks and commit `[core] 完成 CSequence 有序与区间操作`.

## Task 4: Distribution and documentation

**Files:** create `examples/sequence.c`; modify `examples/CMakeLists.txt`, root
build/install/aggregate/export files, `README.md`, `docs/dev/modules/core.md`,
`docs/dev/README.md`, and `docs/dev/3-plan-glib-foundation.md`.

- [x] Add a failing static/shared integration example.
- [x] Install only public sequence headers; add aggregate inclusion and exact
  public exports.
- [x] Document ownership, iterator invalidation, range semantics, complexity and
  verified platform status; update M5 progress.
- [x] Run complete dev and ASan/UBSan/LSan suites, examples, standalone/aggregate
  headers, C++ consumers, install consumer, exports, formatting and scans.
- [x] Execute memory/lifecycle/public-contract/performance review, inspect exact
  diff scope, and commit `[core] 完成 CSequence 集成`.
