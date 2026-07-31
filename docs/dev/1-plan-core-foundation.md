# clib Core Foundation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> `superpowers:subagent-driven-development` (recommended) or
> `superpowers:executing-plans` to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Goal:** 建立 clib 0.1.0 的 C99 双产物工程，实现版本与 libc 直通内存 API，
并提供头文件、安装消费、符号、示例、内存检查和代码扫描验证。

**Architecture:** 根 CMake 工程从同一份显式源码列表分别构建
`clib_static` 和 `clib_shared`，不共享 object library。公共头文件在源码树
中与实现同目录，由 CMake 显式复制或生成到 build-tree 的
`include/clib/`，再安装相同布局；动态库默认隐藏符号，仅 `C_API` 函数
导出。

**Tech Stack:** ISO C99、CMake 3.20+、CTest、C++11 头文件消费测试、平台
C Runtime；开发期按可用性使用 ASan、UBSan、LSan、Valgrind、clang-tidy、
cppcheck 和 clang-format。

## Global Constraints

- 实现只使用 ISO C99：`C_STANDARD 99`、`C_STANDARD_REQUIRED ON`、
  `C_EXTENSIONS OFF`。
- 公共 ABI 是 C ABI；公共头文件必须能被 C99 和 C++11+ 编译器直接包含。
- 首批平台是 Windows、Linux、macOS、Android；本计划不实现 iOS、Web 或
  裸机适配。
- Windows 首个工具链按 MSVC x64 规划，以满足已确认的 `.dll`/`.lib`
  产物和动态 CRT 契约；MinGW 不在本计划的正式验证范围。
- 一次配置始终同时构建静态库和动态库，不提供关闭任一产物的选项。
- build-tree 和 install-tree 只提供 `clib::static`、`clib::shared`，不提供
  `clib::clib`。
- Linux、macOS、Android 的两种库都使用基础名 `clib`；Windows 生成
  `clib.dll`、`clib.lib` 和 `clib-static.lib`。
- 头文件与对应源码放在 `src/` 下的模块目录；根目录保留 `cmake/`、
  `tests/`、`examples/`。
- 新建文件名尽量只使用小写字母，并用中划线分隔单词，不添加 `c` 或
  `c_` 前缀；工具链、第三方或平台约定的固定文件名不受此规则限制。
- 公共头文件使用显式列表安装到 `include/clib/`；总入口是
  `<clib/clib.h>`，每个模块头也必须可单独包含。
- CMake 中的 `CLIB_VERSION_MAJOR`、`CLIB_VERSION_MINOR`、
  `CLIB_VERSION_PATCH` 是唯一版本事实源。
- 不创建 `version.h` 或 `version.h.in` 源文件；CMake 使用
  `file(GENERATE)` 直接生成自包含的
  `${PROJECT_BINARY_DIR}/include/clib/version.h`。
- 静态库向调用方传递 `CLIB_STATIC`；动态库构建目标私有定义
  `CLIB_BUILD_SHARED`。
- 动态库默认隐藏所有符号，只导出以 `C_API` 声明的公共 `c_` 函数；不
  导出可写全局变量。
- `c_malloc`、`c_calloc`、`c_realloc`、`c_free` 直接透传当前 C Runtime，
  不规范化零长度行为、不改写 `errno`、不记录日志、不断言、不因 OOM
  终止进程。
- 不引入第三方运行时依赖或第三方测试框架。
- 普通配置和构建不得要求安装分析工具；显式执行相应检查时，工具缺失必须
  给出清晰错误。
- 不实现全局可替换 allocator、`CAllocator`、fatal-on-OOM API、容器、
  字符串或字节对象。
- 本计划中的构建、测试、安装到 build-tree 临时前缀属于 C1。项目覆盖层
  已启用默认自动提交；每个检查点验证通过并确认暂存范围后执行 C2 提交，
  但不自动推送或改写历史。

---

> 文档元数据
> - 文件编号：1
> - 文档类型：plan
> - 文件路径：docs/dev/1-plan-core-foundation.md
> - 文档版本：v1.1.0
> - 最后更新：2026-07-31
> - 关联需求：实现 clib 首个可交付 core 构建切片
> - 关联调研：不适用；设计事实见 docs/dev/modules/core.md

## 1. 目标与成功标准

- 任务目标：从当前文档仓库建立可构建、可安装、可消费的 clib 0.1.0。
- 成功标准：
  - 同一次 CMake 配置生成 `clib_static` 和 `clib_shared`。
  - 版本 API、内存 API 分别通过静态和动态链接测试。
  - C99 单头测试与 C++11 `<clib/clib.h>` 消费测试通过。
  - 安装后外部 CMake 工程能找到并使用 `clib::static`、`clib::shared`。
  - 动态库导出检查只看到允许的 `C_API` 公共符号及无法避免的工具链符号。
  - memory 示例分别链接两种库并通过 smoke test。
  - 本地普通构建、CTest、可用的 sanitizer、Valgrind、clang-tidy、
    cppcheck 和 clang-format 检查通过。
  - Windows、Linux、macOS 的构建/运行验证命令明确；Android NDK
    `arm64-v8a` 交叉编译命令明确并能在具备 NDK 的环境运行。
- 前置条件：CMake 3.20+ 和可用 C99 编译器；各可选分析任务需要对应工具。
- 非目标：iOS、Web、裸机、Android 设备运行测试、CI 服务配置及 core
  其他子系统。

## 2. 修改边界

- 最大修改范围：根 CMake/README/忽略规则、`cmake/`、`src/`、`tests/`、
  `examples/`，以及本计划、core 模块文档和开发索引的状态记录。
- 禁止触碰范围：`.dj-agent` 通用规则（除非实施发现已确认的 clib 规则
  自相矛盾）、其他未来模块、系统安装目录和仓库外部文件。
- 依赖顺序：构建与版本基础 → 内存 API → 头文件和符号验证 → 安装消费 →
  示例 → sanitizer/泄漏检查 → 静态扫描和最终验证。

### 文件职责

| 文件 | 动作 | 职责 |
|------|------|------|
| `CMakeLists.txt` | 创建 | 版本事实源、双库目标、公共选项和子目录入口 |
| `.gitignore` | 修改 | 保留现有条目并忽略 CMake build-tree 与用户 preset |
| `CMakePresets.json` | 创建 | `dev`、`asan` 的可复现配置/构建/测试入口 |
| `src/clib.h` | 创建 | 聚合全部稳定公共头文件 |
| `src/core/macro.h` | 创建 | `C_API` 和 extern C 宏 |
| `src/core/version.c` | 创建 | 运行时版本查询 |
| `src/core/memory.h` | 创建 | 基础内存公共声明 |
| `src/core/memory.c` | 创建 | libc 直通实现 |
| `cmake/warnings.cmake` | 创建 | 目标级警告和 MSVC 动态 CRT |
| `cmake/sanitizers.cmake` | 创建 | ASan/UBSan/LSan 配置 |
| `cmake/analysis.cmake` | 创建 | clang-tidy、cppcheck、format-check 目标 |
| `cmake/require-tool.cmake` | 创建 | 显式检查缺失工具并报错 |
| `cmake/run-memcheck.cmake` | 创建 | Valgrind/CTest MemCheck 入口 |
| `cmake/install.cmake` | 创建 | 显式头文件安装、target export 和 package |
| `cmake/config.cmake.in` | 创建 | 安装后的 package config |
| `tests/CMakeLists.txt` | 创建 | 静态/动态双份测试目标 |
| `tests/test-version.c` | 创建 | 版本宏与运行时版本一致性 |
| `tests/test-memory.c` | 创建 | libc 行为和交叉释放 |
| `tests/headers/*.c` | 创建 | C99 单头包含验证 |
| `tests/consumer-cpp.cpp` | 创建 | C++11 直接包含及 C ABI 链接 |
| `tests/check-exports.cmake` | 创建 | 平台导出符号白名单检查 |
| `tests/consumer/*` | 创建 | 安装后的独立 CMake 消费工程 |
| `tests/run-install-consumer.cmake` | 创建 | 安装、配置、构建和运行消费工程 |
| `examples/CMakeLists.txt` | 创建 | 同一示例分别链接两种库 |
| `examples/memory.c` | 创建 | 内存 API 与交叉释放示例 |
| `.clang-format` | 创建 | 4 空格、120 列和项目花括号风格 |
| `.clang-tidy` | 创建 | C99 适用的 analyzer/bugprone/portability 检查 |
| `README.md` | 修改 | 构建、测试、安装、链接和开发检查入口 |

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵结论 | L3：新增公共 API/ABI、构建/安装包并覆盖多个平台 |
| 风险标签 | `memory`, `public-contract`, `release` |
| 验证范围 | 模块或关键链路 |
| 记录级别 | 独立文档 |
| 命令权限 | C0/C1；提交检查点为 C2，按项目覆盖层的默认自动提交规则执行 |
| 高风险开发门禁 | 是：C 逻辑、内存、公共 ABI、构建链接和发布产物 |
| 破坏性操作 | 否；测试仅重建 build-tree 中命名明确的临时目录 |
| 用户确认事项 | 已确认阶段自动提交；系统安装、外部发布均不在计划内 |
| 止损/回滚方案 | 停止在首个失败任务；仅撤销该任务新增文件或最小补丁，不使用 reset/checkout 覆盖工作树 |

## 4. 执行计划

### Task 1: 双库、公共宏与版本基础

**Files:**

- Create: `CMakeLists.txt`
- Create: `src/clib.h`
- Create: `src/core/macro.h`
- Create: `src/core/version.c`
- Create: `tests/CMakeLists.txt`
- Create: `tests/test-version.c`
- Modify: `.gitignore`

**Interfaces:**

- Produces CMake targets: `clib_static`, `clib_shared`, `clib::static`,
  `clib::shared`.
- Produces public macros: `C_API`, `C_BEGIN_EXTERN_C`,
  `C_END_EXTERN_C`, `C_VERSION_MAJOR`, `C_VERSION_MINOR`,
  `C_VERSION_PATCH`, `C_VERSION_STRING`.
- Produces functions:

```c
C_API uint32_t    c_version_major (void);
C_API uint32_t    c_version_minor (void);
C_API uint32_t    c_version_patch (void);
C_API const char* c_version_string (void);
```

- [x] **Step 1: 先写版本一致性测试**

Create `tests/test-version.c`:

```c
#include <clib/clib.h>

#include <stdint.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main (void)
{
    CHECK (c_version_major () == (uint32_t)C_VERSION_MAJOR);
    CHECK (c_version_minor () == (uint32_t)C_VERSION_MINOR);
    CHECK (c_version_patch () == (uint32_t)C_VERSION_PATCH);
    CHECK (strcmp (c_version_string (), C_VERSION_STRING) == 0);
    return 0;
}
```

- [x] **Step 2: 运行配置，确认测试先失败**

Run:

```bash
cmake -S . -B build/dev -DBUILD_TESTING=ON
```

Expected: FAIL，因为根 `CMakeLists.txt`、公共头和目标尚不存在。

- [x] **Step 3: 实现 extern C 和导出宏**

Create `src/core/macro.h`:

```c
#ifndef CLIB_MACRO_H
#define CLIB_MACRO_H

#ifdef __cplusplus
#define C_BEGIN_EXTERN_C extern "C" {
#define C_END_EXTERN_C }
#else
#define C_BEGIN_EXTERN_C
#define C_END_EXTERN_C
#endif

#if defined(CLIB_STATIC)
#define C_API
#elif defined(_WIN32) || defined(__CYGWIN__)
#if defined(CLIB_BUILD_SHARED)
#define C_API __declspec(dllexport)
#else
#define C_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define C_API __attribute__((visibility("default")))
#else
#define C_API
#endif

#endif
```

Create the initial `src/clib.h`:

```c
#ifndef CLIB_CLIB_H
#define CLIB_CLIB_H

#include <clib/macro.h>
#include <clib/version.h>

#endif
```

- [x] **Step 4: 增加 build-tree 忽略规则**

Keep the existing entries in `.gitignore` and append:

```gitignore
/build/
CMakeUserPresets.json
```

- [x] **Step 5: 建立 CMake 版本事实源、build-tree 头文件和双库目标**

Create `CMakeLists.txt` with these exact decisions:

```cmake
cmake_minimum_required(VERSION 3.20)

set(CLIB_VERSION_MAJOR 0)
set(CLIB_VERSION_MINOR 1)
set(CLIB_VERSION_PATCH 0)
set(CLIB_VERSION
    "${CLIB_VERSION_MAJOR}.${CLIB_VERSION_MINOR}.${CLIB_VERSION_PATCH}"
)

project(clib VERSION "${CLIB_VERSION}" LANGUAGES C)

include(CTest)
include(GNUInstallDirs)

file(MAKE_DIRECTORY "${PROJECT_BINARY_DIR}/include/clib")
configure_file(src/clib.h "${PROJECT_BINARY_DIR}/include/clib/clib.h" COPYONLY)
configure_file(
    src/core/macro.h
    "${PROJECT_BINARY_DIR}/include/clib/macro.h"
    COPYONLY
)

set(CLIB_VERSION_HEADER [=[
#ifndef CLIB_VERSION_H
#define CLIB_VERSION_H

#include <clib/macro.h>

#include <stdint.h>

#define C_VERSION_MAJOR @CLIB_VERSION_MAJOR@
#define C_VERSION_MINOR @CLIB_VERSION_MINOR@
#define C_VERSION_PATCH @CLIB_VERSION_PATCH@
#define C_VERSION_STRING "@CLIB_VERSION@"

C_BEGIN_EXTERN_C

C_API uint32_t    c_version_major (void);
C_API uint32_t    c_version_minor (void);
C_API uint32_t    c_version_patch (void);
C_API const char* c_version_string (void);

C_END_EXTERN_C

#endif
]=])
string(CONFIGURE "${CLIB_VERSION_HEADER}" CLIB_VERSION_HEADER @ONLY)
file(
    GENERATE
    OUTPUT "${PROJECT_BINARY_DIR}/include/clib/version.h"
    CONTENT "${CLIB_VERSION_HEADER}"
)

set(CLIB_SOURCES
    src/core/version.c
)

add_library(clib_static STATIC ${CLIB_SOURCES})
add_library(clib_shared SHARED ${CLIB_SOURCES})
add_library(clib::static ALIAS clib_static)
add_library(clib::shared ALIAS clib_shared)

function(clib_configure_library target)
    target_include_directories(
        ${target}
        PUBLIC
            "$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/include>"
            "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    )
    target_compile_definitions(
        ${target}
        PRIVATE
            C_BUILD_VERSION_MAJOR=${CLIB_VERSION_MAJOR}
            C_BUILD_VERSION_MINOR=${CLIB_VERSION_MINOR}
            C_BUILD_VERSION_PATCH=${CLIB_VERSION_PATCH}
    )
    set_target_properties(
        ${target}
        PROPERTIES
            C_STANDARD 99
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
            C_VISIBILITY_PRESET hidden
    )
endfunction()

clib_configure_library(clib_static)
clib_configure_library(clib_shared)

target_compile_definitions(clib_static PUBLIC CLIB_STATIC)
target_compile_definitions(clib_shared PRIVATE CLIB_BUILD_SHARED)

set_target_properties(
    clib_static
    PROPERTIES
        EXPORT_NAME static
        OUTPUT_NAME clib
)
set_target_properties(
    clib_shared
    PROPERTIES
        EXPORT_NAME shared
        OUTPUT_NAME clib
        VERSION "${PROJECT_VERSION}"
        SOVERSION "${PROJECT_VERSION_MAJOR}"
)

if(WIN32)
    set_target_properties(clib_static PROPERTIES OUTPUT_NAME clib-static)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
```

Keep the generated header inline in CMake; do not add `version.h.in`.

- [x] **Step 6: 实现运行时版本函数**

Create `src/core/version.c`:

```c
#include <clib/version.h>

#define C_STRINGIFY_RAW(value) #value
#define C_STRINGIFY(value) C_STRINGIFY_RAW (value)

static const char gsVersionText[] =
    C_STRINGIFY (C_BUILD_VERSION_MAJOR) "."
    C_STRINGIFY (C_BUILD_VERSION_MINOR) "."
    C_STRINGIFY (C_BUILD_VERSION_PATCH);

uint32_t c_version_major (void)
{
    return (uint32_t)C_BUILD_VERSION_MAJOR;
}

uint32_t c_version_minor (void)
{
    return (uint32_t)C_BUILD_VERSION_MINOR;
}

uint32_t c_version_patch (void)
{
    return (uint32_t)C_BUILD_VERSION_PATCH;
}

const char* c_version_string (void)
{
    return gsVersionText;
}
```

- [x] **Step 7: 同一测试源码分别链接两种库**

Create `tests/CMakeLists.txt`:

```cmake
function(clib_add_dual_test test_name source)
    foreach(linkage IN ITEMS static shared)
        set(target_name "${test_name}_${linkage}")
        add_executable(${target_name} "${source}")
        target_link_libraries(${target_name} PRIVATE "clib::${linkage}")
        set_target_properties(
            ${target_name}
            PROPERTIES
                C_STANDARD 99
                C_STANDARD_REQUIRED ON
                C_EXTENSIONS OFF
        )
        add_test(NAME "${target_name}" COMMAND ${target_name})
    endforeach()
endfunction()

clib_add_dual_test(version test-version.c)
```

At the root, define and apply this helper to both libraries; later test and
example targets call the same function:

```cmake
function(clib_apply_runtime target)
    if(MSVC)
        set_property(
            TARGET ${target}
            PROPERTY MSVC_RUNTIME_LIBRARY
            "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
        )
    endif()
endfunction()
```

Do not set a global runtime property that changes parent or sibling
projects.

- [x] **Step 8: 构建并验证版本测试**

Run:

```bash
cmake -S . -B build/dev -DBUILD_TESTING=ON
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure -R '^version_(static|shared)$'
```

Expected: 2/2 tests pass.

- [x] **Step 9: C2 提交检查点**

Under the active project auto-submit rule, after verification:

```bash
git add CMakeLists.txt .gitignore src/clib.h src/core/macro.h \
    src/core/version.c tests/CMakeLists.txt tests/test-version.c
git commit -m "feat(core): add dual-library version foundation"
```

### Task 2: libc 直通内存 API

**Files:**

- Create: `src/core/memory.h`
- Create: `src/core/memory.c`
- Create: `tests/test-memory.c`
- Modify: `src/clib.h`
- Modify: `CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**

```c
C_API void* c_malloc (size_t size);
C_API void* c_calloc (size_t count, size_t size);
C_API void* c_realloc (void* ptr, size_t size);
C_API void  c_free (void* ptr);
```

- [x] **Step 1: 写分配器行为测试**

Create `tests/test-memory.c`:

```c
#include <clib/memory.h>

#include <stddef.h>
#include <stdlib.h>

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main (void)
{
    unsigned char* data;
    unsigned char* grown;
    unsigned char* shrunk;
    size_t index;
    void* zero;

    data = (unsigned char*)c_malloc (4);
    CHECK (data != NULL);
    for (index = 0; index < 4; ++index) {
        data[index] = (unsigned char) (index + 1);
    }

    grown = (unsigned char*)c_realloc (data, 8);
    if (grown == NULL) {
        c_free (data);
        return __LINE__;
    }
    for (index = 0; index < 4; ++index) {
        CHECK (grown[index] == (unsigned char)(index + 1));
    }

    shrunk = (unsigned char*)c_realloc (grown, 2);
    if (shrunk == NULL) {
        c_free (grown);
        return __LINE__;
    }
    CHECK (shrunk[0] == 1);
    CHECK (shrunk[1] == 2);
    free (shrunk);

    data = (unsigned char*)c_calloc (8, sizeof (*data));
    CHECK (data != NULL);
    for (index = 0; index < 8; ++index) {
        CHECK (data[index] == 0);
    }
    free (data);

    data = (unsigned char*)malloc (8);
    CHECK (data != NULL);
    c_free (data);

    c_free (NULL);

    zero = c_malloc (0);
    c_free (zero);
    zero = c_calloc (0, sizeof (unsigned char));
    c_free (zero);
    zero = c_realloc (NULL, 0);
    c_free (zero);

    return 0;
}
```

- [x] **Step 2: 构建测试，确认缺少内存 API**

Add `clib_add_dual_test(memory test-memory.c)` to `tests/CMakeLists.txt`, then
run:

```bash
cmake --build build/dev
```

Expected: FAIL at compile or link time because `<clib/memory.h>` and the four
functions do not exist.

- [x] **Step 3: 实现公共头文件**

Create `src/core/memory.h`:

```c
#ifndef CLIB_MEMORY_H
#define CLIB_MEMORY_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

C_API void* c_malloc (size_t size);
C_API void* c_calloc (size_t count, size_t size);
C_API void* c_realloc (void* ptr, size_t size);
C_API void  c_free (void* ptr);

C_END_EXTERN_C

#endif
```

- [x] **Step 4: 实现 libc 直通函数**

Create `src/core/memory.c`:

```c
#include "memory.h"

#include <stdlib.h>

void* c_malloc (size_t size)
{
    return malloc (size);
}

void* c_calloc (size_t count, size_t size)
{
    return calloc (count, size);
}

void* c_realloc (void* ptr, size_t size)
{
    return realloc (ptr, size);
}

void c_free (void* ptr)
{
    free (ptr);
}
```

Add `src/core/memory.c` to `CLIB_SOURCES`. Copy `src/core/memory.h` to
`${PROJECT_BINARY_DIR}/include/clib/memory.h` with `configure_file(COPYONLY)`.
Add `#include <clib/memory.h>` to `src/clib.h`.

- [x] **Step 5: 重配、构建并运行内存测试**

Run:

```bash
cmake -S . -B build/dev -DBUILD_TESTING=ON
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure -R '^memory_(static|shared)$'
```

Expected: 2/2 tests pass, including both cross-free directions.

- [x] **Step 6: C2 提交检查点**

Under the active project auto-submit rule, after verification:

```bash
git add CMakeLists.txt src/clib.h src/core/memory.h src/core/memory.c \
    tests/CMakeLists.txt tests/test-memory.c
git commit -m "feat(core): add libc-compatible memory API"
```

### Task 3: 公共头文件、C++ ABI 与导出符号验证

**Files:**

- Create: `tests/headers/clib.c`
- Create: `tests/headers/macro.c`
- Create: `tests/headers/memory.c`
- Create: `tests/headers/version.c`
- Create: `tests/consumer-cpp.cpp`
- Create: `tests/check-exports.cmake`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**

- Consumes: `<clib/clib.h>`, `<clib/macro.h>`, `<clib/memory.h>`,
  `<clib/version.h>`, `clib::static`, `clib::shared`.
- Produces tests: `header_clib`, `header_macro`, `header_memory`,
  `header_version`, `consumer_cpp_static`, `consumer_cpp_shared`,
  `exports_shared`.

- [x] **Step 1: 添加单头和 C++ 消费源码**

Each file under `tests/headers/` contains only its target include and a valid
C99 `main`:

```c
#include <clib/memory.h>

int main (void)
{
    return 0;
}
```

Use the corresponding include in `clib.c`, `macro.c`, `memory.c`,
`version.c`. Create `tests/consumer-cpp.cpp`:

```cpp
#include <clib/clib.h>

#include <cstdlib>

int main ()
{
    void* data = c_malloc (16);
    if (data == nullptr) {
        return 1;
    }
    std::free (data);
    return c_version_major () == C_VERSION_MAJOR ? 0 : 2;
}
```

- [x] **Step 2: 注册目标并确认 C++ 链接约束**

In the root `CMakeLists.txt`, call `enable_language(CXX)` only inside
`if(BUILD_TESTING)`. In `tests/CMakeLists.txt`:

- Create one executable for each C header file with C99 properties.
- Create `consumer_cpp_static` and `consumer_cpp_shared` from the same C++
  source, set `CXX_STANDARD 11`, `CXX_STANDARD_REQUIRED ON`,
  `CXX_EXTENSIONS OFF`, and link the matching public target.
- Apply the dynamic MSVC CRT helper to both C++ executables.
- Register all six executables with CTest.

Run:

```bash
cmake -S . -B build/dev -DBUILD_TESTING=ON
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure \
    -R '^(header_|consumer_cpp_)'
```

Expected: all header and C++ consumer tests pass.

- [x] **Step 3: 编写平台导出表检查**

Create `tests/check-exports.cmake` with these rules:

- Receive `CLIB_LIBRARY`, `CLIB_PLATFORM`, `CLIB_NM`, and optional
  `CLIB_DUMPBIN`.
- Windows/MSVC runs `dumpbin /exports`; macOS runs `nm -gU`; Linux and
  Android run `nm -D --defined-only`.
- Normalize a single leading underscore used by Mach-O.
- Require exactly these public symbols:

```text
c_calloc
c_free
c_malloc
c_realloc
c_version_major
c_version_minor
c_version_patch
c_version_string
```

- Outside the eight public functions, permit only the ELF linker bookkeeping
  symbols `__bss_start`, `_edata`, `_end`, `_init`, `_fini`. Permit no extra
  Mach-O or PE library-defined symbol. Fail and require a plan review before
  expanding these exact allowlists.
- Fail with the complete actual and expected sorted symbol lists.

Register:

```cmake
add_test(
    NAME exports_shared
    COMMAND
        "${CMAKE_COMMAND}"
        "-DCLIB_LIBRARY=$<TARGET_FILE:clib_shared>"
        "-DCLIB_PLATFORM=${CMAKE_SYSTEM_NAME}"
        "-DCLIB_NM=${CMAKE_NM}"
        "-DCLIB_DUMPBIN=${CLIB_DUMPBIN}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check-exports.cmake"
)
```

Use `find_program(CLIB_DUMPBIN dumpbin)` for MSVC and fail configuration with
a clear message if the required platform symbol tool cannot be found while
`BUILD_TESTING=ON`.

- [x] **Step 4: 运行 ABI 与导出验证**

Run:

```bash
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure \
    -R '^(header_|consumer_cpp_|exports_shared$)'
```

Expected: all tests pass; the export test reports the eight public functions
and no clib-internal symbol.

- [x] **Step 5: C2 提交检查点**

Under the active project auto-submit rule, after verification:

```bash
git add CMakeLists.txt tests/CMakeLists.txt tests/headers \
    tests/consumer-cpp.cpp tests/check-exports.cmake
git commit -m "test(core): verify headers ABI and exported symbols"
```

### Task 4: 安装与独立 CMake 消费

**Files:**

- Create: `cmake/install.cmake`
- Create: `cmake/config.cmake.in`
- Create: `tests/consumer/CMakeLists.txt`
- Create: `tests/consumer/main.c`
- Create: `tests/consumer/main.cpp`
- Create: `tests/run-install-consumer.cmake`
- Modify: `CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**

- Produces installed targets: `clib::static`, `clib::shared`.
- Produces package files: `clib-config.cmake`,
  `clib-config-version.cmake`, `clib-targets.cmake`.
- Installs public headers under `${CMAKE_INSTALL_INCLUDEDIR}/clib/`.

- [x] **Step 1: 先写独立消费工程**

Create `tests/consumer/CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.20)
project(clib_consumer LANGUAGES C CXX)

enable_testing()
find_package(clib 0.1 CONFIG REQUIRED)

add_executable(consumer_static main.c)
target_link_libraries(consumer_static PRIVATE clib::static)
set_target_properties(
    consumer_static
    PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)

add_executable(consumer_shared main.cpp)
target_link_libraries(consumer_shared PRIVATE clib::shared)
set_target_properties(
    consumer_shared
    PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
)

if(MSVC)
    set_property(
        TARGET consumer_static consumer_shared
        PROPERTY MSVC_RUNTIME_LIBRARY
        "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
    )
endif()

add_test(NAME consumer_static COMMAND consumer_static)
add_test(NAME consumer_shared COMMAND consumer_shared)
```

Create `tests/consumer/main.c`:

```c
#include <clib/clib.h>

#include <stdlib.h>
#include <string.h>

int main (void)
{
    void* data = c_malloc (16);

    if (data == NULL) {
        return 1;
    }
    free (data);
    return strcmp (c_version_string (), C_VERSION_STRING) == 0 ? 0 : 2;
}
```

Create `tests/consumer/main.cpp`:

```cpp
#include <clib/clib.h>

#include <cstdlib>
#include <cstring>

int main ()
{
    void* data = c_malloc (16);

    if (data == nullptr) {
        return 1;
    }
    std::free (data);
    return std::strcmp (c_version_string (), C_VERSION_STRING) == 0 ? 0 : 2;
}
```

- [x] **Step 2: 运行消费配置，确认 package 尚不存在**

Run:

```bash
cmake -S tests/consumer -B build/consumer-red \
    -DCMAKE_PREFIX_PATH="$PWD/build/install"
```

Expected: FAIL at `find_package(clib)` because no package has been installed.

- [x] **Step 3: 实现显式安装与 package export**

Create `cmake/config.cmake.in`:

```cmake
@PACKAGE_INIT@

include("${CMAKE_CURRENT_LIST_DIR}/clib-targets.cmake")
check_required_components(clib)
```

Create `cmake/install.cmake`:

```cmake
include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(CLIB_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/clib")

install(
    TARGETS clib_static clib_shared
    EXPORT clib-targets
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

install(
    FILES
        "${PROJECT_BINARY_DIR}/include/clib/clib.h"
        "${PROJECT_BINARY_DIR}/include/clib/macro.h"
        "${PROJECT_BINARY_DIR}/include/clib/memory.h"
        "${PROJECT_BINARY_DIR}/include/clib/version.h"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/clib"
)

configure_package_config_file(
    "${CMAKE_CURRENT_LIST_DIR}/config.cmake.in"
    "${PROJECT_BINARY_DIR}/clib-config.cmake"
    INSTALL_DESTINATION "${CLIB_INSTALL_CMAKEDIR}"
)
write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/clib-config-version.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)

install(
    EXPORT clib-targets
    FILE clib-targets.cmake
    NAMESPACE clib::
    DESTINATION "${CLIB_INSTALL_CMAKEDIR}"
)
install(
    FILES
        "${PROJECT_BINARY_DIR}/clib-config.cmake"
        "${PROJECT_BINARY_DIR}/clib-config-version.cmake"
    DESTINATION "${CLIB_INSTALL_CMAKEDIR}"
)
```

Include `cmake/install.cmake` from the root only after both targets and
all four build-tree public headers are defined.

- [x] **Step 4: 自动执行安装消费验证**

Create `tests/run-install-consumer.cmake` that:

1. Validates all working paths are descendants of the passed
   `CLIB_TEST_ROOT` inside `${PROJECT_BINARY_DIR}`.
2. Removes only its exact `prefix` and `consumer-build` directories.
3. Runs `cmake --install` with the active configuration and temporary prefix.
4. Configures `tests/consumer` with `CMAKE_PREFIX_PATH=<prefix>`.
5. Builds the consumer project.
6. Runs `consumer_static` and `consumer_shared`; on Windows, prepend the
   installed `bin` directory to `PATH`.
7. Fails immediately with captured stdout/stderr when a command returns
   nonzero.

Use this command helper and path boundary:

```cmake
cmake_minimum_required(VERSION 3.20)

foreach(required_var IN ITEMS
        CLIB_SOURCE_DIR
        CLIB_BINARY_DIR
        CLIB_TEST_ROOT
        CLIB_GENERATOR
        CLIB_CONFIG)
    if(NOT DEFINED ${required_var})
        message(FATAL_ERROR "Missing ${required_var}")
    endif()
endforeach()

file(REAL_PATH "${CLIB_BINARY_DIR}" binary_root)
file(REAL_PATH "${CLIB_TEST_ROOT}" test_root BASE_DIRECTORY "${binary_root}")
string(FIND "${test_root}/" "${binary_root}/" root_position)
if(NOT root_position EQUAL 0)
    message(FATAL_ERROR "Install consumer root must be inside the build tree")
endif()

set(prefix "${test_root}/prefix")
set(consumer_build "${test_root}/consumer-build")
file(REMOVE_RECURSE "${prefix}" "${consumer_build}")

function(run_checked)
    execute_process(
        COMMAND ${ARGV}
        RESULT_VARIABLE result
        OUTPUT_VARIABLE stdout
        ERROR_VARIABLE stderr
    )
    if(NOT result EQUAL 0)
        message(FATAL_ERROR
            "Command failed (${result}): ${ARGV}\n${stdout}\n${stderr}")
    endif()
endfunction()

set(config_args
    -S "${CLIB_SOURCE_DIR}/tests/consumer"
    -B "${consumer_build}"
    -G "${CLIB_GENERATOR}"
    "-DCMAKE_PREFIX_PATH=${prefix}"
)
set(build_config_args)
set(ctest_config_args)
if(NOT CLIB_CONFIG STREQUAL "")
    list(APPEND build_config_args --config "${CLIB_CONFIG}")
    list(APPEND ctest_config_args -C "${CLIB_CONFIG}")
endif()
run_checked(
    "${CMAKE_COMMAND}" --install "${CLIB_BINARY_DIR}"
    --prefix "${prefix}" ${build_config_args}
)
run_checked("${CMAKE_COMMAND}" ${config_args})
run_checked(
    "${CMAKE_COMMAND}" --build "${consumer_build}"
    ${build_config_args}
)
if(WIN32)
    set(ENV{PATH} "${prefix}/bin;$ENV{PATH}")
endif()
run_checked(
    "${CMAKE_CTEST_COMMAND}" --test-dir "${consumer_build}"
    ${ctest_config_args} --output-on-failure
)
```

Pass `CLIB_TEST_ROOT=${PROJECT_BINARY_DIR}/install-consumer`,
`CLIB_SOURCE_DIR`, `CLIB_BINARY_DIR`, `CMAKE_GENERATOR`, and `$<CONFIG>` from
the parent CTest registration. Quote each `-D` argument as one CMake command
argument.

Register one `install_consumer` CTest test and pass source directory, binary
directory, generator, configuration and `$<TARGET_FILE_DIR:clib_shared>`.

- [x] **Step 5: 运行安装消费测试**

Run:

```bash
cmake -S . -B build/dev -DBUILD_TESTING=ON
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure -R '^install_consumer$'
```

Expected: the package installs into the build-tree prefix, both external
targets build, and both consumers exit 0.

- [x] **Step 6: C2 提交检查点**

Under the active project auto-submit rule, after verification:

```bash
git add CMakeLists.txt cmake/install.cmake \
    cmake/config.cmake.in tests/CMakeLists.txt tests/consumer \
    tests/run-install-consumer.cmake
git commit -m "build: add installable static and shared packages"
```

### Task 5: 双链接示例与基础使用文档

**Files:**

- Create: `examples/CMakeLists.txt`
- Create: `examples/memory.c`
- Modify: `CMakeLists.txt`
- Modify: `README.md`

**Interfaces:**

- Produces executables: `example_memory_static`, `example_memory_shared`.
- Produces option: `CLIB_BUILD_EXAMPLES`, default ON only when clib is the
  top-level project.

- [x] **Step 1: 写示例源码**

Create `examples/memory.c`:

```c
#include <clib/clib.h>

#include <stdio.h>
#include <stdlib.h>

int main (void)
{
    unsigned char* bytes;
    unsigned char* resized;

    bytes = (unsigned char*)c_calloc (16, sizeof (*bytes));
    if (bytes == NULL) {
        perror ("c_calloc");
        return 1;
    }

    bytes[0] = 42;
    resized = (unsigned char*)c_realloc (bytes, 32);
    if (resized == NULL) {
        c_free (bytes);
        perror ("c_realloc");
        return 1;
    }
    bytes = resized;
    free (bytes);

    bytes = (unsigned char*)malloc (16);
    if (bytes == NULL) {
        perror ("malloc");
        return 1;
    }
    c_free (bytes);

    printf ("clib %s memory example passed\n", c_version_string ());
    return 0;
}
```

- [x] **Step 2: 注册两种链接方式和 smoke test**

In `examples/CMakeLists.txt`, create both executables from the same source,
link `clib::static` and `clib::shared`, apply C99 and MSVC dynamic CRT
properties, and register `example_memory_static` and
`example_memory_shared` when `BUILD_TESTING=ON`.

At the root:

```cmake
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CLIB_BUILD_EXAMPLES_DEFAULT ON)
else()
    set(CLIB_BUILD_EXAMPLES_DEFAULT OFF)
endif()
option(
    CLIB_BUILD_EXAMPLES
    "Build clib examples"
    ${CLIB_BUILD_EXAMPLES_DEFAULT}
)
if(CLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
```

- [x] **Step 3: 构建并运行示例**

Run:

```bash
cmake -S . -B build/dev -DBUILD_TESTING=ON -DCLIB_BUILD_EXAMPLES=ON
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure \
    -R '^example_memory_(static|shared)$'
```

Expected: 2/2 example smoke tests print the 0.1.0 success line and exit 0.

- [x] **Step 4: 更新 README 基础入口**

Document:

```bash
cmake -S . -B build/dev -DCMAKE_BUILD_TYPE=Debug
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure
cmake --install build/dev --prefix build/install
```

Show both CMake links:

```cmake
find_package(clib CONFIG REQUIRED)
target_link_libraries(app PRIVATE clib::shared)
# or: target_link_libraries(app PRIVATE clib::static)
```

Use `#include <clib/clib.h>` in the C example and state the same-CRT
cross-free requirement on Windows.

- [x] **Step 5: C2 提交检查点**

Under the active project auto-submit rule, after verification:

```bash
git add CMakeLists.txt examples README.md
git commit -m "docs: add dual-link memory example"
```

### Task 6: 警告、sanitizer 与泄漏检查

**Files:**

- Create: `cmake/warnings.cmake`
- Create: `cmake/sanitizers.cmake`
- Create: `cmake/require-tool.cmake`
- Create: `cmake/run-memcheck.cmake`
- Create: `CMakePresets.json`
- Modify: `CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`
- Modify: `examples/CMakeLists.txt`
- Modify: `.gitignore`
- Modify: `README.md`

**Interfaces:**

- Produces options: `CLIB_WARNINGS_AS_ERRORS`, `CLIB_ENABLE_ASAN`,
  `CLIB_ENABLE_UBSAN`.
- Produces target: `memcheck`.
- Produces presets: `dev`, `asan`.

- [x] **Step 1: 添加目标级警告函数**

Create `cmake/warnings.cmake` with:

```cmake
function(clib_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(CLIB_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(
            ${target}
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Wconversion
                -Wsign-conversion
                -Wshadow
                "$<$<COMPILE_LANGUAGE:C>:-Wstrict-prototypes>"
                "$<$<COMPILE_LANGUAGE:C>:-Wmissing-prototypes>"
        )
        if(CLIB_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
```

Define `CLIB_WARNINGS_AS_ERRORS` as ON for top-level builds and OFF when
included as a subproject. Apply the function to clib-owned libraries,
tests and examples only.

```cmake
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CLIB_WARNINGS_AS_ERRORS_DEFAULT ON)
else()
    set(CLIB_WARNINGS_AS_ERRORS_DEFAULT OFF)
endif()
option(
    CLIB_WARNINGS_AS_ERRORS
    "Treat clib warnings as errors"
    ${CLIB_WARNINGS_AS_ERRORS_DEFAULT}
)
```

- [x] **Step 2: 先运行严格警告构建**

Run:

```bash
cmake -S . -B build/warnings \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCLIB_WARNINGS_AS_ERRORS=ON
cmake --build build/warnings
ctest --test-dir build/warnings --output-on-failure
```

Expected: build and tests pass with warnings treated as errors.

- [x] **Step 3: 添加 sanitizer 函数**

Create `cmake/sanitizers.cmake`:

```cmake
function(clib_apply_sanitizers target)
    if(MSVC)
        if(CLIB_ENABLE_UBSAN)
            message(FATAL_ERROR "UBSan is not supported by the MSVC configuration")
        endif()
        if(CLIB_ENABLE_ASAN)
            target_compile_options(${target} PRIVATE /fsanitize=address)
            target_link_options(${target} PRIVATE /fsanitize=address)
        endif()
        return()
    endif()

    if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        if(CLIB_ENABLE_ASAN OR CLIB_ENABLE_UBSAN)
            message(FATAL_ERROR
                "Selected compiler does not have a configured sanitizer backend")
        endif()
        return()
    endif()

    set(sanitizers)
    if(CLIB_ENABLE_ASAN)
        list(APPEND sanitizers address)
    endif()
    if(CLIB_ENABLE_UBSAN)
        list(APPEND sanitizers undefined)
    endif()
    if(sanitizers)
        list(JOIN sanitizers "," sanitizer_list)
        target_compile_options(
            ${target}
            PRIVATE
                "-fsanitize=${sanitizer_list}"
                -fno-omit-frame-pointer
        )
        target_link_options(
            ${target}
            PRIVATE
                "-fsanitize=${sanitizer_list}"
                -fno-omit-frame-pointer
        )
    endif()
endfunction()
```

Apply sanitizer compile options privately. Apply sanitizer link options
publicly to instrumented static and shared libraries so build-tree and
installed consumers link the required runtime; apply them privately to
clib-owned executables. Normal builds receive no sanitizer option.

In the root:

```cmake
option(CLIB_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(CLIB_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
```

- [x] **Step 4: 添加 dev 和 asan presets**

Create `CMakePresets.json`:

```json
{
  "version": 2,
  "cmakeMinimumRequired": {
    "major": 3,
    "minor": 20,
    "patch": 0
  },
  "configurePresets": [
    {
      "name": "dev",
      "displayName": "Development",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/build/dev",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "BUILD_TESTING": "ON",
        "CLIB_BUILD_EXAMPLES": "ON",
        "CLIB_WARNINGS_AS_ERRORS": "ON"
      }
    },
    {
      "name": "asan",
      "displayName": "Address and undefined behavior sanitizers",
      "inherits": "dev",
      "binaryDir": "${sourceDir}/build/asan",
      "cacheVariables": {
        "CLIB_ENABLE_ASAN": "ON",
        "CLIB_ENABLE_UBSAN": "ON"
      }
    }
  ],
  "buildPresets": [
    {
      "name": "dev",
      "configurePreset": "dev",
      "configuration": "Debug"
    },
    {
      "name": "asan",
      "configurePreset": "asan",
      "configuration": "Debug"
    }
  ],
  "testPresets": [
    {
      "name": "dev",
      "configurePreset": "dev",
      "configuration": "Debug",
      "output": {
        "outputOnFailure": true
      }
    },
    {
      "name": "asan",
      "configurePreset": "asan",
      "configuration": "Debug",
      "output": {
        "outputOnFailure": true
      },
      "environment": {
        "ASAN_OPTIONS": "detect_leaks=1:halt_on_error=1",
        "UBSAN_OPTIONS": "halt_on_error=1:print_stacktrace=1"
      }
    }
  ]
}
```

The `asan` preset is for GCC/Clang-family hosts. On MSVC, configure a
separate build with `CLIB_ENABLE_ASAN=ON` and `CLIB_ENABLE_UBSAN=OFF`.

- [x] **Step 5: 运行 sanitizer 验证**

Run:

```bash
cmake --preset asan
cmake --build --preset asan
ctest --preset asan
```

Expected on GCC/Clang host: all tests pass without ASan, leak, or UBSan
diagnostics. On MSVC, run ASan without UBSan and record UBSan as unsupported
by the selected compiler.

- [x] **Step 6: 添加 Valgrind memcheck 入口**

Create `cmake/require-tool.cmake`:

```cmake
if(NOT DEFINED CLIB_TOOL_NAME OR CLIB_TOOL_NAME STREQUAL "")
    message(FATAL_ERROR "CLIB_TOOL_NAME is required")
endif()
message(FATAL_ERROR
    "${CLIB_TOOL_NAME} was not found; install it and reconfigure clib")
```

Create `cmake/run-memcheck.cmake`:

```cmake
foreach(required_var IN ITEMS
        CLIB_VALGRIND
        CLIB_BINARY_DIR
        CLIB_CTEST_COMMAND)
    if(NOT DEFINED ${required_var} OR "${${required_var}}" STREQUAL "")
        message(FATAL_ERROR "Missing ${required_var}")
    endif()
endforeach()
if(NOT EXISTS "${CLIB_VALGRIND}")
    message(FATAL_ERROR "Valgrind was not found; install it and reconfigure clib")
endif()

execute_process(
    COMMAND
        "${CLIB_CTEST_COMMAND}"
        -T MemCheck
        -L memory
        --output-on-failure
    WORKING_DIRECTORY "${CLIB_BINARY_DIR}"
    RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "CTest MemCheck failed with exit code ${result}")
endif()
```

At configure time, discover Valgrind with `find_program`, set
`MEMORYCHECK_COMMAND` and strict leak options when found, and label direct
memory/example tests with `LABELS memory`.

Create `memcheck` as an always-present custom target. Missing Valgrind must
not affect normal configure/build; running `cmake --build build/dev --target
memcheck` must fail with the explicit tool message.

- [x] **Step 7: 运行泄漏检查**

When Valgrind is installed:

```bash
cmake --build build/dev --target memcheck
```

Expected: all CTest executables complete with zero definite leaks and zero
invalid memory accesses. If Valgrind is unavailable, record the exact
missing-tool result; the ASan/LSan preset remains mandatory on a supported
GCC/Clang host.

- [x] **Step 8: C2 提交检查点**

Under the active project auto-submit rule, after verification:

```bash
git add CMakeLists.txt CMakePresets.json .gitignore \
    cmake/warnings.cmake cmake/sanitizers.cmake \
    cmake/require-tool.cmake cmake/run-memcheck.cmake \
    tests/CMakeLists.txt examples/CMakeLists.txt README.md
git commit -m "build: add warnings sanitizers and leak checks"
```

### Task 7: 静态扫描、格式检查与最终平台验证

**Files:**

- Create: `cmake/analysis.cmake`
- Create: `.clang-format`
- Create: `.clang-tidy`
- Modify: `CMakeLists.txt`
- Modify: `README.md`
- Modify: `docs/dev/1-plan-core-foundation.md`
- Modify: `docs/dev/modules/core.md`
- Modify: `docs/dev/README.md`

**Interfaces:**

- Produces targets: `clang-tidy-check`, `cppcheck-check`, `analyze`,
  `format-check`.

- [x] **Step 1: 定义格式规则**

Create `.clang-format`:

```yaml
BasedOnStyle: LLVM
UseTab: Never
IndentWidth: 4
ColumnLimit: 120
PointerAlignment: Right
AllowShortBlocksOnASingleLine: Never
AllowShortFunctionsOnASingleLine: None
AllowShortIfStatementsOnASingleLine: Never
BreakBeforeBraces: Custom
BraceWrapping:
  AfterControlStatement: false
  AfterEnum: true
  AfterFunction: true
  AfterStruct: true
  AfterUnion: true
```

Create `.clang-tidy`:

```yaml
Checks: >
  -*,
  bugprone-*,
  clang-analyzer-*,
  performance-*,
  portability-*
WarningsAsErrors: '*'
HeaderFilterRegex: '(^|/)(src|include)/'
FormatStyle: file
```

- [x] **Step 2: 添加只读分析目标**

Create `cmake/analysis.cmake` with an explicit list of project-owned
source/header/test/example files supplied as `CLIB_ANALYSIS_SOURCES` and
`CLIB_FORMAT_FILES`; do not glob. Use this target structure:

```cmake
function(clib_add_missing_tool_target target tool_name)
    add_custom_target(
        ${target}
        COMMAND
            "${CMAKE_COMMAND}"
            "-DCLIB_TOOL_NAME=${tool_name}"
            -P "${PROJECT_SOURCE_DIR}/cmake/require-tool.cmake"
        VERBATIM
    )
endfunction()

find_program(CLIB_CLANG_TIDY clang-tidy)
if(CLIB_CLANG_TIDY)
    add_custom_target(
        clang-tidy-check
        COMMAND
            "${CLIB_CLANG_TIDY}"
            "-p=${PROJECT_BINARY_DIR}"
            ${CLIB_ANALYSIS_SOURCES}
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        VERBATIM
    )
else()
    clib_add_missing_tool_target(clang-tidy-check clang-tidy)
endif()

find_program(CLIB_CPPCHECK cppcheck)
if(CLIB_CPPCHECK)
    add_custom_target(
        cppcheck-check
        COMMAND
            "${CLIB_CPPCHECK}"
            --std=c99
            --enable=warning,style,performance,portability
            --error-exitcode=1
            "-I${PROJECT_BINARY_DIR}/include"
            ${CLIB_ANALYSIS_SOURCES}
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        VERBATIM
    )
else()
    clib_add_missing_tool_target(cppcheck-check cppcheck)
endif()

add_custom_target(analyze DEPENDS clang-tidy-check cppcheck-check)

find_program(CLIB_CLANG_FORMAT clang-format)
if(CLIB_CLANG_FORMAT)
    add_custom_target(
        format-check
        COMMAND
            "${CLIB_CLANG_FORMAT}"
            --dry-run
            --Werror
            ${CLIB_FORMAT_FILES}
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        VERBATIM
    )
else()
    clib_add_missing_tool_target(format-check clang-format)
endif()
```

Set `CMAKE_EXPORT_COMPILE_COMMANDS ON` in the top-level root configuration.
Set `CLIB_ANALYSIS_SOURCES` to `src/core/version.c` and
`src/core/memory.c`. Set `CLIB_FORMAT_FILES` explicitly to:

```text
src/clib.h
src/core/macro.h
src/core/memory.h
src/core/memory.c
src/core/version.c
tests/test-version.c
tests/test-memory.c
tests/consumer-cpp.cpp
tests/headers/clib.c
tests/headers/macro.c
tests/headers/memory.c
tests/headers/version.c
tests/consumer/main.c
tests/consumer/main.cpp
examples/memory.c
```

Exclude the generated `version.h`.

- [x] **Step 3: 运行扫描和格式检查**

When the three tools are installed:

```bash
cmake --build build/dev --target analyze
cmake --build build/dev --target format-check
```

Expected: both targets exit 0 and do not modify source files. If a tool is
missing, record its explicit failure and run the remaining available
targets separately.

- [x] **Step 4: 运行完整 Linux 主机验证**

Run:

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
cmake --preset asan
cmake --build --preset asan
ctest --preset asan
cmake --build build/dev --target analyze
cmake --build build/dev --target format-check
git diff --check
```

Expected: all available commands exit 0; CTest reports zero failures.

- [x] **Step 5: 验证 Windows、macOS 和 Android 命令**

On Windows with MSVC:

```powershell
cmake -S . -B build\msvc -A x64 -DBUILD_TESTING=ON
cmake --build build\msvc --config Debug
ctest --test-dir build\msvc -C Debug --output-on-failure
```

On macOS:

```bash
cmake -S . -B build/macos -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build/macos
ctest --test-dir build/macos --output-on-failure
```

On Android with an installed NDK:

```bash
cmake -S . -B build/android-arm64 \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-24 \
    -DBUILD_TESTING=OFF \
    -DCLIB_BUILD_EXAMPLES=OFF
cmake --build build/android-arm64
```

Expected: desktop commands build both libraries and run all tests; Android
builds both libraries for `arm64-v8a`. If a platform environment is not
available, mark that command unexecuted with the missing toolchain as
residual release risk; do not claim formal platform validation.

- [x] **Step 6: 更新 README 和持久计划状态**

Document the final target names, installed include form, platform commands,
analysis targets, optional tool behavior, and same-CRT Windows rule.

Update this plan's execution checkboxes and validation results with actual
commands. Update `docs/dev/modules/core.md` from “设计阶段” to the actual
implementation status only after the implementation and required host
validation pass. Update the matching `docs/dev/README.md` row to
“已完成” only when no required in-scope work remains.

- [x] **Step 7: C2 最终提交检查点**

Under the active project auto-submit rule, after verification:

```bash
git add .clang-format .clang-tidy CMakeLists.txt \
    cmake/analysis.cmake README.md \
    docs/dev/1-plan-core-foundation.md docs/dev/modules/core.md \
    docs/dev/README.md
git commit -m "build: complete core validation workflow"
```

## 5. 验证计划

- 基础验证：normal Debug configure/build、全部 CTest、静态/动态示例、安装
  消费工程。
- 内存风险：交叉释放、calloc 清零、realloc 非零扩缩容、NULL/零长度边界、
  ASan/LSan、UBSan、Valgrind。
- 公共契约：C99 单头、C++11 总头、静态/动态链接、版本宏/运行时一致性、
  精确导出符号。
- 发布风险：同次构建双产物、Windows 名称冲突规避、显式安装头列表、
  package target、临时前缀安装消费。
- 静态质量：目标级严格警告、clang-tidy、cppcheck、clang-format 只读
  检查、`git diff --check`。
- 验证环境：Linux 7.1.4 x86_64、CMake 4.3.4、GCC/G++ 15.3.0、
  Ninja 1.13.2、clang-format/clang-tidy 22.1.8、cppcheck 2.18.2。
- 实际结果：dev 与 ASan/UBSan/LSan CTest 各 14/14 通过；安装消费者、
  Clang 主机构建与 CTest 14/14、八符号导出白名单、clang-tidy、
  cppcheck、clang-format 和 `git diff --check` 通过。
- 不可执行验证项：Valgrind、Windows/MSVC、macOS 和 Android NDK 当前
  不可用；已验证 `memcheck` 的缺失工具错误，平台构建命令已写入 README。
- 残余风险：未实际运行的平台不能声明正式支持；Android 只完成交叉编译时
  不声明设备运行行为已验证。

## 6. Plan 阶段风险审视

- 范围与安全：文件边界限定在首个 core 切片；不安装到系统路径，不配置
  外部 CI，不执行发布，不触碰未来模块。
- 目标与简洁性：双库分别直接编译同一源码列表，避免 object library 和
  allocator 抽象；测试使用 CTest 和小型程序。
- 内存风险：测试覆盖两个交叉释放方向、realloc 失败保留方式、零长度
  不作指针值假设，并加入 sanitizer/Valgrind。
- 公共契约风险：头文件、C++ ABI、符号表、目标名、安装布局和版本一致性
  都有独立验证。
- 发布风险：安装只进入 build-tree 测试前缀；Windows 动态 CRT 和
  `clib-static.lib` 名称显式固定。
- 未覆盖风险：当前计划不创建跨平台 CI，因此平台正式支持状态取决于后续
  在对应环境执行并保存结果。

## 7. 变更记录

| 日期 | 变更 | 原因 |
|------|------|------|
| 2026-07-31 | 完成 core foundation 实现与 Linux 主机验证 | 七个实施任务均已执行并记录不可用平台风险 |
| 2026-07-31 | 统一新建文件名为小写字母与中划线 | 用户补充项目命名规范 |
| 2026-07-31 | 创建首个 core foundation 实施计划 | 已完成构建、API、平台和验证设计确认 |
