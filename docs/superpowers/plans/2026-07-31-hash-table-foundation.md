# CHashTable Foundation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implement Task 28's owning `CHashTable` foundation with collision-safe lookup, transactional growth, explicit insert/replace ownership, set mode, removal and deterministic model tests.

**Architecture:** Use an opaque table containing parallel slot records with cached normalized hashes and explicit empty/occupied/tombstone states. Probe linearly over power-of-two capacity; allocate and populate replacement storage before committing a resize. Keep traversal, copying and public iterators outside this task.

**Tech Stack:** ISO C99, libc-compatible clib memory APIs, CMake 3.20+, CTest, clang-format, clang-tidy, cppcheck, ASan/UBSan/LSan.

## Global Constraints

- Public ABI uses only opaque structs, C99 types and exact callback signatures.
- All exports use `C_API`, `c_` snake_case names and multiline Doxygen comments.
- Pointer declarations use `Type* name`; function names are followed by one space before `(`.
- Allocation failure returns `NULL` or `-1`, sets `errno`, does not change the table and does not take caller ownership.
- Build and install both `clib_static` and `clib_shared`; hide every non-`C_API` symbol.
- Do not stage or alter the unrelated pending macro/document changes in the worktree.

---

### Task 1: Write the public-contract tests

**Files:**

- Create: `tests/test-hash-table.c`
- Create: `tests/headers/hash-table.c`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**

- Consumes: `CHashFunc`, `CEqualFunc`, `CDestroyNotify` from `<clib/types.h>`.
- Produces test expectations for `c_hash_table_new/free/size/is_empty/clear`, `insert/replace/add`, `lookup/contains`, `remove/steal/remove_all/steal_all`.

- [ ] **Step 1: Add a collision hash and owned string fixtures**

Use a hash callback returning one constant, byte-string equality, separate key/value destroy counters and heap-copy helpers. Verify destructor counters rather than relying only on leak detection.

- [ ] **Step 2: Test empty and NULL-bearing entries**

Create a map with NULL-safe callbacks. Assert empty state, insert `(NULL, NULL)`, distinguish it from absence using `lookup`, and verify optional output pointers remain unchanged on a miss.

- [ ] **Step 3: Test insert versus replace ownership**

Insert two equivalent heap keys. Assert `insert` keeps the first stored key and destroys the incoming equivalent key; assert `replace` stores the incoming key and destroys the prior key. Test identical-pointer self-replacement does not invoke a destructor on the retained pointer.

- [ ] **Step 4: Test remove, steal, clear and set mode**

Assert remove destroys exactly once; steal returns the stored key/value without destruction; steal-all clears without destruction; add works only when `valueDestroy == NULL` and rejects other tables with `-1/EINVAL` without taking the key.

- [ ] **Step 5: Add a deterministic 5000-operation reference model**

Use integer keys encoded through stable object addresses, a deliberately collision-heavy hash, and a fixed-seed LCG. Compare insert/replace/remove/lookup/size against a bounded linear reference map after every operation, forcing repeated growth and tombstone reuse.

- [ ] **Step 6: Register dual-link and standalone-header tests**

Add `hash_table_static`, `hash_table_shared` and `header_hash-table`; do not add exports or implementation yet.

- [ ] **Step 7: Run RED verification**

Run:

```bash
cmake --preset dev
cmake --build --preset dev --target hash_table_static
```

Expected: compilation fails because `<clib/hash-table.h>` does not exist.

### Task 2: Implement transactional open addressing

**Files:**

- Create: `src/core/hash-table.h`
- Create: `src/core/hash-table.c`
- Modify: `CMakeLists.txt`
- Modify: `cmake/install.cmake`
- Modify: `src/clib.h`
- Modify: `tests/check-exports.cmake`

**Interfaces:**

- Produces exactly these Task 28 exports:

```c
C_API CHashTable* c_hash_table_new (CHashFunc hash, CEqualFunc equal,
                                    CDestroyNotify keyDestroy, CDestroyNotify valueDestroy);
C_API void   c_hash_table_free (CHashTable* table);
C_API size_t c_hash_table_size (const CHashTable* table);
C_API bool   c_hash_table_is_empty (const CHashTable* table);
C_API void   c_hash_table_clear (CHashTable* table);
C_API int    c_hash_table_insert (CHashTable* table, void* key, void* value, bool* inserted);
C_API int    c_hash_table_replace (CHashTable* table, void* key, void* value, bool* inserted);
C_API int    c_hash_table_add (CHashTable* table, void* key, bool* inserted);
C_API bool   c_hash_table_lookup (const CHashTable* table, const void* lookupKey,
                                  void** storedKey, void** value);
C_API bool   c_hash_table_contains (const CHashTable* table, const void* lookupKey);
C_API bool   c_hash_table_remove (CHashTable* table, const void* lookupKey);
C_API bool   c_hash_table_steal (CHashTable* table, const void* lookupKey,
                                 void** key, void** value);
C_API void   c_hash_table_remove_all (CHashTable* table);
C_API void   c_hash_table_steal_all (CHashTable* table);
```

- [ ] **Step 1: Add the fully documented public header**

Declare opaque `CHashTable`; every public function gets multiline `/** ... */` documentation covering parameters, return, ownership and failure behavior.

- [ ] **Step 2: Add private slots and normalized hashes**

Use a slot with `size_t hash`, `void* key`, `void* value`, and `uint8_t state`. Normalize callback hashes so no hash value is reserved for state. Start with capacity 8 on first insertion.

- [ ] **Step 3: Implement bounded probing**

Probe at most `capacity` slots, remember the first tombstone for insertion, and continue through tombstones for lookup. Compare cached hash before calling equality.

- [ ] **Step 4: Implement transactional rebuild**

Check capacity multiplication with `c_size_multiply_checked`, allocate zeroed replacement slots, reinsert occupied records without callbacks, then atomically swap storage. Grow before occupied+tombstones exceeds 70%; compact tombstones when they dominate live entries.

- [ ] **Step 5: Implement ownership-sensitive replacement**

For insert, retain the stored equivalent key and destroy the incoming key after commit. For replace, retain the incoming key and destroy the old key after commit. In both cases replace and destroy the old value after commit; skip destruction when the destroyed pointer equals the retained pointer.

- [ ] **Step 6: Implement removal and bulk clearing**

Mark single removals as tombstones and commit size/version before callbacks. Bulk clear zeroes all slots before callbacks. `steal` writes outputs only on success; `steal_all` never invokes destroy callbacks.

- [ ] **Step 7: Integrate build, install, aggregate header and exact exports**

Add both library source lists, generated build-tree header view, explicit installation, `<clib/clib.h>`, format/analysis lists, and the 14 exact `c_hash_table_*` exports.

- [ ] **Step 8: Run targeted GREEN verification**

Run:

```bash
cmake --preset dev
cmake --build --preset dev --target hash_table_static hash_table_shared header_hash-table header_clib
ctest --preset dev -R 'hash_table|header_(hash-table|clib)' --output-on-failure
```

Expected: all targeted tests pass.

### Task 3: Validate and commit Task 28

**Files:**

- Modify: `docs/dev/3-plan-glib-foundation.md`

- [ ] **Step 1: Run sanitizer tests**

Run the hash-table static/shared, standalone header, C++ consumer, export and install-consumer tests under the `asan` preset with leak detection enabled.

- [ ] **Step 2: Run static and formatting gates**

Run `format-check`, `clang-tidy-check`, `cppcheck-check` and `git diff --check`. Existing unrelated worktree files may be mechanically formatted for the global gate but must not be staged.

- [ ] **Step 3: Run the complete dev regression**

Run `cmake --build --preset dev -j2` and `ctest --preset dev --output-on-failure`; require exact export and install consumption to pass.

- [ ] **Step 4: Mark Task 28 complete and commit exact files**

Stage only the hash table source/header, its tests, explicit CMake/install/aggregate/export integration and this plan/status document. Commit subject:

```text
[core] 实现拥有型哈希表基础
```
