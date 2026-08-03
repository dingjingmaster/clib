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
| M3 | 字符串视图、动态字符串、字符串数组、字符串池、格式化、ASCII 数值转换 | 自引用、边界、locale 无关数值转换 | 已完成 |
| M4 | 数组、指针数组、字节数组、链表、队列 | 析构恰好一次、失败原子性、随机操作 | 已完成 |
| M5 | 哈希表、平衡树、序列、节点树、关联数据、Hook | 冲突、重平衡、迭代失效、复杂度 | 已完成 |
| M6 | 随机数、Base64、摘要、HMAC、UUID、排序搜索 | 标准向量、流式输入、统计 smoke test | 已完成 |
| M7 | UTF、Unicode 属性/正规化/分词、字符集转换 | Unicode 数据测试、非法序列、fuzz | 已完成 |
| M8 | 简单模式、PCRE2 正则、URI、主机名、IDN | 第三方门禁、正则/URI fuzz、资源上限 | 已完成 |
| M9 | Markup、Scanner、Shell、Key File、Bookmark、Option | 语法位置、round-trip、fuzz | 已完成（六项均完成首切片；高级兼容能力留待后续） |
| M10 | locale、`.mo`、plural、domain、结构化日志、断言 | locale 矩阵、低内存、重入、并发 | 已完成（各项完成无系统依赖首切片；高级 domain/locale 能力留待后续） |
| M11 | Variant 类型、值、Builder、Iterator、文本/二进制 | 规范向量、canonical、深度限制、fuzz | 已完成（独立静态/共享 fuzz harness、规范向量、非法输入语料和确定性变异验证已完成） |
| M12 | 原子、锁、线程、TLS、once、异步队列、线程池 | detach、强制取消、worker 动态伸缩、任务失败传播 | 已完成首切片（CSpinLock、COnce、CAsyncQueue、CTls、CThreadId、CThread、CThreadPool、超时 join、待处理任务取消/数量、优先级及并发边界已完成；高级契约缺失项暂不实现） |
| M13 | 时间、时区、环境、路径、目录、文件、映射、Channel | 异步 I/O、文件变化通知、时区数据更新策略、Channel 非阻塞语义 | 已完成首切片（时间、时区、环境变量、路径、文件读写、原子文件写入、目录枚举、递归目录创建、只读映射与同步 Channel 已完成；高级契约缺失项暂不实现） |
| M14 | spawn、参数/环境、管道、等待、终止、退出状态 | 异步管道、进程组/作业控制、取消与多调用者所有权组合 | 已完成首切片（进程启动、等待、超时、终止、环境传递、stdin/stdout/stderr 管道、非阻塞运行状态查询和并发边界已完成；高级契约缺失项暂不实现） |
| M15 | Context、Loop、Source、Timer、Idle、I/O、Signal、Child、任务 | Source 与 Context 生命周期边界、回调内 destroy、事件公平性 | 已完成首切片（CContext、超时迭代、CMainLoop、Idle/一次性与周期 Timer/Signal/可读/可写 I/O/Child CSource、Context/Source 优先级和生命周期并发边界已完成；高级契约缺失项暂不实现） |
| 发布门禁 | 全功能、全产物、许可证和文档审计 | Linux 全量测试、sanitizer、fuzz、安装、导出、依赖 | Linux 本地完成（Windows/macOS/Android 与远端 CI 未执行） |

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
- 索引把 research 标记为已确认；M12–M15 的首切片以能力矩阵为准，高级能力单独记录为契约缺失或暂不实现。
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

## 10. M3 字符串基础

### 10.1 GLib 功能对照与范围

M3 对照 `gstring`、`gstrfuncs`、`gprintf`、`gstringchunk` 和
`gstrvbuilder`。独立 API 不复制 GLib 的公开结构布局、负长度约定、隐式终止
参数或失败时中止进程的行为。

| GLib 功能组 | clib 设计 | 本里程碑 |
|-------------|-----------|------------|
| `GString` | 不透明 `CString`，显式访问器，修改操作报告失败 | 完整基础编辑、格式化、转换 |
| `g_str*` | 定长 `CStringView` 和拥有型字符串工具 | 比较、查找、复制、分割、连接 |
| `GStrvBuilder` | 不透明 `CStringArray`，支持复制和接管 | 构建、访问、导出、连接 |
| `GStringChunk` | 不透明 `CStringPool`；追加型稳定地址子集为 `CStringChunk` | 批量存储、去重、清空；追加型池的稳定借用指针 |
| `g_printf*` | C99 `vsnprintf` 后端 | 分配型格式化和动态字符串格式化 |
| `g_ascii_*` | 显式范围、结束位置和输出参数 | 有符号/无符号整数、浮点解析与格式化 |
| Unicode 字符操作 | M7 | 本里程碑只处理 ASCII 字节 |
| URI 转义 | M8 | 不提前制造重复接口 |

本里程碑不引入第三方库。实现仅依赖 C99 libc；Windows 上 locale 无关浮点
转换通过内部平台适配层封装，其他平台优先使用可用的线程局部 locale API，
缺少该能力的平台使用不修改进程 locale 的内部十进制解析器。

### 10.2 公共契约

#### 10.2.1 CStringView

`<clib/string-view.h>` 暴露只读值类型：

```c
typedef struct _CStringView
{
    const char* data;
    size_t      size;
} CStringView;
```

- `{NULL, 0}` 是有效空视图；`data == NULL && size != 0` 无效。
- 视图不拥有数据、不保证尾部 NUL，也不延长来源生命周期。
- `c_string_view_from_cstr`、`c_string_view_subview`、
  `c_string_view_compare/equal`、`c_string_view_find/rfind`、
  `c_string_view_starts_with/ends_with`、`c_string_view_trim_ascii` 和
  `c_string_view_to_cstr` 构成基础接口。
- 查找失败返回 `SIZE_MAX`；越界或无效输入设置 `errno`。查询函数不分配。

#### 10.2.2 拥有型字符串工具

`<clib/string-util.h>` 提供：

```c
C_API char*   c_strdup (const char* text);
C_API char*   c_strndup (const char* text, size_t maxLength);
C_API size_t  c_str_hash (const void* text);
C_API bool    c_str_equal (const void* left, const void* right);
C_API int     c_str_compare (const char* left, const char* right);
C_API char**  c_str_split (const char* text, const char* delimiter, size_t maxParts, size_t* count);
C_API char*   c_str_join (const char* separator, const char* const* values, size_t count);
C_API void    c_strv_free (char** values, size_t count);
C_API char**  c_strv_copy (const char* const* values, size_t count);
```

所有返回字符串都由 `c_malloc` 分配，可用 `c_free` 或 `free` 释放。`split`
返回 `count + 1` 个指针并以 `NULL` 结尾；`count` 仍是权威长度，因而允许输入
和结果包含空字段。`maxParts == 0` 表示不限制。分配失败时不泄漏部分结果。

#### 10.2.3 CString

`<clib/string.h>` 使用 `typedef struct _CString CString;`。公共接口覆盖：

- 创建和销毁：`c_string_new`、`c_string_new_length`、
  `c_string_new_take`、`c_string_new_capacity`、`c_string_copy`、
  `c_string_free`、`c_string_free_to_data`、`c_string_free_to_bytes`；
- 访问：`c_string_data`、`c_string_size`、`c_string_capacity`、
  `c_string_view`；
- 容量和值：`c_string_reserve`、`c_string_resize`、`c_string_clear`、
  `c_string_assign`、`c_string_assign_length`；
- 编辑：`c_string_append/prepend/insert` 及其 `_length` 版本、
  `c_string_append_char`、`c_string_insert_char`、`c_string_erase`、
  `c_string_overwrite`、`c_string_replace`；
- 值操作：`c_string_equal`、`c_string_compare`、`c_string_hash`、
  `c_string_ascii_lower`、`c_string_ascii_upper`。

`CString` 始终维护 `data[size] == '\0'`，但允许正文包含 NUL。接管构造只在
成功时接管 libc 兼容缓冲区。修改操作返回 `0/-1`；需要扩容、处理自引用或
发生溢出时先准备完整新状态，失败后指针、长度、容量和内容均不变。
`replace` 的空查找串语义为在字符边界（本里程碑即字节边界）插入，`limit ==
0` 表示全部替换，并通过输出参数报告替换次数。

#### 10.2.4 CStringArray 与传统字符串向量

`<clib/string-array.h>` 使用不透明、非线程安全的 `CStringArray`：

```c
typedef struct _CStringArray CStringArray;
```

接口包括 `new/free/size/get/append/append_take/append_many/reserve/clear/copy`，
以及 `c_string_array_to_strv` 和 `c_string_array_join`。数组拥有每个字符串；
`append` 复制，`append_take` 仅成功时接管。`to_strv` 成功时消费数组并返回
NUL 终止 `char**`，失败时数组仍有效。空数组也返回可释放的单元素 NULL
向量。元素可以是空字符串，不允许为 `NULL`。

#### 10.2.5 CStringPool

`<clib/string-pool.h>` 使用不透明、非线程安全的 `CStringPool`。接口包括
`c_string_pool_new/free/clear/insert/insert_length/intern/intern_length`。
普通插入返回在池清空或销毁前有效的借用字符串；`intern` 系列在同一池内按
字节值去重并返回同一地址。池按块增长，单个超大字符串使用独立块，避免后续
扩容移动既有地址。

#### 10.2.6 格式化

`<clib/format.h>` 提供 `c_strdup_vprintf/c_strdup_printf` 和
`c_string_vprintf/c_string_printf/c_string_append_vprintf/
c_string_append_printf`。动态字符串版本返回 `0/-1` 并保留失败原子性；
分配版本返回拥有型字符串或 `NULL`。所有 `va_list` 接口使用 `va_copy`，
不消费调用方继续使用原列表的能力。格式字符串无效、长度无法表示或 libc
格式化失败时设置 `errno`。

#### 10.2.7 ASCII 数值转换

`<clib/ascii.h>` 提供以下能力，均不读取或修改全局 locale：

- `c_ascii_to_int64`、`c_ascii_to_uint64`：显式 `CStringView`、`base`
  （0 或 2–36）、输出值和可选消费字节数；
- `c_ascii_to_double`：接受十进制、科学计数、`inf/infinity/nan`，输出值和
  可选消费字节数；
- `c_ascii_from_int64`、`c_ascii_from_uint64`：写入调用方缓冲区并报告所需
  长度，支持 2–36 进制；
- `c_ascii_from_double`：用足以 round-trip 的 locale 无关表示写入调用方
  缓冲区并报告所需长度。

解析成功必须至少消费一个有效字符；允许尾随文本并通过消费长度暴露。符号、
进制前缀、边界值、下溢、上溢、NaN 和无穷都有定向测试。格式化缓冲区不足
返回 `-1/ERANGE`，但仍写出所需长度；若容量非零则保持有效 NUL 终止。

### 10.3 错误、线程、复杂度与 ABI

- 参数错误使用 `EINVAL`，范围/容量使用 `ERANGE`，整数溢出使用
  `ERANGE`，分配失败使用 `ENOMEM`；M3 没有需要附加领域上下文的操作，
  因此不新增 `CError**` 参数。
- 只读值函数可并发；不同拥有对象可并发；同一 `CString`、`CStringArray`
  或 `CStringPool` 的访问与修改需要调用方同步。
- 追加摊销 `O(1)`，插入/删除 `O(n)`，池插入摊销 `O(1)`，intern 平均
  `O(1)`；split/join/format 先 checked 计长，避免反复重分配。
- ABI 只暴露固定的 `CStringView` 两字段；其余对象不透明。公共头仅用 C99
  类型并由 `C_BEGIN_EXTERN_C/C_END_EXTERN_C` 包裹。

### 10.4 文件职责

| 文件 | 动作 | 职责 |
|------|------|------|
| `src/core/string-view.h/.c` | 新建 | 无所有权定长视图 |
| `src/core/string-util.h/.c` | 新建 | C 字符串和 `char**` 工具 |
| `src/core/string.h/.c` | 新建 | 动态字符串和值编辑 |
| `src/core/string-array.h/.c` | 新建 | 拥有型字符串数组和导出 |
| `src/core/string-pool.h/.c` | 新建 | 块存储和池内去重 |
| `src/core/format.h/.c` | 新建 | 分配型和动态字符串格式化 |
| `src/core/ascii.h/.c` | 新建 | locale 无关数值转换 |
| `src/internal/portability/locale.h` | 新建 | 私有 locale 能力契约 |
| `src/internal/portability/locale-posix.c` | 新建 | POSIX locale 后端 |
| `src/internal/portability/locale-windows.c` | 新建 | Windows locale 后端 |
| `tests/test-string-*.c` | 新建 | 各字符串单元和失败测试 |
| `tests/test-format.c` | 新建 | 格式化、`va_list`、失败原子性 |
| `tests/test-ascii.c` | 新建 | 数值边界和 locale 隔离 |
| `examples/string-builder.c` | 新建 | 动态字符串和数组示例 |

### 10.5 TDD 任务与提交检查点

#### Task 14: CStringView 与字符串工具

- [x] 先写空值、嵌入 NUL、子视图、查找、trim、split/join 和失败路径测试。
- [x] 实现视图、复制、比较、哈希、字符串向量工具及公共头门禁。
- [x] 运行定向测试、格式/扫描、C99/C++ 头测试后提交。

#### Task 15: CString

- [x] 先写构造、接管、容量、全部编辑、自引用、嵌入 NUL 和溢出测试。
- [x] 实现不透明动态字符串和 `CBytes` 转换，所有失败保持原值。
- [x] 运行定向测试、ASan/UBSan 和溢出失败原子性验证后提交。

#### Task 16: CStringArray

- [x] 先写复制/接管、增长、clear、copy、join、消费导出和失败回滚测试。
- [x] 实现拥有型数组，验证每个元素析构恰好一次。
- [x] 运行定向测试、ASan/LSan 和 C++ 消费后提交。

#### Task 17: CStringPool

- [x] 先写多块增长、超大输入、清空复用、嵌入 NUL intern 和碰撞测试。
- [x] 实现稳定地址块池和开放寻址去重索引。
- [x] 运行定向测试、ASan/LSan 和压力测试后提交。

#### Task 18: 格式化

- [x] 先写短/长输出、零长度探测、`va_list`、失败原子性和 libc 错误测试。
- [x] 实现分配型格式化及 CString 替换/追加格式化。
- [x] 运行定向测试、ASan/UBSan、编译器格式属性检查后提交。

#### Task 19: ASCII 数值转换

- [x] 先写各进制、边界、消费位置、溢出、浮点特殊值和非 C locale 测试。
- [x] 实现整数转换和私有 locale 浮点后端，不修改进程 locale。
- [x] 运行定向测试、round-trip 随机测试和可用 locale 矩阵后提交。

#### Task 20: M3 集成与发布门禁

- [x] 更新聚合头、CMake 源码、安装清单、精确导出、示例和长期文档。
- [x] dev、ASan/UBSan/LSan、格式、clang-tidy、cppcheck、安装消费通过。
- [x] 记录 Windows/macOS/Android 证据状态，标记 M3 完成并提交。

### 10.6 M3 残余风险

不同 libc 的 `vsnprintf` 错误细节和浮点格式最后一位可能不同，必须用值
round-trip 而不是绑定某个 libc 的全部文本表现。当前主机无法提供的 Windows、
macOS 和 Android 运行结果保持未验证，不得用源码审查替代。

## 11. M4 线性容器

### 11.1 功能映射与方案

M4 对照 `garray`、`glist`、`gslist` 和 `gqueue`，但不复制公开可变字段、
返回新链表头的易错调用方式和失败时中止进程的行为。

| GLib 功能 | clib 设计 | 边界 |
|-----------|-----------|------|
| `GArray` | 不透明 `CArray`，固定元素大小、可选元素析构 | 排序和二分搜索在 M6 |
| `GPtrArray` | 不透明 `CPointerArray`，始终额外维护尾部 NULL | 值排序和高级算法在 M6 |
| `GByteArray` | 不透明 `CByteArray`，可与 `CBytes` 互转 | 不把正文解释为字符串 |
| `GSList` | 拥有型 `CForwardList` 和不透明迭代节点 | 不暴露可破坏不变量的 next 字段 |
| `GList` | 拥有型 `CList` 和不透明双向迭代节点 | 不支持调用方拼接裸节点 |
| `GQueue` | 拥有型双端 `CQueue` | 内部复用私有双链节点实现 |

采用拥有型容器对象，而不是裸节点头或侵入式节点。每个容器都保存长度和可选
析构回调，能够明确区分“删除并销毁”和“移除并转移所有权”。普通可变容器
不自动加锁；同一实例的并发访问由调用方同步。本里程碑不引入第三方依赖。

### 11.2 公共回调

`<clib/types.h>` 增加：

```c
typedef int (*CCopyFunc) (const void* source, void** result, void* userData);
typedef int (*CElementCopyFunc) (const void* source, void* destination, void* userData);
typedef void (*CVisitFunc) (void* value, void* userData);
```

`CCopyFunc` 成功返回 0 并写入拥有型结果，失败返回 -1 并设置 errno；
`CElementCopyFunc` 把固定大小来源元素初始化到已分配的目标元素；
容器深复制在任一元素失败时销毁已复制元素并保持来源不变。`CVisitFunc` 在
调用线程同步执行；回调期间不得结构性修改同一容器。

### 11.3 CArray

`<clib/array.h>` 使用不透明 `CArray`，接口组为：

- `c_array_new/new_capacity/new_take/free`；
- `c_array_size/element_size/data/data_mutable/get/get_mutable`；
- `c_array_reserve/resize/append/prepend/insert`；
- `c_array_remove/remove_fast/remove_range/clear`；
- `c_array_copy/c_array_to_data`。

构造时固定非零 `elementSize` 和可选 `CDestroyNotify`。析构回调接收元素在
数组内的地址，在删除、缩小、清空或释放前恰好执行一次；增长区域清零。
`remove_fast` 用末元素覆盖被删位置，不保持顺序。插入支持来源指向数组自身，
所有乘加经过 checked math。带析构器的数组执行 copy 时必须提供
`CElementCopyFunc`，避免浅复制导致双重析构。`new_take` 仅成功时接管 libc
缓冲区；`to_data` 成功时消费数组并转移原缓冲区，不执行元素析构。

### 11.4 CPointerArray

`<clib/pointer-array.h>` 使用不透明 `CPointerArray`，接口组为：

- `new/new_capacity/new_take/free/size/data/get`；
- `reserve/resize/append/insert/extend/extend_take`；
- `find/find_with/remove/remove_fast/remove_range`；
- `steal/steal_fast/clear/copy/to_data/visit`。

内部始终分配 `capacity + 1` 个指针并维护 `data[size] == NULL`，但 size 是
权威长度，因此正文允许 NULL 元素。追加或插入成功即把指针生命周期交给数组；
失败不接管。普通 remove 调用析构，steal 返回元素且不调用析构。增长产生
NULL 元素；若析构回调不接受 NULL，调用方不得直接增长。`extend_take`
成功消费来源数组，来源和目标相同为 `EINVAL`。

### 11.5 CByteArray

`<clib/byte-array.h>` 使用不透明 `CByteArray`，接口组为：

- `new/new_capacity/new_take/free/copy`；
- `size/capacity/data/data_mutable/get`；
- `reserve/resize/append/prepend/insert`；
- `remove/remove_fast/remove_range/clear`；
- `to_data/to_bytes`。

增长区域清零；编辑支持自引用。`to_data` 成功消费对象并返回 libc 兼容
缓冲区；`to_bytes` 在成功时消费对象并零拷贝转移缓冲区。空数组仍允许 data
为 NULL，所有长度由显式 size 表达。

### 11.6 CForwardList

`<clib/forward-list.h>` 使用不透明 `CForwardList` 和
`CForwardListNode`。接口组为：

- `new/free/size/is_empty/front/front_node`；
- `node_next/node_data`；
- `push_front/push_back/insert_after`；
- `pop_front/remove_node/steal_node/remove/remove_all`；
- `find/find_with/reverse/clear/copy/visit`。

列表拥有成功插入的指针。`pop_front` 和 `steal_node` 转移元素所有权；
`remove*` 调用析构。传入不属于该列表的节点返回 `-1/EINVAL`。节点在任何
结构性修改后都可能失效，只有未被移除节点的地址保持稳定。

### 11.7 CList

`<clib/list.h>` 使用不透明 `CList` 和 `CListNode`。除双向访问外与
`CForwardList` 保持同一所有权模型：

- `front/back/front_node/back_node/node_next/node_previous/node_data`；
- `push_front/push_back/insert_before/insert_after`；
- `pop_front/pop_back/remove_node/steal_node/remove/remove_all`；
- `find/find_with/reverse/clear/copy/visit`。

头尾插入删除为 `O(1)`；已知节点的前后插入、删除为 `O(1)`；按值查找为
`O(n)`。节点归属在运行时验证，避免跨列表误操作破坏链。

### 11.8 CQueue

`<clib/queue.h>` 使用不透明 `CQueue`，接口组为：

- `new/free/size/is_empty/clear/copy/visit`；
- `push_front/push_back/push_at`；
- `peek_front/peek_back/peek_at`；
- `pop_front/pop_back/pop_at`；
- `drop_front/drop_back/drop_at`；
- `find/find_with/remove/remove_all/reverse`。

`pop*` 转移所有权而不析构，`drop*` 和 `remove*` 调用析构。两端操作为
`O(1)`；按位置操作从较近端遍历。空队列 pop/peek 返回 NULL 且不视为错误，
因此允许存储 NULL 时调用方必须结合 `is_empty` 判断。

### 11.9 错误、失败原子性与 ABI

- 参数错误为 `EINVAL`，索引越界为 `ERANGE`，乘加溢出为 `EOVERFLOW`，
  分配失败为 `ENOMEM`。
- 所有可能分配的修改接口返回 `0/-1`；失败时内容、长度、所有权和既有节点
  均不变化。
- 销毁回调同步执行且允许操作其他对象，不允许重入修改当前容器。
- 所有容器和节点在 ABI 中不透明；只有回调 typedef 进入公开布局。
- 容量按几何增长，动态数组尾部操作摊销 `O(1)`；链表/队列节点逐个使用
  libc 兼容分配，后续可在不改变 ABI 的前提下加入私有节点池。

### 11.10 文件职责

| 文件 | 动作 | 职责 |
|------|------|------|
| `src/core/types.h` | 修改 | 复制和遍历回调 |
| `src/core/array.h/.c` | 新建 | 固定元素大小动态数组 |
| `src/core/pointer-array.h/.c` | 新建 | 拥有型指针数组 |
| `src/core/byte-array.h/.c` | 新建 | 字节数组和 CBytes 转换 |
| `src/core/forward-list.h/.c` | 新建 | 拥有型单链表 |
| `src/core/list.h/.c` | 新建 | 拥有型双链表 |
| `src/core/queue.h/.c` | 新建 | 双端队列 |
| `src/internal/linear-node.h` | 新建 | 双链节点私有共享实现 |
| `tests/test-*.c` | 新建 | 单元、随机模型和析构测试 |
| `examples/containers.c` | 新建 | 数组、列表和队列所有权示例 |

### 11.11 TDD 任务与提交检查点

#### Task 21: 回调契约与 CArray

- [x] 先写元素大小、增长清零、自引用插入、稳定/快速删除、析构和溢出测试。
- [x] 实现回调类型、CArray、公共头、构建、安装和导出门禁。
- [x] 运行定向测试、ASan/UBSan、随机 vector 模型后提交。

#### Task 22: CPointerArray

- [x] 先写 NULL 元素、尾部 NULL、接管、steal、extend、查找和析构测试。
- [x] 实现失败不接管、深复制回滚和消费导出。
- [x] 运行定向测试、ASan/LSan、随机指针模型后提交。

#### Task 23: CByteArray

- [x] 先写自引用、增长清零、稳定/快速删除、接管和转换测试。
- [x] 实现字节数组、零拷贝 `to_data/to_bytes`。
- [x] 运行定向测试、ASan/UBSan、随机字节 vector 模型后提交。

#### Task 24: CForwardList

- [x] 先写空表、头尾、节点归属、转移/销毁、反转、复制回滚和遍历测试。
- [x] 实现拥有型单链表和不透明节点访问。
- [x] 运行定向测试、ASan/LSan、随机链表模型后提交。

#### Task 25: CList

- [x] 先写双向不变量、头尾、跨列表节点拒绝、转移/销毁和反转测试。
- [x] 实现拥有型双链表及深复制。
- [x] 运行定向测试、ASan/LSan、随机双向模型后提交。

#### Task 26: CQueue

- [x] 先写双端、按位置、NULL 元素、pop/drop、查找、反转和析构测试。
- [x] 实现队列并复用私有双链节点。
- [x] 运行定向测试、ASan/LSan、随机 deque 模型后提交。

#### Task 27: M4 集成与发布门禁

- [x] 更新聚合头、示例、README、安装和精确导出清单。
- [x] dev、ASan/UBSan/LSan、格式、静态分析和安装消费全部通过。
- [x] 记录非 Linux 平台状态，标记 M4 完成并提交。

### 11.12 M4 残余风险

容器回调重入当前实例属于调用方错误；本里程碑不为普通容器增加锁或运行时
重入检测。Windows、macOS 和 Android 在对应工具链运行前继续标记未验证。

## 12. 后续里程碑细化规则

M5–M15 开始前执行：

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

## 13. 计划自审

- 调研第 7 节所有功能组均映射到 M1–M15。
- M1–M4 每个公共接口组都有产生它的任务和消费它的后续任务。
- M1–M4 每个任务都有失败测试、最小实现、定向验证和提交检查点。
- M1–M4 未引入第三方，未提前创建 `src/3thrd/` 空目录。
- 没有把非 Linux 平台的代码审查写成运行验证。
- M5 只细化当前获准推进的 CHashTable 子项目；M6–M15 仍保持路线级边界。
- 当前无已知删除、覆盖或整体替换。

## 14. 变更记录

| 日期 | 变更 | 原因 |
|------|------|------|
| 2026-07-31 | 创建总体路线并细化 M1 | 用户确认总体设计并要求当前 session 持续迭代 |
| 2026-07-31 | 完成 M1 基础契约 | Linux dev/ASan 各 29/29、TSan 并发 3/3；Valgrind 与非 Linux 平台保持未验证 |
| 2026-07-31 | 细化 M2 内存与引用数据 | 固化无第三方的 API、所有权、线程、ABI、文件职责和 Task 7–13 |
| 2026-07-31 | 完成 M2 内存与引用数据 | Linux dev/ASan 各 45/45、TSan 并发 11/11；Valgrind 与非 Linux 平台保持未验证 |
| 2026-07-31 | 细化 M3 字符串基础 | 固化无第三方的视图、动态字符串、数组、池、格式化和 ASCII 转换契约 |
| 2026-07-31 | 完成 M3 字符串基础 | Linux dev 68/68、ASan/UBSan/LSan 68/68；非 Linux 平台保持未验证 |
| 2026-07-31 | 细化 M4 线性容器 | 采用拥有型容器和不透明节点，固化析构、steal、失败原子性和 Task 21–27 |
| 2026-07-31 | 完成 M4 线性容器 | Linux dev 88/88、ASan/UBSan/LSan 88/88；格式、静态分析、安装消费和精确导出通过，非 Linux 平台保持未验证 |
| 2026-07-31 | 细化 M5 CHashTable 子项目 | 对照 GLib 开放寻址实现，固化独立 API、所有权、迭代失效、复杂度和 Task 28–31 |
| 2026-07-31 | 确认 M5 CTree 设计 | 采用私有 AVL 节点与不透明堆迭代器，不公开节点句柄，统一定位、遍历、失效和迭代修改语义 |
| 2026-07-31 | 确认 M5 CSequence 设计 | 采用隐式 AVL 与不透明堆迭代器，支持对数级位置操作、无节点分配的同序列及跨序列区间移动和稳定排序 |
| 2026-08-01 | 完成 M5 CSequence 子项目 | Linux dev 110/110；格式、静态分析、导出和安装消费通过；非 Linux 平台保持未验证 |
| 2026-08-01 | 完成 M5 CNode 子项目 | Linux dev 与 ASan/UBSan 定向通过；格式、静态分析、导出和安装接线通过；非 Linux 平台保持未验证 |
| 2026-08-02 | 收敛 M4–M8 路线状态 | M4、M5、M7、M8 的实现与 Linux 发布验证已完成，下一步进入 M9 细化 | 非 Linux 平台与大型性能基准仍未验证 |

## 15. M5 高级容器设计：CHashTable 子项目

M5 按 `CHashTable`、`CTree`、`CSequence`、`CNode`、关联数据与 Hook 的顺序
拆分为独立可发布子项目。本节只固化第一个子项目；哈希表完成全部发布门禁
后，再以同样流程细化平衡树，避免一次性冻结互不依赖的公共 API。

### 15.1 GLib 对照与取舍

`/data/source/glib/glib/ghash.c` 使用开放寻址、缓存哈希、空槽/墓碑状态、按
负载伸缩及结构版本号，并区分 insert 保留旧键和 replace 接管新键。clib
保留这些经过验证的语义，但不复制 GLib API/ABI、原子引用计数、公开定长
迭代器占位布局和小整数指针压缩。

首版采用 libc 兼容分配的开放寻址表，容量为二的幂，槽位缓存非零归一化
哈希并用独立状态区分空槽、占用和墓碑。插入前完成必要扩容，因此分配失败
不接管 key/value、不改变表或迭代版本。删除可以留下墓碑，墓碑或低负载达到
阈值后以一次事务式重建清理。平均查找、插入和删除为 `O(1)`，最坏为
`O(n)`；在 platform 提供安全随机源前，不承诺抵抗攻击者构造的哈希碰撞。

### 15.2 公共类型与回调

```c
typedef struct _CHashTable CHashTable;
typedef struct _CHashIterator CHashIterator;

typedef void (*CHashVisitFunc) (void* key, void* value, void* userData);
typedef bool (*CHashPredicateFunc) (const void* key, const void* value, void* userData);
```

表和迭代器均为 ABI 不透明对象。回调同步运行；访问、谓词或析构回调可以
操作其他对象，但不得重入读取或修改当前表。普通表不自动加锁，不同实例可
由不同线程独立使用，同一实例的全部访问由调用方同步。

### 15.3 构造、查询与修改接口

```c
C_API CHashTable* c_hash_table_new (CHashFunc hash, CEqualFunc equal,
                                    CDestroyNotify keyDestroy, CDestroyNotify valueDestroy);
C_API void        c_hash_table_free (CHashTable* table);
C_API size_t      c_hash_table_size (const CHashTable* table);
C_API bool        c_hash_table_is_empty (const CHashTable* table);
C_API void        c_hash_table_clear (CHashTable* table);

C_API int  c_hash_table_insert (CHashTable* table, void* key, void* value, bool* inserted);
C_API int  c_hash_table_replace (CHashTable* table, void* key, void* value, bool* inserted);
C_API int  c_hash_table_add (CHashTable* table, void* key, bool* inserted);
C_API bool c_hash_table_lookup (const CHashTable* table, const void* lookupKey,
                                void** storedKey, void** value);
C_API bool c_hash_table_contains (const CHashTable* table, const void* lookupKey);
C_API bool c_hash_table_remove (CHashTable* table, const void* lookupKey);
C_API bool c_hash_table_steal (CHashTable* table, const void* lookupKey,
                               void** key, void** value);
C_API void c_hash_table_remove_all (CHashTable* table);
C_API void c_hash_table_steal_all (CHashTable* table);
```

`hash` 和 `equal` 必须非 NULL。键和值能否为 NULL 由回调及调用方契约决定；
表本身使用槽状态而非 NULL 表示空槽。`lookup` 返回是否找到，并可选写入两个
借用输出，因此能够区分“不存在”和“存在且 value 为 NULL”；未找到时输出
保持不变。

`insert` 在等价键已存在时保留表内原键、销毁传入新键并替换旧值；`replace`
销毁旧键和值并保存传入的新键和值。`inserted` 可为 NULL，非空时仅在成功后
写入是否新增槽位。新增需要扩容而分配失败时返回 `-1/ENOMEM` 且不接管；
成功返回 0。替换已有项不分配。被销毁指针与最终保留指针地址相同时跳过对应
析构，避免自替换产生悬空引用。

`add` 将表作为集合使用，内部 value 为 NULL，并要求构造时
`valueDestroy == NULL`；不满足时返回 `-1/EINVAL` 且不接管 key。remove 执行
析构，steal 转移键和值且不析构；未找到都返回 false 且不改输出。clear/free
执行析构，steal_all 仅清空槽位。析构调用发生在表状态提交后。

### 15.4 遍历、复制和内置哈希

```c
C_API void   c_hash_table_visit (CHashTable* table, CHashVisitFunc visit, void* userData);
C_API bool   c_hash_table_find (CHashTable* table, CHashPredicateFunc predicate,
                                void* userData, void** key, void** value);
C_API size_t c_hash_table_remove_if (CHashTable* table, CHashPredicateFunc predicate,
                                     void* userData);
C_API size_t c_hash_table_steal_if (CHashTable* table, CHashPredicateFunc predicate,
                                    void* userData);
C_API CHashTable* c_hash_table_copy (const CHashTable* table,
                                     CCopyFunc keyCopy, CCopyFunc valueCopy,
                                     void* userData,
                                     CDestroyNotify keyDestroy, CDestroyNotify valueDestroy);

C_API size_t c_direct_hash (const void* value);
C_API bool   c_direct_equal (const void* left, const void* right);
```

visit/find 期间禁止结构性修改。remove_if/steal_if 是唯一允许由遍历本身删除
当前项的批量入口；谓词返回后再提交删除并执行析构。copy 深复制完整表，任一
复制或分配失败时回滚所有已复制项并保留 errno；拥有型来源要求相应 copy
回调非 NULL。字符串键复用 `<clib/string-util.h>` 已有的
`c_str_hash/c_str_equal`，按完整 NUL 结尾字节串工作且不依赖 locale；
direct 工具按指针值工作且不解引用。

### 15.5 堆分配迭代器

```c
C_API CHashIterator* c_hash_iterator_new (CHashTable* table);
C_API void           c_hash_iterator_free (CHashIterator* iterator);
C_API int            c_hash_iterator_next (CHashIterator* iterator,
                                            void** key, void** value, bool* hasEntry);
C_API int            c_hash_iterator_remove (CHashIterator* iterator);
C_API int            c_hash_iterator_steal (CHashIterator* iterator,
                                             void** key, void** value);
C_API int            c_hash_iterator_replace (CHashIterator* iterator, void* value);
```

迭代器借用 table，table 必须比迭代器存活更久。next 以 `hasEntry` 区分元素和
结束；到达结束仍返回 0。表被迭代器外部结构性修改后，后续操作返回
`-1/EINVAL`。迭代器自己的 remove/steal 更新双方版本并允许继续；每个元素
最多删除一次。replace 只替换值，不改变键或结构，并在提交后析构旧值。

### 15.6 文件职责与 TDD 检查点

| Task | 文件 | 交付与验证 |
|------|------|------------|
| 28（完成） | `src/core/hash-table.h/.c`、`src/core/types.h`、`tests/test-hash-table.c` | 冲突、NULL 键值、insert/replace、自替换、扩缩容、remove/steal、析构和失败原子性已验证；确定性随机 map 模型与发布门禁通过 |
| 29（完成） | `src/core/hash-table.c`、`tests/test-hash-table.c` | visit/find、批量 remove/steal、深复制回滚及 direct 哈希已验证；字符串键复用现有 `c_str_hash/c_str_equal`，ASan/UBSan/LSan 与发布门禁通过 |
| 30（完成） | `src/core/hash-iterator.h/.c`、`tests/test-hash-iterator.c` | 已验证空表、结束、外部失效、迭代删除/转移/替换和生命周期；已实现堆分配迭代器并提交 |
| 31（完成） | 聚合头、安装、导出、C++ 消费、README、模块文档和 `examples/hash-table.c` | 已完成静态/动态示例及全部发布门禁；Windows、macOS 和 Android 仍待真实工具链验证 |

每个 Task 都必须先观察因接口缺失或行为缺失产生的 RED，再做最小实现；每次
提交前运行对应静态/动态测试、独立头、聚合头、安装消费、精确导出、格式及
静态分析。Task 31 运行完整 dev 与 ASan/UBSan/LSan。Windows、macOS 和
Android 在真实工具链执行前继续标记未验证，Valgrind 缺失时不得写成通过。

CTree 子项目采用私有 AVL 节点和不透明 `CTreeIterator`，不公开节点句柄。
迭代器统一承担首尾定位、双向遍历、精确查找、上下界以及当前项修改，并以
结构版本检测外部修改。完整公共契约、所有权、错误模型与验证要求见
[`docs/superpowers/specs/2026-07-31-tree-design.md`](../superpowers/specs/2026-07-31-tree-design.md)。

### 15.7 CTree 文件职责与 TDD 检查点

| Task | 文件 | 交付与验证 |
|------|------|------------|
| 32（完成） | `src/core/tree.h/.c`、`src/core/tree-private.h`、`tests/test-tree.c` | 已验证空树、重复键所有权、自替换和四类 AVL 旋转；完成构造、插入、替换、查询和清空 |
| 33（完成） | `src/core/tree.h/.c`、`tests/test-tree.c` | 已验证叶/单子树/双子树删除、remove/steal、有序访问和 5000 步确定性模型；私有节点导航未导出 |
| 34（完成） | `src/core/tree-iterator.h/.c`、`tests/test-tree-iterator.c` | 已验证首尾、双向移动、精确/上下界定位、外部失效及迭代 remove/steal/replace |
| 35（完成） | 聚合头、安装、导出、C++ 消费、README、模块文档和 `examples/tree.c` | 静态/动态示例及完整 dev、ASan/UBSan/LSan 104/104 通过；格式、静态分析、安装和精确导出通过，非 Linux 平台待验证 |
