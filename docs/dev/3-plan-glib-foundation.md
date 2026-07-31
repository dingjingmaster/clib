# clib GLib 基础层实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> `superpowers:executing-plans` to implement this plan task-by-task in the current
> checkout. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 在保持独立 C99 API、单套静态/动态双产物和自给自足交付的前提下，
分 15 个里程碑实现 clib-core、clib-platform、clib-loop 对标 GLib `glib/`
现代功能的完整能力。

**Architecture:** 公共逻辑模块按 core → platform → loop 依赖，最终仍编译进
同一个静态库和同一个动态库。`src/internal/portability/` 提供不公开的平台
原语以避免 core 与 platform 循环依赖；审计后允许把重型第三方私有内置到
`src/3thrd/`，但不安装其头文件或导出其符号。

**Tech Stack:** ISO C99、CMake 3.20+、CTest、C++11 头文件消费测试；
Linux/Windows/macOS/Android 系统 API；开发期使用 sanitizer、Valgrind、
clang-tidy、cppcheck、clang-format、压力测试和 fuzz harness。

## Global Constraints

- 使用完全独立的 clib API，不兼容 GLib API 或 ABI。
- 实现代码只使用 ISO C99；公共头必须能被 C99 与 C++11+ 编译器包含。
- 公共函数统一使用 `c_` 前缀；公共类型、变量、文件和排版遵守
  `.dj-agent/guide/30-code.md`。
- 当前始终生成 `clib_static` 和 `clib_shared`，调用者只链接其中一个。
- 公共模块依赖固定为 core → platform → loop。
- `src/internal/portability/` 不安装头文件、不导出符号、不形成第三个产物。
- 第三方源码只放在 `src/3thrd/<name>/`，使用显式源码清单和私有包含目录。
- 体积过大、依赖过多、许可证不明确或需要额外运行时的第三方必须在导入前
  向用户报告，不得自行引入。
- 第三方的上游版本、来源、许可证、裁剪、补丁、安全更新和替换状态必须
  可追溯；后续逐步以 clib 自有实现替换。
- 动态库默认隐藏全部符号，只导出使用 `C_API` 声明的稳定 `c_` 函数。
- 返回状态采用 `0/-1`；失败设置 `errno`；需要详情时使用可选 `CError**`。
- 只有真假语义的函数返回 `bool`，不得用 `bool` 隐藏可恢复失败。
- 所有可能分配或失败的修改操作提供强失败保证。
- 单一所有者使用 `new/free`，共享对象使用 `ref/unref`，所有权转移使用
  `take/steal`。
- 普通可变对象实例默认不线程安全；全局状态、共享引用和明确声明的并发对象
  必须线程安全。
- Linux、Windows、macOS、Android 是本计划正式目标；iOS、Web、裸机不在
  当前完成条件内。
- 每个里程碑先测试后实现，验证通过后更新计划状态、模块文档和索引并提交。
- 不自动推送、不改写历史、不删除用户文件；大型第三方下载仍需用户授权。

---

> 文档元数据
> - 文件编号：3
> - 文档类型：plan
> - 文件路径：docs/dev/3-plan-glib-foundation.md
> - 文档版本：v1.0.0
> - 最后更新：2026-07-31
> - 关联需求：完整实现 clib-core、clib-platform、clib-loop
> - 关联调研：docs/dev/3-research-glib-foundation.md

## 1. 目标与成功标准

### 1.1 总体目标

完成调研文档第 7 节的全部功能矩阵和第 9 节的 15 个里程碑。每个里程碑都
必须形成可编译、可测试、可安装、可回滚的增量，不允许用空实现或运行时
“暂不支持”占位。

### 1.2 总体成功标准

- clib-core、clib-platform、clib-loop 的功能矩阵全部有稳定公共 API、
  实现、测试和文档。
- 静态库与动态库行为一致，安装消费和 build-tree 消费均通过。
- 每个公共头独立通过 C99 编译，聚合头通过 C99 和 C++11 消费。
- Linux、Windows、macOS 完成全量运行测试；Android 完成 NDK 构建和适用
  的设备或模拟器测试。
- 内存、生命周期、并发、公共 ABI、系统副作用和性能风险具有对应验证。
- 解析器和二进制输入具有 fuzz harness。
- 动态库没有第三方或内部符号泄漏。
- 第三方目录的许可证、来源、版本、修改和升级方式完整。

### 1.3 前置条件

- 当前 `834f67f` 调研提交及其已确认决策。
- CMake 3.20+ 和可用的 C99 编译器。
- 对应平台实现阶段需要相应工具链或 CI/设备环境；缺失时只能完成代码审查
  和交叉编译，不能宣称该平台验证完成。

### 1.4 非目标

- GLib API/ABI 兼容层。
- `gmodule/`、`gobject/`、`gio/`。
- iOS、Web、裸机正式端口。
- 独立 C++ 包装 API。

## 2. 修改边界

### 2.1 总体最大范围

- `src/core/`、`src/platform/`、`src/loop/`：公共头和对应实现。
- `src/internal/portability/`：私有平台适配。
- `src/3thrd/`：经门禁批准的私有第三方源码。
- `src/clib.h`：聚合稳定公共头。
- 根 `CMakeLists.txt` 与 `cmake/`：显式源码、安装、分析和 sanitizer。
- `tests/`：单元、ABI、安装消费、压力和 fuzz 入口。
- `examples/`：每个功能组的最小所有权与错误处理示例。
- `README.md`、`docs/dev/modules/`、`docs/overview-product-dev.md`、
  `docs/dev/README.md` 和本计划：稳定事实与进度。

### 2.2 禁止触碰范围

- 不改变现有 `c_malloc()` 家族的 libc 直通契约。
- 不把第三方头文件、构建选项或依赖传播给调用者。
- 不批量重写已验证的构建基础，不顺带整理无关代码。
- 不因规划未来模块而提前创建空公共 API。
- 不修改 `.dj-agent/` 或 `AGENTS.project.md`，除非用户另行明确要求。

### 2.3 依赖关系

```text
M1 基础契约
 ├─ M2 内存与引用数据
 ├─ M3 字符串基础
 └─ M12 线程平台层的内部原语

M2 + M3 ─→ M4 线性容器 ─→ M5 高级容器
M3 + M4 ─→ M6 基础算法
M3 + M4 + M6 ─→ M7 Unicode/字符集 ─→ M8 正则/URI
M3 + M4 + M7 ─→ M9 文本/配置 ─→ M10 国际化/日志
M2 + M3 + M4 + M5 + M7 + M9 ─→ M11 Variant
M1 + 内部 portability ─→ M12 线程平台层
M3 + M7 + M12 ─→ M13 系统平台层 ─→ M14 进程平台层
M12 + M13 + M14 ─→ M15 事件循环
```

编号表示产品里程碑，不强制完全串行。若后续实现证明某项前置能力必须提前，
只允许提前其最小内部子集，并在计划变更记录中说明，不得缩减最终范围。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵结论 | L4：跨模块基础设施、公共 API/ABI、内存、并发、系统和发布 |
| 风险标签 | `memory,lifecycle,concurrency,public-contract,system,release,performance-critical` |
| 验证范围 | 每任务定向；每里程碑关键链路；总体完成时全量和跨平台 |
| 记录级别 | 独立文档，编号 3 |
| 命令权限 | C0/C1；项目覆盖层授权阶段提交；第三方下载、push 和历史操作仍为 C2 |
| 高风险开发门禁 | 是：内存生命周期、并发、公共 ABI、进程、文件、事件循环 |
| 破坏性操作 | 无计划内破坏性操作；扩大范围或删除既有功能时必须暂停 |
| 用户确认事项 | 已确认六项总体决策，并授权当前 session 持续迭代 |
| 止损/回滚方案 | 失败时停在当前任务；保留上一验证提交，不使用 reset/checkout 覆盖工作区 |

## 4. 总体里程碑路线

| 里程碑 | 交付内容 | 关键验证 | 状态 |
|--------|----------|----------|------|
| M1 | 类型、checked math、Quark、CError、内部原子适配 | 溢出、错误传播、并发 intern、ABI/导出 | 已完成 |
| M2 | 内存工具、CBytes、引用字符串、普通/原子引用块 | 失败注入、引用压力、ASan/TSan | 已完成 |
| M3 | 字符串视图、动态字符串、字符串数组、格式化 | 自引用、边界、locale 无关数值转换 | 待开始 |
| M4 | 数组、指针数组、字节数组、链表、队列 | 析构恰好一次、失败原子性、随机操作 | 待开始 |
| M5 | 哈希表、平衡树、序列、节点树、关联数据、Hook | 冲突、重平衡、迭代失效、复杂度 | 待开始 |
| M6 | 随机数、Base64、摘要、HMAC、UUID、排序搜索 | 标准向量、流式输入、统计 smoke test | 待开始 |
| M7 | UTF、Unicode 属性/正规化/分词、字符集转换 | Unicode 数据测试、非法序列、fuzz | 待开始 |
| M8 | 简单模式、PCRE2 正则、URI、主机名、IDN | 第三方门禁、正则/URI fuzz、资源上限 | 待开始 |
| M9 | Markup、Scanner、Shell、Key File、Bookmark、Option | 语法位置、round-trip、fuzz | 待开始 |
| M10 | locale、`.mo`、plural、domain、结构化日志、断言 | locale 矩阵、低内存、重入、并发 | 待开始 |
| M11 | Variant 类型、值、Builder、Iterator、文本/二进制 | 规范向量、canonical、深度限制、fuzz | 待开始 |
| M12 | 原子、锁、线程、TLS、once、异步队列、线程池 | TSan、压力、死锁/取消/析构 | 待开始 |
| M13 | 时间、时区、环境、路径、目录、文件、映射、Channel | 时区数据、文件竞态、平台路径 | 待开始 |
| M14 | spawn、参数/环境、管道、等待、终止、退出状态 | 多线程 spawn、句柄泄漏、平台退出码 | 待开始 |
| M15 | Context、Loop、Source、Timer、Idle、I/O、Signal、Child、任务 | 公平性、跨线程唤醒、取消、重入、压力 | 待开始 |
| 发布门禁 | 全功能、全产物、正式平台、许可证和文档审计 | 全量测试、sanitizer、fuzz、安装、导出 | 待开始 |

每进入一个新里程碑，先把该行拆成独立的逐接口任务和文件清单；当前只展开
M1，后续不得把本表当作足以直接编码的替代计划。

## 5. M1 文件职责

| 文件 | 动作 | 职责 |
|------|------|------|
| `src/core/types.h` | 新建 | 公共回调和基础函数类型 |
| `src/core/checked-math.h` | 新建 | checked arithmetic 公共声明 |
| `src/core/checked-math.c` | 新建 | `uint32_t`、`uint64_t`、`size_t` 加法和乘法 |
| `src/internal/portability/atomic.h` | 新建 | 私有原子接口 |
| `src/internal/portability/atomic-gnu.c` | 新建 | GCC/Clang `__atomic` 实现 |
| `src/internal/portability/atomic-msvc.c` | 新建 | MSVC Interlocked 实现 |
| `src/core/quark.h` | 新建 | 线程安全字符串 atom 公共声明 |
| `src/core/quark.c` | 新建 | Quark intern 表和稳定 ID |
| `src/core/error.h` | 新建 | `CError`、错误域和传播 API |
| `src/core/error.c` | 新建 | 错误对象、原因链和强失败保证 |
| `src/clib.h` | 修改 | 聚合 M1 稳定公共头 |
| `CMakeLists.txt` | 修改 | 显式加入 M1 源码和 build-tree 头 |
| `cmake/install.cmake` | 修改 | 显式安装 M1 公共头 |
| `tests/test-checked-math.c` | 新建 | 正常值、边界、溢出和输出不变 |
| `tests/test-quark.c` | 新建 | intern、static/copy、查询和失败行为 |
| `tests/test-error.c` | 新建 | 构造、复制、匹配、包装、传播和清理 |
| `tests/test-quark-thread.c` | 新建 | 多线程重复 intern 一致性 |
| `tests/headers/*.c` | 新建/修改 | M1 单头和聚合头 C99 消费 |
| `tests/consumer-cpp.cpp` | 修改 | M1 C++ 包含与 C ABI 调用 |
| `tests/check-exports.cmake` | 修改 | M1 公共符号精确白名单 |
| `examples/error.c` | 新建 | `errno` 与可选 `CError**` 的标准调用方式 |
| `examples/CMakeLists.txt` | 修改 | error 示例静态/动态双链接 |
| `docs/dev/modules/core.md` | 修改 | M1 稳定契约和验证事实 |
| `docs/dev/README.md` | 修改 | 计划和实现阶段索引状态 |
| `docs/dev/3-plan-glib-foundation.md` | 修改 | 执行状态和验证结果 |

## 6. M1 接口契约

### 6.1 基础回调

```c
typedef void   (*CDestroyNotify) (void* data);
typedef int    (*CCompareFunc) (const void* left, const void* right);
typedef bool   (*CEqualFunc) (const void* left, const void* right);
typedef size_t (*CHashFunc) (const void* value);
```

回调类型只定义签名，不规定目标对象线程安全。保存回调的后续 API 必须单独
说明 user data 所有权、调用线程和销毁时机。

### 6.2 Checked arithmetic

```c
C_API int c_uint32_add_checked (uint32_t left, uint32_t right, uint32_t* result);
C_API int c_uint32_multiply_checked (uint32_t left, uint32_t right, uint32_t* result);
C_API int c_uint64_add_checked (uint64_t left, uint64_t right, uint64_t* result);
C_API int c_uint64_multiply_checked (uint64_t left, uint64_t right, uint64_t* result);
C_API int c_size_add_checked (size_t left, size_t right, size_t* result);
C_API int c_size_multiply_checked (size_t left, size_t right, size_t* result);
```

- 成功返回 `0` 并写入结果。
- 溢出返回 `-1`、设置 `errno = EOVERFLOW`，不修改 `*result`。
- `result == NULL` 返回 `-1`、设置 `errno = EINVAL`。
- 成功后的 `errno` 未指定。
- 实现不得依赖编译器 overflow builtin。

### 6.3 Quark

```c
typedef uint32_t CQuark;
typedef CQuark  CErrorDomain;

#define C_QUARK_INVALID ((CQuark)0)

C_API CQuark      c_quark_try_string (const char* text);
C_API CQuark      c_quark_from_string (const char* text);
C_API CQuark      c_quark_from_static_string (const char* text);
C_API const char* c_quark_to_string (CQuark quark);
```

- 相同字节字符串在进程生命周期内得到同一非零 ID。
- ID 只在当前进程内有效，不得序列化。
- `try` 不分配、不创建；未找到返回 `C_QUARK_INVALID`，这不是错误。
- `from_string` 复制输入；`from_static_string` 长期借用静态输入。
- 空字符串是有效 atom；`text == NULL` 是无效参数。
- 分配失败返回 `C_QUARK_INVALID` 并设置 `errno = ENOMEM`。
- `to_string` 返回进程生命周期内有效的借用字符串；无效 ID 返回 `NULL`。
- 全部函数线程安全；并发 intern 同一字符串只产生一个 ID。
- 达到 `UINT32_MAX` 前必须检测 ID 耗尽并报告 `EOVERFLOW`。

### 6.4 CError

```c
typedef struct _CError CError;

C_API CError*      c_error_new (CErrorDomain domain, int32_t code, const char* message);
C_API CError*      c_error_copy (const CError* error);
C_API void         c_error_free (CError* error);
C_API CErrorDomain c_error_domain (const CError* error);
C_API int32_t      c_error_code (const CError* error);
C_API const char*  c_error_message (const CError* error);
C_API const CError* c_error_cause (const CError* error);
C_API bool         c_error_matches (const CError* error, CErrorDomain domain, int32_t code);
C_API int          c_error_set (CError** error, CErrorDomain domain, int32_t code, const char* message);
C_API int          c_error_wrap (CError** error, CErrorDomain domain, int32_t code, const char* message);
C_API int          c_error_propagate (CError** destination, CError* source);
C_API void         c_error_clear (CError** error);
```

- `domain == C_QUARK_INVALID` 或 `message == NULL` 是 `EINVAL`。
- `new` 复制 UTF-8 消息；M1 只保存字节，不强制验证 UTF-8，验证工具在 M7
  提供后再收紧调用方辅助能力。
- `copy` 深拷贝完整原因链。
- `free(NULL)` 和 `clear(NULL)` 是空操作。
- getter 返回自然值或借用指针，不分配内存。
- `set` 要求 `error == NULL` 或 `*error == NULL`；传入 `error == NULL`
  表示只返回状态，不创建详细错误。
- `wrap` 允许 `*error` 是已有原因；成功时新错误接管旧错误，失败时
  `*error` 保持不变。
- `propagate` 接管 `source`；destination 为 `NULL` 时释放 source 并返回
  `0`；非空 destination 必须指向 `NULL`，否则返回 `-1`、设置
  `errno = EINVAL` 且保持双方所有权不变。
- 分配失败返回 `-1` 或 `NULL`，设置 `errno = ENOMEM`，已有 error 链不变。
- 原因链由 API 构造，不接受环；`copy/free` 必须防止递归深度造成栈溢出，
  使用迭代实现或显式深度上限。

## 7. M1 可执行任务

### Task 1: Checked arithmetic 与基础回调

**Files:**

- Create: `src/core/types.h`
- Create: `src/core/checked-math.h`
- Create: `src/core/checked-math.c`
- Create: `tests/test-checked-math.c`
- Create: `tests/headers/types.c`
- Create: `tests/headers/checked-math.c`
- Modify: `CMakeLists.txt`
- Modify: `cmake/install.cmake`
- Modify: `src/clib.h`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/check-exports.cmake`

**Produces:** 第 6.1、6.2 节的全部接口。

- [x] **Step 1: 写 checked arithmetic 失败测试**

测试必须用哨兵值证明溢出和空输出不会提交结果：

```c
uint32_t result = 17;
errno = 0;
assert (c_uint32_add_checked (UINT32_MAX, 1, &result) == -1);
assert (errno == EOVERFLOW);
assert (result == 17);

errno = 0;
assert (c_size_multiply_checked (SIZE_MAX, 2, NULL) == -1);
assert (errno == EINVAL);
```

- [x] **Step 2: 配置并运行定向测试，确认因接口缺失而失败**

Run:

```bash
cmake --preset dev
cmake --build --preset dev --target checked_math_static
```

Expected: 编译失败，报告 checked math 声明或定义缺失。

- [x] **Step 3: 实现无编译器扩展的加法和乘法检查**

加法使用 `right > MAX - left`，乘法使用
`left != 0 && right > MAX / left`；只在检查通过后写输出参数。

- [x] **Step 4: 接入双链接测试和单头测试**

Run:

```bash
cmake --build --preset dev --target checked_math_static checked_math_shared \
    header_types header_checked-math
ctest --test-dir build/dev -R 'checked_math|header_(types|checked-math)' --output-on-failure
```

Expected: 4 个定向测试全部通过。

- [x] **Step 5: 接入聚合头、安装头和导出白名单**

每个新增公共 API 必须在同一任务完成聚合、显式安装和符号白名单更新，
确保中间提交仍能通过现有全量套件。

- [x] **Step 6: 执行格式、静态检查和现有全量测试**

Run:

```bash
cmake --build build/dev --target format-check
cmake --build build/dev --target analyze
ctest --preset dev --output-on-failure
```

Expected: 新文件无格式、clang-tidy 或 cppcheck 错误，现有全量测试通过。

- [x] **Step 7: 更新计划状态并提交 Task 1**

Stage only Task 1 files and this plan. Commit message:

```text
[feat] 添加基础类型与 checked arithmetic
```

### Task 2: 私有原子适配

**Files:**

- Create: `src/internal/portability/atomic.h`
- Create: `src/internal/portability/atomic-gnu.c`
- Create: `src/internal/portability/atomic-msvc.c`
- Create: `tests/test-internal-atomic.c`
- Modify: `CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`

**Consumes:** ISO C99 与目标编译器平台宏。

**Produces:** 私有 `uint32_t` 和指针的 load、store、compare-exchange、
fetch-add；M1 全部操作使用顺序一致语义。白盒测试只链接静态库，共享库通过
导出检查证明私有符号不可见。

- [x] **Step 1: 写私有原子接口行为测试**

测试初值、CAS 成功/失败时 expected 更新、fetch-add 返回旧值和多线程增量。
测试通过 `PRIVATE` 测试包含目录访问私有头，不安装该头。

- [x] **Step 2: 运行定向构建，确认私有实现缺失**

Run:

```bash
cmake --build --preset dev --target internal_atomic
```

Expected: 编译或链接失败，报告私有原子函数缺失。

- [x] **Step 3: 分别实现 GNU/Clang 与 MSVC 后端**

- GNU/Clang 后端使用 `__atomic_*` 内建函数。
- MSVC 后端使用 Interlocked API。
- CMake 只编译当前工具链对应源文件。
- 不提供不具备可靠原子后端时的伪线程安全回退。

- [x] **Step 4: 运行定向测试和导出检查**

Run:

```bash
cmake --build --preset dev --target internal_atomic clib_shared
ctest --test-dir build/dev -R 'internal_atomic|exports_shared' --output-on-failure
```

Expected: 原子测试通过，动态库不新增任何导出符号。

- [x] **Step 5: 更新计划状态并提交 Task 2**

```text
[platform] 添加私有原子适配层
```

### Task 3: 线程安全 Quark

**Files:**

- Create: `src/core/quark.h`
- Create: `src/core/quark.c`
- Create: `tests/test-quark.c`
- Create: `tests/test-quark-thread.c`
- Create: `tests/headers/quark.c`
- Modify: `src/clib.h`
- Modify: `CMakeLists.txt`
- Modify: `cmake/install.cmake`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/check-exports.cmake`

**Consumes:** Task 1 checked math、Task 2 私有原子。

**Produces:** 第 6.3 节的完整 Quark API。

- [x] **Step 1: 写单线程 Quark 失败测试**

覆盖复制输入后修改原缓冲区、static 字符串、空字符串、重复 intern、
`try` 不创建、非法 ID 和 `NULL` 参数。

- [x] **Step 2: 写并发一致性测试**

至少 8 个线程各自重复 intern 同一组 256 个字符串，最终断言每个字符串只
对应一个 ID，并能反查原文本。

- [x] **Step 3: 运行测试，确认 API 缺失**

Run:

```bash
cmake --build --preset dev --target quark_static quark_thread_static
```

Expected: 编译或链接失败，报告 Quark 函数缺失。

- [x] **Step 4: 实现开放寻址 intern 表**

- 表项保存 hash、ID、文本和是否拥有文本。
- 扩容使用 checked math，准备完成后一次性替换表。
- static 与 copied 输入命中同一文本时复用已有表项。
- 私有短临界区保护表和 ID 分配；不得在发布锁之后返回未提交状态。
- 失败时不消耗 ID、不留下半初始化表项。

- [x] **Step 5: 运行 Quark 定向、sanitizer 和压力测试**

Run:

```bash
cmake --build --preset dev --target quark_static quark_shared \
    quark_thread_static quark_thread_shared header_quark
ctest --test-dir build/dev -R 'quark|header_quark' --output-on-failure
cmake --build --preset asan
ctest --preset asan -R 'quark' --output-on-failure
```

Expected: 全部通过，无泄漏、越界、重复 ID 或死锁。

- [x] **Step 6: 更新计划状态并提交 Task 3**

```text
[feat] 添加线程安全 Quark
```

### Task 4: CError 与双层错误模型

**Files:**

- Create: `src/core/error.h`
- Create: `src/core/error.c`
- Create: `tests/test-error.c`
- Create: `tests/headers/error.c`
- Modify: `src/clib.h`
- Modify: `CMakeLists.txt`
- Modify: `cmake/install.cmake`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/check-exports.cmake`

**Consumes:** Task 1 checked math、Task 3 `CErrorDomain`/Quark。

**Produces:** 第 6.4 节的完整 CError API。

- [x] **Step 1: 写构造、复制、匹配和 getter 测试**

使用动态源消息证明 `new` 会复制；构造三层 cause 后验证 `copy` 深拷贝且
释放副本不影响原链。

- [x] **Step 2: 写 set、wrap、propagate 和 clear 测试**

覆盖 `error == NULL`、空 destination、已有 cause、destination 非空的契约
检查，以及失败时原链不变。

- [x] **Step 3: 运行定向构建，确认 CError 实现缺失**

Run:

```bash
cmake --build --preset dev --target error_static
```

Expected: 编译或链接失败，报告 CError 函数缺失。

- [x] **Step 4: 实现迭代复制和释放**

- 对象布局保持在 `error.c`。
- 消息使用现有 `c_malloc()`/`c_free()` 兼容分配。
- wrap 先完整分配新节点，再提交 `*error`。
- copy 使用显式链表构造，任一节点失败时释放临时副本并保留源对象。
- free 迭代释放原因链。

- [x] **Step 5: 运行定向、sanitizer 和内存测试**

Run:

```bash
cmake --build --preset dev --target error_static error_shared header_error
ctest --test-dir build/dev -R 'error|header_error' --output-on-failure
cmake --build --preset asan
ctest --preset asan -R 'error' --output-on-failure
```

Expected: 全部通过，原因链没有泄漏、递归栈风险或双重释放。

- [x] **Step 6: 更新计划状态并提交 Task 4**

```text
[feat] 添加 CError 双层错误模型
```

### Task 5: 公共头、安装、C++ 和导出审计

**Files:**

- Inspect: `src/clib.h`
- Inspect: `CMakeLists.txt`
- Inspect: `cmake/install.cmake`
- Inspect: `tests/CMakeLists.txt`
- Inspect: `tests/headers/clib.c`
- Modify: `tests/consumer-cpp.cpp`
- Inspect: `tests/check-exports.cmake`
- Modify: `tests/consumer/main.c`
- Modify: `tests/consumer/main.cpp`

**Consumes:** Tasks 1–4 已分别集成的稳定公共 API。

**Produces:** build-tree、install-tree、C99/C++ 和符号可见性的端到端审计。

- [x] **Step 1: 扩展消费断言**

- C/C++ 消费程序调用 checked math、Quark 和 Error 的无副作用路径。
- Tasks 1–4 已逐项更新导出白名单，本任务只审计是否完整。
- 保持安装消费同时验证静态和动态目标。

- [x] **Step 2: 运行扩展后的消费测试**

Run:

```bash
cmake --build --preset dev
ctest --test-dir build/dev -R 'consumer|exports|header_clib' --output-on-failure
```

Expected: 全部通过。运行时行为已经在 Tasks 1–4 分别完成 RED/GREEN；
本任务是只读集成审计，不通过故意破坏头文件或白名单制造失败。

- [x] **Step 3: 审计显式复制和安装的 M1 公共头**

确认没有使用 `*.h` glob；聚合头按依赖顺序包含 `types.h`、
`checked-math.h`、`quark.h`、`error.h`，安装视图不包含私有头。

- [x] **Step 4: 运行完整消费和符号验证**

Run:

```bash
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

Expected: 当前 dev 全量测试通过，导出列表与公共 API 精确一致。

- [x] **Step 5: 更新计划状态并提交 Task 5**

```text
[build] 集成基础契约公共头与安装消费
```

### Task 6: 示例、文档与 M1 发布门禁

**Files:**

- Create: `examples/error.c`
- Modify: `examples/CMakeLists.txt`
- Modify: `README.md`
- Modify: `docs/dev/modules/core.md`
- Modify: `docs/overview-product-dev.md`
- Modify: `docs/dev/README.md`
- Modify: `docs/dev/3-plan-glib-foundation.md`

**Consumes:** 完整 M1 API 和验证入口。

**Produces:** 可复制的双层错误示例、稳定契约文档和 M1 完成证据。

- [x] **Step 1: 添加静态/动态 error 示例**

示例构造一个可选 `CError**` 失败路径，先检查 `-1`，再读取 `errno` 和
`c_error_message()`，最后调用 `c_error_clear()`。

- [x] **Step 2: 更新长期文档和计划状态**

- `core.md` 记录 checked math、Quark、CError 的所有权和线程契约。
- 总开发概览记录双层错误模型与内部 portability 边界。
- 索引把 research 标记为已确认、plan 标记为进行中。
- M1 每项任务只按实际验证结果标记完成。

- [x] **Step 3: 执行 Linux 全量验证**

Run:

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
cmake --build build/dev --target format-check
cmake --build build/dev --target analyze

cmake --preset asan
cmake --build --preset asan
ctest --preset asan --output-on-failure
```

Expected: 构建和测试零失败；格式、静态分析和 sanitizer 零错误。

- [x] **Step 4: 执行可用的内存与并发验证**

Run:

```bash
cmake --build build/dev --target memcheck
```

Expected: Valgrind 可用时零 definite leak；缺失时记录工具不可用。若当前
编译器支持 TSan，增加独立 `tsan` preset 后运行 Quark 并发测试；否则记录
未执行原因，不能声称 TSan 已通过。

- [x] **Step 5: 记录正式平台验证状态**

- 当前环境能运行的平台执行构建与测试。
- Windows、macOS、Android 缺少工具链或设备时记录为未验证，不用代码审查
  替代运行证据。

- [x] **Step 6: 审视 M1 风险并提交**

按 `50-review-checklist.md` 审视 memory、lifecycle、concurrency、
public-contract、system、release、performance-critical。暂存仅 M1 文件和
文档，提交：

```text
[docs] 完成基础契约里程碑验证
```

## 8. M1 验证计划

| 风险 | 验证 |
|------|------|
| 整数溢出 | 每种位宽的 0、边界、刚好不溢出、加一溢出、乘法溢出 |
| 输出失败原子性 | 哨兵输出在 `EINVAL`、`EOVERFLOW`、`ENOMEM` 后不变 |
| Quark 生命周期 | copied/static 输入、重复 intern、空字符串、非法 ID |
| Quark 并发 | 多线程重复 intern、唯一 ID、无死锁；可用时 TSan |
| Error 所有权 | 深拷贝、wrap 接管、propagate、clear、NULL 和失败路径 |
| 深链安全 | 大量 cause 节点的迭代 copy/free，不递归爆栈 |
| C ABI | C99 单头、聚合头、C++11 消费 |
| 符号 | 共享库精确导出白名单，无内部/第三方符号 |
| 双产物 | 所有行为测试分别链接 static/shared |
| 安装 | 外部 C/C++ 工程分别消费 `clib::static`、`clib::shared` |
| 内存 | ASan/LSan、UBSan；Valgrind 可用时运行 |
| 静态质量 | clang-format、clang-tidy、cppcheck |

M1 在 Linux 环境执行全量现有测试和新增测试。Windows、macOS、Android 的
正式运行证据可由后续 CI 环境补齐，但对应后端至少必须在拥有工具链时编译；
缺失证据必须持续记录为残余风险。

## 9. M2 内存与引用数据

### 9.1 范围与 GLib 对照

M2 覆盖 `gmem` 的数组分配、复制和清零能力，以及 `gbytes`、
`grefstring`、`grcbox`、`grefcount`。不复制已经失去独立分配器意义的
`gslice`，不引入 fatal-on-OOM、全局 allocator、C11 原子类型、自动清理
宏或编译器 `typeof` 扩展。对齐分配留到出现明确消费者时单独设计，避免在
C99 与 Windows 释放规则尚无需求时扩张公共 ABI。

M2 不需要第三方源码，继续只依赖当前 C Runtime 和私有原子适配层。

### 9.2 公共 API 契约

#### 9.2.1 内存工具

`<clib/memory.h>` 增加：

```c
C_API void* c_malloc_array (size_t count, size_t elementSize);
C_API void* c_calloc_array (size_t count, size_t elementSize);
C_API void* c_realloc_array (void* ptr, size_t count, size_t elementSize);
C_API void* c_memdup (const void* data, size_t size);
C_API int   c_memzero (void* data, size_t size);
```

- 数组函数先用 checked math 计算总字节数，再调用对应 libc 包装；溢出返回
  `NULL` 并设置 `EOVERFLOW`。
- `c_realloc_array()` 失败时原指针仍有效；零总大小继续继承 libc
  `realloc()` 行为。
- `c_memdup(NULL, 0)` 是有效空复制并返回 `NULL`；`data == NULL &&
  size > 0` 失败并设置 `EINVAL`。
- `c_memzero(NULL, 0)` 成功；非零大小要求有效指针。该函数只用于普通内存
  清零，不承诺编译器不可消除的密钥擦除语义。

#### 9.2.2 引用计数与引用块

`<clib/ref-count.h>` 使用固定 ABI 存储：

```c
typedef uint32_t CRefCount;
typedef uint32_t CAtomicRefCount;

C_API void c_ref_count_init (CRefCount* refCount);
C_API void c_ref_count_inc (CRefCount* refCount);
C_API bool c_ref_count_dec (CRefCount* refCount);
C_API bool c_ref_count_compare (const CRefCount* refCount, uint32_t value);

C_API void c_atomic_ref_count_init (CAtomicRefCount* refCount);
C_API void c_atomic_ref_count_inc (CAtomicRefCount* refCount);
C_API bool c_atomic_ref_count_dec (CAtomicRefCount* refCount);
C_API bool c_atomic_ref_count_compare (const CAtomicRefCount* refCount, uint32_t value);
```

初始计数为 1；`dec` 只在释放最后一个引用时返回 `true`。计数达到
`UINT32_MAX` 后饱和，成为进程生命周期引用。普通版本不保证线程安全，原子
版本保证跨线程操作。零计数再次操作、伪造或混用存储属于契约外错误。

`<clib/rc-box.h>` 提供普通与原子两组 `alloc`、`alloc_zero`、`duplicate`、
`ref`、`unref`、`unref_full` 和 `size` 函数。返回的 payload 对所有基础 C
类型保持适当对齐；内部头布局不进入 ABI。`unref_full` 仅在最后一个引用
释放时对 payload 调用一次 `CDestroyNotify`。普通与原子引用块不得混用。

#### 9.2.3 CBytes

`<clib/bytes.h>` 声明不透明 `CBytes` 和：

```c
typedef void (*CBytesDestroyNotify)(void* data, size_t size, void* userData);
```

构造能力为 copy、take、static、custom destroy 和 slice；查询能力为
`data`、`size` 和 checked region；共享能力为原子 `ref/unref`；值语义为
`hash/equal/compare`；`c_bytes_unref_to_data()` 以状态加输出参数返回调用方
拥有的 libc 兼容缓冲区。

- 非零大小要求非空数据；空 bytes 允许数据为 `NULL`。
- copy 独立复制；take 成功时接管 libc 兼容缓冲区，失败时不接管；static
  长期借用；custom destroy 成功时接管 data/userData 生命周期。
- slice 持有根 bytes 引用并折叠中间 slice；越界失败设置 `ERANGE`。
- data 和 region 返回的借用指针在任一持有数据的引用存活期间稳定。
- `unref_to_data` 仅成功时消费传入引用；失败时 bytes 和输出参数不变。
- ref/unref、只读查询和不可变数据访问支持跨线程；回调在释放最后引用的
  线程执行，必须允许调用 clib，但不得重新引用正在销毁的对象。

#### 9.2.4 CRefString

`<clib/ref-string.h>` 使用不透明 `CRefString`，而不是把带隐藏前缀的内存伪装
成普通 `char*`：

```c
typedef struct _CRefString CRefString;
```

提供 `new`、显式长度 `new_length`、`intern`、`ref/unref`、`data`、
`length` 和 `equal`。内容始终附加 NUL，但显式长度构造允许内容中包含 NUL；
长度和相等比较使用完整字节范围。intern 以完整字节串为键，在对象仍存活时
返回同一对象的新引用，最后一个引用释放时从全局表移除。

引用操作和 intern 保证线程安全；getter 返回的只读借用指针在引用存活期间
有效。M2 不做 UTF-8 验证，文本编码契约在 M7 实现。

### 9.3 文件职责

| 文件 | 动作 | 职责 |
|------|------|------|
| `src/core/memory.h/.c` | 修改 | 数组分配、复制、清零 |
| `src/core/ref-count.h/.c` | 新建 | 普通和原子引用计数 |
| `src/core/rc-box.h/.c` | 新建 | 普通和原子引用块 |
| `src/core/bytes.h/.c` | 新建 | 不可变共享字节及 slice |
| `src/core/ref-string.h/.c` | 新建 | 引用字符串和活跃期 intern |
| `src/internal/portability/atomic.h` | 修改 | M2 所需原子 decrement/CAS 能力 |
| `tests/test-memory.c` | 修改 | 数组、复制、清零边界 |
| `tests/test-ref-count.c` | 新建 | 普通/原子计数及并发 |
| `tests/test-rc-box.c` | 新建 | 对齐、清零、析构、并发 |
| `tests/test-bytes.c` | 新建 | 所有构造、slice、region、值语义、线程 |
| `tests/test-ref-string.c` | 新建 | 长度、内嵌 NUL、intern、并发与移除 |
| 构建、安装、消费、导出和文档文件 | 修改 | 显式集成 M2 稳定 API |

### 9.4 可执行任务

#### Task 7: 内存工具

- [x] 先扩展 `test-memory.c`，覆盖正常数组、乘法溢出、零大小、复制和清零。
- [x] 定向构建确认新增符号缺失，再实现最小 API。
- [x] 静态/动态测试、头文件、导出和 sanitizer 通过后提交。

#### Task 8: 普通与原子引用计数

- [x] 先写生命周期、饱和策略和多线程失败测试。
- [x] 扩展私有原子适配后实现固定 `uint32_t` ABI。
- [x] dev、ASan 与 TSan 定向通过，审计 MSVC 后端并提交。

#### Task 9: 普通与原子引用块

- [x] 先写分配、清零、复制、对齐、析构一次、溢出和并发测试。
- [x] 使用私有对齐头和 Task 8 计数实现；不得把头布局公开。
- [x] 双产物、ASan/UBSan/TSan 与导出检查通过后提交。

#### Task 10: CBytes 构造与生命周期

- [x] 先覆盖 copy/take/static/custom destroy、空值、失败所有权和并发引用。
- [x] 实现不透明对象、原子引用和恰好一次销毁。
- [x] 双产物、sanitizer 和生命周期审计通过后提交。

#### Task 11: CBytes slice、region 与值语义

- [x] 先覆盖边界、溢出、嵌套 slice、hash/equal/compare 和 unref-to-data。
- [x] 实现根引用折叠及事务式数据转移。
- [x] fuzz 风格随机 slice/compare 测试和全量验证通过后提交。

#### Task 12: CRefString

- [x] 先覆盖普通/显式长度/内嵌 NUL、intern 身份、最后引用移除和并发。
- [x] 实现对象内连续存储、原子引用及受锁保护的活跃 intern 表。
- [x] ASan/LSan、TSan、压力和失败原子性通过后提交。

#### Task 13: M2 集成与发布门禁

- [x] 聚合头、显式安装、C99/C++ 消费和精确导出白名单全部更新。
- [x] 增加 bytes/ref-string 示例并补齐长期文档。
- [x] dev、ASan/UBSan/LSan、TSan、可用 MemCheck 和风险审视通过。
- [x] 记录非 Linux 平台状态，标记 M2 完成并提交。

### 9.5 M2 验证与残余风险

| 风险 | 验证 |
|------|------|
| 乘法/头大小溢出 | checked math 边界和输出不变 |
| 对齐 | 基础标量、指针、long double 和代表性结构运行断言 |
| 生命周期 | destroy 恰好一次、take 失败不接管、slice 保持根存活 |
| 并发 | atomic ref、bytes、ref-string 压力和 TSan |
| intern 竞态 | lookup/ref 与最后 unref/remove 同锁交叉测试 |
| ABI | 固定宽度计数、不透明对象、私有头不安装 |
| 性能 | 唯一 libc-owned bytes 零拷贝、slice 根折叠、intern 开放寻址；全局自旋锁争用基准仍是残余风险 |

Windows/MSVC 原子后端、macOS 和 Android 在当前主机仍缺少运行证据；每个
涉及原子的新任务都必须保持这些状态可见。M2 不引入第三方许可证风险。

## 10. 后续里程碑细化规则

M3–M15 开始前执行：

1. 重新读取本计划、调研文档和相关模块文档。
2. 检查工作区，并提交上一里程碑已验证改动。
3. 列出该里程碑全部 GLib 功能对照，确认没有遗漏现代能力。
4. 固化公共 API、所有权、错误、线程、复杂度和 ABI。
5. 建立精确文件职责和 TDD 任务。
6. 第三方候选先做体积、依赖、许可证、平台、符号和替代方案报告。
7. 更新本计划对应里程碑状态和变更记录。
8. 实现、验证、审视、提交后才进入下一里程碑。

任何细化不得删除第 4 节的交付内容。若出现技术不可行，回到 Research/Plan
记录证据和替代方案；只有大型依赖、公共契约无法确定、实质范围变化或高风险
操作才暂停向用户确认。

## 11. 计划自审

- 调研第 7 节所有功能组均映射到 M1–M15。
- M1–M2 每个公共接口都有产生它的任务和消费它的后续任务。
- M1–M2 每个任务都有失败测试、最小实现、定向验证和提交检查点。
- M1–M2 未引入第三方，未提前创建 `src/3thrd/` 空目录。
- 没有把非 Linux 平台的代码审查写成运行验证。
- 没有把尚未细化的 M3–M15 伪装成可直接实施的逐接口计划。
- 当前无已知删除、覆盖或整体替换。

## 12. 变更记录

| 日期 | 变更 | 原因 |
|------|------|------|
| 2026-07-31 | 创建总体路线并细化 M1 | 用户确认总体设计并要求当前 session 持续迭代 |
| 2026-07-31 | 完成 M1 基础契约 | Linux dev/ASan 各 29/29、TSan 并发 3/3；Valgrind 与非 Linux 平台保持未验证 |
| 2026-07-31 | 细化 M2 内存与引用数据 | 固化无第三方的 API、所有权、线程、ABI、文件职责和 Task 7–13 |
| 2026-07-31 | 完成 M2 内存与引用数据 | Linux dev/ASan 各 45/45、TSan 并发 11/11；Valgrind 与非 Linux 平台保持未验证 |
