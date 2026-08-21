# clib 开发概览

> 文档元数据
> - 文档版本：v1.7.0
> - 最后更新：2026-08-02
> - 更新来源：docs/dev/modules/core.md
> - 关联产品文档：不适用（当前尚未建立产品概览）

## 1. 技术栈

| 类别 | 技术/版本 | 用途 | 备注 |
|------|-----------|------|------|
| 语言 | ISO C99 | 全部库实现与公共 C ABI | 不使用 C++ 实现或 C11 语言特性 |
| 构建系统 | CMake 3.20+、CTest | 同时生成静态库和动态库，提供安装、测试和开发检查 | 面向顶层开发和 `add_subdirectory()` 两种使用方式 |
| 首批平台 | Windows、Linux、macOS、Android | 首个实现里程碑 | 桌面平台执行构建和运行测试；Android 先执行 NDK 交叉编译 |
| 后续平台 | iOS、Web、裸机 | 后续端口 | 当前里程碑不设计适配，后续按工具链和能力单独声明 |
| 运行时依赖 | 平台 C Runtime | 分配、错误码及基础系统能力 | 核心库不依赖 GLib 或其他第三方运行时 |

## 2. 架构边界

clib 对标 GLib 的基础库定位，但不兼容 GLib 的 API 或 ABI。库按以下层次
组织：

| 模块 | 职责 | 依赖边界 |
|------|------|----------|
| `clib-core` | 类型、分配器、字符串、字节、容器、错误、日志 | 最底层；只依赖 C Runtime 和必要的平台适配 |
| `clib-platform` | 时间、线程、同步、动态库、进程、环境 | 依赖 core 和系统 API |
| `clib-loop` | 事件循环、定时器、事件源、任务调度 | 依赖 core、platform |
| `clib-io` | 文件、流、Socket、异步 I/O | 依赖 core、platform、loop |
| `clib-object` | 引用计数、接口、属性、信号、弱引用 | 依赖 core；按需使用 platform 同步能力 |
| `clib-graphics` | 后期窗口、输入和图形 API | 位于上层，不让图形类型进入基础模块 ABI |

- 数据流：调用方只通过公共 C 头文件和不透明对象访问库；内部布局不进入
  公共 ABI。
- 控制流：平台差异收敛在平台适配层，功能可用性在构建期确定。
- 外部依赖：核心实现优先依赖标准 C 和目标系统能力；线程能力通过 CMake
  `Threads::Threads` 传递 POSIX/Windows 平台线程依赖；开发期分析工具不得
  成为使用者的构建依赖。
- 裸机边界：端口可只启用无堆组件；需要动态分配的组件在构建期关闭。

## 3. 关键接口

| 接口/协议/ABI | 调用方 | 提供方 | 兼容约束 | 说明 |
|---------------|--------|--------|----------|------|
| 公共 C ABI | C99、C++11+ 调用方 | 全部 clib 模块 | 导出函数统一为 `c_` 前缀；不暴露内部布局 | C++ 只直接包含 C 头文件，不提供独立 C++ API |
| `<clib/clib.h>` | 全部调用方 | core | 聚合当前版本全部稳定公共头文件 | 同时保留按模块包含方式 |
| `<clib/macro.h>` | 所有公共模块头 | core | 提供声明、语句、十六进制字符、数组长度、ASCII 判断/转换、循环退出和函数返回宏 | 隐藏编译器和动态库声明差异，并提供 C99/C++ 可消费的基础辅助宏；控制流宏只适用于其约束的最近函数或控制结构 |
| `<clib/memory.h>` | 全部模块及调用方 | core | 与当前 C Runtime 的 `malloc` 家族兼容 | 允许系统函数与 `c_` 包装交叉释放 |
| `<clib/version.h>` | 全部模块及调用方 | core | 由 CMake 三个版本分量直接生成，编译期宏与运行时函数使用同一版本 | 不使用模板文件，不导出版本全局变量 |
| `<clib/source.h>` | Context/Loop 事件调用方 | core | Source 后续投递优先级数值越小越先执行，已入队任务不重排 | `c_source_set_priority()` 不改变 Source 生命周期和句柄所有权 |
| `<clib/thread-pool.h>` | 并发任务调用方 | core | 线程池任务优先级数值越小越先执行，同优先级 FIFO | `c_thread_pool_push()` 保持默认优先级 0 |
| `<clib/process.h>` | 进程管理调用方 | core | `c_process_is_running()` 非阻塞查询运行状态，已观察退出码仍可 wait | 不改变管道、terminate 和 free 所有权边界 |
| `<clib/checked-math.h>` | 全部模块及调用方 | core | 溢出或无效输出返回 `-1`，失败时不修改输出 | 内部容量计算的统一入口 |
| `<clib/quark.h>` | 错误域及字符串 ID 调用方 | core | ID 仅在当前进程有效，字符串保留至进程结束 | 并发 intern 由内部原子适配保护 |
| `<clib/error.h>` | 可恢复失败的调用方 | core | `0/-1 + errno + 可选 CError**`，错误链为单一所有权 | API/ABI 独立于 GLib |
| `<clib/bytes.h>` | 不可变二进制数据调用方 | core | 原子 ref/unref、共享 slice、事务式数据转移 | copy/take/static/custom destroy 所有权明确 |
| `<clib/ref-count.h>` | 内部及自定义共享对象 | core | 普通/原子计数均为固定 4 字节 ABI | 不暴露 C11 原子类型 |
| `<clib/rc-box.h>` | 需要共享任意 payload 的调用方 | core | payload 前置头不进入 ABI，普通/原子 API 不混用 | 最后引用执行一次析构 |
| `<clib/ref-string.h>` | 共享或 intern 字节字符串调用方 | core | 不透明对象，完整字节长度允许内嵌 NUL | 活跃期 intern，空表释放 |
| CMake package | 外部 CMake 工程 | 构建系统 | 同时安装 `clib::static` 和 `clib::shared` | 不提供含义模糊的默认链接目标 |

公共接口的详细命名、错误、内存和所有权契约见
[core 模块文档](dev/modules/core.md)。

## 4. 数据与配置

- 核心数据结构：可演进对象默认使用 `typedef struct _CArray CArray;` 形式的
  不透明类型。
- 配置文件/参数：当前无运行时配置文件；共享库导出和开发工具通过 CMake
  确定。首个里程碑始终同时构建静态库与动态库；主、次、小三个 CMake
  变量是版本信息的唯一事实源。
- 持久化数据：不适用，基础库本身不持久化业务数据。
- 迁移/兼容规则：公共 ABI 不包含对象布局、平台句柄、内部容量或内部原子
  类型；新增能力优先增加函数，不改变已发布对象布局。
- 敏感信息处理：当前无凭据或密钥配置；日志模块后续不得默认输出调用方的
  敏感缓冲区。

## 5. 高风险区域

| 风险区域 | 关注点 | 验证方式 | 关联文档 |
|----------|--------|----------|----------|
| 内存/生命周期 | 交叉释放、所有权转移、析构次数、失败原子性 | CTest、ASan/LSan、Valgrind、失败注入 | [core 模块文档](dev/modules/core.md) |
| 并发/锁 | Quark intern、后续共享引用计数与同一可变对象并发访问 | 线程压力测试与 TSan | [core 模块文档](dev/modules/core.md) |
| ABI/API | C99/C++ 头文件兼容、符号可见性、静态/动态库边界 | 头文件消费测试、安装消费测试、导出符号检查 | [core 模块文档](dev/modules/core.md) |
| 平台能力 | CRT 一致性、系统错误码、无堆与无线程配置 | 平台 CI 和端口 capability 测试 | [core 模块文档](dev/modules/core.md) |
| 构建发布 | 检查选项污染调用方、静态/动态产物不一致 | 独立消费工程和 package 验证 | [core 模块文档](dev/modules/core.md) |

## 6. 构建与验证

首个 core foundation CMake 工程已经落地：

- `cmake --preset dev` 同时构建 `clib_static`、`clib_shared` 和示例；
  `ctest --preset dev` 执行版本、内存、头文件、C++ ABI、导出符号和安装
  消费验证。
- `cmake --preset asan` 在 GCC/Clang 系列工具链启用 ASan、UBSan 和
  LSan；插桩库向安装消费者传播所需的链接选项。
- `analyze` 聚合 clang-tidy 与 cppcheck，`format-check` 执行只读
  clang-format 检查，`memcheck` 在检测到 Valgrind 时运行带 `memory`
  标签的测试。
- `src/internal/portability/` 封装编译器和平台原子操作，不进入安装头或
  动态库导出；后续 platform/loop 只能通过这一私有边界扩展适配。
- 缺少可选工具不会阻塞普通配置和构建；显式运行对应目标时返回清晰错误。
- 仓库保留 `.github/workflows/ci.yml` 的跨平台验证入口；Linux CI 使用
  `ubuntu-latest` 宿主和 `ubuntu:18.04` job container 编译，格式检查独立在
  `ubuntu-latest` 执行并显式使用 Python 包安装的新版 `clang-format`；format job
  当前保留日志但不阻塞跨平台构建；Android CI 通过 `sdkmanager` 安装固定 NDK
  `27.2.12479018` 并设置 `ANDROID_NDK_HOME`；非 Ubuntu 18.04 容器 job 使用
  `actions/checkout@v6`；本阶段只执行 Linux 本地验证，不据此声明 Windows、macOS
  或 Android 已验证；工作流使用仓库内的 PCRE2 源码。
- 仓库提供 `packaging/gentoo/` 本地 Portage overlay 和 `Makefile emerge` 入口；
  ebuild 使用 `EAPI=8` 与 `cmake.eclass`，关闭测试、示例和 warnings-as-errors，
  复用 CMake install/export 安装到 Gentoo 环境。`make emerge` 只生成 distfile
  并刷新 Manifest，不执行系统级安装。

当前 Linux x86_64 主机上，dev 与 ASan/UBSan/LSan CTest 各 45/45 通过；当前
扩展验证的全量 CTest 为 265/265。
共享引用与内部原子 TSan 测试 11/11 通过，cppcheck、clang-tidy、clang-format
和 Valgrind MemCheck 通过。Windows、macOS 和 Android NDK 当前未执行，不能据此
声明这些平台验证已经完成；复现命令见 [README](../README.md)。

## 7. 发布与回滚

- 产物：Linux、macOS 和 Android 生成同基础名的静态库与动态库；Windows
  生成 `clib.dll`、导入库 `clib.lib` 和静态库 `clib-static.lib`。
- 安装/部署方式：显式安装公共头文件到 `include/clib/`，其中总入口为
  `include/clib/clib.h`；CMake install/export 提供两个显式消费目标。
- 安装产物同时包含 `share/licenses/clib/LICENSE`、
  `share/licenses/clib/LICENCE.md` 和 `share/licenses/clib/NOTICE.md`，分别对应
  clib、静态链接的 PCRE2 和内置 Unicode IDNA 数据。
- 顶层 CMake 通过 CPack 生成 TGZ 分发包，内容复用同一 install/export
  清单，避免归档产物与安装产物分叉。
- Gentoo 安装：`packaging/gentoo` 可作为本地 overlay 使用，包名为
  `dev-libs/clib`；先用 `make emerge` 生成 distfile/Manifest，再由用户在
  Gentoo 环境中显式执行 `emerge dev-libs/clib`。
- 配置变更：构建期 capability 与共享库导出选项必须进入构建记录。
- 升级步骤：遵循公共 C ABI 兼容策略；破坏性变更必须在发布前显式评审。
- 回滚步骤：回退到上一兼容版本的库与头文件；不得混用不同版本的私有
  对象布局。
- 止损条件：内存检查、消费测试、导出符号检查或正式支持平台 CI 失败时
  不得发布。

## 8. 观测与排障

- 关键日志：内存基础函数不记录日志，不因 OOM 终止进程；日志模块后续
  单独定义。
- 指标/告警：不适用，当前没有运行时服务。
- 常见故障：不同 CRT 间交叉释放、忽略失败返回值、错误理解借用指针寿命、
  对同一可变对象进行无同步并发访问。
- 排障入口：先检查返回值，再仅在失败后读取 `errno`；内存问题使用
  sanitizer 或 Valgrind 复现。

## 9. 文档索引

- 需求与任务索引：[docs/dev/README.md](dev/README.md)
- 产品概览：当前尚未建立
- 按需片段模板：`.dj-agent/fragments/`
- 模块文档：
  - [core](dev/modules/core.md)：C99 代码规范、公共 ABI、内存、错误与所有权

## 10. 变更记录

| 日期 | 变更 | 影响 | 关联文档 |
|------|------|------|----------|
| 2026-07-31 | 完成首个 core foundation 工程 | 建立双产物、安装消费、示例、sanitizer、分析和格式验证入口 | [core 模块文档](dev/modules/core.md) |
| 2026-07-31 | 完成 M1 基础契约 | 建立 checked arithmetic、Quark、CError、私有原子适配和双层错误模型 | [core 模块文档](dev/modules/core.md) |
| 2026-07-31 | 完成 M2 内存与引用数据 | 建立安全数组内存、引用计数、引用块、不可变 Bytes 和活跃期引用字符串 | [core 模块文档](dev/modules/core.md) |
| 2026-07-31 | 确认首个构建切片 | 固化源码布局、双产物、符号可见性、版本 API、首批平台和验证范围 | [core 模块文档](dev/modules/core.md) |
| 2026-07-31 | 建立 clib 长期开发事实 | 固化模块边界、公共 ABI、平台和验证策略 | [core 模块文档](dev/modules/core.md) |
| 2026-08-02 | 增加 Source 调度优先级契约 | 让 M15 Source 后续投递复用 Context 优先级排序，不改变既有生命周期和依赖边界 | [M15 Source 调度优先级总结](dev/78-summary-m15-source-priority.md) |
| 2026-08-02 | 增加 ThreadPool 任务优先级契约 | 让 M12 线程池任务按优先级稳定排序，不改变 `CAsyncQueue` 公共 ABI 和线程生命周期 | [M12 ThreadPool 任务优先级总结](dev/79-summary-m12-thread-pool-priority.md) |
| 2026-08-02 | 增加 Process 运行状态查询契约 | 让 M14 调用方无需超时轮询即可查询进程状态，不改变管道和回收边界 | [M14 Process 运行状态查询总结](dev/80-summary-m14-process-running.md) |
| 2026-08-02 | 明确 M14 并发与管道同步契约 | 固化 terminate 与 wait/is_running 的允许组合、wait 与 is_running 的串行边界，以及管道读写/关闭私有同步，不改变公共 ABI | [M12–M14 并发契约调研](dev/83-research-m12-m14-contract-audit.md) |
| 2026-08-02 | 明确 M15 生命周期与 M13 同步 I/O 边界 | 固化 Source/Context 释放顺序、回调自销毁限制、优先级无公平性承诺，以及同步 Channel、文件和时区首切片范围 | [M15 与 M13 契约调研](dev/84-research-m15-m13-contract-audit.md) |
| 2026-08-02 | 细分 M12–M15 未决契约 | 区分禁止/不支持、内部行为未承诺、需要新 API 和暂不实现；闭合 M14 wait/free/管道和 M12 任务所有权/取消边界 | [M12–M15 未决契约闭合调研](dev/85-research-contract-closure-m12-m15.md) |
| 2026-08-02 | 增加 ThreadPool opt-in 任务失败传播 | 保留旧回调和 join ABI，新增结果回调构造与 join 后首个失败副本查询，区分任务失败和取消/投递失败 | [M12 ThreadPool 失败传播总结](dev/88-summary-m12-thread-pool-failure.md) |
| 2026-08-02 | 明确 CNode 深复制数据所有权 | 深复制回调结果由复制节点接管，并使用来源节点析构回调释放；NULL 来源且无析构回调时不得产生无法释放的数据 | [CNode 深复制所有权调研](dev/89-research-node-deep-copy-ownership.md) |
| 2026-08-02 | 建立 GLib core 能力对齐路线 | 对照 GLib 2.89.3 公开 core 头文件，列出必要差距并按基础原语、日期时间、编码、文件、Variant、事件循环和工具分阶段；GObject/GIO 单独规划 | [GLib core 差距调研](dev/91-research-glib-core-gap.md) |
| 2026-08-21 | 增加 Gentoo 本地 overlay 安装入口 | 通过 `Makefile emerge` 生成 distfile/Manifest，`packaging/gentoo/dev-libs/clib` ebuild 复用 CMake install/export 安装 | [workflow 模块文档](dev/modules/workflow.md) |
| 2026-08-02 | 开始 GLib core A.1 基础切片 | 增加零初始化单块分配和带 user-data 的比较/相等回调类型，不改变现有对象布局和错误模型 | [GLib core 对齐计划](dev/91-plan-glib-core-gap.md) |
| 2026-08-02 | 完成 GLib core A.2 基础切片 | 增加指针清理/窃取和通用 user-data 回调类型，保持 C99 所有权和错误边界 | [GLib core A.2 总结](dev/93-summary-glib-core-a2.md) |
| 2026-08-02 | 完成 GLib core B.1 基础同步切片 | 增加顺序一致的 32 位原子整数/指针、位运算和位锁；不暴露 C11 原子类型，不引入运行时依赖 | [GLib core B.1 总结](dev/94-summary-glib-core-b1.md) |
| 2026-08-02 | 完成 GLib core B.2 同步子切片 | 增加不泄露平台布局的 Mutex、Cond、递归 Mutex 和 RWLock，明确 init/clear、try-lock、超时和所有权边界 | [GLib core B.2 总结](dev/95-summary-glib-core-b2.md) |
| 2026-08-02 | 完成 GLib core C.1 计时器切片 | 增加基于单调时钟的可暂停累计计时器，不引入平台句柄或运行时第三方依赖 | [GLib core C.1 总结](dev/96-summary-glib-core-c1.md) |
| 2026-08-02 | 完成 GLib core C.2 日期首切片 | 增加独立公历日期值、闰年校验、比较、日期差和按天运算，不依赖平台时区 | [GLib core C.2 总结](dev/97-summary-glib-core-c2.md) |
| 2026-08-02 | 完成 GLib core C.3 DateTime 首切片 | 增加 Unix 微秒值、UTC/固定偏移构造、字段读取、比较和加法，不保存平台时区句柄 | [GLib core C.3 总结](dev/98-summary-glib-core-c3.md) |
| 2026-08-02 | 完成 GLib core C.4 TimeZone 首切片 | 增加 UTC、固定偏移和初始化时当前系统偏移值，不引入时区数据库或平台句柄 | [GLib core C.4 总结](dev/99-summary-glib-core-c4.md) |
| 2026-08-02 | 完成 GLib core F.1 PathBuf 首切片 | 增加可变路径追加/弹出和值读取，不直接访问文件系统 | [GLib core F.1 总结](dev/100-summary-glib-core-f1.md) |
| 2026-08-02 | 完成 GLib core F.2 目录迭代器首切片 | 增加跨平台持有型目录逐项枚举和显式关闭 | [GLib core F.2 总结](dev/101-summary-glib-core-f2.md) |
| 2026-08-02 | 完成 GLib core F.3 临时文件首切片 | 增加安全创建空临时文件并返回拥有型路径 | [GLib core F.3 总结](dev/102-summary-glib-core-f3.md) |
| 2026-08-02 | 完成 GLib core F.4 文件重命名首切片 | 增加跨平台重命名和目标替换语义 | [GLib core F.4 总结](dev/103-summary-glib-core-f4.md) |
| 2026-08-02 | 完成 GLib core F.5 目录迭代 rewind 首切片 | 增加持有型目录迭代器重置能力 | [GLib core F.5 总结](dev/104-summary-glib-core-f5.md) |
| 2026-08-02 | 完成 GLib core F.6 文件权限模式首切片 | 增加跨平台文件权限模式设置包装 | [GLib core F.6 总结](dev/105-summary-glib-core-f6.md) |
| 2026-08-02 | 完成 GLib core G.1 Variant 类型签名首切片 | 增加不可变 Variant 类型签名解析和比较 | [GLib core G.1 总结](dev/106-summary-glib-core-g1.md) |
| 2026-08-02 | 完成 GLib core G.2 Variant double 基本类型首切片 | 增加 double 值和 clib 自有 canonical round-trip | [GLib core G.2 总结](dev/107-summary-glib-core-g2.md) |
| 2026-08-02 | 完成 GLib core H.1 Wakeup 原语首切片 | 增加跨平台 signal/consume 和可等待句柄 | [GLib core H.1 总结](dev/108-summary-glib-core-h1.md) |
| 2026-08-02 | 完成 GLib core H.2 Poll 轮询首切片 | 增加平台轮询、读写/错误事件和毫秒超时 | [GLib core H.2 总结](dev/109-summary-glib-core-h2.md) |
| 2026-08-02 | 完成 GLib core H.3 Context Wakeup 集成首切片 | 增加 Context 可等待句柄和显式唤醒 | [GLib core H.3 总结](dev/110-summary-glib-core-h3.md) |
| 2026-08-02 | 完成 GLib core H.4 Custom Source 手动触发首切片 | 增加单 Context 手动 dispatch Source | [GLib core H.4 总结](dev/111-summary-glib-core-h4.md) |
| 2026-08-02 | 完成 GLib core H.5 Source Poll 事件首切片 | 增加一次性 Poll 事件 Source，保持句柄非拥有和单次投递 | [GLib core H.5 总结](dev/112-summary-glib-core-h5.md) |
| 2026-08-02 | 完成 GLib core I.1 Process 工作目录首切片 | 增加带工作目录的普通/管道进程启动入口 | [GLib core I.1 总结](dev/113-summary-glib-core-i1.md) |
| 2026-08-02 | 完成 GLib core I.2 Process PATH 搜索首切片 | 增加显式 PATH 搜索普通/管道进程启动入口 | [GLib core I.2 总结](dev/114-summary-glib-core-i2.md) |
| 2026-08-02 | 完成 GLib core J.1 编译型 Glob Pattern 首切片 | 增加可复用 Glob 模式对象和复制/比较语义 | [GLib core J.1 总结](dev/115-summary-glib-core-j1.md) |
| 2026-08-02 | 完成 GLib core J.2 URI 组件序列化首切片 | 增加 URI 组件重组和拥有型输出 | [GLib core J.2 总结](dev/116-summary-glib-core-j2.md) |
| 2026-08-02 | 完成 GLib core J.3 KeyFile 标量类型首切片 | 增加布尔和 int64 读取/写入 | [GLib core J.3 总结](dev/117-summary-glib-core-j3.md) |
| 2026-08-02 | 完成 GLib core J.4 KeyFile double/字符串列表首切片 | 增加 C locale double 和分号/反斜杠字符串列表读写 | [GLib core J.4 总结](dev/118-summary-glib-core-j4.md) |
| 2026-08-02 | 完成 GLib core K.1 显式日志 Router 首切片 | 增加 handler 注册/移除、domain/level 过滤、fatal mask 和同步分发 | [GLib core K.1 总结](dev/121-summary-glib-core-k-log.md) |
| 2026-08-02 | 完成 GLib core K.2 系统熵源首切片 | 增加独立系统安全熵源并保持 CRandom 可复现语义 | [GLib core K.2 总结](dev/124-summary-glib-core-k-random.md) |
| 2026-08-02 | 完成 GLib core K.3 Backtrace 原始栈帧首切片 | 增加可选原始地址采集，不引入符号化和进程控制流副作用 | [GLib core K.3 总结](dev/127-summary-glib-core-k-backtrace.md) |
| 2026-08-02 | 完成 GLib core K.4 Bookmark URI 查询首切片 | 增加条目数量和拥有型 URI 快照 | [GLib core K.4 总结](dev/130-summary-glib-core-k-bookmark.md) |
| 2026-08-02 | 完成 GLib core K.5 系统信息查询首切片 | 增加用户、HOME、临时目录和主机名拥有型查询 | [GLib core K.5 总结](dev/133-summary-glib-core-k-system-info.md) |
| 2026-08-02 | 完成 GLib core K.6 用户数据/配置/缓存目录首切片 | 增加 XDG 与 Windows 用户目录查询 | [GLib core K.6 总结](dev/136-summary-glib-core-k-user-dirs.md) |
| 2026-08-03 | 完成 GLib core K.7 用户 runtime/state 目录首切片 | 增加 XDG runtime/state 与 Windows 平台映射 | [GLib core K.7 总结](dev/139-summary-glib-core-k-runtime-state.md) |
| 2026-08-03 | 完成 GLib core K.8 系统数据/配置目录首切片 | 增加 XDG 与 PROGRAMDATA 目录列表查询 | [GLib core K.8 总结](dev/142-summary-glib-core-k-system-dirs.md) |
| 2026-08-03 | 完成 GLib core K.9 OS metadata 查询首切片 | 增加 os-release 键值查询和 POSIX 文件回退 | [GLib core K.9 总结](dev/145-summary-glib-core-k-os-info.md) |
| 2026-08-03 | 完成 GLib core K.10 XDG 特殊用户目录首切片 | 增加 user-dirs.dirs 八个固定目录查询和 `$HOME` 展开 | [GLib core K.10 总结](dev/148-summary-glib-core-k-special-dirs.md) |
| 2026-08-03 | 完成 GLib core K.11 程序名与应用名首切片 | 增加线程安全名称 getter/setter、复制/清除和应用名回退 | [GLib core K.11 总结](dev/151-summary-glib-core-k-program-names.md) |
| 2026-08-03 | 完成 GLib core K.12 真实用户名查询首切片 | 增加 passwd GECOS/账户名查询和 Windows USERNAME 映射 | [GLib core K.12 总结](dev/154-summary-glib-core-k-real-name.md) |
| 2026-08-03 | 完成 GLib core K.13 PATH 程序查找首切片 | 增加同步 PATH 查找、显式路径和普通/可执行文件检查 | [GLib core K.13 总结](dev/157-summary-glib-core-k-find-program.md) |
| 2026-08-03 | 完成 GLib core K.14 当前工作目录查询首切片 | 增加跨平台拥有型当前目录查询 | [GLib core K.14 总结](dev/160-summary-glib-core-k-current-dir.md) |
| 2026-08-03 | 完成 GLib core K.15 字符集查询首切片 | 增加 locale codeset 和控制台 code page 查询 | [GLib core K.15 总结](dev/163-summary-glib-core-k-charset.md) |
| 2026-08-03 | 完成 GLib core K.16 语言环境名称首切片 | 增加语言环境变量优先级和冒号列表查询 | [GLib core K.16 总结](dev/166-summary-glib-core-k-language-names.md) |
| 2026-08-03 | 完成 GLib core K.17 locale 变体首切片 | 增加 X/Open locale 组件降级组合和拥有型列表 | [GLib core K.17 总结](dev/169-summary-glib-core-k-locale-variants.md) |
| 2026-08-03 | 完成 GLib core K.18 位工具首切片 | 增加位扫描和存储宽度计算 | [GLib core K.18 总结](dev/172-summary-glib-core-k-bit.md) |
| 2026-08-03 | 完成 GLib core K.19 字节大小格式化首切片 | 增加十进制 SI 人类可读大小格式 | [GLib core K.19 总结](dev/175-summary-glib-core-k-format-size.md) |
| 2026-08-03 | 完成 GLib core K.20 完整大小格式化首切片 | 增加 IEC 和 bit 大小格式化 flags | [GLib core K.20 总结](dev/178-summary-glib-core-k-format-size-full.md) |
| 2026-08-03 | 完成 GLib core K.21 大小格式化输出 flags 首切片 | 增加 long、only value、only unit 输出 | [GLib core K.21 总结](dev/181-summary-glib-core-k-format-size-flags.md) |
| 2026-08-03 | 完成 GLib core K.22 旧式大小显示首切片 | 增加 1024 进制 KB 后缀兼容格式 | [GLib core K.22 总结](dev/184-summary-glib-core-k-format-display.md) |
| 2026-08-03 | 完成 GLib core K.23 字符集判定首切片 | 增加字符集副本和 UTF-8 判定组合 API | [GLib core K.23 总结](dev/187-summary-glib-core-k-charset-query.md) |
| 2026-08-03 | 完成 GLib core K.24 调试选项解析首切片 | 增加 CDebugKey 位掩码解析、all/help 和多分隔符 | [GLib core K.24 总结](dev/190-summary-glib-core-k-debug-parse.md) |
| 2026-08-03 | 完成 GLib core K.25 有界格式化首切片 | 增加 snprintf/vsnprintf 包装、截断和长度测量 | [GLib core K.25 总结](dev/193-summary-glib-core-k-bounded-format.md) |
| 2026-08-03 | 完成 GLib core K.26 指针清空首切片 | 增加无析构 c_nullify_pointer 和所有权边界 | [GLib core K.26 总结](dev/196-summary-glib-core-k-nullify.md) |
| 2026-08-03 | 完成 GLib core K.27 进程退出回调首切片 | 增加 CVoidFunc/c_atexit 和正常退出回调契约 | [GLib core K.27 总结](dev/197-summary-glib-core-k-atexit.md) |
| 2026-08-03 | 完成 GLib core E.1 字符串向量 Builder 首切片 | 增加 CStrvBuilder 增量构建、所有权转移和可复用导出 | [GLib core E.1 总结](dev/200-summary-glib-core-e-strv-builder.md) |
| 2026-08-03 | 完成 GLib core D.1 编码转换与 Unicode 首切片收口 | 纳入既有 UTF-8、Unicode 17.0.0 属性/正规化和固定字符集转换能力，不扩展公共 ABI | [GLib core D.1 总结](dev/220-summary-glib-core-d-encoding-unicode.md) |
| 2026-08-03 | 完成 GLib core E.2 可变字符串首切片 | 增加 CString/字符串块能力，冻结任意字节、内嵌 NUL、失败原子性和所有权边界 | [GLib core E.2 总结](dev/201-summary-glib-core-e-string.md) |
| 2026-08-03 | 完成 GLib core E.3 字符串块首切片 | 增加 CStringChunk 固定块追加和稳定借用指针，不承诺删除、去重或 UTF-8 校验 | [GLib core E.3 总结](dev/202-summary-glib-core-e-string-chunk.md) |
| 2026-08-03 | 完成 GLib core E.1–E.3 API 契约复核 | 复核字符串所有权、UTF-8、线程边界和 ABI；未发现当前范围缺口 | [GLib core E.1–E.3 复核](dev/203-review-glib-core-e-strings.md) |
| 2026-08-03 | 完成 GLib core F.7 PathBuf 规范化首切片 | 增加纯字符串路径规范化，明确根路径、`..`、分隔符和失败原子性 | [GLib core F.7 总结](dev/214-summary-glib-core-f-path-normalize.md) |
| 2026-08-03 | 完成 GLib core F.8 路径分量首切片 | 增加 basename/dirname 拥有型查询，不访问文件系统或解析链接 | [GLib core F.8 总结](dev/215-summary-glib-core-f-path-components.md) |
| 2026-08-03 | 完成 GLib core F.11 临时目录首切片 | 增加 POSIX/Windows 唯一临时目录创建，冻结权限、所有权和显式清理边界 | [GLib core F.11 总结](dev/218-summary-glib-core-f-temp-directory.md) |
| 2026-08-03 | 延期 GLib core F.9/F.10/F.12 文件系统高风险能力 | 符号链接、文件类型查询和递归清理待统一安全与跨平台契约后再设计 | [GLib core F.12 计划](dev/219-plan-glib-core-f-temp-cleanup.md) |
| 2026-08-03 | 制定 GLib core 完整对齐下一阶段 | 按 GVariant、历史时区、可扩展 MainContext、文件系统安全、Process owning reaper、容器/KeyFile/Bookmark 顺序推进；不承诺 GLib ABI 或 GVariant 二进制兼容 | [完整对齐计划](dev/221-plan-glib-core-complete-alignment.md) |
