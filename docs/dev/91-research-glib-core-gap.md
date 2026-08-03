# GLib core 能力差距调研报告

> 文档元数据
> - 文件编号：91
> - 文档类型：research
> - 文件路径：docs/dev/91-research-glib-core-gap.md
> - 文档版本：v1.0.0
> - 最后更新：2026-08-02
> - 关联需求：列出 clib 与 `/data/source/glib/glib` 的未对齐且需要对齐能力，并形成计划

## 1. 范围与判断标准

本次比较以 `/data/source/glib/glib` 的公开头文件为基线，当前源码版本为
GLib `2.89.3-2-gde87424ab`。这里的“对齐”指功能和可复用语义对齐，不指
GLib 的函数名、ABI、对象布局或错误码完全兼容；clib 继续使用 C99、`c_`
前缀和不透明对象。

下方第 2 节保留初始调研时的差距快照；它不是当前进度的唯一事实源。当前状态以
本节的状态矩阵、`docs/dev/91-plan-glib-core-gap.md` 和 `docs/dev/modules/core.md`
为准。

纳入范围：

- GLib core 的公开数据结构、系统工具、Unicode、时间、线程、主循环、Variant、进程和 I/O 能力。
- 已有 clib 首切片但功能明显小于 GLib 的模块。
- 能形成稳定公共契约、且对基础库用户有直接价值的能力。

不纳入本轮“GLib core 对齐”：

- `GObject` 类型系统、属性、信号和对象绑定；它应作为独立的 clib-object 里程碑。
- GIO 的文件对象、异步 I/O、网络、Socket、流和应用框架；它应作为独立的 clib-io/高层模块。
- GLib 私有头、测试框架、Valgrind 辅助头、废弃兼容别名和编译器私有扩展。
- 仅为 API 名称兼容而引入的宏或 ABI，不改变 clib 当前 C99/无运行时第三方依赖边界。

## 1.1 当前状态校正（2026-08-03）

初始调研完成后，A、B、C、D、E、F、G、H、I、J、K 已陆续交付多个首切片；因此初始表中
“缺少同步原语、日期时间、PathBuf、目录迭代、Wakeup、Poll、Variant 类型签名”等描述
已经过时。当前应按以下状态理解“对齐”：

| 能力簇 | 当前状态 | 已覆盖 | 仍未对齐或明确排除 |
|---|---|---|---|
| A/B 基础与同步 | 首切片已完成 | 内存辅助、原子、位锁、Mutex、Cond、RWLock、RecMutex、Once、TLS、Thread、AsyncQueue、ThreadPool | TLS 析构回调、GLib 完整线程池/队列高级模型 |
| C/D 日期、时间、编码、Unicode | 基础首切片已完成 | CDate、UTC/固定偏移 DateTime、固定偏移 TimeZone、UTF-8、Unicode 17.0.0 属性/正规化/边界、固定编码转换 | 历史时区/DST、IANA 时区对象、locale/流式编码转换、平台代码页自动识别 |
| E 字符串与容器 | 首切片已完成 | CString、CStringChunk、CStringArray、CStrvBuilder、Array、List、Queue、Hash、Tree、Sequence | GLib 完整容器辅助族、完整 strv/string-util/printf 兼容语义 |
| F 文件、目录、路径 | 基础首切片已完成 | PathBuf、规范化、basename/dirname、目录迭代、临时文件/目录、读写/原子写、重命名、权限 | 符号链接、文件类型、递归安全清理、完整 file-utils 高级语义 |
| G Variant | 部分对齐 | b/d/x/t/s、Tuple、Array、类型签名首切片、clib 自有序列化 | 完整基本类型、Maybe、Dictionary、Variant 包装、完整类型系统和 GLib 二进制兼容 |
| H 主循环与 I/O | 首切片已完成 | Wakeup、Poll、Context、MainLoop、Idle/Timer/Periodic/Signal/I/O/Child/Custom Source | prepare/query/check/dispatch、attach/detach、ready time、thread-default context、完整 IOChannel、异步 I/O |
| I Process | 基础首切片已完成 | spawn、环境、管道、wait/timeout/shared wait、terminate、工作目录、PATH 搜索 | child setup、owning reaper、异步 child watch、process group/Job Object、异步管道 |
| J 解析与格式 | 稳定子集已完成 | Glob、URI、Scanner、Shell、Option、Markup、KeyFile、Bookmark | 完整 GLib 边缘语义、KeyFile include/locale、Bookmark 应用/时间、Markup 暂停恢复 |
| K 工具与诊断 | 首切片已完成 | 日志 Router、系统熵源、原始 Backtrace、系统信息、用户目录、格式化、位工具、c_atexit | 全局日志/printf 族、Backtrace 符号化、完整 GRand、系统日志后端 |

## 1.2 下一阶段调研结论

按用户确认的优先级，下一阶段不再重复补齐已完成首切片，而是进入六个完整模型：

1. GVariant 完整类型系统；
2. DateTime/TimeZone 历史规则；
3. MainContext/Source 可扩展模型；
4. 文件类型/符号链接安全模型；
5. Process owning reaper/process group；
6. 容器和 KeyFile/Bookmark 补齐。

这些方向均会改变公共 API、对象生命周期或跨平台行为，必须分别完成 Research/Plan、独立测试和发布门禁；
不把“完全对齐”解释为 GLib 函数名、ABI、对象布局或 GVariant 二进制格式兼容。

## 2. 未对齐且需要对齐的能力清单

### 2.1 P0：基础契约和公共原语

| GLib 基线 | clib 现状 | 需要补齐 |
|---|---|---|
| `gtypes.h`、`gmacros.h` | 基础类型和宏已有，但集合不等价 | 补齐稳定基础类型、可移植声明、编译器属性和公共错误/返回值约定；不复制 GLib 名称 |
| `gmem.h`、`galloca.h` | 有 `CMemory`，但包装族较少 | 补齐 calloc/realloc/try-allocation、字符串分配和溢出安全辅助；明确 OOM 策略 |
| `gatomic.h`、`gbitlock.h` | 原子适配主要是内部实现，只有部分公开锁能力 | 提供独立的原子读写、交换、CAS、fetch 运算、位锁；明确内存序和对象生命周期边界 |
| `gthread.h` | 有 Thread、TLS、Once，但缺同步对象 | 补齐 Mutex、Recursive Mutex、RWLock、Condition、线程私有值和一次初始化的完整公共模型 |
| `gasyncqueue.h`、`gthreadpool.h` | 有 AsyncQueue/ThreadPool 首切片 | 补齐队列引用/等待组合、线程池最大线程/排序/空闲回调等稳定子集；保留现有失败回调 ABI |

### 2.2 P1：字符串、容器和基础工具扩展

| GLib 基线 | clib 现状 | 需要补齐 |
|---|---|---|
| `garray.h` | Array、ByteArray、PointerArray 已有 | 补齐零终止数组、清零扩展、排序、二分、批量插入/删除和元素移动语义 |
| `glist.h`、`gslist.h` | List、ForwardList 已有 | 补齐 concat、insert-before、排序、反转、查找、位置/索引和 full-free 辅助 |
| `gqueue.h` | Queue 已有 | 补齐双端插入/删除、复制、查找、排序、链表节点转移和队列长度边界 |
| `ghash.h`、`gtree.h`、`gsequence.h` | HashTable、Tree、Sequence 已有 | 补齐 replace/steal、批量遍历、树 lower/upper bound、序列迭代和排序/搜索辅助 |
| `gstring.h`、`gstringchunk.h` | String 有限实现，StringPool 可部分对应 | 补齐可变字符串追加/插入/截断/printf、字符串块分配和稳定的 take/free 语义 |
| `gstrvbuilder.h`、`gstrfuncs.h` | StringArray/StringUtil 有限实现 | 补齐 `strv` 构建、复制、连接、查找、排序、split/join、大小写/空白和 ASCII 数值转换族 |
| `gprintf.h` | 有 Format，但不等价 | 补齐 `vasprintf`、文件/字符串 printf 和格式容量查询；继续保持失败可观察 |
| `gpattern.h` | 有 Glob，但不是完整 Pattern API | 明确 glob 与 GLib pattern 的语法差异，补齐 pattern copy/equal/match 和字节/字符串边界 |

### 2.3 P1：Unicode、编码和日期时间

| GLib 基线 | clib 现状 | 需要补齐 |
|---|---|---|
| `gunicode.h`、`gunichar` API | Unicode 17 属性、规范化、分词和 UTF-8 边界已覆盖较多 | 补齐统一码点分类/判定、脚本转换、大小写/标题化、组合/分解、UTF-16/32 原语和完整字符宽度/镜像辅助 |
| `gconvert.h` | 有固定编码转换，但无 iconv/locale 模型 | 补齐编码名称、流式转换、fallback、locale/filename 转换和错误偏移；不得把系统 locale 隐式引入核心行为 |
| `gdate.h` | 无对应能力 | 实现可验证的日期值、Julian 日、周/月/年计算和格式化边界 |
| `gdatetime.h`、`gtimezone.h` | 只有当前 Unix 时间和当前偏移 | 实现引用计数 DateTime、UTC/local/指定时区构造、加减、比较、格式化/解析和历史偏移查询；先复用平台时区数据库 |
| `gtimer.h` | 有单调/实时时钟，无对象 Timer | 补齐可启动/停止/暂停/继续/重置的 Timer 对象和 elapsed/is-active 语义 |

### 2.4 P1：文件、目录、路径和进程

| GLib 基线 | clib 现状 | 需要补齐 |
|---|---|---|
| `gfileutils.h` | 有完整读写、原子写和大小查询 | 补齐 file test、临时文件/目录、符号链接、rename/chmod、读取链接、目录递归和安全失败清理 |
| `gdir.h` | 只有一次性目录列表 | 增加持有型目录迭代器、rewind、引用计数、错误和目录关闭契约 |
| `gpathbuf.h` | 只有 `path_is_absolute/path_join` | 增加可变 PathBuf、push/pop、basename/dirname、规范化和平台分隔符策略 |
| `gstdio.h`、`gutils.h` | 平台文件/环境能力有限 | 补齐可移植文件系统包装、用户/临时/应用目录、主机名、程序名、环境数组和平台信息查询 |
| `gspawn.h` | 有 Process spawn/wait/terminate/pipe | 补齐 argv/envp 组合、PATH 搜索、child setup、异步 child watch、pid 关闭和进程组边界 |

### 2.5 P1：主循环和 I/O 事件模型

| GLib 基线 | clib 现状 | 需要补齐 |
|---|---|---|
| `gmain.h` | Context/Loop/固定类型 Source、优先级和超时已有 | 补齐 custom Source、prepare/query/check/dispatch、poll FD、ready time、source attach/detach、thread-default context 和 invoke_full |
| `gpoll.h` | 无独立 poll 抽象 | 建立平台 poll descriptor、可读/可写/错误事件和超时精度契约 |
| `giochannel.h` | Channel 仅同步文件流 | 补齐 FD/句柄 Channel、缓冲、编码、行读取、非阻塞状态和关闭/错误传播 |
| `gwakeup.h` | Loop 有跨线程 quit，但无独立 wakeup API | 提供可移植 wakeup 原语，供 Context、Source 和未来异步 I/O 复用 |

### 2.6 P1：Variant、URI 和配置解析

| GLib 基线 | clib 现状 | 需要补齐 |
|---|---|---|
| `gvarianttype.h`、`gvariant.h` | 只有 7 种 Variant 类型和 Tuple/Array | 增加类型签名解析、基本类型全集、Maybe、Variant、数组/字典、固定类型检查、迭代器和格式化/序列化契约 |
| `guri.h` | 有 RFC 3986 编解码和 hostname 校验 | 增加 URI parse/build、scheme/user/password/host/port/path/query/fragment、相对 URI 和 query 参数处理 |
| `gkeyfile.h` | 有内存 Key File 子集 | 补齐 include、locale key、list value、typed value、注释/格式保持和完整错误位置 |
| `gmarkup.h` | 有 XML-like 回调解析子集 | 补齐解析上下文、暂停/恢复、错误位置、实体和回调生命周期契约 |
| `gscanner.h`、`gshell.h`、`goption.h` | 均有首切片 | 补齐 token 类型、源位置、shell 转义矩阵、option group/context/help 和错误格式 |

### 2.7 P2：日志、随机数、诊断和辅助能力

| GLib 基线 | clib 现状 | 需要补齐 |
|---|---|---|
| `gmessages.h` | 有结构化日志首切片 | 补齐 log domain、handler 生命周期、fatal mask、default handler、递归/线程契约和 printf 兼容族 |
| `gbacktrace.h` | 无对应能力 | 提供可选的错误现场查询/stack trace，不进入核心强依赖 |
| `grand.h` | 有可复现随机数 | 补齐算法对象、种子管理、系统熵源和线程隔离；明确不把可预测 PRNG 当安全随机数 |
| `gutils.h` | 环境/路径有限能力 | 补齐用户目录、特殊目录、应用名/程序名、OS 信息和缓存刷新接口 |
| `gbookmarkfile.h` | 有 XBEL 子集 | 补齐时间、组、应用、访问次数、URI/错误查询和完整序列化语义 |

## 3. 已有能力但不要求一比一兼容

以下项目已经有 clib 实现，后续只需补齐能力或测试，不需要复制 GLib API：

- Base64、Checksum、SHA/HMAC、UUID、随机数基础能力。
- Bytes、引用计数、RC Box、引用字符串、内存所有权。
- Hash/Tree/Sequence/Array/List/Queue 等容器首切片。
- Regex、IDNA、URI 编解码、Hostname、Glob。
- Scanner、Shell、Markup、Key File、Bookmark、Option。
- Context、MainLoop、Source、Process、ThreadPool 的 Linux 首切片。

## 4. 明确排除项

- `GObject`、GType、属性、信号、对象接口和弱引用：单独建立 clib-object，不混入当前 core 对齐计划。
- GIO 高层对象、Socket、网络、异步文件 I/O、应用/资源系统：单独建立 clib-io 计划。
- GLib 私有 API、测试工具、内部数据表、deprecated API 兼容别名：不作为公共能力对齐目标。
- Windows/macOS/Android 的实际验证：仍是验证阶段，不在本计划实现阶段执行。

## 5. 初始调研结论

初始调研指出的优先方向已部分完成；当前完整模型差距以第 1.1 节和下一阶段计划为准。
