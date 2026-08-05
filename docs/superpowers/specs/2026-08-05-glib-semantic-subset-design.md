# GLib Core Semantic Subset Design

## Goal

在不破坏 clib 现有 ABI、命名和错误模型的前提下，补齐当前与 GLib 2.89.3 对比中确认的八组高价值能力。目标是可独立使用、可测试的 `c_` API 语义子集，不追求 GLib 源码级替换或 ABI 兼容。

## Scope boundary

- 保留 `c_` 命名、现有公共结构体布局和 `errno`/返回值错误模型。
- 不引入 `GObject/GType`、GLib `GError` ABI 或 GLib 对象布局。
- 不承诺 GLib `GVariant` wire format、D-Bus 序列化或现有 clib 序列化格式破坏性迁移。
- 继续使用现有平台适配层和 C99/CMake 体系；不新增未审计第三方依赖。
- 每个工作包独立增加头文件声明、实现、导出、静态/共享测试、安装消费者和模块文档事实。

## Work packages

### 1. GVariant advanced API

Extend the existing typed variant model with nested builder frames, explicit type/signature based get/set helpers, byte-string and string/object-path vector values, parsed text construction, raw data access and construction, and normal-form operations. New binary helpers remain clib-owned and are not GLib wire-compatible. Varargs APIs, if added, use a documented clib format grammar and reject malformed formats with `EINVAL` without changing outputs.

### 2. URI object model

Add an owning URI object layered over the existing zero-copy parser. It will support component access, authority/user/password/port handling, flags, build/join/resolve, escaped/unescaped component operations, and query-parameter iteration. Borrowed views remain valid only while the URI object owns its copied text; failures preserve existing output objects.

### 3. Charset/Convert and Channel buffering/watch

Keep the fixed built-in charset API stable and add a separate conversion layer for explicit supported encodings, fallback behavior, and filename/locale helpers where portable. Extend `CChannel` with buffer configuration, line terminators, close ownership, character operations and read-to-end. Watch integration will use existing `CContext/CSource` and will not transfer descriptor ownership.

### 4. MainContext/Source convenience API

Add source identifiers and global convenience constructors/removers for idle, timeout, I/O and child sources. IDs are opaque clib-owned handles and removal is idempotent. Existing object-based Source APIs remain available. Dispatch and destroy callbacks execute under documented lifetime rules, with no implicit descriptor or process ownership.

### 5. String/Unicode completion

Add focused string utility families (prefix/suffix, split-set, join-vector, strip/chomp/chug, ASCII conversion, escaping and numeric conversion) and Unicode UTF-8 conversion/casefold/substrings/validation helpers. Tables continue to use the repository’s declared Unicode data version; locale-dependent behavior is not silently introduced.

### 6. Containers

Complete missing ownership/ref/null-termination/foreach operations for Array and PointerArray, add tree node and bound iteration APIs, complete Sequence iterator operations, and add an explicit singly-linked list module rather than changing ForwardList semantics. All new APIs document callback reentrancy, ownership transfer and invalidation rules.

### 7. KeyFile/BookmarkFile

Add missing error-domain/query entry points and remaining stable fields/load paths, including Unix configuration loading where portable. Preserve existing original-text round-trip behavior, atomic save behavior and failure-without-mutation guarantees.

### 8. Peripheral GLib-like facilities

Add gettext lookup helpers with explicit locale/domain inputs, structured logging fields/writer routing, a small `CTest` utility layer for clib tests, and portable stdio/stat wrappers. These APIs remain opt-in and do not mutate process locale or global logging behavior unless explicitly requested by the caller.

## Cross-cutting error and ownership rules

- Invalid arguments return `-1`/`false` and set `errno = EINVAL`.
- Output parameters are unchanged on failure unless a function explicitly documents partial output.
- Allocation failures use the existing allocator and preserve caller ownership.
- `ref/unref`, `new/free`, borrow and take semantics are explicit in every public header.
- New APIs must reject integer-size overflow before allocation or conversion.
- Platform gaps return `ENOTSUP`; they must not be represented as successful no-ops.

## Verification

Each package must have a red-green regression cycle for new behavior, static/shared tests, independent-header compilation, export and install-consumer checks, format-check, and applicable ASan/UBSan/TSan and Valgrind coverage. After each package, run the affected suite; after the final package, run ordinary, sanitizer, thread, memory, formatting, export and installation gates.

## Out of scope

GObject/GType, GIO file/network/D-Bus stacks, GLib ABI/source compatibility, GLib `GError` ABI, GLib variant wire compatibility, process-global locale mutation, and platform-specific APIs without a stable clib portability contract remain out of scope.
