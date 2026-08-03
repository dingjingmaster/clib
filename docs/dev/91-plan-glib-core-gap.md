# GLib core 能力对齐计划

> 文档元数据
> - 文件编号：91
> - 文档类型：plan
> - 文件路径：docs/dev/91-plan-glib-core-gap.md
> - 文档版本：v1.0.0
> - 最后更新：2026-08-02
> - 关联需求：补齐与 `/data/source/glib/glib` 的必要能力差距
> - 关联调研：docs/dev/91-research-glib-core-gap.md

## 1. 目标与成功标准

- 任务目标：以 GLib core 公开能力为参考，补齐 clib 中明确需要的功能差距，同时保持 C99、`c_` 命名、不兼容 GLib ABI 和无运行时第三方依赖。
- 成功标准：每个工作包都有独立 Research/Plan、公共契约、静态/共享测试、独立头、安装消费者、导出和 Linux sanitizer 回归；不因对齐而引入未审计 ABI。
- 前置条件：当前 M1–M15 首切片和 Linux 发布审计保持通过；新工作包先更新能力矩阵。
- 非目标：一次性复制整个 GLib；实现 GObject/GIO；执行 Windows/macOS/Android 或远端 CI。

## 2. 总体优先级

| 阶段 | 工作包 | 主要 GLib 参考 | 优先级 | 依赖 |
|---|---|---|---|---|
| A | 公共类型、内存和错误扩展 | `gtypes.h/gmacros.h/gmem.h` | P0 | 当前 core |
| B | 原子与同步原语 | `gatomic.h/gbitlock.h/gthread.h` | P0 | A、内部 portability |
| C | DateTime、TimeZone、Timer | `gdate.h/gdatetime.h/gtimezone.h/gtimer.h` | P1 | A、B 的等待/时钟能力 |
| D | 编码转换与 Unicode 完整层 | `gconvert.h/gunicode.h` | P1 | A、Unicode 17 数据 |
| E | 字符串、strv、容器扩展 | `gstring.h/gstrvbuilder.h/garray.h/gqueue.h` | P1 | A、B |
| F | FileUtils、Dir、PathBuf、平台工具 | `gfileutils.h/gdir.h/gpathbuf.h/gstdio.h/gutils.h` | P1 | A、C、D |
| G | VariantType 与完整 Variant | `gvarianttype.h/gvariant.h` | P1 | A、E、D |
| H | Poll、Wakeup、可扩展 MainContext/Source | `gmain.h/gpoll.h/giochannel.h/gwakeup.h` | P1 | B、C、F |
| I | Process/Spawn 扩展 | `gspawn.h` | P1 | B、F、H |
| J | URI/Pattern/Parser 完整子集 | `guri.h/gpattern.h/gscanner.h/gmarkup.h/gkeyfile.h` | P1 | D、E、G |
| K | 日志、随机和诊断扩展 | `gmessages.h/grand.h/gbacktrace.h` | P2 | A、B |

## 3. 执行规则

1. 每个工作包先完成 Research：列出 GLib 语义、clib 当前行为、需要对齐的最小子集和明确排除项。
2. 再完成 Plan：冻结类型、所有权、错误、线程安全和 ABI 方案；没有稳定契约不编码。
3. 一个工作包只引入最小公共 API，优先复用现有对象，不复制 GLib 名称或布局。
4. 每个公共 API 必须同时接入静态库、共享库、独立头、聚合头、安装消费者和导出白名单。
5. 运行时不得依赖系统 GLib、PCRE2、ICU 或 libidn；必要第三方源码继续放在 `src/3thrd`。
6. 先完成 Linux 全量验证，再由单独任务决定是否进行其他平台验证。

## 4. 分阶段交付计划

### 阶段 A–B：基础模型和同步

- 补齐公共原子操作、位锁、Mutex、Cond、RWLock、RecMutex、线程私有值。
- 明确内存序、锁递归、销毁、超时和跨线程调用边界。
- 扩展 ThreadPool/AsyncQueue，仅实现契约明确的稳定子集。
- 交付：API 契约、竞争测试、TSan、ASan/UBSan、Valgrind、导出/安装消费者。

### 阶段 C–D：日期时间、编码和 Unicode

- 先设计不暴露平台时区句柄的 `CDateTime/CDate/CTimeZone` 模型。
- 支持当前平台时区数据库，明确历史偏移、夏令时、解析失败和对象引用语义。
- 扩展 Unicode 字符分类/映射和 UTF-16/32；补齐编码转换与 fallback 错误位置。
- 交付：规范日期/时区向量、Unicode 数据哈希检查、编码非法输入和内存测试。

### 阶段 E–F：字符串、容器和文件工具

- 扩展可变字符串、字符串块、strv builder、容器批量操作和排序/查找。
- 增加目录迭代、PathBuf、临时文件、符号链接、权限/重命名和平台工具。
- 先定义路径编码和跨平台路径分隔符，不把 POSIX 字符串语义直接外推到 Windows。
- 交付：失败原子性、所有权、并发路径访问、安装消费者和 Linux 文件系统回归。

### 阶段 G：Variant 完整类型系统

- 先实现类型签名解析和不可变 `CVariantType`，再扩展 Variant 基本/容器类型。
- 明确字典、Maybe、Variant 嵌套、浮点/定宽整数、借用与新引用规则。
- 设计文本/二进制格式时只承诺 clib 自有 canonical 格式，不声称兼容 GLib GVariant 序列化。
- 交付：类型签名规范向量、深度/宽度限制、非法输入 fuzz、canonical round-trip。

### 阶段 H–J：事件循环、进程和解析器

- 先实现平台 poll/wakeup，再扩展 Context/Source；attach/detach、custom Source 和公平性必须单独冻结契约。
- 扩展 Process/Spawn 时明确多调用者 wait、管道所有权、child watch 和进程组语义。
- 逐步补齐 URI、Pattern、Scanner、Markup、KeyFile 的稳定子集，不追求一次复制 GLib 全部边缘行为。
- 交付：并发竞态、超时、管道关闭、事件顺序、解析错误位置和 sanitizer 回归。

### 阶段 K：日志、随机和诊断

- 补齐日志 domain/handler/fatal mask 和线程重入契约。
- 区分可复现 PRNG 与系统安全随机源，禁止混淆用途。
- Backtrace 作为可选平台能力，不进入核心强依赖。

## 5. 暂不进入本计划的能力

- GObject/GType/信号/属性/弱引用。
- GIO 文件对象、Socket、网络、异步 I/O 和应用框架。
- GLib 私有接口、测试框架、deprecated 兼容别名和精确 API/ABI 兼容。
- Windows/macOS/Android 实际验证和远端 CI。

## 6. 验证和发布门禁

- 每个阶段：普通 CTest、独立 C/C++ 头、静态/共享库、安装消费者、导出符号和 `ldd`。
- 涉及内存：ASan/UBSan/LSan、Valgrind。
- 涉及并发：TSan、压力/竞态测试和失败路径测试。
- 涉及第三方数据：来源、版本、哈希、许可证和安装 NOTICE 同步检查。
- 任何阶段失败时保留上一稳定提交，不扩大到下一个工作包。

## 8. 完整对齐下一阶段

首切片计划已完成或延期项的当前状态见本文件第 7 节；下一阶段六方向的完整模型计划见
[`221-plan-glib-core-complete-alignment.md`](221-plan-glib-core-complete-alignment.md)。
执行顺序固定为 GVariant、DateTime/TimeZone、MainContext/Source、文件系统安全、Process owning
reaper/process group、容器与 KeyFile/Bookmark；每个方向独立完成 Research/Plan 后再进入 Code。

## 7. 执行进度

| 切片 | 内容 | 状态 | 证据 |
|---|---|---|---|
| A.1 | 增加 `c_malloc0()` 零初始化单块分配，以及 `CCompareDataFunc`/`CEqualDataFunc` 回调类型 | 已完成 | 全量 CTest 265/265、内存 ASan/UBSan、Valgrind 34/34、导出/安装消费者、format-check 和 analyze 通过 |
| A.2 | 增加 `c_clear_pointer()`、`c_steal_pointer()` 和 `CFunc`/`CHFunc` 通用回调类型 | 已完成 | 全量 CTest 265/265、内存 ASan/UBSan、Valgrind 34/34、导出/安装消费者、format-check 和 analyze 通过 |
| B.1 | 原子读写、CAS、fetch 运算和位锁 | 已完成 | `CAtomicInt`/`CAtomicUint`/`CAtomicPointer`、位锁、独立头、导出/安装和 Linux 并发验证已完成；Mutex/Cond/RWLock/RecMutex 留在 B.2 |
| B.2 | Mutex、Cond、RWLock、RecMutex 首个同步子集 | 已完成 | 公共对象使用固定 `void*` 实现槽；完成 init/clear、try-lock、读写锁和条件变量超时等待；线程私有值留待后续 B.2 子切片 |
| C.1 | 单调计时器 | 已完成 | `CTimer` 支持 start/stop/continue/reset、累计微秒查询和活动状态；不暴露平台句柄，线程安全和跨线程共享不承诺 |
| C.2 | 公历日期值类型首切片 | 已完成 | `CDate` 冻结为 1..9999 年，完成闰年校验、比较、日期差和按天加减；时区和 DateTime 留在后续 C2 子切片 |
| C.3 | DateTime UTC/固定偏移首切片 | 已完成 | `CDateTime` 完成 Unix 微秒值、UTC/固定偏移构造、字段读取、比较和加法；历史时区数据库留待后续 C2 子切片 |
| C.4 | TimeZone 固定偏移首切片 | 已完成 | `CTimeZone` 支持 UTC、显式固定偏移和初始化时当前系统偏移；历史规则、名称解析和自动更新暂不实现 |
| D.1 | 编码转换与 Unicode 首切片 | 已完成 | 现有 UTF-8、Unicode 17.0.0 属性/正规化和固定字符集转换已满足当前范围；locale/平台代码页自动识别及数据更新策略另行设计 |
| F.1 | 可变 PathBuf 首切片 | 已完成 | `CPathBuf` 支持创建、追加、弹出、借用读取和显式释放；复用现有平台分隔符规则，规范化和文件系统访问留待后续 |
| F.2 | 目录持有型迭代器首切片 | 已完成 | `CDirectory` 支持打开、逐项读取和显式关闭；过滤 `.`/`..`，名称为迭代器借用值，不承诺并发共享 |
| F.3 | 临时文件首切片 | 已完成 | `c_file_create_temp()` 安全创建并关闭空临时文件，返回调用方拥有路径；调用方负责删除和释放 |
| F.4 | 文件重命名首切片 | 已完成 | `c_file_rename()` 支持跨平台重命名并替换已有目标；不承诺跨文件系统或断电原子性 |
| F.5 | 目录迭代 rewind 首切片 | 已完成 | `c_directory_rewind()` 将持有型迭代器回到首项之前；不改变无序迭代和非并发契约 |
| F.6 | 文件权限模式首切片 | 已完成 | `c_file_set_mode()` 包装 POSIX `chmod` 和 Windows `_chmod`；Windows 仅承诺可读/可写子集 |
| F.7 | PathBuf 规范化首切片 | 已完成 | 纯字符串处理 `.`、`..`、重复分隔符和平台根路径；不访问文件系统或解析符号链接 |
| F.8 | 路径 basename/dirname 首切片 | 已完成 | 返回拥有型路径分量副本；不访问文件系统、不解析符号链接或规范化 `.`/`..` |
| F.9 | 符号链接/读取链接 | 已完成（L4 收口） | 后续 L4.1–L4.4 已冻结 POSIX/Windows 跟随边界并实现 `c_file_read_link()`；详见 228 Research/Plan/Summary |
| F.10 | 文件类型查询 | 已完成（L4 收口） | 后续 L4.1–L4.4 已实现 `CFileType` 与 follow/no-follow 查询；详见 228 Research/Plan/Summary |
| F.11 | 临时目录首切片 | 已完成 | `c_directory_create_temp()` 原子创建唯一空目录并返回调用方拥有路径；调用方负责删除和释放，不递归清理 |
| F.12 | 临时目录递归清理 | 已完成 | 增加非跟随 symlink/reparse 递归删除、根路径保护和 fail-fast 部分完成语义；普通 CTest 301/301，Sanitizer/Valgrind/cppcheck/导出/安装定向通过；详见 232 Summary |
| G.1 | Variant 类型签名首切片 | 已完成 | `CVariantTypeSpec` 支持 b/x/t/s、数组和 Tuple 的不可变解析、比较与容器判断 |
| G.2 | Variant double 基本类型首切片 | 已完成 | 增加 double 构造/读取，并接入 clib 自有 canonical 文本/二进制 round-trip；不声称 GLib 序列化兼容 |
| G.3 | Variant 完整标量与 D-Bus 字符串类型首切片 | 已完成 | 增加 y/n/q/i/u/h 对应标量、object-path/signature 校验与 clib canonical round-trip；Dictionary 和固定数组留在 222 G3 |
| G.4 | Variant Maybe/Variant 包装首切片 | 已完成 | 增加空 Maybe、Variant 强引用包装、0/1 子值访问、64 层深度限制和 clib canonical round-trip；复合类型空 Maybe 签名元数据留待后续 |
| G.5 | Variant Dictionary/Fixed Array 类型底座首切片 | 已完成 | 增加 DictEntry/Dictionary/Fixed Array 类型、强引用构造、空容器类型元数据和统一子值访问；lookup 与编解码留在 224 G3.2 |
| G.6 | Variant Dictionary lookup 与 canonical 编解码首切片 | 已完成 | 增加标量键 lookup、未命中 NULL/新引用语义和 DictEntry/Dictionary/Fixed Array 文本/二进制 round-trip；排序/hash 和完整复合签名留在 G4 |
| G.7 | Variant Builder 容器类型扩展首切片 | 已完成 | 增加 DictEntry/Dictionary/Fixed Array Builder 和显式元素类型构造；保留既有 Tuple/Array Builder ABI 与失败不清空语义 |
| G.8 | Variant equal/compare/hash/print 首切片 | 已完成 | 增加完整值相等、同类型标量比较、稳定 hash 和 canonical 诊断打印；跨版本 hash 与容器排序比较不承诺 |
| G.9 | Variant G1–G4 完整类型系统首轮收口 | 已完成 | 完成标量、Maybe/Variant、Dictionary/Fixed Array、Builder、Iterator、lookup、比较/hash/打印和 clib canonical 全量门禁 |
| L2.1 | DateTime/TimeZone TZif 历史规则查询首切片 | 已完成 | 新增不可变 `CTimeZoneRules`、系统 zoneinfo TZif v2/v3 解析、按 Unix 秒查询 offset/DST；保留旧 `CTimeZone` 固定偏移 ABI |
| L2.2 | DateTime 本地时间 DST/歧义状态首切片 | 已完成 | 新增按历史规则初始化 DateTime、正常/不存在/歧义状态和失败原子性；不存在/歧义时间不静默选择偏移 |
| L2.3 | DateTime/TimeZone 历史规则首轮收口 | 已完成 | 完成 TZif v2/v3、历史 offset/DST、DateTime 本地时间状态、导出/安装和全量发布门禁 |
| L3.1 | MainContext/Source 扩展回调首切片 | 已完成 | 新增 prepare/check/dispatch 扩展 Source、手动触发和活动状态校验；attach/detach、poll query 和跨线程 trigger 细化留在 227 L3.2 |
| L3.2 | MainContext/Source attach/detach 与 ready time 首切片 | 已完成 | 增加扩展 Source attach/detach、ready time 读写、分离后触发拒绝和跨线程安全投递边界 |
| L3.3 | MainContext/Source 可扩展模型首轮收口 | 已完成 | 完成扩展 Source prepare/check/dispatch、attach/detach、ready time、跨线程 trigger、导出/安装和全量并发门禁 |
| L4.1 | 文件类型/符号链接安全模型 Research | 已完成 | 对照 GLib `g_file_test()`/`g_file_read_link()`，冻结 follow/no-follow、最小类型集合、TOCTOU 边界和 Windows reparse point 差异；详见 228 Research |
| L4.2 | 文件类型查询 API | 已完成 | 增加 `CFileType`、显式 follow/no-follow 查询、POSIX `stat/lstat` 和 Windows 普通/目录/reparse 映射；完成导出/安装和普通文件/symlink 回归 |
| L4.3 | 链接目标读取 API | 已完成 | 增加 `c_file_read_link()`；POSIX 动态扩容读取并保持相对目标原样，Windows 明确返回 `ENOTSUP`；完成非链接、长目标和失败原子性回归 |
| L4.4 | 文件类型/符号链接安全模型收口 | 已完成 | 收口 no-follow/TOCTOU 契约、POSIX/Windows 能力差异和发布门禁；递归删除保持延期，等待安全相对操作模型冻结 |
| L5.1 | Process owning reaper/process group Research | 已完成 | 对照 GLib spawn/child watch 和现有 Process 状态机，冻结独立 owning object、唯一回收权、free/terminate 边界及 POSIX/Windows capability 差异；详见 229 Research |
| L5.2 | CProcessOwner 无管道 owning wait/reaper 首切片 | 已完成 | 新增独立 `CProcessOwner`，由后台回收线程调用 shared wait；free 显式 terminate、等待、join 和释放，不改变既有 `CProcess` ABI |
| L5.3 | Process group/Job Object 显式 capability 首切片 | 已完成 | 增加 POSIX opt-in process group owner；Windows 明确返回 `ENOTSUP`，默认 spawn/terminate 语义保持不变 |
| L5.4 | Process owning/reaper 模型首轮收口 | 已完成 | 完成 owner 取消、超时、回收竞态、POSIX group capability 和全量并发/内存门禁；Child Source 和管道组合继续保持显式边界 |
| L6.1 | 容器、KeyFile/Bookmark 补齐 Research | 已完成 | 核对现有容器排序/边界/批量能力，冻结 KeyFile groups/keys/locale 和 Bookmark 元数据/时间/删除边界；详见 230 Research |
| L6.2 | 容器能力审计与契约收口 | 已完成 | 现有 Array/Sequence/Queue/List/Hash/Tree/PointerArray 已覆盖排序、边界、查找、批量移动/删除和 destroy 组合；无重复 ABI 变更 |
| L6.3 | KeyFile groups/keys 与 locale 字符串 | 已完成 | 增加 groups/keys 顺序快照、locale 专属键优先回退和所有权契约；完成静态/共享、ASan/UBSan/TSan、导出/安装验证 |
| L6.4 | Bookmark 元数据、分组、应用、删除与 Unix 秒字段 | 已完成 | 增加 MIME/应用信息、分组快照、private、删除和 Unix 秒字段；完成 XBEL round-trip、静态/共享和导出验证 |
| L6.5 | 阶段级全量验证与 Summary | 已完成 | 普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10、格式、cppcheck、导出和安装消费者通过；clang-tidy 仅保留既有 time-zone/variant 基线问题；详见 230 Summary |
| H.1 | Wakeup 原语首切片 | 已完成 | `CWakeup` 支持跨平台 signal/consume 和可等待句柄；不改变现有 Context/MainLoop ABI |
| H.2 | Poll 轮询首切片 | 已完成 | `CPollFd`/`c_poll_wait()` 支持读写、错误、挂起事件和毫秒超时；Windows 仅承诺 socket 句柄子集 |
| H.3 | Context Wakeup 集成首切片 | 已完成 | Context 暴露可等待句柄和显式 wakeup；投递仍保持原优先级/FIFO，MainLoop 继续使用任务唤醒兼容路径 |
| H.4 | Custom Source 手动触发首切片 | 已完成 | `c_source_new_custom()`/`c_source_trigger()` 支持单 Context 手动 dispatch；attach/detach 和 custom poll 生命周期暂不实现 |
| H.5 | Source Poll 事件首切片 | 已完成 | `c_source_new_poll()` 接入 `c_poll_wait()`，支持一次性 IN/OUT/ERR/HUP 事件；句柄仍由调用方所有，ready time/attach/detach 暂不实现 |
| I.1 | Process 工作目录首切片 | 已完成 | 新增带工作目录的普通/管道启动入口；目录仅在子进程侧生效，不实现 child setup、进程组或异步 watch |
| I.2 | Process PATH 搜索首切片 | 已完成 | 新增显式 PATH 搜索普通/管道入口；自定义环境仍由调用方提供，不实现命令行解析或 child setup |
| J.1 | 编译型 Glob Pattern 首切片 | 已完成 | 新增可复制、可比较、可复用的 `CGlobPattern`；保留字节匹配和现有通配符语义 |
| J.2 | URI 组件序列化首切片 | 已完成 | 新增 `c_uri_to_string()`，按存在性标志拼接借用组件并返回拥有型字符串；不实现规范化或相对解析 |
| J.3 | KeyFile 标量类型首切片 | 已完成 | 增加布尔和 int64 读取/写入，严格失败不改输出；double 和列表能力由 J.4 补齐 |
| J.4 | KeyFile double/字符串列表首切片 | 已完成 | 增加无 locale double 和分号/反斜杠字符串列表读写；失败不改输出，复杂 locale/类型列表仍暂不实现 |
| K.1 | 显式日志 Router 首切片 | 已完成 | 保留现有 `c_log_emit()`，增加显式 handler 注册/移除、domain/level 过滤、fatal mask 和同步分发；全局日志、fatal 终止和 printf 族暂不实现 |
| K.2 | 系统熵源首切片 | 已完成 | 新增独立 `c_random_system_bytes()`；CRandom 继续保持可预测，平台熵源失败不回退到 PRNG |
| K.3 | Backtrace 原始栈帧首切片 | 已完成 | 新增调用方数组接收的原始地址采集；不实现符号化、自动输出或错误控制流 |
| K.4 | Bookmark URI 查询首切片 | 已完成 | 增加条目数量和拥有型 URI 快照；应用、分组、时间和文件读写暂不实现 |
| K.5 | 系统信息查询首切片 | 已完成 | 增加用户、HOME、临时目录和主机名拥有型查询；程序名 setter、OS metadata 和特殊目录缓存暂不实现 |
| K.6 | 用户数据/配置/缓存目录首切片 | 已完成 | 增加 XDG 与 Windows APPDATA/LOCALAPPDATA 查询；runtime、state、特殊目录和目录创建暂不实现 |
| K.7 | 用户 runtime/state 目录首切片 | 已完成 | 增加 XDG runtime/state 与 Windows 平台映射；不创建目录、不实现 system dirs 和特殊目录 |
| K.8 | 系统数据/配置目录首切片 | 已完成 | 增加 XDG 与 PROGRAMDATA 目录列表查询；不验证存在性、不创建目录、不实现缓存刷新 |
| K.9 | OS metadata 查询首切片 | 已完成 | 增加 os-release 键值查询和 POSIX 文件回退；不实现缓存、版本解析或跨平台伪造 |
| K.10 | XDG 特殊用户目录首切片 | 已完成 | 增加 `user-dirs.dirs` 八个固定目录查询和 `$HOME` 展开；不实现缓存、目录创建或任意变量展开 |
| K.11 | 程序名与应用名首切片 | 已完成 | 增加线程安全的拥有型 getter/setter；不实现 argv 推断、locale 转换或持久化 |
| K.12 | 真实用户名查询首切片 | 已完成 | 增加 POSIX passwd GECOS/账户名查询和 Windows USERNAME 映射；不实现目录服务或缓存 |
| K.13 | PATH 程序查找首切片 | 已完成 | 增加同步 PATH 查找和显式路径检查；不实现执行、shell 解析或 PATHEXT 推断 |
| K.14 | 当前工作目录查询首切片 | 已完成 | 增加跨平台拥有型当前目录查询；不实现目录切换、规范化或缓存 |
| K.15 | 字符集查询首切片 | 已完成 | 增加 locale codeset 和控制台字符集拥有型查询；不实现转换、别名规范化或 locale 修改 |
| K.16 | 语言环境名称首切片 | 已完成 | 增加环境驱动的语言名称列表查询；不实现语言协商、变体推导或缓存 |
| K.17 | locale 变体首切片 | 已完成 | 增加 X/Open locale 组件降级列表；不实现别名数据库、CEN 格式或 locale 修改 |
| K.18 | 位工具首切片 | 已完成 | 增加位扫描和存储宽度计算；不改变 bit-lock ABI，不实现位集合容器 |
| K.19 | 字节大小格式化首切片 | 已完成 | 增加十进制 SI 人类可读格式；不实现 IEC、bit、翻译或可配置精度 |
| K.20 | 完整大小格式化首切片 | 已完成 | 增加 IEC 和 bit flags；不实现 long、only value/unit、翻译或可配置精度 |
| K.21 | 大小格式化输出 flags 首切片 | 已完成 | 增加 long、only value、only unit 输出；不实现本地化分组、翻译或可配置精度 |
| K.22 | 旧式大小显示首切片 | 已完成 | 增加 1024 进制 KB 后缀兼容格式；不改变新式 IEC/flags 语义 |
| K.23 | 字符集判定首切片 | 已完成 | 增加字符集拥有型副本和 UTF-8 判定；不实现转换、alias 数据库或 locale 修改 |
| K.24 | 调试选项解析首切片 | 已完成 | 增加 CDebugKey 位掩码解析、all/help 和多分隔符；不实现动态 key 或数值表达式 |
| K.25 | 有界格式化首切片 | 已完成 | 增加 snprintf/vsnprintf 包装、截断和长度测量；不实现自定义 printf 语法或 locale 状态 |
| K.26 | 指针清空首切片 | 已完成 | 增加无析构 c_nullify_pointer；不改变 clear/steal 所有权语义 |
| K.27 | 进程退出回调首切片 | 已完成 | 增加 `CVoidFunc`/`c_atexit()` 标准 C 退出回调注册；不实现取消、用户数据、异常终止或第三方依赖 |
| E.1 | 字符串向量 Builder 首切片 | 已完成 | 增加 `CStrvBuilder` 的引用、复制追加、接管追加和可复用导出；不承诺同一 builder 并发修改 |
| E.2 | 可变 CString/字符串块首切片 | 已完成 | 固化任意字节、内嵌 NUL、强失败保证、接管/消费所有权和不隐式 UTF-8 校验契约 |
| E.3 | CStringChunk 字符串池首切片 | 已完成 | 按固定块追加字符串，返回 chunk 生命周期内稳定借用指针；不实现删除、去重或 UTF-8 校验；与具备 clear/intern 的 CStringPool 并列 |
| C.5 | 历史时区与夏令时 | 已完成（L2 收口） | 后续 L2.1–L2.3 已实现 TZif 历史规则、offset/DST 查询和本地时间歧义状态；详见 226 Research/Plan/Summary |
| B.3 | 线程私有值析构回调 | 已完成 | 增加带 destructor 的 TLS key、4 轮线程退出析构、CThread 自动清理和外部线程显式清理；普通 CTest 301/301，Sanitizer/Valgrind/导出/安装定向通过；详见 231 Summary |
