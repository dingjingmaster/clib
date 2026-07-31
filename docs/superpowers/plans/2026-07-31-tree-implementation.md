# CTree and CTreeIterator Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implement an owning AVL `CTree` and opaque ordered `CTreeIterator` with deterministic balancing, bounds, invalidation detection, static/shared delivery, and complete release gates.

**Architecture:** `tree.c` owns private AVL nodes with parent links, cached heights, rotations, versioning, and ownership callbacks. `tree-iterator.c` consumes the shared private representation but exposes only a heap-allocated opaque cursor that supports ordered positioning and mutation without exposing node ABI.

**Tech Stack:** ISO C99, libc-compatible clib allocation, CMake 3.20+, CTest, clang-format, clang-tidy, cppcheck, ASan/UBSan/LSan.

## Global Constraints

- Public API and ABI are independent from GLib; do not expose `CTreeNode`.
- Public names use `c_` functions and UpperCamelCase types; filenames use lowercase words joined by hyphens.
- Declarations use `Type* name` and `function (` formatting with multiline Doxygen comments.
- Functions return `0/-1 + errno` for fallible operations and bool for truth queries.
- Successful insert/replace transfers ownership; allocation failure leaves inputs and tree unchanged.
- Build and test both static and shared libraries; only `C_API` symbols may be exported.
- Do not introduce third-party dependencies or modify unrelated containers.
- Linux is the verified platform; Windows, macOS, and Android remain explicitly unverified until run on real toolchains.

---

### Task 1: AVL Tree Foundation

**Files:**
- Create: `src/core/tree.h`
- Create: `src/core/tree-private.h`
- Create: `src/core/tree.c`
- Create: `tests/test-tree.c`
- Create: `tests/headers/tree.c`
- Modify: `CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**
- Consumes: `CCompareFunc`, `CDestroyNotify`, `c_malloc`, `c_free`.
- Produces: the following exact public interfaces:

```c
C_API CTree* c_tree_new (CCompareFunc compare, CDestroyNotify keyDestroy,
                         CDestroyNotify valueDestroy);
C_API void   c_tree_free (CTree* tree);
C_API size_t c_tree_size (const CTree* tree);
C_API bool   c_tree_is_empty (const CTree* tree);
C_API size_t c_tree_height (const CTree* tree);
C_API void   c_tree_clear (CTree* tree);
C_API int    c_tree_insert (CTree* tree, void* key, void* value, bool* inserted);
C_API int    c_tree_replace (CTree* tree, void* key, void* value, bool* inserted);
C_API bool   c_tree_lookup (const CTree* tree, const void* lookupKey,
                            void** storedKey, void** value);
C_API bool   c_tree_contains (const CTree* tree, const void* lookupKey);
```

- [ ] **Step 1: Write the failing public-header and behavior tests**

Add tests that include `<clib/tree.h>` and exercise an empty tree, insertion, lookup with NULL values, duplicate insert/replace ownership, self-replacement, size, clear, and destructor counts. Add deterministic insertion orders that require LL, RR, LR, and RL rotations and assert sorted lookup plus logarithmic height.

```c
CTree* tree = c_tree_new (compare_int, destroy_key, destroy_value);
bool inserted = false;
CHECK (c_tree_insert (tree, key, value, &inserted) == 0);
CHECK (inserted);
CHECK (c_tree_lookup (tree, &query, &storedKey, &storedValue));
CHECK (c_tree_height (tree) <= 2u);
```

- [ ] **Step 2: Run RED and record the missing interface failure**

Run:

```bash
cmake --build --preset dev --target tree_static tree_shared header_tree
```

Expected: compilation fails because `<clib/tree.h>` or the tree symbols do not exist.

- [ ] **Step 3: Implement the minimal AVL insertion foundation**

Define private nodes with key, value, parent, left, right, and `size_t height`; define the tree with root, count, version, comparator, and destroy callbacks. Implement height updates, balance factors, four rotations, upward rebalancing, transactional node allocation, duplicate insert/replace semantics, lookup, clear, and free.

```c
typedef struct _CTreeNode {
    void*              key;
    void*              value;
    struct _CTreeNode* parent;
    struct _CTreeNode* left;
    struct _CTreeNode* right;
    size_t             height;
} CTreeNode;
```

- [ ] **Step 4: Run GREEN and targeted sanitizers**

Run the three dev targets, then their CTest static/shared/header cases under dev and ASan. Expected: all selected tests pass with no sanitizer report.

- [ ] **Step 5: Run format/static checks and commit**

Run `format-check`, `clang-tidy-check`, `cppcheck-check`, and `git diff --check`. Commit only Task 1 files with subject `[core] 实现 AVL 树基础`.

---

### Task 2: Removal, Ordered Access, and Model Verification

**Files:**
- Modify: `src/core/tree.h`
- Modify: `src/core/tree-private.h`
- Modify: `src/core/tree.c`
- Modify: `tests/test-tree.c`
- Modify: `tests/check-exports.cmake`

**Interfaces:**
- Consumes: Task 1 node links, rotations, versioning, comparator, and ownership callbacks.
- Produces: the following public interfaces plus hidden first/last/next/previous/exact/lower/upper node helpers for Task 3:

```c
C_API bool c_tree_remove (CTree* tree, const void* lookupKey);
C_API bool c_tree_steal (CTree* tree, const void* lookupKey,
                         void** key, void** value);
C_API bool c_tree_visit (CTree* tree, CTreeVisitFunc visit, void* userData);
```

- [ ] **Step 1: Write failing deletion and ordered-query tests**

Cover leaf, one-child, two-child, and root deletion; remove versus steal ownership; absent output preservation; ascending early-stop visit; lower/upper helper behavior through public operations used by the forthcoming iterator; and repeated random insert/replace/remove/lookup against a sorted reference array.

```c
CHECK (c_tree_remove (tree, &query));
CHECK (!c_tree_contains (tree, &query));
CHECK (c_tree_steal (tree, &other, &key, &value));
CHECK (destroyedKeys == expectedDestroyedKeys);
```

- [ ] **Step 2: Run RED for missing removal symbols**

Build and run `tree_static` and `tree_shared`. Expected: link failure for `c_tree_remove`, `c_tree_steal`, or `c_tree_visit`.

- [ ] **Step 3: Implement physical-node deletion and private navigation**

When deleting a two-child node, transplant its successor node rather than swapping public payloads. Preserve every nonremoved node address, repair parent links, update cached heights, and rebalance from every affected ancestor. Commit structural state and version before invoking destroy callbacks.

```c
CTreeNode* c_tree_node_first_internal (const CTree* tree);
CTreeNode* c_tree_node_next_internal (const CTreeNode* node);
CTreeNode* c_tree_node_lower_bound_internal (const CTree* tree, const void* key);
```

- [ ] **Step 4: Verify invariants and deterministic model**

After every random operation recursively verify ordering, parent links, cached height, balance factor in `[-1, 1]`, count, and in-order cardinality. Run static/shared dev and ASan tests.

- [ ] **Step 5: Update exact exports and commit**

Add only public Task 1/2 symbols to the export whitelist. Run export, install-consumer, format, clang-tidy, cppcheck, and `git diff --check`; commit with subject `[core] 完成 AVL 树有序操作`.

---

### Task 3: Opaque Ordered Iterator

**Files:**
- Create: `src/core/tree-iterator.h`
- Create: `src/core/tree-iterator.c`
- Create: `tests/test-tree-iterator.c`
- Create: `tests/headers/tree-iterator.c`
- Modify: `CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/check-exports.cmake`

**Interfaces:**
- Consumes: private node navigation/removal helpers and tree version from Task 2.
- Produces: the following exact public interfaces:

```c
C_API CTreeIterator* c_tree_iterator_new (CTree* tree);
C_API void c_tree_iterator_free (CTreeIterator* iterator);
C_API int c_tree_iterator_first (CTreeIterator* iterator,
                                 void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_last (CTreeIterator* iterator,
                                void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_next (CTreeIterator* iterator,
                                void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_previous (CTreeIterator* iterator,
                                    void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_seek (CTreeIterator* iterator, const void* lookupKey,
                                void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_lower_bound (CTreeIterator* iterator, const void* lookupKey,
                                       void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_upper_bound (CTreeIterator* iterator, const void* lookupKey,
                                       void** key, void** value, bool* hasEntry);
C_API int c_tree_iterator_get (CTreeIterator* iterator, void** key, void** value);
C_API int c_tree_iterator_remove (CTreeIterator* iterator);
C_API int c_tree_iterator_steal (CTreeIterator* iterator,
                                 void** key, void** value);
C_API int c_tree_iterator_replace (CTreeIterator* iterator, void* value);
```

- [ ] **Step 1: Write failing iterator tests**

Test empty boundaries with unchanged outputs, default next/previous direction, first/last, exact seek, lower/upper bounds, ascending and descending order, get without current, external invalidation, internal replace/remove/steal, destructor counts, repeated current mutation rejection, and continuation on both sides of a removed item.

```c
CHECK (c_tree_iterator_lower_bound (iterator, &query, &key, &value, &hasEntry) == 0);
CHECK (hasEntry);
CHECK (*(int*)key == expected);
CHECK (c_tree_iterator_remove (iterator) == 0);
CHECK (c_tree_iterator_next (iterator, &key, &value, &hasEntry) == 0);
```

- [ ] **Step 2: Run RED for the missing iterator header**

Build `tree_iterator_static`, `tree_iterator_shared`, and `header_tree-iterator`. Expected: compilation fails because the iterator API is absent.

- [ ] **Step 3: Implement versioned cursor state**

Store borrowed tree, expected version, current node, predecessor recovery node, successor recovery node, and current-valid state. Positioning resets recovery; external version mismatch returns `-1/EINVAL`; iterator mutation calls private tree helpers and updates the expected version.

```c
struct _CTreeIterator {
    CTree*     tree;
    CTreeNode* current;
    CTreeNode* previous;
    CTreeNode* next;
    size_t     expectedVersion;
    bool       hasCurrent;
};
```

- [ ] **Step 4: Run GREEN, sanitizers, and C++ header checks**

Run iterator static/shared, both new standalone headers, aggregate header, C++ static/shared consumers, export, and install-consumer tests under dev and ASan.

- [ ] **Step 5: Run static gates and commit**

Run format, clang-tidy, cppcheck, Doxygen single-line scan, and `git diff --check`; commit with subject `[core] 实现有序树迭代器`.

---

### Task 4: Distribution Integration and Documentation

**Files:**
- Create: `examples/tree.c`
- Modify: `examples/CMakeLists.txt`
- Modify: `CMakeLists.txt`
- Modify: `cmake/install.cmake`
- Modify: `src/clib.h`
- Modify: `README.md`
- Modify: `docs/dev/modules/core.md`
- Modify: `docs/dev/README.md`
- Modify: `docs/dev/3-plan-glib-foundation.md`

**Interfaces:**
- Consumes: complete tree and iterator API from Tasks 1–3.
- Produces: installed public headers, aggregate inclusion, static/shared example, stable module documentation, and completed M5 CTree progress record.

- [ ] **Step 1: Add the example as a failing integration target**

Create a string-key score map that inserts owned keys/values, prints a lower-bound range in sorted order through `CTreeIterator`, and frees all resources. Register both static and shared example targets before completing install/aggregate wiring; observe the expected missing integration failure.

- [ ] **Step 2: Complete build, install, aggregate, and export wiring**

Install `tree.h` and `tree-iterator.h` but never `tree-private.h`; include both from `<clib/clib.h>`; add all and only public `C_API` symbols to the exact export whitelist; include new sources in analysis and format target lists.

- [ ] **Step 3: Document stable ownership and iterator rules**

Update README and core module documentation with insert/replace ownership, remove/steal behavior, iterator borrowing and invalidation, bounds semantics, nonthread-safe status, and Linux-only verified platform status. Mark Tasks 32–35 complete in the M5 plan and update the development index.

- [ ] **Step 4: Run complete release gates**

Run complete dev and ASan/UBSan/LSan builds and all CTest cases; run format, clang-tidy, cppcheck, exact exports, install consumer, C++ consumers, standalone headers, aggregate header, and `git diff --check`. Expected: 100% pass with no sanitizer report or unapproved export.

- [ ] **Step 5: Review scope and commit**

Execute the core, `memory`, `lifecycle`, `public-contract`, and `performance-critical` review checks. Record non-Linux platforms as unverified, stage exact Task 4 files, and commit with subject `[core] 完成 CTree 集成`.
