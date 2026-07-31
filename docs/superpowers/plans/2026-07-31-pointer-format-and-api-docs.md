# Pointer Format and Public API Documentation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 统一 clib 的左侧指针星号、连续声明对齐和 Doxygen 公共 API 注释，并保持现有 API、ABI 与运行时行为不变。

**Architecture:** `.clang-format` 是排版规则的可执行事实源，`.dj-agent/guide/30-code.md` 和 core 模块文档记录长期规则。公共内存头与 CMake 生成的版本头承载 Doxygen 注释；实现、测试和示例只进行格式一致性调整。

**Tech Stack:** ISO C99、C++11 头文件消费测试、CMake 3.20+、clang-format、clang-tidy、cppcheck、CTest、ASan/UBSan/LSan。

## Global Constraints

- 指针和引用使用 `Type* name`、`Type& name`。
- 连续声明按标识符对齐，函数名与 `(` 之间保留一个空格。
- 每个公开函数必须有 Doxygen `/** ... */` 注释。
- 每个具名参数使用 `@param name:`；非 `void` 返回值使用 `@return`。
- `@note` 只说明必要的所有权、释放方式、兼容性或边界行为。
- 公开函数继续使用 `C_API`、`c_` 前缀和 C ABI。
- 不修改函数名称、参数类型、返回类型、导出符号、库目标或安装布局。
- 只使用 ISO C99；公共头文件必须能由 C++ 编译器直接包含。
- 所有修改直接在当前检出目录完成，不创建或切换 worktree。

---

### Task 1: 固化可执行格式规则和编码规范

**Files:**
- Modify: `.clang-format`
- Modify: `.dj-agent/guide/30-code.md`
- Modify: `docs/dev/modules/core.md`

**Interfaces:**
- Consumes: 当前 clang-format 配置和 clib 编码规范。
- Produces: `Type* name`、`Type& name` 和连续函数声明对齐的统一规则。

- [x] **Step 1: 记录修改前格式检查结果**

Run:

```bash
cmake --build build/dev --target format-check
```

Expected: 当前代码通过旧格式规则；这建立无行为改动前的基线。

- [x] **Step 2: 修改 clang-format 的指针和声明对齐配置**

把 `.clang-format` 中的指针规则改为：

```yaml
DerivePointerAlignment: false
PointerAlignment: Left
ReferenceAlignment: Pointer
SpaceBeforeParens: Always
AlignConsecutiveDeclarations:
  Enabled: true
  AcrossEmptyLines: false
  AcrossComments: false
  AlignCompound: false
  AlignFunctionDeclarations: true
  AlignFunctionPointers: false
  PadOperators: false
```

保留当前缩进、列宽和花括号规则。

- [x] **Step 3: 修改编码规范**

在 `.dj-agent/guide/30-code.md` 的 clib 规则和通用 C/C++ 规则中统一写明：

```text
- 指针和引用声明写成 `Type* name`、`Type& name`；同一行只声明一个变量。
- 连续声明尽可能按标识符对齐；函数名与左括号之间必须保留一个空格，统一写成 `name (`。
```

把现有 `Type *name`、`Type &name` 示例全部改为左侧星号/引用符号，并在 clib 公共函数示例中使用：

```c
C_API CArray* c_array_new (size_t elementSize);
C_API void    c_array_free (CArray* array);
C_API int     c_array_append (CArray* array, const void* elements, size_t count);
C_API bool    c_array_is_empty (const CArray* array);
```

- [x] **Step 4: 更新 core 长期模块文档**

在 `docs/dev/modules/core.md` 的语言、命名与头文件章节记录左侧指针星号、连续声明对齐和函数名后保留空格的规则。把该文档中所有 C 声明示例同步为 `Type* name`，并说明公开函数声明需要 Doxygen 注释。

- [x] **Step 5: 检查规则没有互相冲突**

Run:

```bash
rg -n 'Type \*name|Type &name|void \*|const char \*|CArray \*|CString \*|CBytes \*|CHashTable \*' \
    .dj-agent/guide/30-code.md docs/dev/modules/core.md
```

Expected: 无匹配。

- [x] **Step 6: 验证文档和配置格式**

Run:

```bash
git diff --check
clang-format --dump-config >/dev/null
```

Expected: 两条命令均退出 `0`。

- [x] **Step 7: 提交格式规则**

```bash
git add .clang-format .dj-agent/guide/30-code.md docs/dev/modules/core.md
git diff --cached --check
git commit -m "[style] 统一指针与声明对齐规则"
```

### Task 2: 为全部公开 API 添加 Doxygen 注释

**Files:**
- Modify: `src/core/memory.h`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes:
  - `C_API void* c_malloc (size_t size)`
  - `C_API void* c_calloc (size_t count, size_t size)`
  - `C_API void* c_realloc (void* ptr, size_t size)`
  - `C_API void c_free (void* ptr)`
  - 四个现有版本查询函数。
- Produces: 签名不变、带完整 Doxygen 契约的 `memory.h` 和生成的 `version.h`。

- [x] **Step 1: 证明当前公开 API 注释不完整**

Run:

```bash
rg -n -B 8 'C_API .+c_(malloc|calloc|realloc|free|version_major|version_minor|version_patch|version_string)' \
    src/core/memory.h CMakeLists.txt
```

Expected: 八个声明前没有完整的 `@brief`、参数/返回值和必要的 `@note`。

- [x] **Step 2: 为内存 API 添加准确的 Doxygen 注释**

将 `src/core/memory.h` 的声明改为以下契约：

```c
/**
 * @brief 分配指定大小的未初始化内存。
 * @param size: 需要分配的字节数。
 * @return 成功时返回新分配的内存；失败时返回 NULL。
 * @note 返回的内存可以使用 c_free() 或 free() 释放。零长度分配行为与 malloc() 一致。
 */
C_API void* c_malloc (size_t size);

/**
 * @brief 分配数组内存并将全部字节初始化为零。
 * @param count: 元素数量。
 * @param size: 每个元素的字节数。
 * @return 成功时返回新分配的内存；失败时返回 NULL。
 * @note 返回的内存可以使用 c_free() 或 free() 释放。参数行为与 calloc() 一致。
 */
C_API void* c_calloc (size_t count, size_t size);

/**
 * @brief 调整已分配内存块的大小。
 * @param ptr: 需要调整的内存块；可以为 NULL。
 * @param size: 新的内存块大小，单位为字节。
 * @return 成功时返回调整后的内存块；失败时返回 NULL。
 * @note 返回的内存可以使用 c_free() 或 free() 释放。零长度调整行为与 realloc() 一致。
 */
C_API void* c_realloc (void* ptr, size_t size);

/**
 * @brief 释放内存块。
 * @param ptr: 需要释放的内存块；可以为 NULL。
 * @note ptr 必须来自兼容的 malloc() 家族或 clib 内存分配函数；调用后不得继续使用。
 */
C_API void c_free (void* ptr);
```

- [x] **Step 3: 为生成的版本 API 添加准确的 Doxygen 注释**

在 `CMakeLists.txt` 的 `CLIB_VERSION_HEADER` 内容中，将四个声明改为：

```c
/**
 * @brief 获取 clib 的主版本号。
 * @return 编译库时使用的主版本号。
 */
C_API uint32_t c_version_major (void);

/**
 * @brief 获取 clib 的次版本号。
 * @return 编译库时使用的次版本号。
 */
C_API uint32_t c_version_minor (void);

/**
 * @brief 获取 clib 的修订版本号。
 * @return 编译库时使用的修订版本号。
 */
C_API uint32_t c_version_patch (void);

/**
 * @brief 获取 clib 的完整版本字符串。
 * @return 指向静态只读版本字符串的指针。
 * @note 返回值由 clib 持有，调用方不得修改或释放。
 */
C_API const char* c_version_string (void);
```

- [x] **Step 4: 重新生成头文件并检查注释**

Run:

```bash
cmake --preset dev
rg -n -B 8 'C_API .+c_(malloc|calloc|realloc|free)' build/dev/include/clib/memory.h
rg -n -B 8 'C_API .+c_version_(major|minor|patch|string)' build/dev/include/clib/version.h
```

Expected: 八个公开函数声明均带有对应 `@brief`；所有具名参数有 `@param name:`，非 `void` 函数有 `@return`，所有权相关接口有必要的 `@note`。

- [x] **Step 5: 验证 C99 与 C++ 头文件消费**

Run:

```bash
cmake --build --preset dev
ctest --test-dir build/dev --output-on-failure -R 'header_|consumer_cpp_'
```

Expected: 头文件 C99 测试与静态/动态 C++ 消费测试全部通过。

- [x] **Step 6: 检查 API 和 ABI 没有改变**

Run:

```bash
ctest --test-dir build/dev --output-on-failure -R 'version_|memory_|exports_shared'
```

Expected: 版本、内存和共享库导出符号测试全部通过，仍只导出八个既有函数。

- [x] **Step 7: 提交公共 API 文档**

```bash
git add CMakeLists.txt src/core/memory.h
git diff --cached --check
git commit -m "[docs] 补充公共 API Doxygen 注释"
```

### Task 3: 格式化受影响代码并完成全量验证

**Files:**
- Modify: `src/core/memory.c`
- Modify: `src/core/version.c`
- Modify: `tests/test-memory.c`
- Modify: `tests/consumer-cpp.cpp`
- Modify: `tests/consumer/main.c`
- Modify: `tests/consumer/main.cpp`
- Modify: `examples/memory.c`
- Modify: `docs/dev/README.md`
- Modify: `docs/superpowers/plans/2026-07-31-pointer-format-and-api-docs.md`

**Interfaces:**
- Consumes: Task 1 的 clang-format 规则和 Task 2 的已注释公共头文件。
- Produces: 全仓相关 C/C++ 文件的一致指针格式，以及可追溯的验证记录。

- [x] **Step 1: 定向格式化项目登记的 C/C++ 文件**

Run:

```bash
clang-format -i \
    src/clib.h \
    src/core/macro.h \
    src/core/memory.h \
    src/core/memory.c \
    src/core/version.c \
    tests/test-version.c \
    tests/test-memory.c \
    tests/consumer-cpp.cpp \
    tests/headers/clib.c \
    tests/headers/macro.c \
    tests/headers/memory.c \
    tests/headers/version.c \
    tests/consumer/main.c \
    tests/consumer/main.cpp \
    examples/memory.c
```

Expected: 指针声明变为 `Type* name`，连续声明按标识符对齐，函数名与 `(` 之间保留一个空格。

- [x] **Step 2: 检查旧指针格式和异常函数空格**

Run:

```bash
! rg -n '\b(const[[:space:]]+)?[A-Za-z_][A-Za-z0-9_]*[[:space:]]+\*[A-Za-z_]' \
    src tests examples
! rg -n '\bc_[a-z0-9_]+\(' src
```

Expected: 两条否定检查均退出 `0`。

- [x] **Step 3: 运行开发构建、全量测试和格式检查**

Run:

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
cmake --build build/dev --target format-check
```

Expected: 构建成功，全部 CTest 测试通过，格式检查通过。

- [x] **Step 4: 运行静态分析**

Run:

```bash
cmake --build build/dev --target analyze
```

Expected: clang-tidy 与 cppcheck 均退出 `0`。

- [x] **Step 5: 运行 sanitizer 验证**

Run:

```bash
cmake --preset asan
cmake --build --preset asan
ctest --preset asan
```

Expected: ASan/UBSan/LSan 配置构建成功，全部 CTest 测试通过且没有 sanitizer 报告。

- [x] **Step 6: 更新长期上下文索引和计划状态**

在 `docs/dev/README.md` 增加一条 core 记录，摘要写明左侧指针星号、连续声明对齐和 Doxygen 公共 API 注释已落地。将本计划所有已完成步骤的复选框由 `[ ]` 改为 `[x]`。

- [x] **Step 7: 运行提交前检查**

Run:

```bash
git diff --check
git status --short
git diff --stat
```

Expected: 无空白错误；只出现本计划列出的相关文件。

- [x] **Step 8: 提交格式化和验证记录**

```bash
git add \
    src/clib.h \
    src/core/macro.h \
    src/core/memory.h \
    src/core/memory.c \
    src/core/version.c \
    tests/test-version.c \
    tests/test-memory.c \
    tests/consumer-cpp.cpp \
    tests/headers/clib.c \
    tests/headers/macro.c \
    tests/headers/memory.c \
    tests/headers/version.c \
    tests/consumer/main.c \
    tests/consumer/main.cpp \
    examples/memory.c \
    docs/dev/README.md \
    docs/superpowers/plans/2026-07-31-pointer-format-and-api-docs.md
git diff --cached --check
git commit -m "[style] 统一项目指针排版"
```

- [x] **Step 9: 提交后复核**

Run:

```bash
test -z "$(git status --short)"
git log -3 --oneline
ctest --preset dev
cmake --build build/dev --target format-check
```

Expected: 工作区干净，三项实施提交可见，开发测试和格式检查再次通过。
