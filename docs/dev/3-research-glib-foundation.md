# GLib 基础层功能对标调研报告

> 文档元数据
> - 文件编号：3
> - 文档类型：research
> - 文件路径：docs/dev/3-research-glib-foundation.md
> - 文档版本：v1.0.0
> - 最后更新：2026-07-31
> - 关联需求：完整实现 clib-core、clib-platform、clib-loop，对标 GLib
>   `glib/` 的现代功能，但使用独立的 clib C API

## 1. 问题与边界

### 1.1 问题描述

当前 clib 只提供版本查询、libc 兼容的基础内存 API、静态与动态双产物及其
验证基础设施。项目长期定位是对标 GLib 的通用 C 基础库能力，但不兼容
GLib API 或 ABI。需要根据本地 GLib 源码建立完整功能边界、依赖拓扑、
第三方策略、实施顺序和验收门禁。

### 1.2 调研目的

- 识别 GLib `glib/` 基础层的现代公共功能，而不是按头文件机械复制接口。
- 将功能映射到 clib-core、clib-platform、clib-loop。
- 找出会造成模块循环依赖的平台原语，并确定内部适配边界。
- 确定重型能力的第三方引入原则和后续替换策略。
- 将总体目标拆成能够独立验证、提交和回滚的实施里程碑。

### 1.3 包含

- 类型、内存、字符串、字节、容器、错误、日志。
- Unicode、字符集转换、正则表达式、URI 和国际化。
- Variant、配置文件、Markup、Scanner、Shell 和参数解析。
- 原子操作、线程、同步、异步队列、线程池。
- 时间、时区、环境、路径、文件、目录、映射文件和基础 Channel。
- 进程创建、管道、等待、终止和退出状态。
- 主循环、事件源、定时器、I/O 监视、信号、子进程事件和任务调度。
- Linux、Windows、macOS、Android 的设计与验证边界。

### 1.4 不包含

- GLib 已废弃 API、兼容别名和历史分配器接口。
- `gmodule/`、`gobject/`、`gio/`、`girepository/`。
- GObject 类型注册、属性、信号、弱引用和接口系统。
- GIO 流、VFS、Socket 对象、DBus、TLS、应用模型和资源系统。
- iOS、Web 和裸机的本轮实现与正式验收。
- GLib API/ABI 兼容层及独立 C++ 包装 API。

### 1.5 禁止触碰范围

- 不改变现有 libc 兼容内存 API 的透传和交叉释放契约。
- 不把 C11、GNU C 扩展、编译器原子类型或平台句柄放入公共 ABI。
- 不把开发期工具或系统可选库变成调用者必须安装的运行时依赖。
- 未经单独评估和用户确认，不引入体积过大、依赖树过深或许可证不明确的
  第三方源码。

## 2. 当前证据

### 2.1 clib 当前状态

- 实现语言为 ISO C99，构建系统为 CMake 3.20+。
- 同一次配置生成 `clib_static` 和 `clib_shared`，安装目标分别为
  `clib::static` 和 `clib::shared`。
- 公共函数使用 `c_` 前缀和 `C_API`；动态库默认隐藏其他符号。
- 当前公共功能只有版本查询和 `c_malloc()`、`c_calloc()`、
  `c_realloc()`、`c_free()`。
- 已有 C99/C++ 头文件消费、安装消费、导出符号、sanitizer、静态分析和
  格式检查基础设施。
- 错误、字符串、容器、Unicode、线程、事件循环等目标功能均尚未实现。

### 2.2 本地 GLib 源码证据

调研基准是 `/data/source/glib` 的 `main` 分支，检查时版本为 `2.89.3`，
提交为 `de87424ab`。

- `glib/glib.h` 聚合约 80 个现代公共子头文件。
- `glib/meson.build` 的基础库列表包含约 100 个实现源文件。
- `glib/tests/meson.build` 注册 127 个基础层 C 测试源，覆盖容器、Unicode、
  Variant、线程、进程和主循环等关键语义。
- `gobject/` 和 `gio/` 分别拥有独立头文件、实现和测试体系，证明它们不是
  本轮 `glib/` 基础层的必要组成部分。
- GLib 的正则实现直接使用 PCRE2；字符集转换依赖 iconv 或平台替代；
  国际化使用 gettext 或 fallback；线程、时钟、spawn 和 wakeup 有明确的
  Windows/POSIX 分支。

### 2.3 GLib 不能直接照搬的部分

- GLib 长期 ABI 兼容产生了废弃 API、兼容宏和历史行为。
- GLib 的 `GError` 通常以布尔返回值表达成功，和 clib 已确定的
  `0/-1 + errno` C 习惯不同。
- GLib 部分公共便利能力依赖 `typeof`、自动清理属性或编译器扩展，不符合
  clib 的 ISO C99 公共接口约束。
- GLib 的部分类型公开结构布局，clib 要求可演进对象使用不透明类型。
- GLib 以多个链接库交付；clib 当前明确只生成一套静态库和动态库。
- GLib 使用系统 locale、iconv、gettext 等能力时存在平台行为差异，clib
  需要在公共契约层收敛这些差异。

### 2.4 证据不足项

- 尚未把任何第三方源码导入 `src/3thrd/`，因此具体版本、裁剪后体积、
  编译时间、许可证文件和符号隐藏结果需要在对应里程碑单独验证。
- 当前环境未提供 Windows、macOS 和 Android 运行测试结果。
- Unicode、IANA 时区和字符集数据的固定版本尚未在计划阶段选定。
- PCRE2 之外是否需要引入第三方，要由对应功能的先行原型和依赖评估决定，
  不能在总体调研阶段推测性引入。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵初判 | L4：新增长期基础设施，影响公共 API/ABI、并发、内存、系统行为和发布 |
| 风险标签 | `memory,lifecycle,concurrency,public-contract,system,release,performance-critical` |
| 验证范围 | 每个里程碑定向与受影响套件；发布门禁执行全量和跨平台验证 |
| 记录级别 | 独立文档；编号 3 的 Research、Plan、Summary 使用同一需求编号 |
| 命令权限 | 调研为 C0；文档、代码和本地验证为 C1；提交按项目覆盖层自动授权；第三方下载与推送仍为 C2 |
| 高风险开发门禁 | 是：内存生命周期、并发、公共 ABI、进程、文件和事件循环 |
| 破坏性操作 | 当前无；后续删除、覆盖、历史改写和高风险系统操作仍需单独确认 |
| 用户已有修改 | 当前工作区干净 |
| 用户确认事项 | 2026-07-31 已确认本报告第 5 节中的六项总体决策 |

## 4. 候选方案

| 方案 | 核心思路 | 优点 | 风险/代价 | 结论 |
|------|----------|------|-----------|------|
| A：全部自研 | 正则、Unicode、字符集、国际化和平台层均从零实现 | 源码完全自主 | 周期最长；正则安全性、Unicode 正确性和跨平台一致性风险最高 | 不采用 |
| B：系统依赖优先 | 直接链接系统 PCRE2、iconv、gettext 等 | 初期开发较快 | 部署不自给自足；平台功能和行为不一致；静态消费复杂 | 不采用 |
| C：混合内置 | 公共契约和主要数据结构自研；成熟重型算法作为私有源码内置，后续逐步替换 | 自给自足、风险可控、便于统一行为 | 需要许可证、版本、安全更新、符号和体积治理 | 采用 |

## 5. 已确认的总体决策

用户于 2026-07-31 确认以下决策：

1. 第三方库采用混合内置策略，放在 `src/3thrd/`；后续逐步替换。体积过大、
   依赖过多或不适合内置的候选必须在导入前单独报告。
2. 使用完全独立的 clib API，不兼容 GLib API/ABI。
3. 继续只生成一个静态库和一个动态库。
4. 公共模块依赖为 core → platform → loop，另设不公开的内部平台适配层。
5. 使用双层错误模型：`0/-1 + errno + 可选 CError**`。
6. 按 15 个里程碑持续实现，每阶段验证并提交。

## 6. 架构设计

### 6.1 物理产物与逻辑模块

三大模块是源码和依赖边界，不是三个调用者必须分别链接的库：

```text
clib_static / clib_shared
├── clib-core
├── clib-platform
└── clib-loop
```

- `<clib/clib.h>` 聚合当前版本全部稳定公共头文件。
- 调用者可以按模块包含 `<clib/array.h>`、`<clib/thread.h>` 等头文件。
- 公共源码位于 `src/core/`、`src/platform/`、`src/loop/`。
- 第三方源码位于 `src/3thrd/<name>/`，不得把第三方头文件安装给调用者。
- 内部平台适配头和实现位于 `src/internal/portability/`，不安装、不导出。

### 6.2 依赖拓扑

```text
src/internal/portability
    ├── 原子、TLS、线程标识和一次初始化原语
    ├── 时钟、错误码转换、poll 和跨线程唤醒原语
    └── Windows/POSIX 的最小编译期适配
             │
             ▼
         clib-core
             │
             ▼
       clib-platform
             │
             ▼
         clib-loop
```

内部 portability 层不是第四个公共模块。它只解决 core 的共享引用、全局
初始化和内部同步需求，避免形成 `core → platform → core` 循环依赖。

### 6.3 公共 API 与 ABI

- 函数统一使用 `c_` 前缀，类型使用大写开头驼峰格式。
- 公共可演进对象使用不透明类型。
- C++ 编译器可直接包含纯 C 头文件，通过 `C_BEGIN_EXTERN_C` 保持 C ABI。
- 不导出公共可写全局变量、第三方符号、平台句柄或内部布局。
- 动态库只导出使用 `C_API` 声明的稳定 `c_` 函数。
- 公共 API 的格式、命名、Doxygen 和所有权说明遵守
  `.dj-agent/guide/30-code.md`。

### 6.4 返回值与错误

```c
int   c_operation (...);   /* 成功 0，失败 -1 */
bool  c_predicate (...);   /* 只表达真假 */
Type* c_type_new (...);    /* 成功返回对象，失败 NULL */
```

重型可失败 API 使用可选错误输出：

```c
typedef struct _CError CError;

C_API int c_key_file_load (..., CError** error);
```

- 返回值始终是成功或失败的主要信号。
- `errno` 提供 `ENOMEM`、`EINVAL`、`ERANGE`、`EOVERFLOW`、`EILSEQ`、
  `ENOENT` 等通用类别。
- `CError` 提供错误域、稳定错误码、UTF-8 消息、可选源位置和原因链。
- 调用前 `*error` 必须为 `NULL`；成功后保持 `NULL`。
- 调用者可传 `NULL` 忽略详细错误。
- 内存不足时不能依赖错误对象分配成功，`errno == ENOMEM` 必须可靠。
- 修改操作失败时保持对象、输出参数和所有权不变。

### 6.5 所有权与线程

- 单一所有者使用 `new/free`，共享不可变对象使用 `ref/unref`。
- `take` 和 `steal` 只在操作成功时转移所有权。
- 普通可变容器实例默认不自动加锁。
- clib 内部全局状态必须线程安全。
- 不可变共享对象的引用操作保证跨线程安全。
- `CAsyncQueue`、`CThreadPool`、`CMainContext`、`CMainLoop` 和已挂接的
  `CSource` 明确支持跨线程操作。
- 每个回调 API 必须说明执行线程、可重入性、取消语义和销毁回调时机。

## 7. 完整功能矩阵

### 7.1 clib-core

| 功能组 | GLib 对照 | clib 目标 |
|--------|-----------|-----------|
| 基础类型与宏 | `gtypes`、`gmacros`、checked math | 精确类型、布尔、范围、断言、溢出检查、回调类型 |
| 内存 | `gmem`、`gslice` | libc 兼容分配、数组分配、复制、清零；不复制历史 slice 分配器 |
| 错误 | `gerror`、`gquark` | `CError`、错误域、传播、包装、匹配和清理 |
| 引用数据 | `gbytes`、`grefstring`、`grcbox`、`grefcount` | 不可变字节、引用字符串、普通和原子引用块 |
| 字符串 | `gstring`、`gstrfuncs`、`gprintf`、`gstringchunk` | 视图、动态字符串、字符串数组、池、格式化、ASCII 数值转换 |
| 线性容器 | `garray`、`glist`、`gslist`、`gqueue` | 动态数组、指针数组、字节数组、链表和队列 |
| 关联容器 | `ghash`、`gtree`、`gsequence`、`gnode` | 哈希表、平衡树、有序序列和节点树 |
| 回调数据 | `gdataset`、`ghook` | 数据关联、回调链、析构和所有权 |
| 算法 | `gqsort`、`gbsearcharray`、`gprimes` | 排序、搜索、素数容量工具 |
| 编码摘要 | `gbase64`、`gchecksum`、`ghmac`、`guuid` | Base64、摘要、HMAC 和 UUID |
| 普通随机 | `grand` | 可复现伪随机生成器；安全随机后端来自 platform |
| Unicode | `gunicode`、`gutf8`、`gunibreak` | UTF 编解码、验证、属性、大小写、正规化、分词 |
| 字符集 | `gcharset`、`gconvert` | 内置基础编码和映射表，统一转换错误语义 |
| 模式匹配 | `gpattern`、`gregex` | 简单模式和完整正则 |
| URI/主机名 | `guri`、`ghostutils` | 解析、构造、转义、规范化、Punycode/IDN |
| Variant | `gvariant*` | 类型、值、Builder、Iterator、文本与二进制格式 |
| 文本解析 | `gmarkup`、`gscanner`、`gshell` | 轻量 Markup、词法扫描和 shell 参数处理 |
| 配置 | `gkeyfile`、`gbookmarkfile` | INI 风格配置和书签格式 |
| 参数解析 | `goption` | context、group、类型转换、帮助文本 |
| 国际化 | `ggettext`、`gi18n` | `.mo`、domain、context、plural、locale fallback |
| 日志 | `gmessages`、`gbacktrace` | 结构化日志、处理器、fatal 策略和可选回溯 |
| 低层工具 | `galloca`、`gtrashstack` | C99 可实现的便利能力；非标准栈分配不进入稳定公共 ABI |

### 7.2 clib-platform

| 功能组 | GLib 对照 | clib 目标 |
|--------|-----------|-----------|
| 原子与 bit lock | `gatomic`、`gbitlock` | 整数/指针原子操作、引用计数和 bit lock |
| 线程同步 | `gthread` | 线程、Mutex、递归 Mutex、RWLock、Condition、TLS、once |
| 并发集合 | `gasyncqueue`、`gthreadpool` | 线程安全队列和线程池 |
| 日期时间 | `gdate`、`gtimer`、`gtimezone`、`gdatetime` | 日期、单调计时、时区和日期时间 |
| 环境与应用信息 | `genviron`、`gutils` | 环境、程序名、应用名、用户目录、主机名 |
| 路径与文件 | `gpathbuf`、`gfileutils`、`gstdio` | 路径、临时文件、状态、读写和安全替换 |
| 目录与映射 | `gdir`、`gmappedfile` | 目录遍历和映射文件 |
| Channel | `giochannel` | 文件描述符/句柄的基础同步 channel，不扩展为 GIO 对象层 |
| 进程 | `gspawn` | 参数、环境、管道、等待、终止和退出状态 |
| 平台扩展 | `glib-unix`、`gwin32` | 收敛到通用 API；确有必要时提供显式平台头 |

### 7.3 clib-loop

| 功能组 | GLib 对照 | clib 目标 |
|--------|-----------|-----------|
| 主循环对象 | `GMainContext`、`GMainLoop`、`GSource` | 不透明 Context、Loop、Source 三层模型 |
| 派发生命周期 | prepare/query/check/dispatch | 支持单步和外部事件循环集成 |
| 内置事件源 | idle、timeout、child、signal | 空闲、一次/周期定时器、子进程、Unix 信号 |
| I/O 事件 | `GPollFD`、Channel watch | FD、Socket、Windows HANDLE 的统一监视 |
| 跨线程调用 | context invoke、wakeup | 同步 invoke、异步 post 和可靠唤醒 |
| 调度 | priority、recursive dispatch | 优先级、公平性、递归控制、取消和销毁时机 |
| 后端 | poll/wakeup | Linux/Android epoll、macOS kqueue、Windows 分层后端及 poll 回退 |

### 7.4 测试辅助

GLib 的 `gtestutils` 功能不进入运行时核心 API。后续作为同一源码树中的可选
`clib-test` 开发组件提供断言、测试注册、临时目录、子进程测试和随机种子
复现能力；正式库的使用者不需要链接该组件。

## 8. 第三方内置策略

### 8.1 目录和隔离

- 所有第三方源码放在 `src/3thrd/<name>/`。
- 第三方源码使用独立 CMake 源码清单，不使用递归 glob。
- 第三方编译警告、宏和包含目录不得传播给 clib 调用者。
- 第三方公共符号必须隐藏或重命名，动态库不得导出。
- 安装过程不得安装第三方头文件、工具、pkg-config 或 CMake package。
- 每个第三方目录必须记录上游名称、版本、来源、许可证、裁剪内容、修改、
  安全更新方法和替换状态。
- 第三方修改优先使用独立补丁或极小适配层，避免无法跟踪上游差异。

### 8.2 首批候选

| 候选 | 用途 | 初步结论 | 导入前门禁 |
|------|------|----------|------------|
| PCRE2 8-bit | 完整正则表达式 | 推荐私有内置并裁剪为 UTF-8 所需能力 | 核对许可证、源码体积、JIT 平台支持、符号隐藏、sanitizer 和 fuzz |
| Unicode 数据 | 字符属性、大小写、正规化、分词 | 固定 Unicode 版本并生成只读表，不作为运行时依赖 | 记录数据许可证、生成器版本、可复现性和表体积 |
| IANA tzdata | 跨平台时区规则 | 固定版本生成紧凑数据；允许系统区数据作为可选更新源 | 记录许可证、版本、更新策略和 Android/Windows 映射 |
| 字符集映射数据 | 非 UTF 编码转换 | 优先生成静态映射表，系统 iconv 只作可选扩展 | 明确首批编码集合、数据来源、表体积和非法序列语义 |

### 8.3 必须先报告而不能直接内置的候选

以下类型默认视为“体积过大或依赖过多”，不得直接导入：

- ICU：功能全面但源码、数据和构建体系过大。
- GNU gettext 完整工具链：包含运行库之外的工具和构建依赖。
- GNU libiconv 完整实现：编码面广，需先比较裁剪体积与自有映射表方案。
- libunistring 或同类完整 Unicode 库：与计划内 Unicode 数据和算法高度重叠。
- 带额外运行时、代码生成器或递归依赖树的正则、时区、配置解析库。

报告至少包含：

1. 引入原因和无法由已有能力解决的功能缺口。
2. 上游版本、许可证和维护状态。
3. 源码与最终二进制体积。
4. 直接和传递依赖。
5. 支持平台、编译器和 C 标准要求。
6. 符号、异常、线程、allocator 和全局状态风险。
7. 不引入该依赖的替代方案。
8. 后续替换成本和边界。

## 9. 实施里程碑

1. 基础契约：精确类型、checked math、回调、错误域、`CError`、内部
   portability 接口。
2. 内存与引用数据：扩展内存工具、`CBytes`、引用字符串、普通/原子引用块。
3. 字符串基础：字符串视图、动态字符串、字符串数组、格式化和 ASCII
   数值转换。
4. 线性容器：数组、指针数组、字节数组、单/双链表和队列。
5. 高级容器：哈希表、平衡树、序列、节点树、关联数据和 Hook。
6. 基础算法：随机数、Base64、校验和、HMAC、UUID、排序和搜索。
7. Unicode 与字符集：UTF 编解码、属性、大小写、正规化、分词和转换。
8. 正则与 URI：简单模式、完整正则、URI、主机名和 IDN。
9. 文本与配置：Markup、Scanner、Shell、Key File、Bookmark 和参数解析。
10. 国际化与日志：locale、`.mo`、plural、domain、结构化日志和断言策略。
11. Variant：类型描述、值、Builder、Iterator、文本格式和二进制格式。
12. 线程平台层：原子、锁、线程、TLS、once、异步队列和线程池。
13. 系统平台层：时间、时区、环境、路径、目录、文件、映射文件和 Channel。
14. 进程平台层：跨平台 spawn、管道、等待、退出状态和终止。
15. 事件循环：Context、Loop、Source、Timer、Idle、I/O、Signal、Child、
    跨线程唤醒和任务调度。

计划阶段可以根据实际依赖拆分里程碑内部任务，但不得缩减功能矩阵。需要改变
里程碑顺序时，必须说明依赖理由并保持最终范围完整。

## 10. 每个里程碑的固定闭环

1. 写出本里程碑的公共 API、所有权、错误、线程和 ABI 契约。
2. 先增加会失败的行为测试，再写最小实现。
3. 完成正常、边界、分配失败、溢出和销毁路径。
4. 运行定向测试、受影响测试和适用 sanitizer。
5. 对解析器和二进制输入增加随机化测试或 fuzz harness。
6. 更新模块文档、公共总入口、示例和安装头清单。
7. 检查静态/动态行为一致、C99/C++ 消费和动态库导出符号。
8. 审阅实际 diff，确认未扩大最小修改边界。
9. 验证通过后提交独立、可回滚的阶段提交。

“声明了头文件”或“能够编译”不能证明里程碑完成。必须有行为、错误路径、
内存生命周期和 ABI 证据。

## 11. 总体验收标准

### 11.1 功能

- 第 7 节每个现代功能组都有稳定的独立 clib API 和实现。
- 第 9 节 15 个里程碑全部完成，没有以延期项替代已确认范围。
- 废弃 GLib API 和 GObject/GIO 范围没有混入基础层。

### 11.2 平台

- Linux、Windows、macOS 完成全量构建和运行测试。
- Android 完成 NDK 构建，并在设备或模拟器运行适用测试。
- iOS、Web 和裸机不作为本轮完成条件。

### 11.3 质量

- 静态库、动态库、build-tree 和 install-tree 消费全部通过。
- 每个公共头分别通过 C99 编译，聚合头通过 C99 和 C++ 消费。
- ASan、UBSan、LSan 覆盖适用测试；并发模块增加 TSan 或平台等价验证。
- Unicode、正则、URI、Markup、Key File 和 Variant 有 fuzz harness。
- 导出符号只包含稳定 `C_API c_*` 函数。
- 每个公共函数有 Doxygen 所有权、线程、错误和释放说明。
- 第三方许可证、版本、修改、符号和更新记录完整。

### 11.4 发布与止损

- 任一正式支持平台构建失败、内存检查失败、导出符号泄漏、安装消费失败或
  第三方许可证缺失时不得发布。
- 每个里程碑保持独立提交，可回退到上一完整里程碑。
- `0.x` 阶段允许实验 API 调整，但进入 stable 后同一主版本保持 ABI 和
  源码向后兼容。

## 12. 风险审视

| 风险 | 证据与结论 | 应对 |
|------|------------|------|
| 范围失控 | GLib 基础层约百个实现文件和 127 个测试，不能一次性交付 | 15 个里程碑，每个独立验收和提交 |
| 循环依赖 | core 的共享引用和全局状态需要原子与初始化原语 | 使用不公开的 portability substrate |
| 第三方膨胀 | ICU/gettext/libiconv 等完整实现可能显著扩大源码和依赖 | 导入前强制体积、依赖和替代方案报告 |
| ABI 演进 | 容器、线程和事件循环若暴露布局会阻止内部演进 | 不透明公共类型，不暴露平台句柄 |
| 错误不一致 | 只用 errno 无法描述解析位置和错误域 | `0/-1 + errno + 可选 CError**` |
| 内存与所有权 | 容器、Variant、事件源存在复杂失败和销毁路径 | 强失败保证、故障注入、sanitizer、fuzz |
| 并发与重入 | Source 销毁、跨线程唤醒、线程池容易竞态或死锁 | 明确锁顺序、回调线程、取消和销毁契约；TSan |
| 平台语义差异 | spawn、locale、时区、文件和 poll 在各平台不同 | 公共契约先行、分平台实现、正式平台 CI |
| 性能退化 | Variant、Unicode、正则和事件循环属于高频或重计算路径 | 建立基准、限制无界分配、记录复杂度和输入上限 |

当前调研文档不执行部署、不改变发布产物，也不引入运行时副作用。尚未覆盖的
主要风险是非 Linux 平台的实际运行证据和第三方导入后的具体体积；这些必须
由对应计划任务和平台验证补齐。

## 13. 推荐结论

- 采用第 4 节方案 C。
- 以第 6 节架构、第 7 节功能矩阵和第 9 节里程碑作为 Plan 的强制输入。
- 第一个实施计划只展开里程碑 1；总体 Plan 同时记录后续 14 个里程碑的
  输入、产物、依赖和验收门禁，避免单份计划膨胀为无法审阅的逐函数清单。
- 每完成一个里程碑，再为下一个里程碑写可执行的细化计划。
- PCRE2 等第三方只能在对应里程碑进行依赖评估后进入 `src/3thrd/`。
- ICU、完整 gettext、完整 libiconv、libunistring 或其他大型依赖必须先向
  用户报告，不得由实施者自行决定导入。

## 14. 参考资料

- `/data/source/glib/glib/glib.h`：GLib 基础层聚合公共头。
- `/data/source/glib/glib/meson.build`：基础库源码、平台分支和依赖。
- `/data/source/glib/glib/tests/meson.build`：基础层测试矩阵。
- `/data/source/glib/docs/reference/glib/`：错误、线程、主循环、Unicode、
  Variant、数据结构等行为文档。
- `docs/dev/modules/core.md`：clib 已确认的 C99、ABI、错误、所有权、内存和
  构建契约。
- `docs/overview-product-dev.md`：clib 模块边界、目标平台和发布验证事实。
