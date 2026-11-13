# core 模块文档

> 文档元数据
> - 文档类型：module
> - 文件路径：docs/dev/modules/core.md
> - 文档版本：v1.33.0
> - 最后更新：2026-08-03
> - 维护范围：clib-core 的 C99 代码规范、公共 ABI、内存、错误、所有权、线程与验证契约

## 1. 模块边界

- 职责：基础类型、分配器、字符串、字节、容器、错误和日志。
- 当前里程碑：已实现基础类型、内存与引用数据、字符串基础、线性容器、
  哈希表、AVL 有序树、checked arithmetic、Quark、`CError`、CDataSet、CHook、CAlgorithm、CBase64、CSHA256、CRandom、CUuid、UTF-8、Unicode 标量值、公共声明宏、版本查询、静态/
  动态库、安装消费测试、开发检查和示例。
- 非职责：平台服务、事件循环、文件与网络 I/O、对象系统、窗口输入和图形
  API；这些能力由上层模块提供。
- 相关代码路径：
  - `src/clib.h`
  - `src/core/macro.h`
  - `src/core/memory.h`
  - `src/core/memory.c`
  - `src/core/utility.h`
  - `src/core/utility.c`
  - `src/core/checked-math.h`
  - `src/core/quark.h`
  - `src/core/error.h`
  - `src/core/array.h`
  - `src/core/base64.h`
  - `src/core/checksum.h`
  - `src/core/random.h`
  - `src/core/uuid.h`
  - `src/core/utf8.h`
  - `src/core/unicode.h`
  - `src/core/pointer-array.h`
  - `src/core/byte-array.h`
  - `src/core/forward-list.h`
  - `src/core/list.h`
  - `src/core/queue.h`
  - `src/core/hash-table.h`
  - `src/core/hash-iterator.h`
  - `src/core/tree.h`
  - `src/core/tree-iterator.h`
  - `src/core/sequence.h`
  - `src/core/sequence-iterator.h`
  - `src/core/node.h`
  - `src/core/dataset.h`
  - `src/core/hook.h`
  - `src/core/algorithm.h`
  - `src/internal/portability/`
  - `src/core/version.c`
  - `build/include/clib/version.h`（生成）
  - `cmake/`
  - `tests/`
  - `examples/memory.c`
  - `examples/error.c`
  - `examples/containers.c`
  - `examples/hash-table.c`
  - `examples/tree.c`
  - `examples/sequence.c`
  - `examples/node.c`
  - `examples/dataset.c`
  - `examples/hook.c`
- 相关长期文档：[clib 开发概览](../../overview-product-dev.md)。

当前 core 不包含运行时全局分配器、公共 `CAllocator`、按对象分配器、
fatal-on-OOM API 或 `c_malloc_n`/`c_realloc_n`。

## 2. 当前行为

core foundation 和基础契约里程碑已经实现版本、内存、基础类型、checked
arithmetic、Quark、`CError`、双产物、安装消费、示例和开发检查。以下规则
同时描述当前行为与后续实现必须遵守的稳定契约。

### 2.1 语言、命名与头文件

- 全部实现只使用 ISO C99，并以纯 C 静态库或动态库提供。
- 公共头文件可由 C99 和 C++11 及以上编译器直接包含；C++ 调用仍使用
  C ABI，不提供独立 C++ API。
- 导出函数使用 `c_` 前缀和小写下划线命名；公共类型使用 `C` 前缀和
  大驼峰命名；公共宏、枚举值和构建开关使用 `C_` 前缀。
- 新建文件名尽量只使用小写字母，并用中划线分隔单词；不添加 `c` 或
  `c_` 前缀，例如 `array.c` 和 `hash-table.h`。
- 工具链规定的固定文件名（如 `CMakeLists.txt`、`CMakePresets.json`、
  `.clang-format`）以及第三方或平台约定的文件名不受此规则限制。
- C/C++ 变量统一使用首字母小写的驼峰命名。参数和局部变量不加前缀，
  例如 `versionText`；全局变量使用 `g` 前缀，例如 `gVersionText`；
  文件作用域静态变量使用 `gs` 前缀，例如 `gsVersionText`。
- C/C++ 类型统一使用首字母大写的驼峰命名；函数统一使用小写单词加
  下划线命名。导出函数仍须额外使用 `c_` 前缀。
- 指针和引用声明写成 `Type* name`、`Type& name`；同一行只声明一个变量。
- 连续声明尽可能按标识符对齐；函数名与左括号之间必须保留一个空格，
  统一写成 `name (`。
- 公开函数声明必须提供 Doxygen 注释。
- 公共头文件使用标准 `<stdbool.h>` 的 `bool`、`true` 和 `false`，不定义
  `CBool`、`C_TRUE` 或 `C_FALSE`。
- 表示大小、数量和索引时使用 `size_t`；位宽属于接口契约时使用
  `<stdint.h>` 的定宽整数类型。
- 公共对象默认不透明：

```c
typedef struct _CArray CArray;
typedef struct _CString CString;
typedef struct _CBytes CBytes;
typedef struct _CHashTable CHashTable;
```

源码树中，头文件与对应源码放在一起，模块使用 `src/` 下的内部目录组织：

```text
src/
  clib.h
  core/
    macro.h
    memory.h
    memory.c
    version.c
cmake/
tests/
examples/
```

安装时使用显式公共头文件列表重组为：

```text
include/
  clib/
    clib.h
    macro.h
    memory.h
    version.h
```

不得使用 `*.h` 通配安装，避免把内部头文件公开。构建目录生成相同的
`include/clib/` 视图供测试、示例和 build-tree 消费者使用。

后续模块分别增加 `array.h`、`bytes.h`、`string.h` 等头文件。模块头可按
`<clib/array.h>` 单独包含，`<clib/clib.h>` 聚合当前版本全部稳定公共
头文件。include guard 从安装路径生成且不带尾随下划线，例如
`CLIB_ARRAY_H` 和 `CLIB_CLIB_H`。

`<clib/macro.h>` 提供 `C_BEGIN_EXTERN_C`、`C_END_EXTERN_C`、`C_API`、
`C_STMT_START`/`C_STMT_END` 语句宏、`C_HEX_DIGIT`、`C_N_ELEMENTS`、
ASCII 判断/转换宏、`C_BREAK_*` 控制流宏和 `C_RETURN_*` 返回宏。语句宏使用 `do { ... } while (0)` 封装多语句宏；MSVC
下局部抑制 C4127 并恢复调用方原有告警状态。
`C_HEX_DIGIT` 的输入必须是 `0..15`，`C_N_ELEMENTS` 只能用于直接数组
表达式，不能用于指针。ASCII 宏只接受无副作用参数，并按固定 ASCII 字符
范围判断，不受 locale 影响。
`C_BREAK_*` 只能在循环或 `switch` 中使用，退出最近一层控制结构，且不得
使用 `C_STMT_START` 包装；`C_BREAK_IF_NULL` 依赖 `macro.h` 提供的 `NULL`。
`C_RETURN_IF_*` 只能在无返回值函数中使用，`C_RETURN_VAL_IF_*` 只能在有
兼容返回值的函数中使用。

### 2.2 原子与位锁

- `CAtomicInt`、`CAtomicUint` 和 `CAtomicPointer` 是固定布局的顺序一致原子值，支持 C99 调用方直接声明和初始化。
- 原子整数支持读写、加减、交换、CAS 及按位与/或/异或；返回旧值的操作均在线性化点返回更新前的值，整数加法按 32 位无符号表示进行模运算。
- 原子指针只保证指针值本身的原子访问，不延长指向对象的生命周期；对象所有权仍由调用方管理。
- `c_bit_lock()`、`c_bit_try_lock()` 和 `c_bit_unlock()` 使用 `CAtomicUint` 的单个位作为自旋锁。位编号范围为 `0..31`；无效地址或位编号不产生副作用。不同位可以独立使用，但同一位不得递归获取。
- 当前公共 API 固定采用顺序一致内存序，不暴露 C11 `<stdatomic.h>` 类型或编译器原子类型；Mutex、Cond、RWLock 和 RecMutex 已完成首个公共同步子集，线程私有值仍属于后续 B.2 子切片。
- TLS 当前只提供显式 key/value 访问和 key 释放，不提供线程退出析构回调；外部线程和平台 TLS 后端差异使析构语义暂缓。
- Mutex、Cond、递归 Mutex 和 RWLock 使用固定 `void*` 实现槽，公共头不暴露平台同步对象布局。初始化失败时对象保持未初始化状态；清理前不得仍有持有者或等待者。

### 2.3 单调计时器

- `CTimer` 使用 `c_time_monotonic_us()`，不受系统校时影响；对象只保存整数时间戳和累计微秒数，不拥有平台资源。
- `c_timer_start()` 会重新开始并清零累计值；`stop()` 暂停并保留累计值；`continue()` 从暂停位置继续；`reset()` 清零后立即开始。
- `c_timer_elapsed_us()` 在运行中返回截至查询时刻的快照，在暂停时返回最后一次停止后的累计值。计时器对象不承诺跨线程并发访问安全。

### 2.4 公历日期

- `CDate` 是不依赖 locale 和时区的公历值类型，支持年份 1..9999；`c_date_is_valid_year()`/`c_date_is_valid_month()`/`c_date_is_valid_day()`/`c_date_is_valid_weekday()` 提供字段级范围判断；`c_date_init_today_utc()`/`c_date_init_today_local()` 从当前系统时间生成当天日期，`c_date_init_unix_seconds()` 按 Unix 秒生成 UTC 日期；无效值可由 `c_date_clear()` 表示。
- 同时提供 GLib 旧版 `c_date_valid()`、`c_date_valid_dmy()`、`c_date_valid_julian()` 和字段级 `c_date_valid_*()` 兼容入口。
- 日期运算使用项目内置的公历序列算法，`c_date_days_between()` 返回 `right - left` 的天数，`c_date_add_days()` 超出年份范围时保持原值并失败。`c_date_days_in_month()`/`c_date_get_days_in_month()` 查询月份天数；`c_date_get_julian()`/`c_date_init_julian()` 使用公元 1 年 1 月 1 日为 1 的 Gregorian Julian day number；`c_date_is_first_of_month()`/`c_date_is_last_of_month()` 提供月边界判断，`c_date_get_iso_week()` 提供 ISO 8601 周编号，`c_date_get_week_of_year()` 支持任意 ISO 星期起始日，`c_date_get_week_number()` 提供以周日或周一为周起点且允许第 0 周的年度周号，另提供 monday/sunday/ISO8601 兼容命名入口以及指定年份周数查询；`c_date_add_months()` 和 `c_date_add_years()` 在目标月份没有原日时截断到月末，越界时保持原值并失败。
- `c_date_clamp()` 将有效日期限制到闭区间，`c_date_order()` 将两个有效日期按升序排列；无效日期或反向边界返回失败并设置 `EINVAL`。
- `c_date_to_struct_tm()` 将有效日期转换为午夜 `struct tm`，填充年月日、年内日和星期，`tm_isdst` 固定为 `-1`；失败时不修改输出。
- `c_date_format_pattern()`/`c_date_format()` 使用标准 `strftime` 日期模板生成拥有型文本，支持任意不含 NUL 的 `CStringView` 模板，结果使用 `c_free()` 释放。
- `c_date_format_iso8601()` 使用固定 ASCII 数字输出 `YYYY-MM-DD`，不受 locale 影响。
- `c_date_parse_iso8601()`/`c_date_from_iso8601()` 解析严格 `YYYY-MM-DD` 文本，成功后报告末尾偏移，非法结构或日期报告错误位置并保持输出不变。

### 2.5 DateTime

- `CDateTime` 保存 Unix 微秒瞬时值和构造时固定的 UTC 偏移秒数；同一瞬时可由不同偏移表示，比较只比较 Unix 微秒值。支持 Unix 秒/微秒双向互操作、按固定偏移或调用时系统固定偏移的日历字段构造、带固定偏移或调用时系统偏移的 Unix 秒/微秒构造以及按命名时区历史规则的 Unix 秒/微秒构造，秒级输出对负小数采用 floor；`c_datetime_to_unix()`/`c_datetime_to_unix_usec()` 与既有 Unix 输出 API 共享相同语义。`c_datetime_add_hours()`/`c_datetime_add_minutes()`/`c_datetime_add_seconds()` 提供带溢出检查的固定时长调整。`c_datetime_now_local()` 获取当前瞬时并附加调用时系统固定 UTC 偏移，`c_datetime_now_timezone()` 按命名规则查询当前瞬时偏移；`c_datetime_init_today_utc()`/`c_datetime_init_today_local()` 初始化当前日期午夜。
- UTC/固定偏移构造会校验公历日期和时分秒微秒范围；字段读取按保存偏移展开，支持跨 Unix epoch 的负时间。
- `c_datetime_parse_iso8601()`/`c_datetime_from_iso8601()` 和 `c_datetime_format_iso8601()` 支持固定宽度日期、时分秒、可选微秒和 `Z`/数值偏移；失败时保持 DateTime 输出不变。
- `c_datetime_format()`/`c_datetime_format_pattern()` 的 `%Z` 对零偏移输出 `UTC`，对固定非零偏移输出 `UTC±HH:MM`；它不伪造命名时区缩写。
- `c_datetime_init_timezone()` 对命名时区本地字段执行历史规则反查；正常本地时间成功，不存在和歧义本地时间失败并通过 `CDateTimeLocalStatus` 报告原因。`c_datetime_init_timezone_full()` 增加 `CDateTimeLocalChoice`，歧义时间可显式选择 reject、较早瞬时或较晚瞬时；不存在时间仍失败。
- `c_datetime_convert_timezone()`/`c_datetime_to_timezone()` 保持瞬时值不变，按命名 `CTimeZoneRules` 的历史偏移重新展开；当前仍不承诺 DateTime 跨线程并发访问。
- `c_datetime_convert_offset()`、`c_datetime_to_utc()` 和 `c_datetime_to_local()` 保持瞬时值不变，支持原位或独立结果转换到固定偏移、UTC 或调用时系统偏移；无效偏移或系统查询失败时保持目标结果不变；由于 `CDateTime` 不保存命名时区身份，不承诺 GLib `get_timezone()` 或历史本地时区对象语义。
- `c_datetime_add_us()` 只改变瞬时值并保留偏移；负 Unix 时间和负偏移的展开会进行无溢出检查。`c_datetime_add_days()`、`c_datetime_add_weeks()`、`c_datetime_add_months()` 和 `c_datetime_add_years()` 按保存的 UTC 偏移重新展开日历字段，月末和闰日沿用 `CDate` 的截断规则，失败保持原值。`c_datetime_difference()` 返回 `right - left` 的 Unix 微秒差，溢出时保持输出不变。
- `c_datetime_add_full()` 按年月日、时分和秒顺序组合调整；秒参数转换为微秒时使用四舍五入，并在任一阶段失败时保持原值。
- `c_datetime_get_ymd()`、`c_datetime_get_year()`、`c_datetime_get_month()`、`c_datetime_get_day()`/`c_datetime_get_day_of_month()`、`c_datetime_get_hour()` 和 `c_datetime_get_minute()` 提供日期/单字段读取，复用现有保存偏移展开逻辑；多输出 getter 的 NULL 参数失败返回 `EINVAL` 且不写入已有输出；`c_datetime_get_day_of_week()` 和 `c_datetime_get_utc_offset()` 提供 GLib 兼容命名入口，`c_datetime_get_week_numbering_year()`/`c_datetime_get_week_of_year()` 提供 ISO 周历年份和周号兼容入口。
- `c_datetime_get_second()` 和 `c_datetime_get_microsecond()` 提供秒（含微秒小数）及微秒部分读取；旧 `c_datetime_get_seconds()` 保持兼容。

### 2.6 TimeZone

- `CTimeZone` 是固定偏移值类型，不包含平台时区句柄；支持 UTC、显式偏移和初始化时读取当前系统偏移。
- 当前系统偏移只在 `c_timezone_init_current()` 调用时采样，之后对象不会自动跟随系统时区变化。
- `CTimeZoneRules` 从系统 zoneinfo 读取不可变命名规则，支持按 Unix 秒查询历史偏移/DST/独立夏令时状态/缩写、下一次 transition 和去重后的可用 offset 列表；容量不足时返回 `ERANGE` 并报告所需数量；支持标识符、UTC、当前本地和固定偏移构造，规则对象支持 `c_timezone_rules_ref()`/`c_timezone_rules_unref()` 共享引用，`c_timezone_rules_free()` 释放一个引用；DateTime 可使用该规则完成瞬时转换和本地时间初始化。
- `c_timezone_rules_get_interval()` 返回查询瞬时所在的 `[start, end)` transition 区间，以及该区间的 offset/DST 状态；无边界时分别使用 `INT64_MIN` 和 `INT64_MAX`。`c_timezone_rules_get_transition_count()` 与 `c_timezone_rules_get_transition()` 提供稳定索引的完整 transition 枚举。
- `c_timezone_rules_get_identifier()` 返回规则名借用字符串；`c_timezone_rules_get_next_transition()` 返回下一次切换时间、前后 offset 和新 DST 状态；无后续切换返回 `ENOENT`。
- TimeZone 查询在 NULL 输出参数或越界 transition 失败时返回 `EINVAL`/`ERANGE`，并保持调用方已有输出值不变。
- 完整 transition 区间枚举和更完整格式化语义仍属于本需求后续阶段；无 transition 规则路径避免对空数组执行零长度 `memcpy`。
- C.5 评估确认历史规则需要先冻结数据后端、版本、许可证和歧义本地时间策略；当前固定偏移 ABI 保持不变。

### 2.7 PathBuf

- `c_file_read_all()` 打开或读取失败时保持调用方的 `data`/`size` 输出；`c_directory_list()` 枚举失败时保持 `count` 输出；`CChannel` 参数错误返回 `EINVAL` 且不修改 `transferred`。
- `c_directory_list()` 在有效路径但缺少 `count` 输出时返回 `EINVAL`。
- `c_path_basename()`/`c_path_dirname()` 对 NULL 返回 `EINVAL`，空路径和根路径保持稳定纯字符串语义；`CPathBuf` 的 NULL/无效片段操作失败且不改变已有路径值。
- `c_channel_read_line()` 和 `c_channel_read_line_utf8()` 参数失败时保持调用方的行指针和长度输出；成功时返回拥有型 NUL 终止字符串。
- `c_file_query_type()`、`c_file_size()` 和 `c_file_get_mode()` 查询失败时保持对应输出参数不变。
- `c_directory_next()` 到达 EOF 或参数失败时保持名称输出；打开空路径/不存在路径和 `c_directory_rewind(NULL)` 均返回 `EINVAL` 或平台错误。
- `c_directory_rewind()` 在迭代器到达 EOF 后可恢复后续 `c_directory_next()` 枚举。
- `c_directory_open()` 对普通文件路径失败并返回平台错误，不创建目录迭代器。
- `c_directory_remove()` 对普通文件路径失败并保留原文件。
- `c_directory_remove_recursive()` 对普通文件路径失败并保留原文件。
- `c_directory_create()`、`c_directory_create_parents()` 和 `c_directory_remove()` 对 NULL 路径返回 `EINVAL`。
- `c_file_read_all()`、`c_file_size()`、`c_file_query_type()` 和 `c_file_get_mode()` 在有效路径但输出参数为 NULL 时返回 `EINVAL`。
- `c_file_read_link()` 在有效符号链接但目标输出为 NULL 时返回 `EINVAL`。
- `c_file_read_link()` 对 NULL 路径返回 `EINVAL`，且保持目标输出。
- `c_file_read_all()` 读取目录路径失败时保持已有 `data`/`size` 输出。
- `c_file_read_all()` 仅读取普通文件；目录等非普通文件在分配前返回 `EINVAL`。
- `c_file_write_all_atomic()` 的 NULL 非零长度数据返回 `EINVAL`，且不改变原文件内容。
- `c_file_rename()` 的 NULL 目标返回 `EINVAL`，且保留源文件内容。
- `c_channel_write()`、`c_channel_write_utf8()` 的无效参数不修改 `transferred`；`c_channel_tell()` 不修改位置输出，`c_channel_seek()` 对 NULL Channel 返回 `EINVAL`。
- 有效 Channel 的 `read`/`read_line`/`tell` NULL 输出参数返回 `EINVAL`，且不推进流状态。
- 有效 Channel 的非法 `seek` 起点返回 `EINVAL`，且不改变当前位置。
- 有效 Channel 的负 `SEEK_SET` 偏移定位失败返回 `EIO`，且不改变当前位置。
- 只写 Channel 的 `read`、只读 Channel 的 `write` 返回 `EINVAL`，且不修改 `transferred` 或流位置。
- 只读 Channel 的 `flush` 返回 `EINVAL`，且不改变流位置。
- 有效可写 Channel 的 `write`/`write_utf8` NULL 计数参数返回 `EINVAL`，且不写入数据。
- 有效可写 Channel 的 NULL 非零长度输入返回 `EINVAL`，且不修改 `transferred` 或流位置。
- 有效 Channel 的 `read_line_utf8` NULL 行输出返回 `EINVAL`，且不推进流状态。
- `c_channel_read_line()` 到达 EOF 返回 `ENOENT`，且保持已有行指针与长度输出。
- `c_channel_read()` 到达 EOF 成功返回并报告 0 字节，同时 EOF 标志为真且位置不变。
- `c_channel_read()`/`c_channel_write()` 允许零长度 NULL 数据，成功报告 0 字节且不改变位置。
- `c_channel_write_utf8()` 允许 `{NULL, 0}` 空文本视图，成功报告 0 字节且不改变位置。
- `c_channel_read()`/`c_channel_write()` 对零长度 NULL 数据在调用 stdio 前直接成功返回，避免未定义行为。
- `c_channel_read_line_utf8()` 到达 EOF 返回 `ENOENT`，且保持已有行指针与长度输出。
- `c_channel_write_utf8()` 遇到非法 UTF-8 输入返回 `EILSEQ`，且保持 `transferred` 与流位置。
- `c_channel_write_utf8()` 遇到非法字符集枚举返回 `EINVAL`，且保持 `transferred` 与流位置。
- `c_channel_read_line_utf8()` 遇到非法源编码返回 `EILSEQ`，且保持调用方的行指针和长度输出。
- `c_channel_open()` 和 `c_channel_open_fd()` 对非法模式或无效描述符返回 `EINVAL`，不创建 Channel。
- `c_file_mapping_open()` 对 NULL/不存在路径失败；空文件映射大小为 0、数据指针为 NULL；`c_file_mapping_free(NULL)` 安全无操作。
- `c_checksum_final()`、`c_checksum_sha1_final()` 和 `c_checksum_hmac_final()` 对 NULL digest 返回 `EINVAL`；`c_checksum_final_hex()` 参数失败时保持 `required` 输出。
- `c_charset_convert_with_error()` 要求非 NULL 的 `errorOffset`；非法源视图返回 `EINVAL`，且保持 `required` 与已有错误偏移。
- `c_random_next_uint32/uint64()`、`c_random_next_double/boolean()` 和 `c_random_int_range()` 在有效生成器但输出指针为 NULL 时返回 `EINVAL`。
- `c_plural_index()` 对非法 locale 视图或 NULL 输出索引返回 `EINVAL`，失败时保持已有索引值。
- MO 单复数及上下文单复数翻译入口校验 `msgid`/`msgidPlural` 的非零长度 NULL 视图，失败返回 `EINVAL` 且不覆盖 translation 输出。
- `c_mo_catalog_load()` 解析损坏数据失败时保持已有 catalog，且将非 NULL `errorOffset` 置为 0。
- `c_log_emit()`、`c_log_router_add/set_fatal_mask/get_fatal_mask/emit()` 对 NULL 回调、非法级别/字段/mask 或输出指针返回 `EINVAL`。
- `c_bookmark_file_load()` 解析损坏 XBEL 失败时保持已有 bookmark 条目和标题。
- `c_datetime_difference()` 对 NULL 输入或输出指针返回 `EINVAL`，失败时保持已有微秒差值。
- `CPathBuf` 拥有可变路径字符串，`push/pop` 只执行字符串拼接和末段移除，不访问文件系统。
- `c_path_buf_normalize()` 只执行纯字符串规范化：折叠 `.`、相对 `..` 和重复分隔符，绝对路径不越过根；失败保持原值。
- `c_path_basename()` 和 `c_path_dirname()` 返回路径分量的拥有型副本；空路径、根路径和尾分隔符按固定纯字符串规则处理。
- 当前文件与目录 API 不创建或读取符号链接；链接类型、跟随策略和 Windows reparse point 语义需后续独立设计。
- 当前 `c_file_size()` 只承诺普通文件；文件类型枚举与 follow/no-follow 查询需统一 POSIX/Windows 后端后再增加。
- 分隔符和绝对路径规则复用 `c_path_join()` 的当前平台语义；规范化、符号链接解析和文件系统校验不属于当前契约。
- 实现复用内部平台原子适配，仅依赖 C99、C Runtime 和必要的平台 API，不依赖系统 GLib。

### 2.8 Directory 迭代器

- `CDirectory` 持有平台目录句柄，支持打开、逐项读取和显式释放。
- `c_directory_next()` 过滤 `.`/`..`，返回名称只借用到下一次读取或释放前；迭代顺序不保证排序。
- `c_directory_create_with_mode()` 支持单层目录创建时指定 POSIX 权限模式；`c_directory_create()` 继续使用 0700 默认值，Windows 忽略 mode。
- `c_directory_create_parents_with_mode()` 将同样的权限模式用于递归创建的缺失目录；`c_directory_create_parents()` 继续使用 0700 默认值。
- `c_directory_rewind()` 将迭代器重置到首项之前；迭代器不允许并发调用。
- 迭代器不允许并发调用、不递归、不跟踪符号链接；需要稳定排序时使用 `c_directory_list()`。

### 2.9 临时文件

- `c_file_create_temp()` 使用平台安全创建机制创建并关闭空临时文件，返回调用方拥有的路径。
- 调用方负责使用后删除文件并使用 `c_free()` 释放路径；失败路径不写入输出参数并清理已创建文件。

#### 2.9.1 临时目录

- `c_directory_create_temp()` 使用平台原子创建机制创建唯一的空临时目录，返回调用方拥有的路径。
- POSIX 目录权限为 `0700`；调用方负责使用 `c_directory_remove()` 删除空目录并使用 `c_free()` 释放路径。
- 不递归清理目录内容；失败不改写输出参数，也不留下本 API 创建的目录。
- 当前不提供递归删除；递归清理涉及符号链接、Windows reparse point、路径竞态和部分失败语义，待独立设计。

### 2.10 文件重命名

- `c_file_rename()` 使用平台重命名语义，目标已存在时替换目标。
- 不承诺跨文件系统、断电持久化或符号链接解析的一致高级语义。

### 2.11 文件权限

- `c_file_set_mode()` 在 POSIX 使用权限位，在 Windows 仅映射可读/可写属性。
- `c_file_set_mode()` 对 NULL 路径返回 `EINVAL`。
- `c_file_get_mode()` 读取普通路径权限；POSIX 返回 `07777` 权限位，Windows 返回可读/可写映射。
- 不承诺跨平台权限位完全等价，也不递归修改目录或改变文件所有权。

### 2.12 Variant 类型签名

- `CVariantTypeSpec` 保存不可变、拥有型签名副本，当前支持 `b/x/t/s`、数组和 Tuple。
- Variant 当前另支持 `double`（签名 `d`），并接入 clib 自有文本/二进制 round-trip。
- Variant 当前还支持 byte/int16/uint16/int32/uint32/handle，以及经过纯字符串校验的 object-path/signature；
  新标量已接入 clib 自有文本/二进制 round-trip。
- 构造时校验完整签名并限制递归深度；Maybe、字典、Variant 包装和 GLib 二进制兼容暂不实现。

### 2.13 Wakeup

- `CWakeup` 封装平台可等待句柄，支持 signal、consume 和显式清理。
- POSIX 使用非阻塞 pipe，Windows 使用手动复位 Event；Context/MainLoop 集成和并发调用仍未承诺。

### 2.14 Poll

- `CPollFd`/`c_poll_wait()` 提供读写、错误、挂起事件和毫秒超时；POSIX 面向文件描述符，Windows 当前面向 socket。
- Poll 不拥有句柄，不允许并发修改同一描述符数组；Context/Source 集成留待后续。

### 2.15 Context Wakeup

- `CContext` 持有内部 Wakeup，并提供 `c_context_handle()`/`c_context_wakeup()`。
- wakeup 只唤醒等待者，不创建任务；MainLoop 的退出兼容路径仍投递内部空任务以保持原有 iteration 语义。
- `c_context_wakeup(NULL)` 和 `c_context_close(NULL)` 返回 false 并设置 `EINVAL`。
- thread-default 栈必须按压入逆序弹出；错误 Context pop 返回 `EINVAL` 且不改变当前栈顶。
- `c_context_close()` 可重复调用并保持成功；关闭后新的 `c_context_invoke()` 返回 `EPIPE`。
- `c_context_poll()` 返回前同步写回调用方 `revents`；无事件/超时时清为 0，Context wakeup 不计入返回数量。
- `c_context_release()` 仅允许当前线程释放已获取的 Context；未获取或重复 release 返回 `EPERM`。
- `c_context_pending()`、`c_context_is_owner()` 和 `c_context_is_closed()` 接收 NULL 时返回 false 并设置 `EINVAL`。
- `CMainLoop` 的 NULL 构造、运行、超时运行和 quit 参数返回 `EINVAL`；`c_main_loop_free(NULL)` 为幂等成功。
- `c_main_loop_free()` 在 loop 尚未 quit 时返回 `EBUSY`，quit 后才释放对象。

### 2.16 Custom Source

- `c_source_new_custom()` 创建绑定单个 Context 的手动 Source，`c_source_trigger()` 投递一次 dispatch。
- Custom Source 不自动轮询、不拥有句柄、不支持 attach/detach 或跨 Context 迁移；回调返回值不自动重复调度。
- `c_source_new_extended_full()` 支持注册 `CSourceDestroyNotify`；回调在 Source 的最后一个内部引用释放时执行，适合释放用户数据，不改变旧 `c_source_new_extended()`。Extended Source 创建后自动注册到绑定 Context，Context 空队列迭代会执行 prepare/query/check 并在 ready 时 dispatch；dispatch 返回 false 时自动解除 attached 状态。Poll 构造校验非负句柄、非空且受支持的事件集合；Timeout/Readable/Writable 等构造拒绝 NULL 回调。
- `c_source_query()` 统一执行 Extended Source 的 prepare/check 查询；`c_source_get_poll_fd()` 返回可读/可写/Poll Source 的句柄和事件快照，内建 readable/writable Source 额外报告 `C_POLL_ERR|C_POLL_HUP`，非 I/O Source 返回 `ENOTSUP` 且不改已有快照；非 Extended Source 的 `c_source_get_ready_time()` 返回 `EINVAL` 且不改输出。
- Extended Source 已 attach 时重复 attach、已 detach 时重复 detach 均返回 `EALREADY`，不改变 attached 状态。
- Source 的 NULL context/attached/poll/trigger/priority 查询或控制参数返回 `EINVAL`。
- Extended Source 的 `prepare/query/check` NULL 输出参数返回 `EINVAL`，且不修改其他调用方输出。
- 有效 Source 的 `get_ready_time/get_poll_fd/get_priority` NULL 输出参数返回 `EINVAL`。
- 非 Extended Source 不支持 `attach/detach/set_ready_time`，调用返回 `EINVAL`。
- 各类 Source 构造器收到 NULL Context 时返回 `EINVAL`，不创建对象或后台等待线程。
- 各类 Source 构造器收到 NULL 回调时返回 `EINVAL`，不创建对象或后台等待线程。
- DateTime 时区转换、时区缩写和 DST 查询收到 NULL 输出参数时返回 `EINVAL`。
- TimeZone 的 interval/transition/next-transition 多输出查询在任一输出 NULL 时返回 `EINVAL`，并保持其他输出。
- TimeZone 的 previous-transition 多输出查询在任一输出 NULL 时返回 `EINVAL`，并保持其他输出。
- TimeZone 的 transition count、offsets count、abbreviation 和 DST NULL 输出参数返回 `EINVAL`。
- DateTime 的 date/offset/utc_offset/iso_week 基础 getter NULL 输出参数返回 `EINVAL`。
- DateTime 的年月日、星期、时分秒和微秒标量 getter NULL 输出参数返回 `EINVAL`。
- Date 的年月日、weekday/day-of-year、周数和 Julian getter NULL 输出参数返回 `EINVAL`。
- Date 的 `struct tm` 与 format/format_iso8601 NULL 输出参数返回 `EINVAL`，且失败时保持已有输出。
- Date ISO-8601 解析允许 `errorOffset` 为 NULL；无效输入仍保持目标日期不变。
- Date `days_in_month` 与 format/format_iso8601 的 NULL 输出参数返回 `EINVAL`。
- Date `days_between` 的 NULL 或非法参数返回 `EINVAL`。
- Date `add_days` 的 NULL 参数返回 `EINVAL`，溢出或超出可表示日期范围返回 `ERANGE` 且保持日期。
- Date `add_years` 超出可表示日期范围返回 `ERANGE` 且保持对象。
- Date `add_months` 的 NULL 参数返回 `EINVAL`，范围溢出返回 `ERANGE` 且保持对象。
- DateTime `add_full` 的 NULL 参数返回 `EINVAL`，范围失败返回 `ERANGE` 且保持对象。
- DateTime today/now/Unix 构造与转换收到 NULL 目标参数时返回 `EINVAL`。
- DateTime week_numbering_year/week_of_year NULL 输出参数返回 `EINVAL`。
- DateTime Unix seconds/usec 转换及兼容别名的 NULL 输出参数返回 `EINVAL`。
- `c_source_new_poll()` 创建绑定单个 Context 的一次性 Poll Source，复用 `c_poll_wait()` 等待调用方提供的句柄，支持 IN/OUT/ERR/HUP；Poll Source 不拥有句柄，回调返回值不自动重复轮询。
- Readable/Writable 构造拒绝负句柄，Signal 构造拒绝零或越界信号号，并返回 `EINVAL`。
- 内建 readable/writable 和 custom Poll Source 的后台等待每 10ms 检查取消状态；`c_source_destroy()` 不关闭调用方句柄，空闲等待也会在一个短周期内结束。
每个导出函数使用 `C_API` 并放在 extern C 宏之间，各模块头不得重复展开
`#ifdef __cplusplus`。

### 2.2 基础内存 API

`<clib/memory.h>` 导出：

```c
C_API void* c_malloc (size_t size);
C_API void* c_calloc (size_t count, size_t size);
C_API void* c_realloc (void* ptr, size_t size);
C_API void  c_free (void* ptr);
```

四个函数直接调用当前平台的 `malloc`、`calloc`、`realloc` 和 `free`：

- 不特殊处理零长度分配。
- 不主动清除、保存或改写 `errno`。
- `c_realloc()` 完全继承系统 `realloc()` 的零长度行为。
- 非零长度的 `c_realloc()` 失败时原指针仍然有效。
- `c_free(NULL)` 是空操作。
- 不记录日志、不触发断言、不终止进程。

在受支持的托管平台上，`c_malloc()` 的结果可由 `free()` 释放，
`malloc()` 的结果也可由 `c_free()` 释放。交叉释放要求分配方和释放方使用
同一个 C Runtime。MSVC 动态库正式支持动态 CRT；不承诺两个独立静态 CRT
实例之间可以交叉释放。

M2 增加 `c_malloc_array()`、`c_calloc_array()` 和
`c_realloc_array()`，在调用 libc 前检查 `count * elementSize`；溢出返回
`NULL` 并设置 `EOVERFLOW`，realloc 失败时原指针保持有效。
`c_memdup()` 复制非空内存并返回 libc 兼容缓冲区；零长度复制返回 `NULL`
表示有效空副本，非零长度的空输入设置 `EINVAL`。`c_memzero()` 对普通内存
清零，但不提供不可被编译器消除的密钥安全擦除保证。

### 2.3 版本 API

首个版本为 `0.1.0`。版本号只在 CMake 中分别定义主版本号、次版本号和
小版本号，再拼接后传给 `project()`。CMake 不使用 `version.h.in`，而是
通过 `file(GENERATE)` 直接生成自包含的
`${PROJECT_BINARY_DIR}/include/clib/version.h`；使用常规 `build/` 目录时
即为 `build/include/clib/version.h`。安装时使用该生成文件。

`<clib/version.h>` 同时提供编译期版本宏和运行时查询函数：

```c
#define C_VERSION_MAJOR 0
#define C_VERSION_MINOR 1
#define C_VERSION_PATCH 0
#define C_VERSION_STRING "0.1.0"

C_API uint32_t    c_version_major (void);
C_API uint32_t    c_version_minor (void);
C_API uint32_t    c_version_patch (void);
C_API const char* c_version_string (void);
```

三个 CMake 版本变量同时用于：

- 组成传给 `project()` 的 `0.1.0`。
- 作为私有编译宏 `C_BUILD_VERSION_MAJOR`、`C_BUILD_VERSION_MINOR` 和
  `C_BUILD_VERSION_PATCH` 传给 `clib_static`、`clib_shared`，供
  `version.c` 实现运行时查询。
- 生成 `C_VERSION_MAJOR`、`C_VERSION_MINOR`、`C_VERSION_PATCH` 和
  `C_VERSION_STRING`。
- 设置库文件版本和 CMake package version。

安装后的 `version.h` 不依赖 target 编译宏，直接使用编译器的调用方也能
获得完整版本信息。版本函数不会失败；`c_version_string()` 返回静态只读
字符串，调用方不得修改或释放。版本信息不使用公共全局变量，避免增加
数据符号 ABI。

### 2.4 Checked arithmetic

`<clib/checked-math.h>` 为 `uint32_t`、`uint64_t` 和 `size_t` 分别提供加法
与乘法检查。成功返回 `0` 并写入结果；溢出返回 `-1` 并设置
`errno = EOVERFLOW`；结果指针为 `NULL` 时返回 `-1` 并设置
`errno = EINVAL`。所有失败路径保持输出值不变。

这些函数是容量、字节数和索引计算的统一入口。内部实现不得先执行可能溢出
的表达式再检查结果。

### 2.5 返回值与错误

| 返回类型 | 成功 | 失败 |
|----------|------|------|
| 指针 | 有效指针 | `NULL` |
| `int` | `0` | `-1` |
| `bool` | `true` 或 `false` | 仅表达真假，不报告失败 |

零长度 `c_malloc()`、`c_calloc()` 和 `c_realloc()` 直接透传 libc，是指针
规则的例外：系统可以用 `NULL` 表示一次有效零长度结果。

可恢复失败通过 `errno` 分类：

- `ENOMEM`：内存不足。
- `EINVAL`：可检测的无效参数。
- `ERANGE`：索引或数值范围错误。
- `EOVERFLOW`：大小或数量计算溢出。

成功后的 `errno` 未指定，只能在函数报告失败后读取。正式支持的端口必须
提供这些错误码。悬空或伪造对象指针、重复释放、不兼容分配器指针及无同步
并发修改同一可变对象仍属于契约之外的未定义行为。

所有 `c_xxx_free(NULL)` 是空操作。要求有效对象的查询和引用操作不得把
`NULL` 静默解释为正常对象。

### 2.6 引用计数与引用块

`<clib/ref-count.h>` 定义 `CRefCount` 和 `CAtomicRefCount`，两者都是固定
4 字节的 `uint32_t` ABI 存储。初始化值为 1；递减最后一个引用时返回
`true`；达到 `UINT32_MAX` 后保持饱和并视为进程生命周期引用。

普通引用计数只允许由一个线程或在调用方同步下使用。原子引用计数通过
`src/internal/portability/` 实现顺序一致的跨线程操作，不在公共 ABI 暴露
C11 或编译器原子类型。初始化期间不得并发访问；计数归零后再次操作、直接
篡改活跃计数或混用普通/原子 API 属于契约外错误。

`<clib/rc-box.h>` 在调用方可直接使用的 payload 前保存私有引用头，分别
提供普通和原子的 allocate、zero、duplicate、ref、unref、unref-full 与
size 操作。payload 对 C99 基础类型保持适当对齐，头大小和布局不进入公共
ABI；请求为 0 设置 `EINVAL`，头与 payload 总大小溢出设置 `EOVERFLOW`。

`unref_full` 的 `CDestroyNotify` 仅在最后一个引用上调用一次，回调接收
payload，回调返回后 clib 释放整块内存。普通与原子引用块不得混用；原子
版本只保证引用生命周期并发安全，不自动同步调用方对 payload 内容的读写。

### 2.7 CBytes

`<clib/bytes.h>` 提供原子引用计数的不可变 `CBytes`。`new` 复制数据；
`new_take` 仅成功时接管 libc 兼容缓冲区；`new_static` 长期借用静态数据；
`new_with_destroy` 仅成功时接管 data/userData 生命周期，并在最后一个引用
释放的线程调用一次自定义回调。非零大小要求非空数据，空 bytes 允许数据为
`NULL`。

`c_bytes_data()` 返回只读借用指针，`c_bytes_size()` 返回固定字节数。引用
操作跨线程安全，数据内容在对象发布后不得修改；引用安全不自动同步调用方
对外部 custom/static 数据的违规写入。

`c_bytes_slice()` 不复制数据，并把嵌套 slice 折叠为对根对象的直接引用；
越界设置 `ERANGE`。`c_bytes_region()` 同时检查元素乘法、结束偏移和边界，
参数无效设置 `EINVAL`，溢出或越界设置 `ERANGE`。hash、equal 和 compare
都按完整无符号字节序列工作。

`c_bytes_unref_to_data()` 以状态和两个输出参数区分空数据与失败。唯一且由
libc 兼容分配器持有的数据直接零拷贝转移；其他来源先复制。只有成功时才
消费传入引用并写输出，返回缓冲区使用 `free()` 或 `c_free()` 释放。

### 2.8 CRefString

`<clib/ref-string.h>` 提供不透明、原子引用计数的 `CRefString`。普通构造复制
NUL 结尾字符串；显式长度构造按完整字节复制、允许内嵌 NUL，并额外追加一个
终止 NUL。getter 返回的借用数据在任一引用存活期间有效，equal 按完整长度
和字节比较，不以首个 NUL 截断。

`c_ref_string_intern()` 以完整字节串为键。全局开放寻址表只保存弱指针，并由
私有原子锁同步 lookup/ref 与最后 unref/remove；对象存活期间返回同一实例，
最后引用释放时移除条目，空表同时释放。引用和 intern 跨线程安全；当前全局
自旋锁在极端争用下仍是后续性能基准与优化点。

### 2.9 Quark 与 CError

`CQuark` 是进程内稳定的非零字符串 ID。`c_quark_from_string()` 复制输入，
`c_quark_from_static_string()` 长期借用调用方保证进程生命周期有效的输入；
相同字节串始终得到相同 ID。`c_quark_try_string()` 只查询不创建。
`c_quark_to_string()` 返回进程生命周期有效的只读借用字符串。Quark 表允许
多线程并发 intern；内部表和保存的字符串故意保留到进程退出。

`CError` 是单一所有者的不透明错误链，错误域使用 `CErrorDomain`（即
`CQuark`），错误代码使用 `int32_t`。消息由对象复制持有，getter 返回的
消息和 cause 都是借用值。`c_error_copy()` 深拷贝整条原因链；
`c_error_free()` 和 `c_error_clear()` 迭代释放，深链不会递归耗尽栈。

双层错误模型约定：

- 业务函数先以 `0/-1` 报告结果，失败时设置 `errno`。
- 调用方需要详情时传入空的 `CError**`；不需要时传入 `NULL`。
- `c_error_set()` 只写入空位置，`c_error_wrap()` 成功后接管原错误并把它
  作为 cause，`c_error_propagate()` 成功后接管 source。
- 创建或包装详情本身失败时返回 `-1`，保持已有错误位置和所有权不变。
- `CError` 对象本身不提供并发修改；只读访问可由调用方在生命周期同步后
  跨线程进行。

### 2.10 CDataSet 关联数据

`CDataSet` 使用调用方保证稳定的 `const void*` 位置和 `CQuark` 键关联借用数据。
`c_dataset_set_data_full()` 支持可选析构回调；同键替换、移除和显式
`c_dataset_destroy()` 都只在内部锁外执行旧值析构，析构回调可以重入关联 API。
`c_dataset_foreach()` 先复制键/数据快照再解锁回调，因此回调可重入；快照中的数据仍
是借用值，调用方必须自行同步其与并发移除之间的生命周期。

关联表使用全局自旋锁保护位置记录和 quark 查找，不注册 `atexit` 清理。显式 destroy
是关联项析构的公共生命周期入口；进程退出时未显式清理的表内存由运行时回收，库不承诺
执行其用户析构回调。

### 2.11 CHook 回调链

`CHookList` 和 `CHook` 都是不透明对象。列表拥有 Hook 的一份引用；调用方如需跨越
列表修改或调用生命周期保存节点，必须显式 `c_hook_ref()`，并以 `c_hook_unref()` 配对。
`c_hook_destroy()` 只摘除 active Hook，调用栈临时引用和外部引用释放后才执行数据析构，
因此回调可以销毁自身或后续 Hook。

普通 Hook 和检查型 Hook 可共存：普通 invoke 只调用普通 Hook，check invoke 只调用检查型
Hook，返回 false 的检查型 Hook 会被摘除。调用中追加的新 Hook 不进入当前调用；
`mayRecurse=false` 屏蔽同列表嵌套 invoke，`true` 才允许递归。HookList 不提供线程安全，
列表释放不得与回调并发或在回调中执行。

### 2.12 CAlgorithm 排序与搜索

`c_sort()` 对连续数组执行就地 `qsort()`，`c_binary_search()` 对已排序连续数组执行
迭代二分查找。两者都复用 `CCompareFunc`，检查元素大小、数组指针、比较器和字节偏移
溢出；空数组排序允许 base 为 NULL。二分查找命中时写入下标，未命中不修改输出。
排序稳定性和比较器合法性由调用方/底层 libc 契约决定。

### 2.13 CBase64 编解码

`c_base64_encode()` 将带长度的二进制数据编码为标准 Base64 文本并追加 NUL；
`c_base64_decode()` 将显式长度的规范 Base64 文本还原为二进制数据。两者使用调用方
缓冲区和 `required` 输出长度，容量不足返回 `ERANGE`，整数溢出返回 `EOVERFLOW`。
解码只接受标准字母表、规范 `=` 填充和无空白文本，不会在格式无效时写入输出。

### 2.14 CSHA256 摘要

`c_checksum_md5()`、`c_checksum_sha1()`、`c_checksum_sha384()`、`c_checksum_sha512()`、`c_checksum_crc32()` 和 `c_checksum_sha256()` 使用标准压缩函数计算一次性摘要，分别输出固定 16/20/48/64/4/32 字节；CRC32 输出 IEEE 标准值的大端字节序。输入使用显式长度，空输入有效；输出由调用方提供，函数不分配内存。MD5/SHA-1 仅用于兼容已有格式或协议。SHA-1 另提供专用上下文；`CChecksum` 提供覆盖六种算法的统一 update/final/reset/copy/free 接口，六种算法上下文均按块增量计算，空消息和 `final` 重复查询不改变上下文，`reset` 保留算法类型，`copy` 产生独立分支。`c_checksum_final_hex()` 将当前摘要输出到调用方缓冲区，`c_checksum_get_string()` 返回当前摘要的小写十六进制拥有型字符串，两者都不结束上下文。`c_checksum_hmac_sha256()` 使用同一 SHA-256 核心计算一次性 HMAC，支持任意长度密钥和输入。

### 2.15 CUuid UUID

`c_uuid_parse()` 严格解析 36 字节的 `8-4-4-4-12` UUID 文本，接受大小写十六进制并将结果
保存为固定 16 字节值；`c_uuid_format()` 输出小写规范文本。`c_uuid_generate_v4()` 使用
调用方提供的 `CRandom` 填充 UUID v4 的版本和变体位，不维护全局随机状态，也不承诺密码学安全。

### 2.16 UTF-8

`c_utf8_validate()` 和 `c_utf8_validate_with_error()` 按显式长度检查完整字节视图，后者报告首个错误偏移；接受空视图，拒绝无效起始字节、续字节错误、
过长编码、UTF-16 代理项、超出 U+10FFFF 和截断序列。`c_utf8_decode()` 和 `c_utf8_encode()`
分别完成视图开头的单码点解码与调用方缓冲区编码，`c_utf8_count()` 统计完整视图的码点数量，
`c_utf8_next()` 和 `c_utf8_previous()` 按边界偏移双向安全遍历码点；`c_utf8_grapheme_next()` 从合法的码点起始偏移返回下一个
Extended Grapheme Cluster 结束偏移，覆盖 UAX #29 的 CRLF、控制符、Hangul、Extend/ZWJ、SpacingMark、Prepend、
Extended_Pictographic ZWJ、Regional Indicator 和 GB9c（Indic Conjunct Break）规则；`c_utf8_word_next()` 按 Unicode 17.0.0 Word_Break 规则返回下一个单词边界，`c_utf8_sentence_next()` 按 Unicode 17.0.0 Sentence_Break 规则返回下一个句子边界。全部接口均不分配内存。
Unicode 属性、正规化和句子边界已在本模块提供，非 UTF-8 字符集转换仍不在当前切片内。

### 2.17 Unicode 标量值

`c_unicode_is_scalar()` 判断码点是否位于 U+0000..U+10FFFF 且不属于 UTF-16 代理项范围；
`c_unicode_is_noncharacter()` 判断 U+FDD0..U+FDEF 和各平面末尾两个保留非字符；
`c_unicode_is_whitespace()` 覆盖规范 White_Space 集合，`c_unicode_is_pattern_whitespace()` 覆盖
Pattern_White_Space 集合，`c_unicode_is_bidi_control()` 覆盖 Bidi_Control 集合，`c_unicode_is_deprecated()` 覆盖 Deprecated 集合，`c_unicode_is_logical_order_exception()` 覆盖 Logical_Order_Exception 集合，`c_unicode_is_prepended_concatenation_mark()` 覆盖 Prepended_Concatenation_Mark 集合，`c_unicode_is_hex_digit()` 覆盖 Hex_Digit 集合，`c_unicode_is_ascii_hex_digit()` 覆盖 ASCII_Hex_Digit 集合，`c_unicode_is_hyphen()` 覆盖 Hyphen 集合，`c_unicode_is_quotation_mark()` 覆盖 Quotation_Mark 集合，`c_unicode_is_modifier_combining_mark()` 覆盖 Modifier_Combining_Mark 集合，`c_unicode_is_other_id_start()` 覆盖 Other_ID_Start 集合，`c_unicode_is_other_id_continue()` 覆盖 Other_ID_Continue 集合，`c_unicode_is_other_default_ignorable()` 覆盖 Other_Default_Ignorable_Code_Point 集合，`c_unicode_is_ids_binary_operator()` 覆盖 IDS_Binary_Operator 集合，`c_unicode_is_ids_trinary_operator()` 覆盖 IDS_Trinary_Operator 集合，`c_unicode_is_ids_unary_operator()` 覆盖 IDS_Unary_Operator 集合，`c_unicode_is_other_uppercase()` 覆盖 Other_Uppercase 集合，`c_unicode_is_other_lowercase()` 覆盖 Other_Lowercase 集合，`c_unicode_is_soft_dotted()` 覆盖 Soft_Dotted 集合，`c_unicode_is_regional_indicator()` 覆盖 Regional_Indicator 集合，`c_unicode_is_unified_ideograph()` 覆盖 Unified_Ideograph 集合，`c_unicode_is_radical()` 覆盖 Radical 集合，`c_unicode_is_ideographic()` 覆盖 Ideographic 集合，`c_unicode_is_dash()` 覆盖 Dash 集合，`c_unicode_is_control()` 覆盖 Cc 控制字符
范围，`c_unicode_is_format()` 覆盖 Cf 格式字符范围，`c_unicode_is_private_use()` 覆盖 BMP 和两个补充私用区，
`c_unicode_get_digit_value()` 覆盖 Unicode 17.0.0 的 Nd 范围并返回 0..9 数值，
`c_unicode_is_line_break()` 判断 LF、VT、FF、CR、NEL、LS 和 PS 硬换行码点，
`c_unicode_is_variation_selector()` 判断 BMP 与补充区变体选择符，`c_unicode_is_join_control()`
判断 U+200C/U+200D，`c_unicode_is_default_ignorable()` 覆盖 Unicode 17.0.0 的
Default_Ignorable_Code_Point 范围。

本切片同时提供 `c_unicode_is_id_compat_math_start()`、`c_unicode_is_id_compat_math_continue()` 和 `c_unicode_is_extender()`，覆盖 Unicode 17.0.0 的 ID_Compat_Math_Start、ID_Compat_Math_Continue 与 Extender 集合。
此外提供 `c_unicode_is_other_grapheme_extend()`，覆盖 Other_Grapheme_Extend 集合。
同时提供 `c_unicode_is_sentence_terminal()`，覆盖 Sentence_Terminal 集合。
`c_unicode_category()` 使用 Unicode 17.0.0 `UnicodeData.txt` 的压缩范围表查询 General_Category，未分配码点返回 `C_UNICODE_CATEGORY_Cn`。
`c_unicode_to_uppercase()`、`c_unicode_to_lowercase()` 和 `c_unicode_to_titlecase()` 使用 Unicode 17.0.0 的简单大小写映射；多码点映射保持单码点 API 的原值。
`c_unicode_is_pattern_syntax()` 覆盖 Unicode 17.0.0 Pattern_Syntax 集合。
`c_unicode_is_terminal_punctuation()` 覆盖 Unicode 17.0.0 Terminal_Punctuation 集合。
`c_unicode_is_other_math()` 覆盖 Unicode 17.0.0 Other_Math 集合。
`c_unicode_is_other_alphabetic()` 覆盖 Unicode 17.0.0 Other_Alphabetic 集合。
`c_unicode_is_diacritic()` 覆盖 Unicode 17.0.0 Diacritic 集合。
`c_unicode_combining_class()` 查询 Unicode 17.0.0 Canonical_Combining_Class 数值，为正规化排序提供基础数据。
`c_unicode_decompose()` 提供递归规范分解和兼容分解，并覆盖 Hangul 算法分解；容量不足时返回所需码点数量。
`c_unicode_compose()` 提供规范二码点组合，并覆盖 Hangul 算法组合。
`c_unicode_normalize()` 提供 UTF-8 文本的 NFD、NFC、NFKD 和 NFKC 转换，输出使用调用方缓冲区且不附加 NUL。
`c_unicode_line_break_class()` 查询 Unicode 17.0.0 Line_Break 类别，未覆盖值返回 XX。
`c_unicode_east_asian_width()` 查询 Unicode 17.0.0 East_Asian_Width 类别，未覆盖值返回 N。
`c_unicode_bidi_class()` 查询 Unicode 17.0.0 Bidi_Class 类别，未覆盖值返回 L。
`c_unicode_script()` 查询 Unicode 17.0.0 Scripts 类别，未覆盖值返回 UNKNOWN。
`c_unicode_grapheme_break_class()` 查询 Unicode 17.0.0 Grapheme_Cluster_Break 类别，未覆盖值返回 OTHER；Hangul L/V/T/LV/LVT 使用规范算法判定。
`c_unicode_is_extended_pictographic()` 查询 Unicode 17.0.0 Extended_Pictographic 属性，使用静态范围表判断。
`c_unicode_indic_conjunct_break_class()` 查询 Unicode 17.0.0 Indic_Conjunct_Break 类别，未覆盖值返回 NONE。
`c_unicode_word_break_class()` 查询 Unicode 17.0.0 Word_Break 类别，未覆盖值返回 OTHER。
`c_unicode_sentence_break_class()` 查询 Unicode 17.0.0 Sentence_Break 类别，未覆盖值返回 OTHER。

### 2.18 基础字符集转换

`c_charset_convert()` 在 ASCII、ISO-8859-1、ISO-8859-2、ISO-8859-5、ISO-8859-7、ISO-8859-9、ISO-8859-15、UTF-8、UTF-16LE/BE、UTF-32LE/BE、Windows-1252 和 Windows-1251 之间转换完整字节视图。ASCII、ISO-8859-1/2/5/7/9/15、Windows-1252 和 Windows-1251 使用单字节映射，UTF-8/UTF-16/UTF-32 使用严格的 Unicode 标量值编码；UTF-16/UTF-32 使用显式固定端序且不自动处理 BOM。目标无法表示码点或代码页输入为未定义字节时返回 `EILSEQ`，容量不足返回 `ERANGE` 并写入所需字节数，失败时不写入目标缓冲区；非法编码参数返回 `EINVAL` 且保留输出参数。`c_charset_convert_with_error()` 在 `EILSEQ` 时额外报告首个源字节错误偏移，其他失败不改错误偏移。接口不依赖 locale，不支持其他平台代码页。

### 2.19 简单 glob 匹配

`c_glob_match()` 按原始字节视图匹配简单模式：`*` 匹配任意长度字节序列，`?` 匹配单个字节，`[]` 支持字符和范围，`!`/`^` 支持否定字符类，反斜杠用于转义。接口不依赖 locale 或 Unicode，不分配内存；非法转义、空字符类和逆序范围返回 `EILSEQ`。

`CGlobPattern` 在创建时复制并校验模式，支持复制、相等比较和重复匹配；对象不借用输入，也不引入 locale、Unicode 或文件系统语义。

### 2.20 URI 通用解析与 percent 编解码

`c_uri_parse()` 解析 RFC 3986 URI reference 的 scheme、authority、path、query 和 fragment，并通过布尔字段区分组件未定义与空组件。返回值全部借用输入视图，不分配内存、不解析具体 scheme 语义。`CUriObject` 提供复制输入文本的拥有型对象、组件查询、authority 的 user-info/host/port 查询、query 参数迭代、复制、序列化和基础 reference resolve；对象释放后其组件视图失效。`c_uri_percent_encode()` 仅保留 unreserved 字节，`c_uri_percent_decode()` 严格校验 `%HH`，容量不足返回 `ERANGE` 并写入所需字节数。

`c_uri_to_string()` 按 `CUri` 存在性标志重组组件并返回拥有型 NUL 终止字符串；不执行规范化、percent 编码或相对 URI 解析。

### 2.21 ASCII 主机名校验

`c_hostname_validate()` 校验不依赖 locale 或 DNS 的 ASCII hostname：标签使用 LDH 字节，首尾必须为字母或数字，单标签最多 63 字节，名称主体最多 253 字节；调用方可选择允许单个末尾根点。接口不执行 IDN 转换和网络查询，并报告首个错误偏移。

`c_system_get_user_name()`、`c_system_get_real_name()`、`c_system_get_home_dir()`、`c_system_get_temp_dir()`、`c_system_get_current_dir()`、`c_system_get_codeset()`、`c_system_get_charset()`、`c_system_get_console_charset()`、`c_system_get_language_names()`、`c_system_get_language_names_with_category()`、`c_system_get_locale_variants()`、`c_system_get_host_name()`、`c_system_get_num_processors()` 以及用户数据/配置/缓存/runtime/state、系统数据/配置目录、OS metadata 和 `c_system_get_user_special_dir()` 查询返回本次系统查询的拥有型副本或标量结果；language names、locale variants、system data dirs 和 system config dirs 列表的 count 输出可为 NULL，返回的 NULL 终止数组可用 `c_strfreev()` 释放；`c_get_*` 便利层覆盖同类用户/主机信息、处理器数量、charset、语言名称、带 category 的语言名称、locale variants、用户目录、系统目录、OS info、special dir、程序/应用名和 PATH 查找入口并直接转发到 `c_system_*`。POSIX 支持 passwd GECOS 首字段回退、XDG 默认回退、`user-dirs.dirs` 查询、DESKTOP 特殊目录缺失时回退 `$HOME/Desktop`、os-release 文件回退、`nl_langinfo(CODESET)` 和 `sysconf(_SC_NPROCESSORS_ONLN)`，特殊目录仅展开 `$HOME` 前缀，runtime 缺少环境变量时返回 `ENOENT`，Windows 映射 APPDATA/LOCALAPPDATA/PROGRAMDATA 并通过 `GetSystemInfo()` 查询处理器数量，OS metadata 和特殊目录查询返回 `ENOTSUP`。`c_system_get_num_processors()` 无法查询时保守返回 1；`c_system_get_charset()` 额外返回 UTF-8 判定；`c_system_get_program_name()`/`c_system_get_application_name()` 返回进程内名称副本，应用名未设置时回退程序名，名称状态由平台互斥保护；`c_system_set_program_name_once()`/`c_set_program_name_once()` 仅在程序名尚未设置时初始化并返回 true，已设置时不覆盖并返回 false，NULL 只执行 once 检查，空字符串返回 `EINVAL`；`c_system_find_program_in_path()` 按 PATH 顺序返回普通文件路径，程序名为绝对路径时返回原路径副本，包含目录分隔符的相对路径通过当前工作目录拼成绝对路径后返回；`c_system_get_language_names_with_category()` 按 `LANGUAGE`、`LC_ALL`、指定 category、`LANG` 的优先级读取第一个非空 locale 列表，按冒号拆分并展开 X/Open 组件降级变体，结果去重且始终追加 `C` fallback，`c_system_get_language_names()` 使用 `LC_MESSAGES` 作为默认 category；`c_system_get_locale_variants()` 返回 X/Open 组件降级列表。不修改环境、不创建目录、不验证目录存在性；自动名称推断、版本解析、目录服务、shell/PATHEXT 解析、目录切换、字符转换、语言协商、locale 别名和 runtime 权限检查、特殊目录缓存暂不实现。
`c_bit_nth_lsf()`、`c_bit_nth_msf()` 和 `c_bit_storage()` 提供无状态位扫描与位宽计算；不分配内存、不改变 bit-lock ABI，不提供位集合容器。
`c_format_size()` 使用十进制 SI 单位格式化字节数，小值保留 byte 单复数，大值使用一位小数和 UTF-8 不换行空格；不实现 IEC、bit 或本地化格式。
`c_format_size_full()` 支持 `C_FORMAT_SIZE_LONG_FORMAT`、`C_FORMAT_SIZE_IEC_UNITS`、`C_FORMAT_SIZE_BITS`、`C_FORMAT_SIZE_ONLY_VALUE` 和 `C_FORMAT_SIZE_ONLY_UNIT`；输出 flags 互斥，未知组合返回 `EINVAL`，字节转位溢出返回 `ERANGE`，不实现本地化分组、翻译和可配置精度。
`c_format_size_for_display()` 保留旧式 1024 进制 `KB`/`MB` 等后缀，与新式 `KiB` IEC 输出分开；不提供 flags、bit 单位或本地化格式。
`c_parse_debug_string()` 使用 `CDebugKey` 数组解析调试名称，支持多分隔符、ASCII 大小写不敏感匹配、`all` 反选和 `help` 输出；未知项忽略且不分配内存。
`c_snprintf()`/`c_vsnprintf()` 提供有界格式化，返回所需长度并保证可用容量内 NUL 终止；支持容量为零测量，不引入自定义 printf 语法或 locale 状态。
`c_nullify_pointer()` 仅清空调用方指针位置，不释放或转移原指针；与 `c_clear_pointer()`、`c_steal_pointer()` 的所有权语义保持区分。

`c_atexit()` 使用 ISO C `atexit()` 注册无参数退出回调。回调由调用方拥有，不能取消；NULL 参数返回 `-1/EINVAL`，注册失败返回 `-1/EIO`。只承诺正常进程退出路径，不承诺 `_Exit()`、异常终止或信号终止执行回调。

### 2.22 PCRE2 UTF-8 正则

`c_regex_new()`、`c_regex_new_full()`、`c_regex_match()`、`c_regex_match_from()`、`c_regex_match_captures()` 和 `c_regex_match_captures_from()` 使用仓库内私有静态 PCRE2 10.47 8-bit 库，按 UTF-8/UCP 语义编译并匹配；`c_regex_new()` 保持默认 flags，`c_regex_new_full()` 支持 caseless、multiline、dotall 和 extended。`c_regex_match_from()` 与 `c_regex_match_captures_from()` 从指定 UTF-8 字节边界开始匹配，偏移可等于文本长度，偏移在多字节字符中间返回 `EILSEQ`。`c_regex_get_pattern()` 返回编译 pattern 借用视图，`c_regex_get_capture_count()` 返回不含完整匹配的捕获组数量，`c_regex_get_string_number()` 按命名捕获组查询编号，未知名称返回 `ENOENT` 且不改输出参数。`c_regex_escape_string()` 将有效 UTF-8 文本转为字面量正则 pattern，转义 PCRE 元字符并把内嵌 NUL 写为 `\\x{0}`。编译错误返回 `EILSEQ` 和错误偏移，输入 UTF-8 无效同样返回 `EILSEQ`。匹配上下文设置固定 match/depth/heap 上限，资源耗尽返回 `ERANGE`。捕获范围使用文本字节偏移，`captures[0]` 是完整匹配，未参与匹配的可选捕获使用 `SIZE_MAX`；`CRegexMatchInfo` 始终复制输入文本，有匹配时复制编译模式并拥有捕获结果，`c_regex_match_info_new_from()` 从指定 UTF-8 字节边界创建结果对象，`c_regex_match_info_get_subject()` 返回对象持有的原始输入借用视图，无匹配结果时也可查询原文；支持按索引或命名组读取借用视图，也支持复制单个、命名或全部捕获为拥有型字符串，`c_regex_match_info_fetch_all()` 的 count 输出可为 NULL，返回 NULL 终止数组可用 `c_strfreev()` 释放，并可通过 `c_regex_match_info_fetch_pos()`/`fetch_named_pos()` 直接读取捕获字节位置，未参与匹配的捕获复制为空字符串且位置返回 `SIZE_MAX`；`c_regex_match_info_expand_references()` 按当前匹配展开 `\\0`、`\\1`、`\\g{1}` 和 `\\g{name}`，失败时不修改输出参数；可在正则对象释放后通过 `c_regex_match_info_next()` 继续迭代。`c_regex_check_replacement()` 检查当前支持的 replacement 引用语法并报告是否含引用。`c_regex_replace()` 对全部匹配执行替换，支持同一组反向引用，未参与匹配的组替换为空；`c_regex_replace_from()` 从指定 UTF-8 字节边界开始替换并保留起始偏移前文本；`c_regex_replace_literal()` 对全部匹配执行 UTF-8 字面量替换，不展开 replacement 中的反向引用；`c_regex_replace_literal_from()` 从指定 UTF-8 字节边界开始执行字面量替换；`c_regex_split()` 返回拥有型字符串向量，count 输出可为 NULL，返回 NULL 终止数组可用 `c_strfreev()` 释放，并在成功转移后释放内部 Builder，失败时不修改输出参数；`c_regex_split_from()` 从指定 UTF-8 字节边界开始分割，起始偏移前文本不进入结果；这些接口均不暴露 PCRE2 对象或系统依赖符号。

### 2.23 严格 IDNA2008 ToASCII

`c_idna_to_ascii()` 和 `c_idna_to_unicode()` 按 Unicode 17.0.0 IDNA2008 派生属性执行 UTF-8 U-label 与 ASCII A-label 转换，包含 NFC、PVALID/上下文类别、连字符、前导组合标记、RFC 5893 Bidi、Punycode、标签/域名长度和 UTS #46 四种分隔符识别。ToUnicode 会验证 A-label 的 Punycode 往返一致性。`c_idna_uts46_to_ascii()` 和 `c_idna_uts46_to_unicode()` 提供基于内置 Unicode 17.0.0 `IdnaMappingTable.txt` 的非过渡映射兼容接口；ToUnicode 映射后复用严格 IDNA2008 校验。输出使用调用方缓冲区，容量不足返回 `ERANGE` 并报告所需长度；接口不执行 DNS，不依赖 ICU/libidn/locale。

### 2.24 CScanner 词法扫描

`c_scanner_set_skip_characters()` 可替换默认的空格、制表、回车和换行跳过集合。
`c_scanner_set_scan_hex_dollar()` 可选开启 `$FF` 形式的十六进制整数。

`c_checksum_final_hex()` 将六种通用摘要上下文的当前结果输出为小写十六进制文本，支持容量查询和 `ERANGE` 截断语义；`c_checksum_get_string()` 返回同一内容的拥有型字符串。
`c_scanner_set_integer_as_float()` 可选将整数 token 返回为浮点 token。
`c_scanner_set_identifier_as_string()` 可选将标识符 token 返回为字符串 token。
`c_scanner_peek()` 使用当前配置非消费式预读下一 token；成功、EOF 和错误结果均不推进原 scanner 的位置、行列或 finished 状态。
`c_scanner_get_position()` 查询当前扫描游标的 byte offset 与 1-based 行列，输出参数均可为 NULL。

`CScanner` 借用 UTF-8 输入视图，不复制输入；`c_scanner_next()` 输出带字节范围、1-based 行列和数值字段的 token，当前支持 EOF、错误、标识符、整数、浮点数、字符串、字符和单字节符号；`c_scanner_is_finished()` 在 EOF 或错误终止后报告扫描结束。空白默认跳过，可通过 `c_scanner_set_skip_whitespace()` 关闭；`#` 单行注释和 `/* */` 多行注释默认跳过，`//` C++ 风格单行注释可显式开启；整数默认识别十进制、`0b` 二进制、`0o` 八进制和 `0x` 十六进制，可通过 `c_scanner_set_number_bases()` 独立关闭后三种进制；浮点扫描默认开启，可通过 `c_scanner_set_scan_float()` 关闭；单引号和双引号字符串可通过 `c_scanner_set_scan_strings()` 独立关闭；标识符扫描默认开启，可通过 `c_scanner_set_scan_identifier()` 关闭；符号表匹配默认开启，可通过 `c_scanner_set_scan_symbols()` 关闭；反斜杠字符转义默认开启，可通过 `c_scanner_set_scan_character()` 关闭；标识符连字符默认开启，可通过 `c_scanner_set_identifier_dash()` 关闭。符号表默认大小写敏感，可通过 `c_scanner_set_case_sensitive_symbols()` 关闭并启用 ASCII 大小写折叠；默认符号作用域为 0，可通过 `c_scanner_set_scope()` 切换并用 `c_scanner_get_scope()` 查询，符号增删查和扫描匹配都限定当前 scope，同名符号可在不同 scope 独立存在；`c_scanner_set_scope_0_fallback()` 默认关闭，开启后当前非 0 scope 的 `c_scanner_lookup_symbol()` 与 token 符号匹配会在当前 scope 未命中时回退 scope 0。输入、数值、转义和未闭合结构错误终止扫描并保留错误 token。`c_scanner_add_symbol()`/`c_scanner_remove_symbol()` 可增删当前 scope 内带 `symbolValue` 的 `SYMBOL` token，重复注册更新值，删除不存在的符号返回 `ENOENT`；`c_scanner_lookup_symbol()` 按当前 scope、fallback 配置和大小写配置查询已注册符号值，未命中返回 `ENOENT` 且不改输出；`c_scanner_scope_add_symbol()`、`c_scanner_scope_remove_symbol()` 和 `c_scanner_scope_lookup_symbol()` 可对指定 scope 增删查符号且不改变当前扫描 scope，也不应用 scope 0 fallback；`c_scanner_scope_foreach_symbol()` 遍历指定 scope 的符号名和值且不改变当前扫描 scope，也不应用 scope 0 fallback；未注册标识符保持原语义。扫描器不执行文件/环境访问，不依赖 locale 或第三方库。

### 2.25 所有权词汇

| 形式 | 所有权语义 |
|------|------------|
| `new` | 创建新对象；需要保存的输入数据默认复制 |
| `copy` | 创建独立深拷贝 |
| `take` | 成功时接管输入；失败时输入仍归调用方 |
| `borrow` | 长期借用外部数据，不接管或延长其生命周期 |
| `static` | 引用保证不会提前失效的静态数据 |
| `steal` | 把内部资源转交调用方，原对象变为空状态 |

基础内存层同时提供 `c_malloc()`、`c_malloc0()`、`c_calloc()` 及数组溢出检查
分配；`CCompareDataFunc` 和 `CEqualDataFunc` 为后续容器扩展提供带 user-data
的比较回调类型。

### 2.26 Shell 参数处理

`c_shell_quote()`、`c_shell_unquote()` 和 `c_shell_parse_argv()` 只处理引号、反斜杠和空白，不执行命令、不展开变量/通配符，也不访问系统 Shell。quote 输出使用单引号并安全编码内部单引号；argv 输出为拥有型 NUL 终止向量，使用 `c_strv_free()` 释放；坏引号返回 `EILSEQ`，空命令返回 `EINVAL`。

### 2.27 Markup 回调解析

`c_markup_parse()` 对有效 UTF-8 输入执行 XML-like 元素、属性、文本、注释、CDATA 和处理指令解析，拒绝同一元素内重复属性，回调收到输入视图内借用切片；结构错误报告首个字节偏移。`CMarkupContext` 可接收跨 UTF-8 字符和标记边界的多个分块，完整的文本、标记和 passthrough 片段到达时立即派发回调，结束时只检查未完成输入，`c_markup_context_end_parse()` 的 error offset 输出可为 NULL；上下文复制 parser 但借用 userData；`c_markup_context_get_user_data()` 返回创建上下文时传入的借用 userData；`c_markup_context_get_position()` 可读取当前已解析位置，错误后返回错误 offset 对应的 1-based 行列；`c_markup_context_get_offset()` 是 offset-only 入口，错误后同样返回错误 offset；`c_markup_context_get_element()` 返回当前打开元素，在 startElement/endElement 回调内返回正在处理的元素，空栈返回空视图；`c_markup_context_get_element_stack()` 按当前元素到祖先元素顺序返回借用视图，`NULL,0` 可只查询栈深，容量不足返回 `ERANGE` 并写入所需深度。`c_markup_collect_attributes()` 从 startElement 属性数组中收集已知属性，支持 borrowed string、strdup、boolean、tristate 和 optional，tristate 缺失输出 -1，未知属性、缺少必需属性或非法布尔返回 `EINVAL` 且失败不写输出。`c_markup_escape_text()` 将 `&`、`<`、`>`、引号和撇号编码为预定义实体；`c_markup_printf_escaped()`/`c_markup_vprintf_escaped()` 使用 printf 风格格式化并只转义转换项输出，保留格式字符串字面量 markup，返回拥有型字符串；`c_markup_unescape_text()` 解码预定义及十进制/十六进制数字实体，拒绝非法 XML 标量，容量不足返回 `ERANGE`。该模块不访问文件/网络，不处理 DTD 或外部实体。

`CKeyFile` 在内存中解析 UTF-8 的组/键值文本，支持注释、空行、CRLF、重复键替换、查询、首个组查询、comment 读写删除、可配置列表分隔符、组/键删除、修改和确定性序列化；`c_key_file_set_comment()` 在 comment 为 `CStringView{NULL,0}` 时删除组或键注释，普通空字符串仍可设置；groups/keys 查询的 count 输出可为 NULL，返回的 NULL 终止数组可用 `c_strfreev()` 释放；对象支持原子 `c_key_file_ref()`/`c_key_file_unref()`，`c_key_file_free()` 释放一个引用；解析成功替换内部数据时保留对象原有引用计数；`c_key_file_load_from_data()`/`c_key_file_load_from_bytes()`/`c_key_file_load_from_file()`/`c_key_file_load_from_dirs()`/`c_key_file_load_from_data_dirs()` 提供内存、不可变字节、文件、按目录和按用户/系统数据目录搜索加载，`c_key_file_save_to_file()` 使用原子替换保存，加载失败保持原对象不变。加载后未发生修改时，`c_key_file_to_data()`/文件保存原样保留注释、空白和换行；首次成功修改后保留已关联注释并回退到确定性序列化。`c_key_file_get_value()`/`c_key_file_set_value()` 提供与字符串读写相同语义的 GLib 兼容入口；locale 字符串列表按 locale 变体回退后复用同一列表转义规则。类型转换和列表转义仅实现下文明确的稳定子集。

`c_key_file_get_boolean()`/`c_key_file_set_boolean()`、`c_key_file_get_int32()`/`c_key_file_set_int32()`、`c_key_file_get_integer()`/`c_key_file_set_integer()`、`c_key_file_get_int64()`/`c_key_file_set_int64()` 和 `c_key_file_get_uint64()`/`c_key_file_set_uint64()` 提供严格标量转换；`c_key_file_get_double()`/`c_key_file_set_double()` 使用项目自有 C locale 文本转换；`c_key_file_get_string_list()`/`c_key_file_set_string_list()` 使用分号分隔并支持 `\\;`、`\\\\`、`\\n`、`\\t`、`\\r`、`\\s` 转义，string list 和 locale string list 的 count 输出可为 NULL，返回的 NULL 终止数组可用 `c_strfreev()` 释放；`c_key_file_get_boolean_list()`/`c_key_file_set_boolean_list()` 提供严格布尔列表，`c_key_file_get_double_list()`/`c_key_file_set_double_list()` 提供 C locale double 列表，`c_key_file_get_int64_list()`/`c_key_file_set_int64_list()`、`c_key_file_get_int32_list()`/`c_key_file_set_int32_list()` 和 `c_key_file_get_uint64_list()`/`c_key_file_set_uint64_list()` 提供严格十进制整数列表，typed list 查询的 count 输出也可为 NULL。locale 专属查询按显式 locale 的变体链逐级尝试，显式 locale 为 `C` 时 string 和 string list 的读写使用未翻译基础 key；`c_key_file_get_locale_for_key()` 命中 locale 专属 key 时返回实际 locale，回退基础 key 时返回 `C`。解析失败返回 `EINVAL` 或 `EILSEQ` 且不改输出参数；其他复杂类型列表和 GLib 兼容转义语法仍未实现。
`c_key_file_get_integer_list()`/`c_key_file_set_integer_list()` 是 GLib integer 列表命名入口，语义等同于 int32 列表。

`CBookmarkFile` 在内存中处理 XBEL 子集，支持 URI 项、标题、描述、条目数量、URI 快照、分组批量替换、URI 移动、深复制、get_size、load_from_data/to_file、private/application_info/add_application/icon 和 DateTime 时间兼容命名入口、预定义 XML 实体、加载和序列化；`c_bookmark_file_move_item()` 在 new URI 为 `CStringView{NULL,0}` 时删除旧 URI，普通空字符串仍为无效参数。icon 使用 `bookmark:icon` 元数据保存 href 和 MIME 类型，href 非空但 MIME 为空时默认保存 `application/octet-stream`，`c_bookmark_file_get_icon()` 的 href/MIME 输出参数可分别为 NULL 以只取单项或只检查存在性；`c_bookmark_file_add_application()` 在 name 为空时使用当前应用名、程序名或 `clib` 回退，在 exec 为空时生成 `程序名 %u`，已有记录递增 count 并刷新 UTC Unix 秒 stamp；`c_bookmark_file_set_app_info()`/`set_application_info()` 在 count 为 0 时删除指定应用记录；application info 的 exec/count/stamp 输出也可分别为 NULL，URI/groups/applications 查询的 count 输出可为 NULL，返回的 NULL 终止数组可用 `c_strfreev()` 释放，条目 added/modified/visited 以及 application info stamp 均可通过 DateTime 入口按 UTC Unix 秒保存并恢复。`c_bookmark_file_load_from_file()`/`c_bookmark_file_load_from_data_dirs()` 从文件或用户/系统数据目录读取，`c_bookmark_file_save_to_file()` 使用原子替换保存，加载失败保持原对象不变。加载后未修改时原始 XML 文本可 round-trip 保留；首次成功修改后回退到本库稳定序列化格式。

`c_option_parse()` 使用调用方提供的静态选项表解析布尔、字符串、filename、`int64`、`uint64`、`int32`、`uint32`、浮点、字符串数组、filename 数组和 callback 参数，支持长短选项、内联值、`--` 和剩余参数压缩；filename 类型按本库字符串语义保留输入字节，不做平台文件名编码转换。`C_OPTION_ARG_CALLBACK` 的 entry target 指向 `COptionArgFunc` 变量，`c_option_parse_with_data()` 向 callback 传入 user data，`C_OPTION_FLAG_NO_ARG` 使 callback 以 NULL 值调用，`C_OPTION_FLAG_OPTIONAL_ARG` 使无值 callback 接收 NULL。`C_OPTION_FLAG_OPTIONAL_ARG` 对其他带参数选项启用可选内联值，长/短选项无内联值时接受该选项但不消费后续位置参数且不修改 target，有内联值时按原类型解析，help 输出使用 `[ARG]` 标注。未知选项在严格模式返回 `EINVAL` 且不修改 `argc/argv`，`ignoreUnknown` 模式保留未知参数。字符串结果由 clib 分配并由调用方释放。`COptionContext` 可复制摘要、选项定义和带标题的选项分组，生成帮助文本，help-enabled 默认为 true，`c_option_context_get_help()` 会生成 `Help Options` 段、`-h/--help`（若 `-h` 被占用则使用 `-?/--help`）以及存在分组时的 `--help-all`，关闭 help-enabled 后不生成内置帮助项；分组选项带 `C_OPTION_FLAG_IN_MAIN` 时在主选项区展示且不重复列入普通分组，带 `C_OPTION_FLAG_DEPRECATED` 时在选项名后标记 `(deprecated)`；摘要可在解析前通过 `c_option_context_set_summary()` 替换或清空，help-enabled 可在解析前通过 `c_option_context_set_help_enabled()` 切换，在解析完成后调用应用层 callback、延迟到 parse 时执行，并在解析后冻结上下文；`c_option_context_parse()` 在程序名未设置时使用 `argv[0]` 的 basename 调用 `c_system_set_program_name_once()`，已有程序名不覆盖；`c_option_context_get_main_group()` 返回 context 内部持有的当前 main group 借用只读指针，未设置时返回 NULL；target 仍由调用方拥有。除程序名 once 初始化外，该接口不访问系统 getopt、环境或 Shell；自动 `--help` 解析/输出矩阵仍未完整实现。

`CMoCatalog` 校验并读取 GNU MO little/big endian 目录，支持内存加载、`c_mo_catalog_load_from_file()` 文件加载和 `c_mo_catalog_load_domain()` 按 locale variants 搜索 `LC_MESSAGES/domain.mo`，提供单数、context、双形式复数和 context+复数查询；context 使用 GNU gettext 的 `context\\004msgid` 键，未命中返回输入消息副本，目录加载失败保持原对象不变。当前不自动修改进程 locale，也不求值 GNU plural 表达式。

`c_plural_index()` 按调用方显式传入的 locale 名称计算 gettext 风格复数索引，内置 CJK、French/Portuguese、Slavic、Czech/Slovak 和 Polish 规则；未知语言使用二形式回退，不读取或修改进程 locale。`c_system_get_locale()` 只复制当前进程 locale 名称，不修改全局 locale 状态。

`c_unicode_collate_key()`/`c_unicode_collate_compare()` 使用 Unicode 17.0.0 NFKD、简单小写映射和 UTF-8 码元顺序提供确定性基础排序键和比较，不读取 locale；它不承诺 ICU/UCA 的多级权重、语言特定排序或标点忽略。

`c_log_emit()` 校验并同步转发 domain、日志级别、消息和借用键值字段，不保存回调、不产生默认输出，也不访问 syslog 或平台日志后端。

K.1 增加显式 `CLogRouter`，承载 handler 注册、移除、domain/level 过滤、fatal mask 和同步分发；全局日志状态、fatal 自动终止、printf 族和系统日志后端暂不实现。

`CRandom` 是显式 seed 的可复现伪随机生成器，内部使用 MT19937 状态模型；32 位 seed `5489` 的 `c_random_next_uint32()` 序列按标准 MT19937 向量验证，进程级全局生成器在 `c_random_global_set_seed()` 后复用同一序列。它支持单 seed、32 位 seed 数组、从系统熵源派生初始 seed、自动播种、状态复制和重置；`c_random_set_seed()` 用 32 位 seed 重置已有对象，`c_random_reset()` 保留 64 位 seed 重置入口，`c_random_set_seed_array()` 用 32 位 seed 数组重置对象；`c_random_new_auto_seeded()` 优先使用系统熵源，熵源失败时回退时间/进程扰动初始化非安全 PRNG。对象级采样提供 uint32/uint64、bool、`[0, 1)` double、无偏 uint32 range、有符号 int32 range 和 double range。`c_random_global_*()` 提供受内部 mutex 保护的进程级全局生成器，覆盖 uint32/uint64、bool、double、无符号 uint32 range、有符号 int32 range 和 double range，适合非安全便利采样；需要独立可复现序列时使用 `CRandom` 对象。`c_random_system_bytes()` 独立使用平台安全熵源，不回退到 `CRandom`，可用于安全随机初始材料。

`c_backtrace_capture()` 只捕获当前线程的原始栈帧地址到调用方数组，不分配堆内存、不做符号解析、不输出或改变进程控制流；符号化和错误现场处理留给上层诊断工具。

`c_assert_check()` 检查条件并可同步调用报告回调，失败返回 false；它不输出、不 abort、不 exit，也不修改全局状态。

`CVariant` 当前支持布尔、int64、uint64、UTF-8 字符串、Tuple 和同质 Array，使用显式引用计数管理生命周期；字符串构造时复制并校验输入，复合值拥有子值引用，取值要求精确类型匹配。`CVariantBuilder` 可收集引用并生成 Tuple/Array，成功后清空暂存值。`CVariantIterator` 持有复合父值引用并顺序返回子值新引用。`c_variant_to_text()`/`c_variant_from_text()` 和 `c_variant_to_binary()`/`c_variant_from_binary()` 提供无依赖 canonical 编解码，文本解析允许表达式前后 ASCII 空白，解析限制嵌套深度并返回错误偏移；canonical 文本格式仍不是完整 GLib text grammar。`CSpinLock` 复用内部平台原子适配，提供顺序一致的 init/lock/try_lock/unlock；`COnce` 使用 0/1/2 原子状态机保证初始化回调只执行一次；`CAsyncQueue` 在 `CQueue` 外层使用平台 mutex/condition 提供线程安全的 push/try_pop/pop/close/is_closed/length，关闭后拒绝新元素并让空队列 pop 返回 false；`CTls` 使用编译器 TLS 和原子键位图提供固定 32 槽的线程本地值；`CThreadId` 使用编译器 TLS 地址提供进程内线程身份比较；`CThread` 提供 POSIX/Windows create/join/free 生命周期；`CThreadPool` 提供固定 worker、任务回调和 close/join/free。线程 API 依赖 CMake Threads。
`CVariant` 当前支持布尔、int64、uint64、UTF-8 字符串、Tuple 和同质 Array，使用显式引用计数管理生命周期；字符串构造时复制并校验输入，复合值拥有子值引用，取值要求精确类型匹配。`CVariantBuilder` 可收集引用并生成 Tuple/Array，成功后清空暂存值。`CVariantIterator` 持有复合父值引用并顺序返回子值新引用。`c_variant_to_text()`/`c_variant_from_text()` 和 `c_variant_to_binary()`/`c_variant_from_binary()` 提供无依赖 canonical 编解码，文本解析允许表达式前后 ASCII 空白，解析限制嵌套深度并返回错误偏移；canonical 文本格式仍不是完整 GLib text grammar。`CSpinLock` 复用内部平台原子适配，提供顺序一致的 init/lock/try_lock/unlock；`COnce` 使用 0/1/2 原子状态机保证初始化回调只执行一次；`CAsyncQueue` 在 `CQueue` 外层使用平台 mutex/condition 提供线程安全的 push/try_pop/pop/close/is_closed/length，关闭后拒绝新元素并让空队列 pop 返回 false；`CTls` 使用编译器 TLS 和原子键位图提供固定 32 槽的线程本地值；`CThreadId` 使用编译器 TLS 地址提供进程内线程身份比较；`CThread` 提供 POSIX/Windows create/join/free 生命周期；`CThreadPool` 提供固定 worker、任务回调和 close/join/free，`c_thread_pool_push_priority()` 数值越小越先执行、同优先级保持 FIFO，已取出任务不受影响。`CContext` 提供 mutex/condition 保护的线程安全优先级任务投递，数值越小越先执行、同优先级保持 FIFO，支持阻塞或非阻塞单次迭代、pending 查询和释放时丢弃未执行任务；NULL 回调、NULL handle 或非法 poll 数组参数返回 `EINVAL`；`c_context_iteration_timeout()` 使用单调时钟维护从调用开始计算的总等待预算，`c_context_poll()` 在已有任务时不阻塞，同时继续检查调用方 fd；`CMainLoop` 绑定一个 Context，提供阻塞运行、跨线程 quit 唤醒和停止后释放；`CSource` 提供绑定 Context 的可重复 Idle、一次性 Timer、按间隔重复的周期 Timer、一次性 Signal、一次性可读/可写 I/O 和一次性 Child 回调，Source 后续投递可通过 `c_source_set_priority()` 参与 Context 优先级排序，数值越小越先执行，已入队任务不重排；`c_source_set_name_by_id()` 通过全局 source registry 按 ID 设置名称，未知 ID 返回 `ENOENT`；Extended Source 的 ready time 会参与 query/prepare 的就绪判断和超时收敛，修改 ready time 会唤醒绑定 Context；Idle/周期 Timer/Signal 回调返回 false 或显式 destroy 后停止，Signal 每个信号号同时只允许一个活动 Source，创建时保存的旧处理器在 destroy 时恢复，Timer/I/O/Child 触发前可取消，并在队列任务执行期间保持自身引用；I/O Source 不拥有调用方句柄，Child Source 不拥有进程对象。`CProcess` 额外提供 `c_process_is_running()` 的非阻塞状态查询；查询不终止进程、不消费管道，已观察退出码仍可由 wait 返回。`c_time_monotonic_us()` 提供不受校时影响的单调微秒时钟。`c_time_real_us()` 提供 Unix 实时微秒时钟。`c_timezone_current_offset()` 提供基于系统时区数据库的当前本地 UTC 偏移。`c_environment_get/set/unset()` 提供跨平台环境变量读写，读取结果由调用方拥有。`c_path_is_absolute()` 和 `c_path_join()` 提供不访问文件系统的跨平台路径基础操作。`c_file_read_all()` 和 `c_file_write_all()` 提供跨平台二进制文件完整读取、覆盖写入和空文件语义；读取结果由调用方拥有，写入不接管输入缓冲区。`c_file_size()` 提供普通文件大小查询。`c_directory_list()` 提供跨平台直接子项枚举和稳定排序，`c_directory_create()` 提供单层目录创建，`c_directory_create_parents()` 提供递归创建缺失父目录并复用已有目录，`c_directory_remove()` 提供空目录删除。`CFileMapping` 提供跨平台只读文件映射和显式释放。`CChannel` 提供不暴露平台流句柄的同步文件读写和显式关闭。`CProcess` 提供跨平台普通环境继承或显式环境数组启动、可选 stdin/stdout/stderr 同步管道、等待、超时等待、退出码获取、终止请求和显式释放。管道读写为阻塞式单次传输，关闭 stdin 可向子进程传递 EOF，stdout 与 stderr 分别保持独立。线程 API 依赖 CMake Threads。

GVariant format 子集支持 `@` 引用格式、`?` 基本类型通配、`&s/&o/&g` 借用字符串、`^as/^ao/^ag` 和 `^a&s/^a&o/^a&g` 字符串类数组、`^ay` 拥有型 bytestring 复制和 `^&ay` 借用 bytestring；`^&ay` 读取返回 Variant 生命周期内稳定的连续 bytes 缓存。signature array 通过 `c_variant_new_signature_array()` 与 `c_variant_dup_signature_array()` 暴露命名入口。`m<child-format>` 构造和获取会消费 child format 并校验 child 类型，NULL child 对基本类型创建 typed empty maybe。
GVariant `glib-compat.h` 命名层增加 `g_variant_new_strv/dup_strv/new_objv/dup_objv/get_type_string`，复用 `CVariant` 的 string/object-path array 和类型签名复制能力；返回的 type string 当前为拥有型副本，需要调用方释放。
GVariant iterator compat 命名层增加 `GVariantIter` 与 `g_variant_iter_init/free/copy/n_children/next/loop/next_value`；当前 `g_variant_iter_init()` 返回堆迭代器指针，`next/loop` 复用 `CVariantIterator` 的扩展 format 语义。
`c_file_write_all_atomic()` 在目标文件同目录使用独占临时文件，完整写入并关闭后执行平台原子替换；失败时清理临时文件并保持原目标内容不变，不承诺断电持久化。

`c_thread_join_timeout()` 在指定毫秒内等待线程完成并回收句柄；超时返回 `ETIMEDOUT`，不取消线程且保留后续 `join/free` 能力。

`c_async_queue_pop_timeout()` 在指定毫秒内等待队列元素；超时返回 `ETIMEDOUT`，关闭空队列立即返回 false，超时或关闭失败均不修改输出指针。

`c_context_iteration_timeout()` 在指定毫秒内等待并执行 Context 任务或已注册 Extended Source；Source 的最早 ready time 会收敛等待上限，超时返回 `ETIMEDOUT`，关闭空 Context 立即返回 false，回调仍在锁外执行。`c_context_pending()` 同时报告已有任务或当前已 ready 的 Extended Source。

`c_context_poll()` 将 Context 唤醒句柄与调用方 `CPollFd` 一起等待，已有任务或已 ready 的 Extended Source 时不阻塞，返回调用方 fd 的就绪数量并消费 Context 唤醒；该接口只等待，不执行 Context 任务。

`c_main_loop_run_timeout()` 使用单调截止时间在总预算内运行 Loop；收到 quit 返回 0，超时返回 `ETIMEDOUT`，连续任务不会重置总预算。

`c_thread_pool_cancel_pending()` 通过调用方提供的取消回调处理当前仍在队列中的任务，返回实际取消数量；正在执行的任务不被打断，线程池不因此关闭。

`c_thread_pool_pending()` 返回当前尚未被 worker 取出的任务数量快照，不包含正在执行的任务，结果可能随并发 push/cancel 立即变化。

`c_thread_pool_push()` 与 `c_thread_pool_close()` 可并发，内部锁决定线性化顺序；关闭后 push 失败且任务仍由调用方负责。`c_thread_pool_cancel_pending()` 与 worker 取任务并发安全，只取消仍在队列中的任务，执行中任务不被打断。结果线程池可通过 `c_thread_pool_new_with_result()` opt-in 任务失败回调：返回 0 表示成功，非零表示失败，失败详情由可选 `CError**` 提供；成功 join 后 `c_thread_pool_get_failure()` 返回首个失败的独立副本，取消和投递失败不计为任务失败。
`c_thread_pool_get_failure_snapshot()` 可在 result pool 仍运行时读取已观察到的首个失败；返回的是查询线性化点的独立副本，不要求 close/join、不清除状态，也不代表尚未执行或正在执行任务的最终结果。全部错误集合仍未定义。
`c_thread_pool_new_with_result_collect()` opt-in 收集全部任务失败，`c_thread_pool_get_failures()` 仅在成功 join 后返回独立 `CError**` 数组；数组和元素均由调用方释放，收集记录分配失败时返回 `ENOMEM` 而不返回不完整集合。旧 result pool 不承担该额外内存成本。

`c_thread_pool_join_timeout()` 使用单调总超时预算等待 worker；超时不终止线程，逐 worker 的已 join 状态保留，解除阻塞后可继续调用完成回收。

`c_process_read_stdout_timeout()` 和 `c_process_read_stderr_timeout()` 使用平台管道可读等待，在限定毫秒内读取 stdout/stderr；无数据超时返回 `ETIMEDOUT` 且不消费、不改写输出参数，EOF 返回成功和 0 字节，不改变既有阻塞读取及管道所有权。

`CProcess` 的并发契约只覆盖明确列出的操作组合：`terminate()` 与 `wait()`/`is_running()` 可并发，状态查询是瞬时快照；多个 `wait_shared()` 可并发并共享同一退出码，但 `wait_shared()` 不得与 `wait()`、`wait_timeout()` 或 `is_running()` 混用并发；可能回收子进程状态的旧等待 API 必须由调用方串行协调。`free()` 必须在 wait 成功后单独调用，不得与其他操作并发。管道端点共享私有同步，不因读超时、进程退出或关闭竞态暴露已关闭句柄；端点 close 幂等成功，关闭后的具体平台 errno 不属于公共承诺。

`c_process_wait_shared()` 仅与自身并发调用共享一个平台退出码；它不与旧等待、状态查询 API 混用，并在成功后保留既有 `free()` 生命周期要求。

`c_process_wait_shared_timeout()` 为每个调用者使用独立的单调毫秒预算；超时仅结束当前调用并释放共享回收权，后续 shared 调用仍可继续等待。

当前不提供独立取消或后台回收；`terminate()` 仅为显式终止请求，`wait*()` 是公共子进程回收入口，`CSource` Child 不拥有 `CProcess`。后台回收需独立 owning reaper 生命周期设计。

当前也不提供进程组或 Windows Job Object；组级终止、后代范围和 Job 句柄所有权需独立 owning group/job 设计后再实现。

`c_process_spawn_with_directory()` 和 `c_process_spawn_with_pipes_directory()` 允许调用方指定子进程工作目录；目录参数只借用到启动调用返回，不由 `CProcess` 持有。NULL 保持默认目录，空字符串被拒绝；child setup、进程组和异步 child watch 仍未实现。

`c_process_spawn_search_path()` 和 `c_process_spawn_search_path_with_pipes()` 显式允许使用不带目录的 executable；POSIX 复用 `execvp()` 搜索父进程 PATH，Windows 复用平台路径解析。自定义环境不会改变 POSIX 的搜索路径来源。

`CChannel` 使用标准 C 二进制文件流提供同步 path/FD read/write/flush/seek/tell/EOF/close，支持只读、只写、追加和读写复合模式，并提供拥有型按行读取、指定内置源编码到 UTF-8 的按行转换以及 UTF-8 到指定内置编码的写入；另支持 setvbuf 缓冲模式、自定义行终止符、单字符读取和读到 EOF，`c_channel_read/write()`、`c_channel_read_char()`、`c_channel_read_to_end()`、`c_channel_read_line*()` 的 transferred/value/length/size 输出可为 NULL。Channel 支持普通引用计数，`c_channel_ref()` 增加引用，`c_channel_unref()` 释放引用；默认 close-on-unref 为 true，最后一个引用释放时关闭底层流，可通过 `c_channel_set/get_close_on_unref()` 管理；`c_channel_close()` 立即关闭流并释放一个引用。`CChannelError`、`c_channel_error_quark()` 和 `c_channel_error_from_errno()` 提供 channel 错误域和 errno 分类；现有 I/O API 仍返回 -1 并设置 errno，不改为 CError 输出模型。Channel 会记录最近一次成功设置的 buffering mode/size，`c_channel_get_buffering()` 可查询该状态；`c_channel_set_buffer_size()` 在不改变当前 buffering mode 的前提下更新记录的 setvbuf size，`c_channel_get_buffer_size()` 查询当前 size；`c_channel_set_buffered()` 是布尔便利入口，false 切到 `C_CHANNEL_BUFFER_NONE`，true 切到 `C_CHANNEL_BUFFER_FULL` 且 size 为 0，`c_channel_get_buffered()` 返回当前 mode 是否非 NONE；`c_channel_get_flags()` 返回追加、可读、可写、可定位和当前是否启用缓冲的快照；`c_channel_get_line_terminator()` 返回当前行终止符借用视图，`CStringView{NULL,0}` 表示自动识别 CR、LF 或 CRLF；`c_channel_read_line_full()` 在成功读取时额外返回行终止符起始偏移，未遇到终止符但读到字节时返回 `SIZE_MAX`。Channel 级默认 encoding 初始为 UTF-8，`c_channel_set/get_encoding()` 管理该默认值，`c_channel_read_line_to_utf8()` 和 `c_channel_write_string()` 复用该默认编码。FD 构造会复制调用方 descriptor，因此 Channel 关闭不关闭原 descriptor；`c_channel_get_fd()` 返回 Channel 当前 C runtime fd，`c_channel_get_poll_handle()` 复用同一 fd 查询逻辑。行读取默认保留 `\n`，自动 terminator 模式保留实际匹配到的 `\n`、`\r` 或 `\r\n`，空 EOF 返回 `ENOENT`，编码无法表示或输入非法时返回 `EILSEQ`。不提供非阻塞、pipe/socket、事件循环或跨线程共享对象语义。`CFile` 的每次调用独立打开和关闭文件；并发访问同一路径遵循平台文件系统语义，不提供业务级互斥或多写者顺序保证。文件变化通知和异步 I/O 当前没有 API，继续暂不实现。`c_timezone_current_offset()` 只查询当前时刻的本地 UTC 偏移，夏令时和时区数据更新交由平台数据库处理，不内置历史时区数据。
`CChannel` 使用标准 C 二进制文件流提供同步 read/write/flush/seek/EOF/close 和拥有型按行读取；不提供非阻塞、pipe/socket、事件循环或跨线程共享对象语义。`CFile` 的每次调用独立打开和关闭文件；并发访问同一路径遵循平台文件系统语义，不提供业务级互斥或多写者顺序保证。文件变化通知和异步 I/O 当前没有 API，继续暂不实现；独立 watcher 的句柄所有权、取消和回调线程模型待后续设计。`c_timezone_current_offset()` 只查询当前时刻的本地 UTC 偏移，夏令时和时区数据更新交由平台数据库处理，不内置历史时区数据。

| `ref` | 获得新的共享引用 |
| `unref` | 释放一个共享引用 |
| `free` | 销毁单一所有者对象 |

普通 getter 返回借用指针，不添加 `_borrow` 后缀。借用指针只在所属对象
未被修改或销毁期间有效；扩容、删除和重排都可能使其失效。

`_take` 和 `_steal` 使用事务式所有权转移：

- 只有成功时才转移所有权。
- 失败时输入、输出参数和原对象保持不变。
- 输出参数只在成功时写入。

为区分空缓冲区的 `NULL` 与失败，`_steal` 返回状态并使用输出参数：

```c
int c_array_steal (CArray* array, void** data, size_t* length);
```

`_take` 接受的普通缓冲区必须由兼容的系统 `malloc` 家族分配；`_steal`
返回的普通缓冲区保证可由 `free()` 或 `c_free()` 释放。

每个公共函数文档必须明确指针是否可空、仅在调用期间借用、被对象长期
借用、成功后被接管，或作为调用者拥有的资源返回。

### 2.11 对象与析构

- `CArray`、`CPtrArray`、`CString`、`CHashTable` 等可变对象使用
  `new/free`，由单一所有者管理。
- `CBytes` 等不可变共享对象使用 `ref/unref`。

`CString` 是单一所有者的可变 NUL 终止字节串，正文按字节计数且允许内嵌
NUL。`c_string_new_take()` 仅成功时接管兼容分配器缓冲区；
`c_string_free_to_data()` 和 `c_string_free_to_bytes()` 仅成功时消费原对象。
字符串修改支持扩容、赋值、追加、前置、插入、删除、覆盖和替换；所有失败
路径保持正文、长度、容量和所有权不变。字符串 API 不隐式验证 UTF-8，非法
字节原样保存；Unicode 语义由 `c_utf8_*()` API 提供。同一 `CString` 不承诺
并发修改安全，也不引入内部锁。

`CStringChunk` 是单一所有者的字符串池，按需向固定容量块追加复制的 NUL
终止字节串。插入返回的借用指针在 chunk 释放前保持稳定；释放 chunk 一次性
释放全部块和字符串。字符串块允许内嵌 NUL、不去重、不验证 UTF-8，插入失败
不改变已有内容；同一 chunk 不承诺并发修改安全。

`CStringArray` 是单一所有者的 NUL 终止字符串数组；普通追加复制输入，
`append_take` 仅成功时接管，批量追加失败时不改变数组，`to_strv` 成功时消费
数组并转移为调用方拥有的向量。数组元素按 C 字符串处理，不隐式验证 UTF-8，
同一数组不承诺并发修改安全。

`CStringPool` 是具备清空和按字节去重能力的稳定地址字符串池；普通插入不去重，
`intern` 对完整字节值返回同一地址，`clear` 会使已有借用指针失效。它与
`CStringChunk` 都不验证 UTF-8 且不承诺并发修改安全；需要追加型单一所有者
池时使用 `CStringChunk`，需要清空或 intern 时使用 `CStringPool`。

通用析构回调为：

```c
typedef void (*CDestroyNotify)(void* data);
```

该签名允许直接传入 `free` 或 `c_free`，首版不增加 `userData` 参数。

- `CArray` 的析构函数接收元素存储地址。
- `CPtrArray` 和 `CHashTable` 的析构函数接收所保存的指针值。
- 删除、替换或销毁拥有的元素时，析构函数恰好调用一次。
- `_steal` 取走的元素不调用析构函数。
- `NULL` 析构函数表示容器不负责销毁元素。
- 析构函数不可失败，且不得修改正在执行析构的同一容器。

### 2.12 修改操作与失败原子性

所有可能分配内存或因参数失败的修改操作返回 `int`：

```c
int c_array_reserve (CArray* array, size_t capacity);
int c_array_append (CArray* array, const void* elements, size_t count);
int c_string_append (CString* string, const char* text);
```

这些操作提供强失败保证：

- 成功返回 `0`。
- 失败返回 `-1` 并设置 `errno`。
- 失败时对象内容、长度、容量和所有权不变。
- 先检查参数、范围和整数溢出，再准备所需内存，最后一次性提交状态。
- 分配失败时不调用元素析构函数。
- 替换操作先确保新状态可以提交，再调用旧元素析构函数。

直接透传 libc 的 `c_realloc(ptr, 0)` 不受对象强失败保证约束。

不会失败的查询使用自然返回类型：

```c
size_t      c_array_size (const CArray* array);
bool        c_array_is_empty (const CArray* array);
const void* c_bytes_data (const CBytes* bytes);
```

字符串操作支持将自身内部字符串作为 append 或 insert 的输入。通用数组的
批量输入默认不得与自身内部存储重叠；需要重叠复制时以后定义显式范围操作。

`CStrvBuilder` 用于增量构建 NUL 终止字符串向量。引用计数操作线程安全，内容修改不承诺并发安全；`add` 复制输入，`add_take` 仅成功时接管输入，`add_many` 失败时不追加任何元素。`end` 转移当前向量并清空 builder，builder 可继续使用，导出结果使用 `c_strv_free()` 释放。

### 2.13 线程与平台能力

- 不同可变对象实例可由不同线程同时使用。
- 同一个可变对象不保证线程安全，需要调用方同步。
- `CBytes` 的读取和 `ref/unref` 在启用线程的平台上保证线程安全。
- 公共 ABI 不暴露 C11 或编译器原子类型；内部原子实现按 GCC/Clang、
  MSVC 和后续具体端口适配。适配声明只位于 `src/internal/portability/`，
  不安装、不导出，也不允许上层模块绕过该边界直接使用编译器原子。
- 未启用线程能力的端口不声明跨线程保证。
- 托管平台直接使用当前 C Runtime。
- 裸机端口若提供 `malloc` 家族，clib 使用同一实现；无堆配置在构建期
  关闭需要动态分配的组件。
- 功能裁剪在构建期完成，不让已声明可用的函数在运行时返回“不支持”。
- 正式支持必须有对应持续集成验证。首批目标为 Windows、Linux、macOS 和
  Android；iOS、Web 与裸机不进入首个里程碑。

### 2.14 公共 ABI

- 静态库定义 `CLIB_STATIC`，`C_API` 不应用 DLL import/export 属性。
- Windows 动态库构建定义 `CLIB_BUILD_SHARED`，此时 `C_API` 展开为
  `__declspec(dllexport)`；动态库调用方展开为 `__declspec(dllimport)`。
- GCC/Clang 默认使用隐藏可见性，`C_API` 为公共符号恢复默认可见性；
  不支持可见性属性的编译器安全退化为空。
- 动态库只导出使用 `C_API` 声明的公共 `c_` 函数，其他符号全部隐藏。
- 禁止公共可写全局变量；版本等公共数据通过函数查询。
- 公共功能使用真实导出函数；宏只用于声明控制、常量和无副作用的编译期
  操作。
- 公共参数只使用标准 C 类型、不透明 clib 类型和精确签名的函数指针。
- 不暴露平台句柄、对象布局、内部容量或内部原子类型。

### 2.15 构建与产物

根构建文件使用：

```cmake
cmake_minimum_required(VERSION 3.20)

set(CLIB_VERSION_MAJOR 0)
set(CLIB_VERSION_MINOR 1)
set(CLIB_VERSION_PATCH 0)
set(CLIB_VERSION
    "${CLIB_VERSION_MAJOR}.${CLIB_VERSION_MINOR}.${CLIB_VERSION_PATCH}"
)

project(clib VERSION "${CLIB_VERSION}" LANGUAGES C)
```

- 一次配置始终同时生成 `clib_static` 和 `clib_shared`。
- 两个目标直接分别编译同一份显式源码列表，不共享 object library。
- 两个目标都强制 `C_STANDARD 99`、`C_STANDARD_REQUIRED ON` 和
  `C_EXTENSIONS OFF`。
- 两个目标共享公共头文件、版本号、包含目录和只作用于 clib 自身的警告
  配置。
- CMake 把三个版本分量作为私有编译宏传给两个库目标，并直接生成
  `build/include/clib/version.h`；源码树不保留 `version.h` 或
  `version.h.in`。
- build-tree 和 install-tree 分别提供 `clib::static`、`clib::shared`；
  不提供含义不明确的 `clib::clib`。
- Linux、macOS 和 Android 的静态库与动态库使用相同基础名 `clib`，由
  文件扩展名区分。
- Windows 生成 `clib.dll`、DLL 导入库 `clib.lib` 和静态库
  `clib-static.lib`。
- 首个里程碑不提供关闭静态库或动态库的构建选项。
- 根目录 `Makefile` 提供独立的 `static`、`shared` 和 `docs` target；CMake
  构建目录统一为 `build/`，Doxygen HTML 输出到 `build/docs/html/`。
- 安装包在 `share/licenses/clib/` 同时提供 clib 和 PCRE2 许可证；仓库 CI 对
  Linux、Windows、macOS 执行 CTest，对 Android arm64-v8a 执行 NDK 构建。

### 2.16 线性容器

`CArray`、`CPointerArray`、`CByteArray`、`CForwardList`、`CList` 和
`CQueue` 均为 ABI 不透明的可变对象。数组按几何策略增长；链表节点也保持
不透明，调用方只能通过访问函数遍历。容器实例本身不保证线程安全。

固定元素数组的析构回调接收元素存储地址；指针容器和链式容器的析构回调
接收元素指针。普通删除、清空和释放会执行析构，`pop`、`steal` 和
`to_data` 则明确转移所有权。允许存储 `NULL` 的指针容器仍以显式 size 或
`is_empty` 判断是否为空，不能仅凭 `peek`/`pop` 的返回值判断。

所有分配型修改都提供强失败保证：失败不改变容器内容，也不接管新元素。
越界使用 `ERANGE`，无效对象、回调或跨列表节点使用 `EINVAL`，容量计算
溢出使用 `EOVERFLOW`。回调可以操作其他对象，但不得重入修改当前容器。

### 2.17 关联容器

`CHashTable` 是拥有型开放寻址表，`CTree` 是拥有型 AVL 有序映射。两者均为
ABI 不透明对象，成功插入后接管键值；insert 命中等价键时保留原键，replace
替换原键。remove 执行析构，steal 将键值所有权交还调用方。分配失败不接管
输入并保持容器不变。

`CHashIterator` 和 `CTreeIterator` 都是堆分配、借用容器的不透明对象。外部
结构性修改或键值替换会使迭代器失效；迭代器自身的 remove、steal 和 replace
同步版本后可以继续。树迭代器提供首尾、双向移动、精确查找以及 lower/upper
bound；越过边界后不自动环回。内部 AVL 节点不安装、不导出，也不进入公共
ABI。普通关联容器不自动加锁，回调不得重入当前容器。

## 3. 关键约束

- 安全边界：所有权转移、析构调用和可失败修改必须遵守强失败保证；所有
  长度和容量计算在分配前检查溢出。
- 兼容性要求：系统分配函数与 clib 包装只在同一 C Runtime 中承诺交叉
  释放；公共 ABI 只由不透明类型和明确的 C99 签名组成。
- 性能/稳定性要求：基础分配函数保持 libc 直通，不增加日志、锁、全局
  allocator 跳转或 fatal 行为。
- 禁止触碰范围：首版不得引入可替换全局 allocator、公共 allocator 对象、
  C++ 包装层或把 C11 原子类型放进 ABI。

## 4. 验证方式

当前及后续验证矩阵如下；首个里程碑已把适用于现有 API 的场景接入 CTest、
独立消费工程或显式开发检查目标：

| 场景 | 验证命令/步骤 | 备注 |
|------|---------------|------|
| 分配器兼容 | 同一测试源码分别链接 `clib::static`、`clib::shared`；验证 `c_malloc`/`free`、`malloc`/`c_free`，并检查 calloc 清零、realloc 保留内容、`c_free(NULL)` | 零长度结果不假设必须为 NULL 或非 NULL |
| 版本一致性 | 对比四个 `C_VERSION_*` 宏、各运行时查询函数和 `c_version_string()` | 生成头、静态库、动态库和 package version 必须一致 |
| 头文件与 ABI | 每个公共模块头由 C99 单独编译；`<clib/clib.h>` 分别由 C99、C++11+ 消费程序编译链接 | C++ 仍链接 C ABI |
| 构建消费 | 同一次构建生成并安装两种库，再由外部工程 `find_package()` 使用 `clib::static` 和 `clib::shared` | 不提供隐式默认目标 |
| 符号可见性 | 检查动态库导出符号列表 | 只允许使用 `C_API` 声明的公共 `c_` 符号 |
| 首批平台 | Windows、Linux、macOS 执行构建和运行测试；Android 使用 NDK 交叉编译 | Android 运行测试在接入设备或模拟器后补齐 |
| 失败原子性 | 注入溢出、无效参数和分配失败 | 对象及输出参数保持不变 |
| 所有权 | 验证 take 失败、steal 成功、析构次数及返回缓冲区释放 | 失败注入仅为内部测试能力 |
| 内存安全 | ASan、UBSan、LSan、Linux Valgrind；MSVC ASan | 检测结果导致对应 CI 失败 |
| 并发 | Quark 并发 intern 与内部原子压力测试；TSan | 仅在线程 capability 启用时 |
| 静态扫描 | GCC/Clang 警告即错误、MSVC `/W4 /WX`、clang-tidy、cppcheck | 警告选项只作用于 clib 目标 |
| 格式 | clang-format 只读检查 | CI 不自动改写源码 |
| 示例 | 将 `examples/` 中各示例分别链接静态库和动态库并执行 smoke test | 由 `CLIB_BUILD_EXAMPLES` 控制 |

`CLIB_BUILD_EXAMPLES` 在 clib 作为顶层项目时默认启用，作为子项目时默认
关闭。开发工具是可选依赖：缺少工具不影响普通用户配置和构建，显式运行
相应检查时才报告清晰错误。

当前 Linux x86_64 主机验证结果：

- CMake 4.3.4、GCC/G++ 15.3.0、Ninja 1.13.2 的 `dev` preset 构建成功，
  CTest 104/104 通过。
- ASan、UBSan 和 LSan 组合验证 104/104 通过，包含安装后的静态与动态库
  消费者及八类示例。
- GCC 15.3.0 ThreadSanitizer 下，Quark、引用计数、引用块、`CBytes`、
  `CRefString` 静态/动态并发测试和内部原子压力测试 11/11 通过。
- cppcheck 2.18.2（warning/performance/portability）、clang-format 22.1.8
  和 clang-tidy 22.1.8 的只读检查通过；项目约定的不透明类型和 C 内存 API
  模式通过精确检查配置保留。
- Valgrind MemCheck 34/34 通过，覆盖示例及 bytes、memory、error、引用字符串、
  引用块等 memory 标签测试。
- Windows、macOS 和 Android NDK 工具链在当前环境不可用，相关命令已写入
  README，但这些平台尚未完成正式验证。

M1 风险审视证据与结论：

- memory/lifecycle：checked math 失败保持输出不变；`CError` 深链采用迭代
  copy/free；ASan/UBSan/LSan 全量通过，Valgrind MemCheck 34/34 通过。
- concurrency/performance-critical：私有原子压力与 Quark 并发测试在 TSan
  下通过；Quark 当前使用全局自旋锁，极端争用性能尚无基准，是后续优化风险。
- public-contract/release：C99 单头、聚合头、C++、安装消费者和共享库精确
  导出测试通过；私有 portability 符号未导出。回滚点为 M1 前已验证提交，
  任一 ABI、内存或正式平台门禁失败即停止发布。
- system：当前只取得 Linux 运行证据；MSVC 原子后端经过代码和静态格式
  审视，但 Windows、macOS、Android 未用真实工具链验证。

M2 风险审视证据与结论：

- memory/lifecycle：数组溢出、引用块对齐和析构一次、Bytes take/slice/
  unref-to-data、RefString intern 移除均有静态/动态行为测试；ASan/LSan
  全量通过。Valgrind 仍缺失。
- concurrency：五组共享引用能力和私有原子在 TSan 下通过；payload 内容
  与外部 static/custom bytes 的写入仍由调用方同步。
- public-contract/release：新增四个显式安装头通过 C99 单头、C++ 聚合头、
  install-tree 和精确导出检查；回滚点为 M1 完成提交。
- performance-critical：唯一 libc-owned Bytes 的数据转移是零拷贝，slice
  折叠到根对象；RefString intern 使用开放寻址，但全局自旋锁尚无独立性能
  基准，极端争用是 M2 的残余风险。

M4 风险审视证据与结论：

- memory/lifecycle：六类线性容器均覆盖所有权转移、析构次数、失败回滚及
  随机模型；ASan、UBSan 和 LSan 全量通过。
- public-contract/release：新增容器头均通过 C99 单头、C++ 聚合头、
  install-tree 和精确导出检查；容器综合示例同时消费静态库和动态库。
- performance-critical：动态数组采用几何增长，队列两端和已知链表节点
  操作为 `O(1)`；尚未建立大型数据基准。
- system：Linux 已完成运行验证；Windows、macOS 和 Android 尚无当前
  工具链实测结果，继续标记为未验证。

M5 哈希表与 AVL 树子项目风险审视证据与结论：

- memory/lifecycle：哈希表和 AVL 树均覆盖 insert/replace、remove/steal、
  自替换、析构次数和迭代中修改；完整 ASan/UBSan/LSan 104/104 通过。
- public-contract：关联容器和迭代器保持 ABI 不透明；单头、聚合头、C++、
  install-tree 和精确导出通过，私有槽位与 AVL 节点助手未导出。
- performance-critical：哈希表使用开放寻址；AVL 树在 5000 步确定性模型中
  持续满足有序性、条目数和高度上界。尚未建立大型数据吞吐基准。
- system：Linux 已完成运行验证；Windows、macOS 和 Android 尚无当前
  工具链实测结果，继续标记为未验证。Linux Valgrind Memcheck 已完成全量复核。

M5 CSequence 子项目风险审视证据与结论：

- memory/lifecycle：序列、迭代器和区间移动均保持拥有型元素语义；范围删除、
  steal、跨序列移动和析构回调兼容性由定向测试覆盖。
- public-contract/release：基础头、迭代器头、聚合头、安装消费和精确导出均已
  接线；节点和 AVL 辅助结构保持私有。
- performance-critical：隐式 AVL 提供对数级位置操作和无节点分配的区间移动；
  稳定排序使用临时指针空间，尚未建立大型数据吞吐基准。
- system：Linux dev 与 ASan/UBSan 定向验证通过；Windows、macOS 和 Android
  仍未进行真实工具链验证。

M5 CNode 子项目风险审视证据与结论：

- memory/lifecycle：节点按自身析构回调拥有数据；摘链不析构，递归释放和深复制
  回滚由定向测试与 ASan/UBSan 覆盖。深复制回调返回的数据由复制节点接管，并
  必须兼容来源节点的析构回调；来源数据和析构回调均为 NULL 时应返回 NULL，
  不能在测试或调用方回调中产生无法释放的结果。
- public-contract/release：节点句柄保持不透明，聚合头、安装消费和精确导出已
  接线；内部父子/兄弟布局不进入 ABI。
- performance-critical：父子/兄弟链接和位置插入为 `O(1)`（位置查询为 `O(n)`）；
  遍历和节点计数为 `O(n)`，尚未建立大型树基准。
- system：Linux dev 与 ASan/UBSan 定向验证通过；Windows、macOS 和 Android
  仍未进行真实工具链验证。

M5 CDataSet 子项目风险审视证据与结论：

- memory/lifecycle：替换、移除、显式 destroy 和析构回调重入由静态/动态定向测试覆盖；
  数据回调不在全局锁内执行，快照数据的并发生命周期仍由调用方同步。
- concurrency：同一位置的不同 quark 并发 set/get/remove smoke test 通过；TSan
  dataset/quark/internal-atomic 5/5 通过。
- public-contract/release：不透明位置关联 API 已接入独立头、聚合头、示例、安装消费和
  精确导出；dev 全量 124/124 通过。
- performance-critical：每位置线性查找，单位置关联项数较大时为残余性能风险，尚未建立
  大型数据基准。
- system：当前仅 Linux 代码和测试路径，Windows、macOS、Android 仍未验证。

M5 CHook 子项目风险审视证据与结论：

- memory/lifecycle：列表引用、调用临时引用、自销毁、销毁后续、列表释放和检查回调
  自动摘除均由静态/动态测试及 ASan/UBSan 覆盖；数据析构延迟到最后引用。
- public-contract/release：普通/检查型回调、不透明 Hook 句柄、聚合头、安装消费者和
  精确导出均通过；列表不承诺线程安全，回调中释放列表是明确禁止场景。
- performance-critical：Hook 追加/摘除为 O(1)，调用沿链遍历为 O(n)，未建立大型回调链基准。
- system：当前仅 Linux 代码和测试路径，Windows、macOS、Android、LSan/Valgrind 未验证。

M6 CAlgorithm 子项目风险审视证据与结论：

- memory：数组指针、元素大小和乘法溢出均在进入 qsort/指针运算前检查；空数组不触碰 base。
- public-contract/release：公共算法头、聚合头、C++、安装消费者和精确导出均通过。
- performance-critical：排序委托 libc qsort，搜索为 O(log n)；稳定性和大型数据基准未保证。
- system：当前仅 Linux dev/ASan/UBSan 验证，其他平台和 Valgrind 未验证。

M6 CBase64 子项目风险审视证据与结论：

- memory：编码长度、缓冲区容量和解码输出长度均先检查；格式错误和容量不足不会写入输出。
- public-contract/release：独立头、聚合头、C++、安装消费者和精确导出纳入同一构建链路。
- performance-critical：编解码为线性时间、无内部动态分配；暂未建立大型数据吞吐基准。
- system：当前仅 Linux dev/ASan/UBSan 验证，其他平台和 Valgrind 未验证。

M6 CSHA256 子项目风险审视证据与结论：

- memory：输入长度位数转换有溢出保护，固定栈工作区不分配外部内存；标准向量覆盖空输入和多轮压缩。
- public-contract/release：固定摘要长度、独立头、聚合头、C++、安装消费者和精确导出均通过。
- performance-critical：一次摘要按输入长度线性处理；当前未提供流式 API，超大输入需由调用方分段能力留待后续设计。
- system：当前仅 Linux dev/ASan/UBSan 验证，其他平台和 Valgrind 未验证。

M6 HMAC-SHA256 子项目风险审视证据与结论：

- memory：密钥长于 SHA-256 分组时先摘要，ipad/opad 和中间摘要使用固定栈缓冲区，不分配外部内存。
- public-contract/release：RFC 4231 关键向量、参数错误、聚合头、安装消费者和精确导出均纳入验证。
- performance-critical：HMAC 对 key/data 为线性处理；当前只提供一次性接口，未承诺流式性能模型。
- system：当前仅 Linux dev/ASan/UBSan 验证，其他平台和 Valgrind 未验证。

M6 CRandom 子项目风险审视证据与结论：

- memory/lifecycle：生成器为不透明拥有型对象，new/free 成对；无全局状态，无内部并发承诺。
- public-contract/release：显式 seed、确定性序列、无偏区间、独立头、聚合头、安装消费者和精确导出通过。
- performance-critical：生成和区间采样为常数级期望时间；拒绝采样在极端区间仍保持无偏，未建立统计基准。
- system：明确不提供密码学安全性；当前仅 Linux dev/ASan/UBSan 验证，安全随机后端留待 platform。

M6 CUuid 子项目风险审视证据与结论：

- memory：固定 16 字节值类型，不分配内部内存；格式化在容量检查后写入 37 字节缓冲区，解析只写入完整有效值。
- public-contract/release：解析、格式化、UUID v4、独立头、聚合头、安装消费者和精确导出均通过。
- performance-critical：解析/格式化/生成均为固定规模线性操作，无内部动态分配；未建立批量 UUID 基准。
- system：UUID v4 的安全性取决于调用方随机源；当前使用的 `CRandom` 明确不是密码学安全源，当前仅 Linux dev/ASan/UBSan 验证。

M7 UTF-8 子项目风险审视证据与结论：

- memory：仅读取调用方字节视图，固定局部计算，不分配内存；所有读取前均检查剩余长度。
- public-contract/release：UTF-8 校验、单码点编解码、码点计数、偏移迭代、独立头、聚合头、安装消费者和精确导出均通过。
- performance-critical：校验按字节线性扫描，单码点解码为常数时间；未建立大型文本基准。
- system：实现仅依赖 C99 整数类型和 libc 无关规则；Unicode 属性、正规化、分词和基础字符集转换均不依赖平台 locale。

M7 Unicode 标量值子项目风险审视证据与结论：

- memory：仅执行定宽整数比较和位运算，范围表查询不读取外部内存，不分配资源。
- public-contract/release：上述 Unicode 属性、General_Category、简单大小写映射、分解/组合、NFD/NFC/NFKD/NFKC、Line_Break、East_Asian_Width、Bidi_Class、Scripts、Grapheme_Cluster_Break、Extended_Pictographic、Indic_Conjunct_Break、Word_Break 判断与查询，以及 UTF-8 Extended Grapheme Cluster/Word Boundary 下一边界 API、独立头、聚合头、安装消费者和精确导出均通过。
- performance-critical：属性范围表使用静态压缩数据，查询为有界范围搜索；字素簇边界迭代为无分配线性扫描；尚未建立大型文本正规化和批量查询基准。
- system：算法属性和基础字符集转换不依赖平台 locale；全部数据固定为 Unicode 17.0.0，Extended Grapheme Cluster、Word Boundary 和 Sentence Boundary 均已通过对应规范扫描；数据生成流程、来源哈希和许可证元数据已完成 Linux 发布审计，升级 Unicode 版本时需重新核对。

## 5. 故障模式与修复记录

| 日期 | 类型 | 现象/需求 | 处理结果 | 验证 |
|------|------|-----------|----------|------|
| 2026-08-05 | fix | Windows 示例在 MinGW 下因 `%zu` 格式检查失败；macOS Date 测试因字符串字面量地址比较触发 `-Wstring-compare` | 示例将 size 输出改为 `%llu` 并显式转换；Date 测试使用本地哨兵数组指针验证失败保持语义 | 示例语法检查、Date/Context/SystemInfo/DateTime/TimeZone 受影响目标构建和相关 CTest 12/12 通过 |
| 2026-08-05 | fix | Windows MinGW `charset.c` 因 `_WIN32` 分支未使用 `converter` 变量在 `-Werror=unused-variable` 下失败；macOS Darwin SDK 全局 `timezone` 与 `date-time.c` 局部变量在 `-Wshadow -Werror` 下冲突 | `converter` 声明移入非 Windows iconv 分支；DateTime 本地时区临时变量改名为 `localZone`，不改变运行时语义 | Windows 条件 `charset.c` syntax-only 通过；DateTime/UTF-8 静态共享 6/6；dev 静态/共享库构建通过 |
| 2026-08-05 | fix | macOS `poll.c` 因 `size_t` 传给 `nfds_t` 在 `-Wshorten-64-to-32` 下失败；Windows `system-info.c` POSIX helper 未使用；Android NDK 暴露 iconv 类型但无函数声明 | `poll()` 调用前按 `nfds_t` 上限检查并显式转换；POSIX user-directory helper 只在非 Windows 编译；命名 charset converter/iconv 路径在 Android 返回 `ENOTSUP` | Android 条件 `charset.c` syntax-only、POSIX `poll.c` syntax-only、Poll/SystemInfo/UTF-8 定向 6/6 通过 |
| 2026-08-05 | fix | macOS `directory.c` 缺少 `mkdtemp` 声明；Android `system-info.c` 缺少 `nl_langinfo` 声明；Windows `process.c` 未使用 `searchPath` 参数 | 非 Windows 目录源码启用 Darwin/POSIX 声明宏；Android codeset 固定返回 `UTF-8`；Windows spawn 分支显式标记 `searchPath` 未使用 | Darwin 条件 `directory.c` syntax-only、Android `system-info.c` syntax-only、Directory/Process/SystemInfo 定向 6/6、dev 静态/共享库构建通过 |
| 2026-08-05 | fix | Android portability 缺少 `getrandom/backtrace` 声明；macOS `locale-posix.c` 缺少 `strtod_l` 声明；Windows `entropy-windows.c` 在 `bcrypt.h` 前缺少 Windows 基础类型；Linux 18.04 `variant-serialize.c` 触发 sign-conversion | Android entropy 直接走 `/dev/urandom` fallback，Android backtrace 对非空采集返回 `ENOTSUP`；macOS locale 启用 Darwin 声明宏；Windows 先包含 `windows.h` 再包含 `bcrypt.h`；decimal digit 做显式 `uint64_t` 计算 | Android 条件 entropy/backtrace syntax-only、Darwin 条件 locale syntax-only、variant syntax-only、格式检查和 diff check 通过 |
| 2026-08-05 | fix | Windows shared link 因 `WSAPoll` 缺少 winsock 库失败；macOS SDK 仍未声明 `strtod_l`；Linux ctest 在只构建库后运行导致 342 个测试 Not Run | Windows 静态/共享库链接 `ws2_32`；POSIX locale 转 double 改为 `uselocale()+strtod()`；Linux CI build step 改为完整 `cmake --build --preset dev` | workflow 解析、Darwin 条件 locale syntax-only、格式检查、diff check、dev build 和 ctest 344/344 通过 |
| 2026-08-03 | task | 将 Unicode/IDNA 代码片段从 `.inc` 迁移为 `.h` 并集中到生成目录 | 重命名 `src/core` 下 24 个数据/枚举片段并移动到 `src/core/generated/`，同步源码包含、CMake 生成/安装路径、生成器说明和维护文档；不改变片段内容或运行时行为 | CMake 配置/构建通过；全量 CTest 298/298；安装消费者通过 |
| 2026-07-31 | task | 实现首个 core foundation 构建切片 | 完成双产物、版本/内存 API、安装消费、示例和开发检查 | Linux dev 与 sanitizer 各 14/14；分析和格式检查通过 |
| 2026-07-31 | task | 完成 M1 基础契约 | 完成 checked math、Quark、CError、私有原子适配、双层错误示例及公共契约审计 | Linux dev 与 ASan 各 29/29；TSan 并发 3/3；分析和格式检查通过 |
| 2026-07-31 | task | 完成 M2 内存与引用数据 | 完成安全数组内存、引用计数、引用块、CBytes、CRefString、示例及消费审计 | Linux dev 与 ASan 各 45/45；TSan 并发 11/11；分析和格式检查通过 |
| 2026-07-31 | task | 完成 M4 线性容器 | 完成六类线性容器、所有权示例、随机模型与公共消费审计 | Linux dev 与 ASan 各 88/88；分析、格式、安装和导出检查通过 |
| 2026-07-31 | task | 完成 M5 哈希表与 AVL 树子项目 | 完成拥有型关联容器、不透明迭代器、随机模型、范围示例与公共消费接线 | Linux 全量结果见本次 M5 变更记录；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M5 CSequence 子项目 | 完成隐式 AVL 序列、迭代器、区间操作、稳定排序、示例与发布接线 | Linux dev 110/110；格式、静态分析、导出和安装消费通过；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M5 CNode 子项目 | 完成多叉节点树、所有权、摘链、遍历、深复制、示例与发布接线 | Linux dev 与 ASan/UBSan 定向通过；格式、静态分析和导出通过；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M5 CDataSet 子项目 | 完成关联数据 Research/Plan、公共契约、位置记录、并发 smoke、示例和发布接线 | Linux 关键链路、独立头、安装消费和精确导出通过；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M5 CHook 子项目 | 完成不透明 Hook 列表、引用保护、may-recurse、检查回调、示例与发布接线 | Linux dev/ASan/UBSan 各 129/129；TSan 不适用；格式、cppcheck、Hook clang-tidy、安装和导出通过 |
| 2026-08-01 | task | 完成 M6 CAlgorithm 子项目 | 完成连续数组排序、二分搜索、边界测试与发布接线 | Linux 关键链路验证通过；排序稳定性和非 Linux 平台仍未验证 |
| 2026-08-01 | task | 完成 M6 CBase64 子项目 | 完成标准 Base64 编解码、规范校验、边界测试与发布接线 | Linux dev 与 ASan/UBSan 135/135；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M6 CSHA256 子项目 | 完成 SHA-256 单次摘要、标准向量、长度边界与发布接线 | Linux dev 与 ASan/UBSan 138/138；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M6 HMAC-SHA256 子项目 | 完成一次性 HMAC、RFC 4231 向量、长密钥边界与发布接线 | Linux dev 与 ASan/UBSan 138/138；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M6 CRandom 子项目 | 完成可复现伪随机、无偏区间采样、生命周期测试与发布接线 | Linux dev 与 ASan/UBSan 141/141；非 Linux 平台仍待验证 |
| 2026-08-04 | task | 扩展 M6 CRandom 状态复制 | 增加从当前状态复制可复现生成器的公共 API、无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M6 CRandom 状态重置 | 增加复用已有生成器并恢复指定 seed 初始序列的公共 API、无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M6 CRandom 双精度采样 | 增加 `[0, 1)` 双精度采样 API、范围边界测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M6 CRandom 布尔采样 | 增加布尔采样 API、确定性序列测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-06 | task | GLib 功能对齐 Random 算法语义 | 将 `CRandom` 内部 PRNG 从 xorshift64* 切到 MT19937 状态模型，单 seed `5489` 和全局 seed 后的 uint32 序列按标准向量验证；保留现有 `c_*` API 和错误契约 | random/header 定向、格式、diff check 和全量 CTest 通过 |
| 2026-08-06 | task | GLib 功能对齐 Random 自动播种对象 | 增加 `c_random_new_auto_seeded()`，优先使用系统熵源，熵源失败时回退时间/进程扰动初始化非安全 PRNG；不新增 `g_*` 兼容入口 | Random 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | task | GLib 功能对齐 Random 对象 set_seed | 增加 `c_random_set_seed()`，用 32 位 seed 重置已有 `CRandom` 到可复现初始序列，与 `c_random_new(seed)` 的 32 位 MT19937 序列一致；不新增 `g_*` 兼容入口 | Random 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | task | GLib 功能对齐 Random 全局无符号范围 | 增加 `c_random_global_int_range()`，在进程级全局生成器上复用无偏 uint32 range 采样并保持 mutex 保护；不新增 `g_*` 兼容入口 | Random 静态/共享、header/export 定向验证通过，完整阶段验证继续 |
| 2026-08-04 | task | 扩展 M6 CUuid nil 查询 | 增加全零 UUID 查询 API、有效/非 nil/无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M6 CUuid 内容比较 | 增加 UUID 内容相等判断、差异值和无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M6 CUuid 字典序比较 | 增加 UUID 固定字节字典序比较、边界方向测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M6 CUuid 内容哈希 | 增加 UUID 稳定内容哈希、重复计算和无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CDate 闰年查询 | 增加受年份范围约束的闰年查询、边界年份测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CDate 月份天数查询 | 增加按年份月份查询天数、闰年和非法月份边界测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CDate ISO 星期查询 | 增加周一至周日 ISO 编号查询、日期边界测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CDate 年内序号查询 | 增加 1..366 年内序号、闰年边界测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CDateTime ISO 周查询 | 增加 ISO 周年/周数公共查询、周历边界测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | fix | 修复 M2 CDate 极大偏移边界 | 在日期反解前校验 1..9999 支持范围，避免超范围年份转换并验证失败不改对象 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 CDate 年份边界回归 | 覆盖 0001-01-01 与 9999-12-31 的越界加减及失败不变性 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 CDateTime 解析回归 | 覆盖合法 ISO 解析、非法日期错误偏移及失败输出不变性 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 TimeZone offset 集合回归 | 覆盖容量探测、容量足够成功返回、去重结果及 count 一致性 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CTimeZone 固定偏移相等判断 | 增加固定偏移 equality、差异偏移和无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CTimeZone 固定偏移哈希 | 增加固定偏移稳定哈希、相等值一致性和无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 CDateTime 微秒溢出回归 | 覆盖 INT64 极值加法、ERANGE 错误及失败不变性 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 TimeZone transition 边界回归 | 覆盖恰好命中 transition 秒时 next/previous 的严格前后语义 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 CDateTime 格式化失败回归 | 覆盖 ISO 格式化空对象错误及 text/size 输出参数保持不变 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 CDateTime pattern 错误回归 | 覆盖未知格式说明符错误及 text/size 输出参数保持不变 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 TimeZone 构造错误回归 | 覆盖空名称参数的 EINVAL 错误并保持正常规则加载路径 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 CTimeZone 偏移边界回归 | 覆盖 -86400/+86400 合法边界及超界非法值分界 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | test | 加强 M2 CDateTime ISO 偏移边界回归 | 覆盖 ±23:59 合法偏移和 +24:00 非法输入 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CDateTime 瞬时相等判断 | 增加按 Unix 微秒值判断相等、不同偏移同瞬时和无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CDateTime 瞬时哈希 | 增加基于 Unix 微秒值的稳定哈希、不同偏移一致性和无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | task | 增加 Date clamp/order 辅助能力 | 增加有效日期闭区间限制与升序排列入口，覆盖边界、交换和无效边界 | Date 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 Date struct tm 转换 | 增加公历日期到标准 `struct tm` 的午夜字段转换和原子失败语义 | Date 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 Date pattern 格式化 | 增加基于 `strftime` 的日期模板和兼容格式化入口，覆盖标准年月日输出 | Date 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 Date ISO-8601 解析 | 增加严格 `YYYY-MM-DD` 解析、错误偏移和失败输出不变性 | Date 静态/共享、导出和全量 CTest 通过 |
| 2026-08-04 | task | 扩展 M2 CDate 内容相等判断 | 增加日期值 equality、差异值和无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-04 | task | 扩展 M2 CDate 内容哈希 | 增加稳定日期哈希、相等值一致性和无效参数测试与导出接线 | 定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-01 | task | 完成 M6 CUuid 子项目 | 完成规范 UUID 解析、格式化、UUID v4 生成和发布接线 | Linux dev 与 ASan/UBSan 144/144；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 UTF-8 首个子项目 | 完成 UTF-8 校验、单码点解码、非法序列边界和发布接线 | Linux dev 与 ASan/UBSan 147/147；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 扩展 M7 UTF-8 基础子项目 | 增加单码点编码、码点计数、容量和非法码点边界 | Linux dev 与 ASan/UBSan 147/147；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 扩展 M7 UTF-8 基础子项目 | 增加按字节偏移的安全码点迭代和越界边界 | Linux dev 与 ASan/UBSan 147/147；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Unicode 标量值子项目 | 增加标量值、非字符判断并统一 UTF-8 编码边界 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Unicode White_Space 子项目 | 增加规范 White_Space 集合判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Unicode Cc 子项目 | 增加控制字符范围判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Unicode Cf 子项目 | 增加格式字符范围判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Unicode Private Use 子项目 | 增加 BMP 和补充私用区范围判断及边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Unicode Nd 子项目 | 增加 Unicode 17.0.0 十进制数字范围表和值查询 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 扩展 M7 UTF-8 基础子项目 | 增加从结束偏移向前的安全码点迭代和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 扩展 M7 UTF-8 基础子项目 | 增加首个非法字节偏移报告和成功终点语义 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 硬换行子项目 | 增加 LF/VT/FF/CR/NEL/LS/PS 判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 变体选择符子项目 | 增加 BMP 与补充区变体选择符判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Join_Control 子项目 | 增加 U+200C/U+200D 判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | fix | 修正 M7 Unicode 非字符上界 | 超出 U+10FFFF 的数值不再误判为非字符，并增加 uint32_t 上界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Default_Ignorable_Code_Point 子项目 | 增加 Unicode 17.0.0 默认可忽略码点范围表和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Pattern_White_Space 子项目 | 增加 Unicode 17.0.0 模式空白判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Bidi_Control 子项目 | 增加 Unicode 17.0.0 双向控制码点判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Deprecated 子项目 | 增加 Unicode 17.0.0 废弃码点判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Logical_Order_Exception 子项目 | 增加 Unicode 17.0.0 逻辑顺序例外码点判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Prepended_Concatenation_Mark 子项目 | 增加 Unicode 17.0.0 前置连接标记判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Hex_Digit 子项目 | 增加 Unicode 17.0.0 十六进制数字判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Regional_Indicator 子项目 | 增加 Unicode 17.0.0 区域指示符判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Unified_Ideograph 子项目 | 增加 Unicode 17.0.0 统一表意文字判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Radical 子项目 | 增加 Unicode 17.0.0 部首码点判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Ideographic 子项目 | 增加 Unicode 17.0.0 表意文字判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Dash 子项目 | 增加 Unicode 17.0.0 横线/破折号判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 ASCII_Hex_Digit 子项目 | 增加 Unicode 17.0.0 ASCII 十六进制数字判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Hyphen 子项目 | 增加 Unicode 17.0.0 连字符判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Quotation_Mark 子项目 | 增加 Unicode 17.0.0 引号判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Modifier_Combining_Mark 子项目 | 增加 Unicode 17.0.0 修饰组合标记判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Other_ID_Start 子项目 | 增加 Unicode 17.0.0 额外标识符起始码点判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Other_ID_Continue 子项目 | 增加 Unicode 17.0.0 额外标识符延续码点判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Other_Default_Ignorable_Code_Point 子项目 | 增加 Unicode 17.0.0 其他默认可忽略码点判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 IDS_Binary_Operator 子项目 | 增加 Unicode 17.0.0 表意描述二元运算符判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 IDS_Trinary_Operator 子项目 | 增加 Unicode 17.0.0 表意描述三元运算符判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 IDS_Unary_Operator 子项目 | 增加 Unicode 17.0.0 表意描述一元运算符判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Other_Uppercase 子项目 | 增加 Unicode 17.0.0 额外大写属性判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Other_Lowercase 子项目 | 增加 Unicode 17.0.0 额外小写属性判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Soft_Dotted 子项目 | 增加 Unicode 17.0.0 软点字符判断和边界测试 | Linux dev 与 ASan/UBSan 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | summary | 对齐 M7 Unicode 已实现事实 | 确认 ID_Compat_Math_Start 至 Scripts 的实现均已提交；剩余范围为分词、字符集转换及跨平台验证 | 独立 CMake 测试构建 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 增加 M7 Grapheme_Cluster_Break 查询 | 接入 Unicode 17.0.0 静态范围表与 Hangul 算法分类，增加公共 API 和导出/边界测试 | 格式检查通过；CMake/CTest、独立头、导出和安装消费者 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 增加 M7 Extended_Pictographic 属性查询 | 接入 Unicode 17.0.0 emoji-data 静态范围表，作为 UAX #29 字素簇算法的数据基础 | Linux CMake/CTest 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 增加 M7 UTF-8 Extended Grapheme Cluster 边界迭代 | 增加无分配下一边界 API，覆盖 UAX #29 GB3、GB4/GB5、GB6-GB9a、GB11 和 GB12/GB13 | Linux CMake/CTest 150/150；GB9c 在后续切片补齐 |
| 2026-08-01 | task | 完成 M7 Indic_Conjunct_Break 与 GB9c | 接入 Unicode 17.0.0 静态范围表，增加公开查询并覆盖 Consonant Extend* Linker Extend* × Consonant | GraphemeBreakTest 规范用例通过；Linux CMake/CTest 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Word_Break 与 UTF-8 单词边界迭代 | 接入 Unicode 17.0.0 Word_Break 静态范围表，增加查询和 `c_utf8_word_next()` | WordBreakTest 规范用例通过；Linux CMake/CTest 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 Sentence_Break 与 UTF-8 句子边界迭代 | 接入 Unicode 17.0.0 Sentence_Break 静态范围表，增加查询和 `c_utf8_sentence_next()` | SentenceBreakTest 规范用例通过；Linux CMake/CTest 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 完成 M7 基础字符集转换 | 增加 ASCII、ISO-8859-1/2/5/7/9/15、UTF-8、UTF-16/32、Windows-1251/1252 等内置编码之间的无 locale 转换和容量查询 | 字符集边界测试；Linux CMake/CTest 150/150；非 Linux 平台仍待验证 |
| 2026-08-01 | task | 启动 M8 简单 glob 匹配 | 增加无分配原始字节 glob 匹配、字符类、转义、独立头、静态/共享构建和导出接线 | 阶段性定向验证通过；后续全量 Linux 发布门禁已完成 |
| 2026-08-01 | task | 完成 M8 无第三方基础文本组件 | 增加 RFC 3986 通用 URI/percent 编解码和 ASCII hostname 校验，均为无分配公共 API | 阶段性定向验证通过；后续全量 Linux 发布门禁已完成 |
| 2026-08-01 | fix | 修正 M8 glob 字符类预校验状态 | 初始化字符类匹配状态，避免空文本模式预校验读取未初始化值，并增加非匹配字符类回归测试 | glob 静态/共享与 ASan/UBSan 定向通过 |
| 2026-08-01 | fix | 修正 UTF-16 读取的转换告警 | 显式收窄组合表达式结果，恢复严格 warnings-as-errors 下的 sanitizer 构建 | 全量 CTest 159/159；M8 新模块严格 ASan/UBSan 3/3 |
| 2026-08-01 | task | 内置 PCRE2 UTF-8 正则适配 | 导入并审计 PCRE2 10.47，私有静态链接 8-bit Unicode 库，增加 `CRegex` 编译/匹配/捕获 API、资源限制和导出/安装接线 | regex 定向、完整 CTest、Sanitizer、Valgrind、导出/安装和动态依赖审计通过 |
| 2026-08-02 | task | 完成 M9 CScanner 首切片 | 增加 UTF-8 视图扫描、token 位置、注释/数值/转义错误和公共发布接线 | Scanner 定向 5/5、ASan/UBSan 1/1、全量 CTest 168/168、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M9 Shell 参数处理 | 增加纯文本 quote/unquote/argv 分词、坏引号错误和公共发布接线 | Shell 定向 5/5、ASan/UBSan 1/1、全量 CTest 171/171、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M9 Markup 回调解析 | 增加 UTF-8 XML-like 嵌套解析、属性/注释/CDATA 回调、转义和公共发布接线 | Markup 定向、ASan/UBSan、全量 CTest 173/173、格式与安装导出通过 |
| 2026-08-06 | task | 增加 Bookmark 应用信息 DateTime 入口 | 新增 `c_bookmark_file_set/get_application_info_date_time()`，应用 stamp 可通过 `CDateTime` 读写并继续按 UTC Unix 秒保存 | Bookmark 静态/共享、头文件和导出测试通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark icon 默认 MIME | `c_bookmark_file_set_icon()` 在 href 非空且 MIME 为空时默认保存 `application/octet-stream`；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark icon 加载默认 MIME | 加载 `<bookmark:icon href=...>` 且缺少 type 时默认恢复 MIME 为 `application/octet-stream`；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark icon 查询可选输出 | `c_bookmark_file_get_icon()` 允许 href/MIME 输出分别为 NULL，两个都为 NULL 时仅检查 icon 是否存在；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark application info 查询可选输出 | `c_bookmark_file_get_app_info()`、`c_bookmark_file_get_application_info()` 和 DateTime 入口允许 exec/count/stamp 输出分别为 NULL；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark groups/applications 查询可选 count | `c_bookmark_file_get_groups()` 和 `c_bookmark_file_get_applications()` 允许 count 输出为 NULL，返回 NULL 终止数组；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark URI 查询可选 count | `c_bookmark_file_get_uris()` 允许 count 输出为 NULL，返回 NULL 终止数组；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark move-to-null 删除 | `c_bookmark_file_move_item()` 在 new URI 为 `CStringView{NULL,0}` 时删除旧 URI，普通空字符串仍为无效参数；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 KeyFile groups/keys 查询可选 count | `c_key_file_get_groups()` 和 `c_key_file_get_keys()` 允许 count 输出为 NULL，返回 NULL 终止数组；不新增 `g_*` 兼容入口 | KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 KeyFile string list 查询可选 count | `c_key_file_get_string_list()` 和 locale string list 允许 count 输出为 NULL，并保证返回 NULL 终止数组；不新增 `g_*` 兼容入口 | KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 KeyFile typed list 查询可选 count | `c_key_file_get_boolean_list()`、double/int64/int32/integer/uint64 list 查询允许 count 输出为 NULL；不新增 `g_*` 兼容入口 | KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 KeyFile set-comment NULL 删除 | `c_key_file_set_comment()` 在 comment 为 `CStringView{NULL,0}` 时删除组或键注释，普通空字符串仍可设置；不新增 `g_*` 兼容入口 | KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | task | 增加 KeyFile 列表转义语义 | 字符串列表支持 `\\n`、`\\t`、`\\r`、`\\s` 读写，未知转义保持 `EILSEQ` 失败 | KeyFile 静态/共享测试通过 |
| 2026-08-06 | task | 增加 Option callback 参数 | 新增 `C_OPTION_ARG_CALLBACK`、`C_OPTION_FLAG_NO_ARG` 和 `c_option_parse_with_data()`，覆盖必选值、无值和可选 NULL 值 callback | Option 静态/共享和头文件测试通过 |
| 2026-08-06 | GLib 功能对齐 Option filename 参数 | 增加 `C_OPTION_ARG_FILENAME` 和 `C_OPTION_ARG_FILENAME_ARRAY`，按本库字符串语义解析单值和重复文件名数组；help 输出显示 `FILENAME`/`FILENAMES`，remaining 可收集 filename array；不新增 `g_*` 兼容入口 | Option 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Option IN_MAIN help | `C_OPTION_FLAG_IN_MAIN` 分组选项在 `c_option_context_get_help()` 的主选项区展示，并从普通分组区排除；不新增 `g_*` 兼容入口 | Option 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Option deprecated help | `C_OPTION_FLAG_DEPRECATED` 选项在 `c_option_context_get_help()` 的选项名后标记 `(deprecated)`，标记文本复用 context translate hook；不新增 `g_*` 兼容入口 | Option 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 SystemInfo Desktop 特殊目录回退 | POSIX `c_system_get_user_special_dir("DESKTOP")` 在 `user-dirs.dirs` 不存在或没有 DESKTOP 项时回退 `$HOME/Desktop`，其他 special dir 保持原错误语义；不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel 自动行终止符 | `c_channel_set_line_terminator()` 接受 `CStringView{NULL,0}` 进入自动识别模式，读取行按 CR、LF 或 CRLF 停止并保留实际终止符；不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Option main group 查询 | 增加 `c_option_context_get_main_group()`，返回 context 当前 main group 的借用只读指针，未设置时返回 NULL；不新增 `g_*` 兼容入口 | Option 静态/共享、header/export 定向验证通过 |
| 2026-08-06 | GLib 功能对齐 Option help-enabled 状态 | 增加 `c_option_context_set_help_enabled()` 与 `c_option_context_get_help_enabled()`，默认开启并允许解析前切换；自动 help 输出矩阵仍未完整实现；不新增 `g_*` 兼容入口 | Option 静态/共享、header/export 定向验证通过 |
| 2026-08-06 | GLib 功能对齐 Option summary 设置 | 增加 `c_option_context_set_summary()`，解析前可复制新摘要或传 NULL 清空，解析后冻结拒绝修改；不新增 `g_*` 兼容入口 | Option 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Option argv0 程序名 | `c_option_context_parse()` 在程序名未设置时使用 `argv[0]` basename 调用自有 once 程序名初始化，已有名称不覆盖；不新增 `g_*` 兼容入口 | Option 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | task | 增加 Markup 属性收集 helper | 新增 `c_markup_collect_attributes()` 和 `CMarkupCollectType`，覆盖 string/strdup/boolean/tristate/optional 与未知/缺失/非法值失败 | Markup 静态/共享和头文件测试通过 |
| 2026-08-06 | task | 增加 Markup 当前元素查询 | 新增 `c_markup_context_get_element()`，startElement/endElement/text 回调内可读取当前打开或正在处理的元素，空栈返回空视图 | Markup 静态/共享、头文件和导出定向测试通过 |
| 2026-08-06 | task | 增加 Markup 元素栈查询 | 新增 `c_markup_context_get_element_stack()`，按当前元素到祖先元素返回栈快照；支持 count-only 查询和容量不足报告 | Markup 静态/共享、头文件和导出定向测试通过 |
| 2026-08-06 | task | 增加 Markup printf escaped | 新增 `c_markup_printf_escaped()` 和 `c_markup_vprintf_escaped()`，按 printf 转换项定位参数输出并转义，格式字面量保持原样 | Markup 静态/共享、头文件和导出定向测试通过 |
| 2026-08-06 | task | 增加 Markup offset 查询 | 新增 `c_markup_context_get_offset()`，返回当前解析字节偏移，错误后返回错误 offset | Markup 静态/共享、头文件和导出定向测试通过 |
| 2026-08-06 | task | 增加 Markup user data 查询 | 新增 `c_markup_context_get_user_data()`，返回创建上下文时传入的借用 userData | Markup 静态/共享、头文件和导出定向测试通过 |
| 2026-08-04 | task | 增加 Markup 分块 Context | 增加可跨 UTF-8/标记边界追加输入的拥有型上下文、结束解析和生命周期校验，保持原有一次性 API | Markup 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Markup 实体解码 | 新增预定义、十进制和十六进制数字实体解码，保持容量查询和非法标量失败语义 | Markup 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-02 | task | 完成 M9 Key File 内存解析 | 增加 UTF-8 组/键值解析、查询、修改、确定性序列化和失败原子性 | Key File 静态/共享、ASan/UBSan、全量 CTest 177/177、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M9 Bookmark 内存 XBEL 子集 | 增加 URI 项、标题/描述、实体编码、加载和序列化 | Bookmark 静态/共享、ASan/UBSan、全量 CTest 180/180、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M9 Option 无依赖命令行解析 | 增加长短选项、布尔/字符串/int64、剩余参数压缩和公共发布接线 | Option 静态/共享、ASan/UBSan、全量 CTest 183/183、格式与安装导出通过 |
| 2026-08-04 | task | 增加 Option Context | 增加摘要、选项定义复制、单次解析冻结和上下文释放 API，保持 `c_option_parse()` 兼容 | Option 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Option Context 帮助文本 | 增加摘要、短/长选项和参数类型的确定性帮助文本生成 | Option 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Option Context 解析回调 | 增加解析后回调，回调可观察已写入选项和压缩后的剩余参数；上下文仍只允许单次解析 | Option 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Option Context 选项分组 | 增加带标题的选项分组和分组帮助输出，保持既有无分组帮助格式 | Option 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 扩展 Option 无符号定宽整数 | 增加 `C_OPTION_ARG_UINT64`，支持完整 uint64 范围和负值拒绝 | Option 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Option 无符号 32 位整数 | 增加 `C_OPTION_ARG_UINT32` 和上界校验，溢出返回 ERANGE | Option 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 File 权限模式查询 | 新增 `c_file_get_mode()` 与既有设置接口配对，明确 POSIX/Windows 权限映射 | File 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Directory 创建权限模式 | 新增 `c_directory_create_with_mode()`，保留默认创建的 0700 行为并覆盖 POSIX 权限回归 | Directory 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 扩展 Directory 递归创建权限模式 | 新增 `c_directory_create_parents_with_mode()`，递归缺失目录时传递显式 mode | Directory 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Option 显式布尔参数 | 增加 `C_OPTION_ARG_BOOLEAN`，接受 `true/false` 与 `1/0`，保持无值 flag 兼容并在帮助中显示 BOOLEAN | Option 静态/共享、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Option 浮点参数 | 增加 `C_OPTION_ARG_DOUBLE`，复用 ASCII 浮点解析，帮助显示 DOUBLE 并保持失败输出不改 | Option 静态/共享、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Option 32 位整数参数 | 增加 `C_OPTION_ARG_INT32` 和范围校验，溢出返回 ERANGE 且保持目标值不变 | Option 静态/共享、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Option 字符串数组参数 | 增加可重复出现的 `C_OPTION_ARG_STRING_ARRAY`，追加拥有型副本并按 `c_strv_free()` 释放 | Option 静态/共享、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Regex 拥有型 MatchInfo | 增加复制输入文本、匹配状态、捕获数量和捕获文本视图查询，保持既有一次性匹配 ABI | Regex 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Regex literal replace/split | 增加受资源限制的全匹配原样替换和字符串向量分割，覆盖 UTF-8 边界及零长度匹配推进 | Regex 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Regex MatchInfo 迭代 | MatchInfo 独立复制编译模式，支持释放 CRegex 后迭代后续匹配 | Regex 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Regex 反向引用替换 | `c_regex_replace()` 支持 `\\1` 与 `\\g{1}` 捕获组引用，并覆盖无效组号失败语义 | Regex 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Regex 编译 flags | 新增 `c_regex_new_full()`，支持 caseless、multiline、dotall、extended flags，旧构造保持默认行为 | Regex 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Scanner symbol 表 | 增加标识符到整数值的注册、更新和 token 命中语义，保持未注册标识符兼容 | Scanner 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Scanner 注释跳过配置 | 增加默认启用、可分别关闭的单行/块注释跳过开关，关闭时保持原始 token 扫描 | Scanner 静态/共享、导出和全量 CTest 通过 |
| 2026-08-04 | fix | 修正 TimeZone offset 列表去重 | 容量不足时按规则类型完整去重并返回准确所需容量 | TimeZone 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-02 | task | 完成 M10 GNU MO 内存目录首切片 | 增加 MO 字节序/表校验、单数与双形式复数查询和公共发布接线 | MO 静态/共享、ASan/UBSan、全量 CTest 186/186、格式与安装导出通过 |
| 2026-08-04 | task | 增加 GNU MO 文件加载 | 增加从文件读取 MO 数据并保持失败原子性的 API，复用既有字节序和表校验 | MO 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 GNU MO locale/domain 搜索 | 按 locale variants、`LC_MESSAGES` 和 domain.mo 约定搜索加载，找不到时返回 ENOENT，不修改进程 locale | MO 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 GNU MO context 查询 | 按 `context\\004msgid` 规则查询上下文翻译，未命中回退 msgid | MO 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 GNU MO context plural 查询 | 按 context 组合键查询并选择 GNU MO 双形式，未命中回退单/复数原文 | MO 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加当前 Locale 名称查询 | 增加不修改进程 locale 的拥有型当前 locale 名称查询，并复用现有 codeset/language API | SystemInfo 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加基础 Unicode collation | 基于内置 Unicode 17.0.0 NFKD 和简单小写映射提供无 locale 的确定性比较 API，明确与完整 UCA 的边界 | Unicode 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 暴露 Unicode collation key | 增加可缓存的基础 collation key API，保持现有 compare 语义和 UCA 边界 | Unicode 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-02 | task | 完成 M10 显式 Locale 复数规则 | 增加无分配 locale 前缀规则和 GNU 形式索引公共 API | Plural 静态/共享、ASan/UBSan、全量 CTest 189/189、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M10 结构化日志同步回调首切片 | 增加日志级别、借用字段校验和无全局状态回调 | Log 静态/共享、ASan/UBSan、全量 CTest 192/192、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M10 非终止断言检查 | 增加条件检查、文件/行号报告和可选回调 | Assert 静态/共享、ASan/UBSan、全量 CTest 195/195、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M11 Variant 基础值首切片 | 增加标量类型、UTF-8 字符串、引用计数和严格取值 API | Variant 静态/共享、ASan/UBSan、全量 CTest 198/198、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M11 Variant Tuple 复合值 | 增加 Tuple 子值引用、数量查询、索引访问和失败回滚 | Variant 静态/共享、ASan/UBSan、全量 CTest 198/198、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M11 Variant 同质 Array 复合值 | 增加同质类型校验、子值引用和复用索引访问 API | Variant 静态/共享、ASan/UBSan、全量 CTest 198/198、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M11 Variant Builder 首切片 | 增加 Tuple/Array 引用收集、同质校验、end 生成和 Builder 复用 | Builder 静态/共享、ASan/UBSan、全量 CTest 201/201、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M11 Variant Iterator 首切片 | 增加 Tuple/Array 顺序迭代、父值持有和子值新引用输出 | Iterator 静态/共享、Variant ASan/UBSan 11/11、全量 CTest 204/204、格式与安装导出通过；后续 89 号任务已闭合 Node 深复制测试泄漏 |
| 2026-08-02 | task | 完成 M11 Variant 文本/二进制序列化首切片 | 增加六种 Variant 类型的 canonical 编解码、深度限制和错误偏移 | 序列化静态/共享、定向 ASan/UBSan 14/14、全量 CTest 207/207、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M11 Variant 规范与模糊输入验证 | 增加规范向量、确定性随机 round-trip、非法输入语料和深度限制回归 | 静态/共享 fuzz 风格测试、定向 ASan/UBSan 16/16、全量 CTest 209/209、格式与安装导出通过 |
| 2026-08-06 | task | GLib 功能对齐 Variant parser 空白语义 | `c_variant_parse_text()`/typed canonical parser 在文本表达式前后跳过 ASCII 空白；内部紧凑文本格式本身未扩展为完整 GLib text grammar | variant_serialize 定向、格式、diff check 和全量 CTest 通过 |
| 2026-08-02 | task | 完成 M11 Variant 独立 fuzz harness | 增加文本/二进制 canonical 边界向量、显式非法输入语料和无第三方运行时依赖的确定性静态/共享 fuzz harness | 定向 harness、全量 CTest、ASan/UBSan/TSan、Valgrind、clang-tidy、cppcheck、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M12 CSpinLock 首切片 | 增加无 pthread 运行时依赖的原子自旋锁和竞争测试 | 静态/共享、TSan 4/4、定向 ASan/UBSan 19/19、全量 CTest 212/212、格式与安装导出通过 |
| 2026-08-02 | task | 完成 M12 COnce 首切片 | 增加无 pthread 运行时依赖的一次性初始化状态机和竞争测试 | 静态/共享、TSan 7/7、定向 ASan/UBSan 22/22、全量 CTest 215/215、格式与安装导出通过；ldd 仅含 libc 和动态加载器 |
| 2026-08-02 | task | 完成 M12 CAsyncQueue 首切片 | 增加基于平台 mutex/condition 的线程安全异步队列与 close 语义 | 静态/共享、线程相关 TSan 23/23、定向 ASan/UBSan 38/38、全量 CTest 227/227、格式与安装导出通过；当前 Linux ldd 仅含 libc 和动态加载器 |
| 2026-08-02 | task | 完成 M12 CTls 首切片 | 增加无 pthread 运行时依赖的固定键槽线程本地存储 | 静态/共享、TSan 13/13、定向 ASan/UBSan 28/28、全量 CTest 221/221、格式与安装导出通过；ldd 仅含 libc 和动态加载器 |
| 2026-08-02 | task | 完成 M12 CThreadId 首切片 | 增加无 pthread 运行时依赖的进程内线程身份获取和比较 | 静态/共享、线程相关 TSan 20/20、定向 ASan/UBSan 35/35、全量 CTest 224/224、格式与安装导出通过；ldd 仅含 libc 和动态加载器 |
| 2026-08-02 | task | 优化 M12 自旋等待 | 为 CSpinLock 和 CAsyncQueue 忙等路径加入平台 pause/yield hint，保持 API/ABI 和无系统库依赖不变 | 全量 CTest 224/224、关键 ASan/UBSan 22/22、关键 TSan 7/7、格式与动态依赖检查通过 |
| 2026-08-02 | task | 完成 M12 CThread 生命周期首切片 | 增加 POSIX/Windows create、join、free 和 Threads 依赖传递 | 静态/共享、线程相关 TSan 20/20、定向 ASan/UBSan 35/35、全量 CTest 224/224、格式与安装导出通过；当前 Linux ldd 仅含 libc 和动态加载器 |
| 2026-08-02 | task | 完成 M12 CThread 超时 join 首切片 | 增加完成状态通知、毫秒超时等待、超时后继续 join 和句柄生命周期保持 | 静态/共享、线程/线程池/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M12 CAsyncQueue 超时弹出首切片 | 增加毫秒超时、零超时、关闭空队列和输出保持语义 | 静态/共享、异步队列/导出/头文件消费者 TSan 3/3、ASan/UBSan 3/3、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 CContext 超时迭代首切片 | 增加毫秒超时、零超时、已有任务执行和锁外回调语义 | 静态/共享、Context/导出/头文件消费者 TSan 3/3、ASan/UBSan 3/3、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 MainLoop 有界运行首切片 | 增加单调总超时、零超时、quit 返回和连续任务预算语义 | 静态/共享、MainLoop/导出/头文件消费者 TSan 3/3、ASan/UBSan 3/3、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M12 线程池待处理任务取消首切片 | 增加取消回调、实际取消数量和执行中任务不打断语义 | 静态/共享、线程池/导出/头文件消费者 TSan 3/3、ASan/UBSan 3/3、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M12 线程池待处理数量首切片 | 增加线程安全队列长度快照、取消后归零和执行中任务排除语义 | 静态/共享、线程池/导出/头文件消费者 TSan 3/3、ASan/UBSan 3/3、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M12 线程池超时 join 首切片 | 增加单调总超时、逐 worker join 状态和超时后续接语义 | 静态/共享、线程池/导出/头文件消费者 TSan 3/3、ASan/UBSan 3/3、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M12 线程池任务优先级高级切片 | 增加私有排序队列、`c_thread_pool_push_priority()`、同优先级 FIFO 和优先级取消顺序 | 线程池静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、cppcheck、clang-tidy、格式与全量 CTest 265/265 通过 |
| 2026-08-02 | task | 完成 M12 CThreadPool 首切片 | 增加固定 worker、条件队列 drain、close/join/free 和任务回调 | 静态/共享、线程相关 TSan 23/23、定向 ASan/UBSan 38/38、全量 CTest 227/227、格式与安装导出通过；当前 Linux ldd 仅含 libc 和动态加载器 |
| 2026-08-02 | task | 完成 M13 时间基础首切片 | 增加跨平台单调微秒时钟和 Unix 实时微秒时钟 | 静态/共享、时间/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 230/230、格式通过 |
| 2026-08-02 | task | 完成 M13 环境变量首切片 | 增加跨平台环境变量读取、设置、覆盖和删除 | 静态/共享、环境/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 233/233、格式通过 |
| 2026-08-02 | task | 完成 M13 路径基础首切片 | 增加跨平台绝对路径判断和路径片段拼接 | 静态/共享、路径/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 236/236、格式通过 |
| 2026-08-02 | task | 完成 M13 文件读取首切片 | 增加跨平台二进制文件完整读取和空文件语义 | 静态/共享、文件/导出/安装消费者 TSan 11/11、ASan/UBSan 11/11、全量 CTest 239/239、格式通过 |
| 2026-08-02 | task | 完成 M13 文件写入首切片 | 增加二进制覆盖写入、空文件截断、NULL 数据校验和关闭失败传播 | 静态/共享、文件/导出/安装消费者 TSan 8/8、ASan/UBSan 8/8、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M13 原子文件写入首切片 | 增加同目录独占临时文件、完整写入后原子替换和失败清理 | 静态/共享、文件/映射/导出/安装消费者 TSan 8/8、ASan/UBSan 8/8、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M13 目录读取首切片 | 增加跨平台直接子项枚举、过滤和排序 | 静态/共享、目录/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 251/251、格式通过 |
| 2026-08-02 | task | 完成 M13 递归目录创建首切片 | 增加跨平台逐层创建父目录、已有目录复用和普通文件冲突错误 | 静态/共享、目录/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M13 文件映射首切片 | 增加跨平台只读文件映射、长度查询和显式释放 | 静态/共享、映射/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 245/245、格式通过 |
| 2026-08-02 | task | 完成 M13 Channel 首切片 | 增加同步文件 Channel、读写模式、传输量和显式关闭 | 静态/共享、Channel/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 248/248、格式通过 |
| 2026-08-04 | task | 扩展 Channel 同步流能力 | 增加 FD 复制包装、读写复合模式、flush、EOF、seek/tell、拥有型按行读取、双向内置编码转换，固化 descriptor 所有权、空 EOF、行尾和 EILSEQ 语义 | Channel 静态/共享、FD/读写/编码/定位/行读取/导出、格式和全量 CTest 通过 |
| 2026-08-02 | task | 完成 M13 时区基础首切片 | 增加基于平台时区数据库的当前本地 UTC 偏移查询 | 静态/共享、时区/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 251/251、格式通过 |
| 2026-08-02 | task | 完成 M13 目录修改首切片 | 增加单层目录创建和空目录删除 | 静态/共享、目录/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 251/251、格式通过 |
| 2026-08-02 | task | 完成 M13 文件大小首切片 | 增加普通文件大小查询和非普通文件拒绝语义 | 静态/共享、文件/映射/导出/安装消费者 TSan 14/14、ASan/UBSan 14/14、全量 CTest 251/251、格式通过 |
| 2026-08-02 | task | 完成 M14 进程启动首切片 | 增加跨平台 spawn、wait、退出码和显式释放 | 静态/共享、进程/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 254/254、格式通过 |
| 2026-08-02 | task | 完成 M14 进程终止首切片 | 增加跨平台 terminate 请求并复用 wait/free 生命周期 | 静态/共享、进程/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 254/254、格式通过 |
| 2026-08-02 | task | 完成 M14 进程超时等待首切片 | 增加毫秒超时等待、ETIMEDOUT 和后续 terminate/wait 语义 | 静态/共享、进程/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 254/254、格式通过 |
| 2026-08-02 | task | 完成 M14 进程环境传递首切片 | 增加按调用方环境数组启动和 NULL 环境继承语义 | 静态/共享、进程/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 254/254、格式通过 |
| 2026-08-02 | task | 完成 M14 进程 stdin/stdout 管道首切片 | 增加管道启动、单次同步读写、端点关闭和 wait/free 生命周期接线 | 静态/共享、进程/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 254/254、格式通过 |
| 2026-08-02 | task | 完成 M14 进程 stderr 管道首切片 | 增加 stderr 独立管道、读取、关闭和输出隔离测试 | 静态/共享、进程/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 254/254、格式通过 |
| 2026-08-02 | task | 完成 M14 进程管道读取超时首切片 | 增加 stdout/stderr 有界读取、ETIMEDOUT、EOF 和超时不消费语义 | 静态/共享、进程/导出/安装消费者 TSan/ASan/UBSan 各 5/5、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M14 Process 运行状态查询高级切片 | 增加 `c_process_is_running()`、POSIX/Windows 非阻塞查询和退出码缓存兼容 | 进程静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、cppcheck、clang-tidy、格式与全量 CTest 265/265 通过 |
| 2026-08-02 | task | 完成 GLib core I.1 Process 工作目录首切片 | 增加普通/管道进程工作目录入口，POSIX 使用子进程 chdir，Windows 使用 CreateProcess 工作目录参数 | 进程静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core I.2 Process PATH 搜索首切片 | 增加普通/管道显式 PATH 搜索入口，复用平台既有搜索语义 | 进程静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core J.1 编译型 Glob Pattern 首切片 | 增加可复用模式对象、深复制、相等判断和复用匹配 | Glob 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core J.2 URI 组件序列化首切片 | 增加 URI 组件重组、拥有型输出和 round-trip 语义 | URI 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-05 | task | 增加 URI 拥有型对象模型 | 增加对象复制/释放、组件访问、序列化和基础 reference resolve；保留既有借用型 `CUri` 解析 API | URI 静态/共享定向验证进行中 |
| 2026-08-05 | task | 增加 Charset fallback 转换能力 | 在非法源序列或目标不可表示码点处使用调用方指定的 Unicode replacement code point，保持原转换 API 不变 | UTF8/Channel 静态/共享定向验证进行中 |
| 2026-08-05 | task | 增加 Source ID 与 thread-default 构造入口 | 为 Source 分配非零单调 ID，提供带 ID 校验的取消和 idle/timeout/periodic 的 thread-default Context 构造入口 | Source 静态/共享定向验证进行中 |
| 2026-08-05 | task | 补齐字符串基础工具 | 增加 prefix/suffix、按字符集 split、strip/chug/chomp 和 locale-free ASCII 大小写转换 | String util 静态/共享定向验证进行中 |
| 2026-08-05 | task | 增加 UTF-8 casefold、substring 与 UCS-4 转换 | 使用现有 Unicode 表执行无 locale 的小写折叠、按 code point 子串和 UTF-8/UCS-4 容量查询转换 | UTF8 静态/共享定向验证进行中 |
| 2026-08-05 | task | 增加 CSList 公共封装 | 以现有 ForwardList 为后端提供独立 `CSList`/`c_slist_*` 命名，保持析构、接管、steal、copy 和遍历语义 | CSList 静态/共享、导出/安装、ASan/TSan/Valgrind 通过 |
| 2026-08-05 | task | 增加 KeyFile/BookmarkFile 错误域映射 | 在保留 errno 失败契约的同时，提供稳定的领域错误枚举映射 | KeyFile/Bookmark 静态/共享定向验证进行中 |
| 2026-08-02 | task | 完成 GLib core J.3 KeyFile 标量类型首切片 | 增加布尔/int64 类型读写、严格解析和失败输出保护 | KeyFile 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core J.4 KeyFile double/字符串列表首切片 | 增加 C locale double、分号/反斜杠字符串列表读写、失败输出保护 | KeyFile 静态/共享、导出/安装消费者、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core K.1 显式日志 Router 首切片 | 增加 handler 注册/移除、domain/level 过滤、fatal mask 和多线程 emit | Log 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core K.2 系统熵源首切片 | 增加独立系统熵源 API、POSIX/Apple/Windows portability 和安全用途边界 | Random 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core K.3 Backtrace 原始栈帧首切片 | 增加原始地址采集、POSIX/Windows portability 和无副作用诊断边界 | Backtrace 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core K.4 Bookmark URI 查询首切片 | 增加条目数量和拥有型 URI 快照查询 | Bookmark 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core K.5 系统信息查询首切片 | 增加用户、HOME、临时目录和主机名拥有型查询 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-02 | task | 完成 GLib core K.6 用户数据/配置/缓存目录首切片 | 增加 XDG 与 Windows 用户目录查询、默认回退和无副作用契约 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.7 用户 runtime/state 目录首切片 | 增加 XDG runtime/state 与 Windows 平台映射 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.8 系统数据/配置目录首切片 | 增加 XDG 与 PROGRAMDATA 目录列表查询 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.9 OS metadata 查询首切片 | 增加 os-release 键值查询、文件回退和无缓存契约 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.10 XDG 特殊用户目录首切片 | 增加 user-dirs.dirs 八个固定目录查询和 `$HOME` 展开 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.11 程序名与应用名首切片 | 增加线程安全名称 getter/setter、复制/清除和应用名回退 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.12 真实用户名查询首切片 | 增加 passwd GECOS/账户名查询和 Windows USERNAME 映射 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.13 PATH 程序查找首切片 | 增加同步 PATH 查找、显式路径和普通/可执行文件检查 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.14 当前工作目录查询首切片 | 增加 POSIX getcwd/Windows GetCurrentDirectoryA 拥有型查询 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.15 字符集查询首切片 | 增加 POSIX nl_langinfo(CODESET) 和 Windows code page 查询 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.16 语言环境名称首切片 | 增加语言环境变量优先级和冒号列表查询 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.17 locale 变体首切片 | 增加 X/Open locale 组件降级组合和拥有型列表 | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.18 位工具首切片 | 增加位扫描、位存储宽度、独立头和安装导出 | Bit 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.19 字节大小格式化首切片 | 增加十进制 SI 单位、byte 单复数和固定小数格式 | Format 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.20 完整大小格式化首切片 | 增加 IEC/bit flags、溢出检查和 full API | Format 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.21 大小格式化输出 flags 首切片 | 增加 long/only value/only unit 输出和互斥校验 | Format 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.22 旧式大小显示首切片 | 增加 1024 进制 KB 后缀和兼容入口 | Format 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.23 字符集判定首切片 | 增加字符集副本和 UTF-8 判定组合 API | SystemInfo 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.24 调试选项解析首切片 | 增加 CDebugKey、分隔符解析、all/help 和无分配位掩码计算 | Debug 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.25 有界格式化首切片 | 增加 snprintf/vsnprintf 包装、截断、长度测量和参数保护 | Format 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.26 指针清空首切片 | 增加无析构指针清空和所有权边界测试 | Memory 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core K.27 进程退出回调首切片 | 增加 CVoidFunc/c_atexit、NULL 错误和正常注册边界 | Utility 静态/共享、导出/安装消费者、Sanitizer、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core E.1 字符串向量 Builder 首切片 | 增加 CStrvBuilder 引用、复制/接管追加、批量追加和可复用导出 | StrvBuilder 静态/共享、导出/安装消费者、Sanitizer、Valgrind、格式与全量 CTest 回归通过 |
| 2026-08-03 | task | 完成 GLib core E.2 CString/字符串块首切片 | 固化任意字节、内嵌 NUL、强失败保证、所有权消费和 UTF-8 不隐式校验契约；补充非法 UTF-8 与内嵌 NUL 回归 | 普通/ASan/UBSan/TSan 全量 CTest 298/298、Valgrind 10/10、format-check 和 analyze 通过；LSan 受 ptrace 环境限制 |
| 2026-08-03 | task | 完成 GLib core E.3 CStringChunk 字符串池首切片 | 增加按需固定块、复制插入、chunk 生命周期内稳定借用指针和批量释放；冻结失败、内嵌 NUL、UTF-8 与线程边界 | 普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10、format-check 和 analyze 通过；LSan 受 ptrace 环境限制 |
| 2026-08-03 | task | 完成 GLib core G.3 Variant 完整标量与 D-Bus 字符串类型首切片 | 增加 y/n/q/i/u/h 对应标量、object-path/signature 校验、静态/共享构造读取和 clib canonical 文本/二进制 round-trip | Variant 定向 21/21、普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind memory 10/10、导出/安装消费者和 format-check 通过 |
| 2026-08-03 | task | 完成 GLib core G.4 Variant Maybe/Variant 包装首切片 | 增加空 Maybe、Variant 强引用包装、0/1 子值访问、64 层深度限制和 clib canonical round-trip | Variant 定向 21/21、普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind memory 10/10、导出/安装消费者和 format-check 通过 |
| 2026-08-03 | task | 完成 GLib core G.5 Dictionary/Fixed Array 类型底座首切片 | 增加 DictEntry、Dictionary、Fixed Array、强引用构造、空容器类型元数据和统一迭代访问 | Variant 静态/共享定向通过；lookup、编解码和全量门禁待 G3.2/G3.3 |
| 2026-08-03 | task | 完成 GLib core G.6 Dictionary lookup 与 canonical 编解码首切片 | 增加标量键 lookup、未命中 NULL/新引用语义和 DictEntry/Dictionary/Fixed Array 文本/二进制 round-trip | Variant 定向 21/21、普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind memory 10/10、导出/安装消费者和 format-check 通过 |
| 2026-08-03 | task | 完成 GLib core G.7 Variant Builder 容器类型扩展首切片 | 增加 DictEntry/Dictionary/Fixed Array Builder 和显式元素类型构造；保留既有 Builder 语义 | Variant Builder 静态/共享定向通过；G4.2/G4.3 全量门禁待完成 |
| 2026-08-03 | task | 完成 GLib core G.8 Variant equal/compare/hash/print 首切片 | 增加完整值相等、同类型标量比较、稳定 hash 和 canonical 诊断打印 | Variant 静态/共享定向通过；G4.3 全量门禁待完成 |
| 2026-08-03 | task | 完成 GLib core G.9 Variant G1–G4 首轮收口 | 收口完整标量、Maybe/Variant、Dictionary/Fixed Array、Builder、Iterator、lookup、比较/hash/打印和 canonical 边界 | Variant 定向 21/21、普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind memory 10/10、导出/安装消费者和 format-check 通过 |
| 2026-08-04 | task | 增加 GVariant 容器子类型查询 | 增加 `c_variant_get_child_type()`，无需创建临时引用即可查询容器子值类型 | Variant 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 收口 GLib core 233 GVariant 公共语义首轮 | 增加 `c_variant_is_container()`、`c_variant_is_of_type()`，修复 `variant-dict.h` 安装接线；不改变 clib canonical 序列化格式 | Variant/导出/安装消费者 24/24、format-check 和 diff check 通过 |
| 2026-08-04 | task | 增加 GVariant Array 元素类型查询 | 为普通 Array 补齐与 FixedArray 对称的元素类型公共查询 | Variant 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-05 | task | 增加 GVariant bytestring 与字符串数组值 API | 增加 bytestring、字符串数组和 object-path 数组的构造/复制，失败保持输出参数不变 | Variant 静态/共享定向验证进行中 |
| 2026-08-05 | task | 增加 GVariant Builder 嵌套 frame API | 增加 `open/open_typed/close`，支持多层子 Builder、关闭后自动加入父 Builder，未关闭时 `end` 返回 `EBUSY` | Builder 静态/共享定向验证进行中 |
| 2026-08-05 | task | 增加 GVariant format/raw data API | 增加标量 format varargs 构造/读取、文本 parse 别名、clib binary raw data 构造/复制和序列化大小查询 | Variant serialize 静态/共享定向验证进行中 |
| 2026-08-03 | task | 完成 GLib core L2.1 TZif 历史规则查询首切片 | 新增不可变 `CTimeZoneRules`、系统 zoneinfo TZif v2/v3 解析和按 Unix 秒查询 offset/DST；保留旧固定偏移 ABI | TimeZone 静态/共享 DST 向量、导出和安装消费者定向通过；L2.2/L2.3 待完成 |
| 2026-08-03 | task | 完成 GLib core L2.2 DateTime DST/歧义状态首切片 | 新增按历史规则初始化 DateTime、正常/不存在/歧义状态和失败原子性 | DateTime/TimeZone 静态/共享定向 4/4；L2.3 全量门禁待完成 |
| 2026-08-03 | task | 完成 GLib core L2.3 DateTime/TimeZone 历史规则首轮收口 | 收口 TZif v2/v3、历史 offset/DST、DateTime 本地时间状态、导出/安装和全量发布门禁 | DateTime/TimeZone 定向、普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind memory 10/10、format-check 通过 |
| 2026-08-04 | task | 启动 GLib core 233 DateTime/TimeZone 完整语义 | 增加 ISO-8601 解析/格式化、命名时区瞬时转换，并修复负 Unix 时间的偏移溢出判断；保留既有固定偏移 ABI | DateTime 定向 4/4、普通 CTest 329/330；安装消费者的 `variant-dict.h` 接线失败待 GVariant 阶段处理 |
| 2026-08-04 | task | 扩展 GLib core 233 TimeZone transition 查询 | 增加规则 identifier、前后 transition 查询，返回前后 offset/DST；不改变既有 TZif 解析和固定偏移 ABI | DateTime/TimeZone 定向 6/6、format-check、diff check 通过 |
| 2026-08-04 | task | 增加 DateTime pattern 格式化 | 增加 `%Y/%m/%d/%H/%M/%S/%f/%z/%%` 模板字段，按保存偏移展开并保持失败原子性 | DateTime 定向 10/10、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 扩展 DateTime pattern 格式化 | 增加星期、月份、年内日、12/24 小时制、AM/PM 和 Unix 秒字段，保持未知字段失败 | DateTime Extended 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 DateTime pattern 组合字段 | 增加 `%F/%D/%R/%T/%r/%n/%t` 常用组合和空白字段 | DateTime Extended 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 扩展 DateTime 周历格式化 | 增加 `%C/%y/%u/%w/%U/%W/%V/%G/%g` 年份、星期和 ISO 周历字段，保持固定英文输出和失败原子性 | DateTime Extended、format-check 和共享库导出测试通过 |
| 2026-08-04 | task | 扩展 DateTime 常用组合格式化 | 增加 `%c/%x/%X/%v` 日期时间组合字段，保持固定英文月份/星期输出 | DateTime Extended、format-check 和共享库导出测试通过 |
| 2026-08-04 | task | 增加 DateTime 命名时区状态查询 | 增加按瞬时查询时区缩写和夏令时状态的只读 API，复用既有 TZif 规则和失败语义 | 普通 CTest 306/306；DateTime/TimeZone、头文件、导出和安装消费者通过 |
| 2026-08-04 | task | 增加 DateTime 固定偏移转换 | 增加同一瞬时转换到固定 UTC 偏移和 UTC 的结果型入口，支持原位转换并明确不伪造命名时区身份 | DateTime 静态/共享、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 DateTime 日历字段查询 | 增加 ISO 星期和年内日查询，复用保存偏移展开逻辑并保持失败输出不改 | DateTime Extended、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 DateTime 秒数查询 | 增加包含微秒小数的当前分钟秒数查询，复用现有时间展开和错误语义 | DateTime Extended、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 DateTime Unix 秒互操作 | 增加 Unix 秒级构造和输出，明确负微秒按 floor 转换并保持微秒 API 不变 | DateTime 静态/共享、负时间、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 DateTime 单字段 getter | 增加 year/month/day/hour/minute 查询并复用现有展开逻辑 | DateTime 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 DateTime 本地 now 构造 | 增加当前瞬时的系统固定偏移构造，保持 DateTime 输出原子性 | DateTime 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 DateTime 秒/微秒 getter | 增加单数秒和微秒部分查询，复用现有时间展开逻辑并保留旧 API | DateTime 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 TimeZone transition 区间查询 | 增加按 Unix 秒查询 `[start, end)` offset/DST 区间，复用 TZif transition 数组 | TimeZone 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 TimeZone transition 枚举 | 增加 transition 数量和按索引读取前后 offset/DST，复用已有 TZif 数据 | TimeZone 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 扩展 Scanner C++ 注释配置 | 增加可选 `//` 单行注释跳过，默认关闭并保持原有 `/` 符号语义 | Scanner 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Charset 错误偏移查询 | 保留原转换 API，新增 EILSEQ 源字节偏移输出并覆盖不可表示码点与非法字节 | UTF-8/Charset 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Date 字段 getter | 增加 year/month/day 输出参数查询并复用日期有效性校验 | Date 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加可复用 HMAC-SHA-256 上下文 | 增加拥有型流式 HMAC 对象、分段 update、可重复 final/reset/copy 和安全清零释放，保留一次性 API | Checksum 静态/共享、RFC 向量、导出和全量 CTest 通过 |
| 2026-08-04 | task | 增加 SHA-384/SHA-512 摘要 | 增加标准 SHA-384/SHA-512 一次性摘要 API、固定长度常量、标准向量和导出检查 | Checksum 静态/共享、标准向量、独立头和共享库导出通过 |
| 2026-08-04 | task | 增加 CRC32 摘要 | 增加 IEEE CRC32 一次性摘要、统一上下文算法枚举、按块增量状态、标准向量和导出检查 | Checksum 静态/共享、分段标准向量、独立头和共享库导出通过 |
| 2026-08-04 | task | 增加 MD5 增量上下文 | 统一 `CChecksum` 的 MD5 分段 update/final/reset/copy 路径，复用现有 MD5 压缩函数并增加标准向量 | Checksum 静态/共享、分段标准向量、独立头和共享库导出通过 |
| 2026-08-04 | task | 增加 SHA-256 增量上下文 | 统一 `CChecksum` 的 SHA-256 分段 update/final/reset/copy 路径，复用现有 SHA-256 压缩函数并增加标准向量 | Checksum 静态/共享、分段标准向量、独立头和共享库导出通过 |
| 2026-08-04 | task | 增加 SHA-384/SHA-512 增量上下文 | 统一 `CChecksum` 的 SHA-384/SHA-512 分段 update/final/reset/copy 路径，复用 128 字节压缩函数并处理 128 位长度编码 | Checksum 静态/共享、分段标准向量、独立头和共享库导出通过 |
| 2026-08-04 | task | 增加 SHA-1 增量上下文 | 统一 `CChecksum` 的 SHA-1 分段 update/final/reset/copy 路径，复用既有 SHA-1 状态机并增加标准向量 | Checksum 静态/共享、分段标准向量、独立头和共享库导出通过 |
| 2026-08-04 | fix | 收口统一 Checksum 状态存储 | 移除已不再使用的消息缓存，六种统一摘要上下文均只保留按块增量状态 | Checksum 静态/共享、copy/reset/free、格式和全量 CTest 通过 |
| 2026-08-06 | task | GLib 功能对齐 Checksum hex string | 增加 `c_checksum_get_string()`，返回当前通用摘要上下文的小写十六进制拥有型字符串，复用可重复 final 语义且不结束上下文；不新增 `g_*` 兼容入口 | Checksum 静态/共享、header/export 定向验证通过，完整阶段验证继续 |
| 2026-08-04 | task | 增加 TimeZone abbreviation 查询 | 保留 TZif ttinfo 缩写表并按 Unix 瞬时查询 EST/EDT 等时区缩写 | TimeZone 定向 8/8、format-check 和共享库导出测试通过 |
| 2026-08-04 | task | 扩展 TimeZone 规则引用计数 | 增加原子 `ref/unref` 生命周期入口，保留 `free` 单引用兼容行为并覆盖共享引用释放 | TimeZone 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 扩展 TimeZone 构造入口 | 增加标识符、UTC 和固定偏移规则构造，并覆盖固定偏移查询与标识符格式 | TimeZone 静态/共享、导出和全量 CTest通过 |
| 2026-08-03 | task | 完成 GLib core L3.1 Source 扩展回调首切片 | 新增 prepare/check/dispatch 扩展 Source、手动触发和活动状态校验，保持旧 Source ABI | Source 静态/共享、导出和安装消费者定向 4/4；L3.2/L3.3 待完成 |
| 2026-08-03 | task | 完成 GLib core L3.2 Source attach/detach 与 ready time 首切片 | 增加扩展 Source attach/detach、ready time 读写、分离后触发拒绝和跨线程安全投递边界 | Source 静态/共享定向通过；L3.3 全量并发门禁待完成 |
| 2026-08-03 | task | 完成 GLib core L3.3 MainContext/Source 可扩展模型首轮收口 | 收口扩展 Source 回调、attach/detach、ready time、跨线程 trigger、独立头、导出/安装消费者和生命周期测试 | 普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind memory 10/10、format-check、导出和安装消费者通过 |
| 2026-08-04 | task | 增加 Context thread-default 栈 | 增加 TLS 支持的嵌套 push/pop/get API，线程退出时清理栈记录并校验逆序弹出 | Context 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Context ownership 子集 | 增加 acquire/release/is_owner 线程所有权 API，关闭 Context 拒绝获取，非所有者释放返回 EPERM | Context 静态/共享、独立头、导出和全量 CTest 通过 |
| 2026-08-04 | task | 加固 Source ready time 并发访问 | 使用 Source 回调锁保护 Extended Source ready time 的跨线程 set/get，保持回调不持锁执行 | Source 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Source 生命周期状态查询 | 增加绑定 Context 和 attached 状态的只读查询，保持 destroy、attach/detach 和回调引用语义不变 | Source 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | fix | 加固 Source attach 状态线程安全 | 将 Extended Source attached 状态改为原子状态，attach/detach 使用 CAS，避免跨线程状态竞争 | Source 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | feat | 增加 Context close 生命周期 | 增加显式 close/closed 查询，关闭时拒绝新任务并唤醒等待者，最终释放仍由 free 完成 | Context 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 Source priority 查询 | 增加当前 Source 优先级读取 API，保持数值越小越先调度语义 | Source 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 扩展 GLib core 233 Source 生命周期回调 | 增加 `c_source_new_extended_full()` 和最后引用销毁通知，保留旧 Source 构造和销毁语义 | Source/Context 定向 6/6、format-check、diff check 通过 |
| 2026-08-03 | plan | 启动 GLib core L4 文件类型/符号链接安全模型 | 冻结 `CFileType`、follow/no-follow、链接目标所有权、TOCTOU、POSIX lstat/openat 与 Windows reparse point 边界；按 228 L4.2–L4.4 分步实施 | Research 完成，Plan 进行中；代码阶段尚未开始 |
| 2026-08-03 | task | 完成 GLib core L4.2 文件类型查询首切片 | 增加 `CFileType` 和显式 follow/no-follow 查询；POSIX 使用 `stat/lstat`，Windows 将 reparse point 显式报告为 REPARSE；不改变 `c_file_size()` | file 静态/共享、独立头、导出和安装消费者定向通过；L4.3 链接目标读取进行中 |
| 2026-08-03 | task | 完成 GLib core L4.3 链接目标读取首切片 | 增加拥有型 `c_file_read_link()`，POSIX 动态扩容、相对目标原样返回和失败原子性；Windows 首轮明确 ENOTSUP | file 静态/共享、独立头、导出、安装消费者、format-check 和长目标/非链接回归通过；L4.4 收口进行中 |
| 2026-08-03 | task | 完成 GLib core L4.4 文件类型/符号链接安全模型首轮收口 | 收口 `CFileType`、follow/no-follow、原始链接目标所有权、TOCTOU 警示和 POSIX/Windows 能力差异；递归删除继续延期 | 普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind MemCheck 10/10、format-check、导出和安装消费者通过；analyze 受既有 time-zone/variant 历史诊断阻断 |
| 2026-08-03 | plan | 启动 GLib core L5 Process owning reaper/process group | 冻结独立 `CProcessOwner`、唯一回收权、后台 reaper、取消/超时、POSIX process group 与 Windows Job Object capability 边界；按 229 L5.2–L5.4 分步实施 | Research 完成，Plan 进行中；代码阶段尚未开始 |
| 2026-08-03 | task | 完成 GLib core L5.2 CProcessOwner owning wait/reaper 首切片 | 新增无管道 `CProcessOwner`、后台 shared wait、显式 terminate/free 和回收线程 join；保持既有 CProcess/Child Source 所有权 | Process 静态/共享、独立头、导出和安装消费者定向通过；L5.3 group/job 进行中 |
| 2026-08-03 | task | 完成 GLib core L5.3 POSIX process group capability 首切片 | 增加显式 `c_process_owner_spawn_group()`，POSIX 建立独立 process group 并组级终止；Windows 明确返回 ENOTSUP | Process 静态/共享、独立头、导出和安装消费者定向通过；L5.4 全量门禁进行中 |
| 2026-08-03 | task | 完成 GLib core L5.4 Process owning/reaper 首轮收口 | 收口 `CProcessOwner` 无管道 owning wait/reaper、terminate/free、POSIX group capability 和旧 CProcess 隔离 | 普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind MemCheck 10/10、format-check、导出和安装消费者通过；analyze 受既有 time-zone/variant 历史诊断阻断 |
| 2026-08-03 | plan | 启动 GLib core L6 容器、KeyFile/Bookmark 补齐 | 冻结容器现有能力不重复造 ABI，按 groups/keys/locale、Bookmark 元数据/时间/删除和稳定格式边界分步实现 | Research 完成，Plan 进行中；代码阶段尚未开始 |
| 2026-08-03 | task | 完成 GLib core L6.2 容器能力审计 | 确认现有容器已覆盖排序、lower/upper bound、批量移动/删除、查找和 destroy 组合；不新增重复公共 ABI | 普通/ASan/UBSan/TSan 受影响容器套件 22/22 通过；L6.3 KeyFile 进行中 |
| 2026-08-03 | task | 完成 GLib core L6.3 KeyFile groups/keys 与 locale 首切片 | 增加拥有型 groups/keys 快照、locale 专属键读写和基础 key 回退；不改变既有转义/序列化格式 | KeyFile 静态/共享、ASan/UBSan/TSan、独立头、导出和安装消费者定向通过；L6.4 Bookmark 已完成，进入阶段验证 |
| 2026-08-04 | task | 扩展 KeyFile locale 变体回退 | 使用显式 locale variants 链查找 locale 专属键，再回退基础键 | KeyFile 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-03 | task | 完成 GLib core L6.4 Bookmark 元数据与时间字段 | 增加 MIME、应用信息、分组、private、删除及 Unix 秒字段；XBEL 保持稳定顺序并支持 round-trip | Bookmark 静态/共享、独立头、导出、安装消费者和格式定向通过；L6.5 全量验证进行中 |
| 2026-08-04 | task | 增加 KeyFile/Bookmark 文件 I/O | 增加 UTF-8 文件加载和原子保存 API，失败保持对象状态；明确当前不保留原始注释/空白 | KeyFile/Bookmark 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-04 | task | 增加 KeyFile 未修改格式保留 | 加载后缓存原始 UTF-8 文本，未修改序列化时保留注释、CRLF 和空白；修改后继续使用既有确定性序列化 | KeyFile 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-05 | task | 扩展 KeyFile 引用计数 | 增加原子 `ref/unref` 生命周期入口，保留 `free` 单引用兼容行为并覆盖共享引用释放 | KeyFile 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 KeyFile bytes 加载 | 从不可变 `CBytes` 读取 UTF-8 配置，借用输入且复用现有失败保持语义 | KeyFile 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 KeyFile 目录搜索加载 | 按目录顺序查找首个文件并返回命中路径，复用文件加载和失败保持语义 | KeyFile 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 KeyFile 数据目录搜索加载 | 按 XDG 用户/系统数据目录顺序搜索配置文件，复用目录加载和失败原子性 | KeyFile 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 Bookmark 数据目录搜索加载 | 按 XDG 用户/系统数据目录顺序搜索 XBEL 文件并返回命中路径 | Bookmark 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 TimeZone 独立 DST 查询 | 增加按 Unix 秒查询夏令时状态的兼容入口，复用既有历史规则解析 | TimeZone 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 Date valid 兼容入口 | 增加日期、年月日、Julian day 和字段级旧版有效性查询别名 | Date 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 Date ISO-8601 格式化 | 增加固定 `YYYY-MM-DD` ASCII 输出入口，独立于 locale | Date 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 DateTime ISO-8601 解析兼容命名 | 增加 `from_iso8601` 入口，复用既有严格解析和错误偏移语义 | DateTime 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 Date ISO-8601 解析兼容命名 | 增加 `from_iso8601` 入口，复用既有严格日期解析和错误偏移语义 | Date 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 DateTime add_full | 增加组合年月日时分秒调整和小数秒微秒四舍五入，保持失败原子性 | DateTime 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 DateTime Unix 输出兼容命名 | 增加 `to_unix`/`to_unix_usec` 别名，保持负时间 floor 和微秒输出语义 | DateTime 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 DateTime 本地转换 | 增加同一瞬时按调用时系统固定偏移转换的入口，明确不承诺历史本地时区规则 | DateTime 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 DateTime 时区转换兼容入口 | 增加 `to_timezone` 命名别名，复用既有命名规则瞬时转换语义 | DateTime 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 TimeZone 本地构造入口 | 按 `TZ` 或 POSIX `/etc/localtime` zoneinfo 链接发现当前本地规则，无法发现时返回 `ENOTSUP` | TimeZone 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 DateTime Unix 本地构造 | 增加 Unix 秒/微秒按调用时系统固定偏移构造入口，复用既有偏移构造与失败语义 | DateTime 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 增加 DateTime 命名时区 now 构造 | 增加当前瞬时按命名时区历史规则展开的构造入口 | DateTime 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 补齐内建 I/O Source 事件快照 | readable/writable Source 的 `c_source_get_poll_fd()` 报告读写事件及 `C_POLL_ERR|C_POLL_HUP`，custom Poll Source 保持调用方事件原样 | Source 静态/共享、导出和全量 CTest 通过 |
| 2026-08-05 | task | 补齐 I/O Source 取消等待 | 后台 poll/句柄等待周期检查 active，空闲 Source destroy 可及时结束且不关闭调用方句柄 | Source 静态/共享、format-check 和全量 CTest 通过 |
| 2026-08-04 | task | 增加 Bookmark 未修改格式保留 | 加载后缓存原始 XBEL 文本，未修改序列化时保留输入字节；各类成功修改后回退到稳定 XBEL 序列化 | Bookmark 静态/共享、格式检查和共享库导出测试通过 |
| 2026-08-03 | summary | 完成 GLib core L6 容器、KeyFile/Bookmark 补齐 | L6.2 容器审计无新增 ABI；L6.3 KeyFile groups/keys/locale；L6.4 Bookmark 元数据/应用/分组/private/删除/Unix 秒 | 普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10、格式/cppcheck/导出/安装消费者通过；clang-tidy 仅保留既有 time-zone/variant 基线问题，详见 230 Summary |
| 2026-08-03 | task | 完成 GLib core B.3 TLS destructor 首切片 | 增加带 `CDestroyNotify` 的 TLS key、4 轮线程退出析构、外部线程显式清理，并接入 CThread 自动收尾 | TLS 静态/共享、独立头、导出和安装消费者定向通过；阶段级验证进行中 |
| 2026-08-03 | summary | 完成 GLib core B.3 TLS destructor | 固化 key destructor、析构前清空、4 轮重入收口、CThread 自动清理和外部线程显式清理边界 | 普通 CTest 301/301；ASan/UBSan、TSan、Valgrind TLS 定向、格式、导出和安装消费者通过；clang-tidy 仅剩既有 time-zone/variant 基线问题 |
| 2026-08-03 | task | 实现 GLib core F.12 非跟随递归目录删除 | 增加 `c_directory_remove_recursive()`，POSIX 使用 lstat/unlink，Windows 不进入 reparse point；根保护和 fail-fast 语义已冻结 | 目录静态/共享、独立头、格式、导出和安装消费者定向通过；F12.3 安全边界测试进行中 |
| 2026-08-03 | task | 完成 GLib core F.12 安全边界测试 | 覆盖根路径、`.`/`..` 拒绝、symlink 叶子删除且目标保留和递归清理 | 目录静态/共享、导出/安装消费者和格式定向通过；F12.4 阶段验证进行中 |
| 2026-08-03 | summary | 完成 GLib core F.12 非跟随递归目录删除 | 固化根保护、lstat/非跟随 symlink、Windows reparse point 不进入和 fail-fast 部分完成语义 | 普通 CTest 301/301；ASan/UBSan、TSan、Valgrind 目录定向、cppcheck、格式、导出和安装消费者通过 |
| 2026-08-03 | task | 完成 M12 ThreadPool 运行中失败快照首切片 | 增加 result pool 运行中首个任务失败的独立副本查询；保持旧回调、join/free、取消和任务所有权语义 | 普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10、format-check 和 analyze 通过；LSan 受 ptrace 环境限制 |
| 2026-08-02 | validation | 收敛 Linux 发布门禁 | cppcheck、clang-tidy、clang-format、全量 CTest 265/265、Valgrind MemCheck、CPack/安装消费者、导出符号、版本、许可证和动态依赖审计通过；跨平台环境仍待验证 |
| 2026-08-02 | task | 完成 M15 CContext 首切片 | 增加线程安全任务投递、阻塞/非阻塞迭代、pending 查询和释放时任务丢弃语义 | 静态/共享、Context/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 257/257、格式通过 |
| 2026-08-02 | task | 完成 M15 CMainLoop 首切片 | 增加绑定 Context 的阻塞运行、跨线程 quit 唤醒和停止后释放 | 静态/共享、Context/Loop/导出/安装消费者 TSan 8/8、ASan/UBSan 8/8、全量 CTest 260/260、格式通过 |
| 2026-08-02 | task | 完成 M15 CSource Idle 首切片 | 增加可重复 Idle 回调、返回值控制重复调度、取消和任务引用保护 | 静态/共享、Context/Loop/Source/导出/安装消费者 TSan 11/11、ASan/UBSan 11/11、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 CSource Timer 首切片 | 增加一次性超时投递、平台线程等待、到期前取消和线程引用释放 | 静态/共享、Context/Loop/Source/导出/安装消费者 TSan 11/11、ASan/UBSan 11/11、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 CSource 可读 I/O 首切片 | 增加 POSIX poll/Windows 句柄等待、一次性可读投递、取消和句柄非拥有语义 | 静态/共享、Context/Loop/Source/导出/安装消费者 TSan 11/11、ASan/UBSan 11/11、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 CSource 可写 I/O 首切片 | 增加 POSIX POLLOUT/Windows 句柄等待、一次性可写投递、取消和句柄非拥有语义 | 静态/共享、Context/Loop/Source/导出/安装消费者 TSan 11/11、ASan/UBSan 11/11、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 CSource Child 首切片 | 增加子进程有限等待、退出码回调、取消和进程非拥有语义 | 静态/共享、Context/Loop/Source/导出/安装消费者 TSan 11/11、ASan/UBSan 11/11、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 CSource 周期 Timer 首切片 | 增加按间隔重复投递、Context 线程回调、返回值停止、取消唤醒和单 Source 回调不重入语义 | 静态/共享、Context/Loop/Source/导出/安装消费者 TSan 11/11、ASan/UBSan 11/11、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 CSource Signal 首切片 | 增加平台信号处理器、原子待处理标记、Context 线程回调、单信号号占用和旧处理器恢复 | 静态/共享、Context/Loop/Source/导出/安装消费者 TSan 11/11、ASan/UBSan 11/11、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 Context 优先级任务首切片 | 增加数值优先级、同优先级 FIFO、默认 API 兼容和关闭时有序队列释放 | 静态/共享、Context/导出/安装消费者 TSan 5/5、ASan/UBSan 5/5、全量 CTest 263/263、格式通过 |
| 2026-08-02 | task | 完成 M15 Source 调度优先级首个高级切片 | 增加 `c_source_set_priority()`、原子优先级存储、后续投递排序和已入队任务不重排契约 | Source 静态/共享、导出/安装消费者、ASan/UBSan/TSan、Valgrind、cppcheck、clang-tidy、格式与全量 CTest 265/265 通过 |
| 2026-08-02 | validation | 建立 M12–M15 高级能力矩阵并修复 M15 并发边界 | 明确已完成、契约缺失和暂不实现范围；修复周期 Source 回调期间跨线程 destroy 提前销毁 callback 同步对象的问题 | M15 Source 静态/共享、TSan/ASan/UBSan 各 2/2；全量 CTest 265/265；格式通过 |
| 2026-08-02 | validation | 补齐 M15 Source/MainLoop 生命周期与并发规范测试 | 覆盖 Timer 提前 destroy、false 停止、Context/Source 释放顺序、周期回调不重入、并发 destroy 唯一成功、Context 投递并发和跨线程 quit | Source/MainLoop 静态/共享、TSan/ASan/UBSan 各 4/4；Valgrind 0 errors；全量 CTest 265/265；格式通过 |
| 2026-08-02 | validation | 补齐 M12 ThreadPool 与 M14 Process 并发规范测试 | 覆盖线程池 push/close、cancel_pending/worker、任务单次执行、进程 terminate/wait、terminate/is_running、管道读超时/关闭/退出竞态；内部进程生命周期标志和管道端点使用私有同步 | ThreadPool/Process 静态/共享、TSan/ASan/UBSan 各 4/4；Valgrind 主测试 0 errors；全量 CTest 265/265；格式通过 |
| 2026-08-02 | audit | 明确 M12/M14 并发契约并完成 Linux 发布审计 | 固化 terminate 与 wait/is_running、管道读写/关闭边界；wait 与 is_running 并发仍属契约外；完成许可证、CPack、导出、版本和依赖检查 | 安装/CPack/导出/ldd、analyze、format、Valgrind 和全量 CTest 通过；Windows/macOS/Android 与远端 CI 未执行 |
| 2026-08-02 | research/validation | 完成 M15 生命周期/公平性与 M13 I/O 契约审计 | 固化 Source 回调自销毁、Context/Source 顺序、attach/detach、优先级饥饿、同步 Channel、文件并发、文件通知、异步 I/O 和时区更新边界；增加同优先级 Source FIFO 测试 | TSan/ASan/UBSan 定向、Valgrind 0 errors、全量 CTest 265/265、format-check 和 analyze 通过；跨平台和远端 CI 未执行 |
| 2026-08-02 | research/validation | 闭合 M12/M14 未决契约分类 | 将原“契约缺失”细分为禁止/不支持、内部行为未承诺、需要新 API 和暂不实现；明确 M14 wait/free/管道边界、M12 任务所有权/取消边界；增加管道重复 close 正向测试 | Process/ThreadPool 静态共享、TSan/ASan/UBSan 4/4、Valgrind、全量 CTest 265/265、format-check 和 analyze 通过；不新增 ABI |
| 2026-08-02 | task | 完成 M12 任务失败传播首个 API 切片 | 保留旧 ThreadPool ABI，新增结果回调构造和 join 后首个失败独立副本查询；区分任务失败、取消、投递失败和 worker 回收失败；补齐七项边界测试 | ThreadPool 静态/共享、TSan/ASan/UBSan 2/2、Valgrind 0 errors、C99/C++、导出/安装消费者、普通全量 CTest 265/265、format-check 和 analyze 通过；Node 泄漏由后续 89 号任务修正 |
| 2026-08-02 | fix | 修正 CNode 深复制测试的 NULL 所有权并补释放规范 | 明确复制结果兼容来源节点析构回调；NULL 来源且无析构回调时不分配；增加深复制数据析构次数断言 | 普通/TSan/ASan-UBSan、Valgrind、全量 CTest、analyze 和 format-check 结果见 89 号总结；非 Linux 平台仍未验证 |
| 2026-08-01 | task | 增加严格 IDNA2008 ToASCII/ToUnicode | 接入 Unicode 17.0.0 IDNA 派生属性范围表、NFC、上下文/Bidi 校验和 Punycode 双向转换，提供容量/错误偏移 API | 全量 CTest 165/165；ASan/UBSan 定向 1/1 |
| 2026-07-31 | fix | sanitizer 安装消费者缺少运行时链接要求 | 插桩库向消费者传播 sanitizer 链接选项，编译插桩仍保持私有 | 安装后的静态、动态消费者在 ASan/UBSan 下均通过 |
| 2026-07-31 | task | 设计首个可交付构建切片 | 确认同次构建双产物、源码布局、安装头、版本 API、可见性和平台验证范围 | 书面规格一致性审查，待实施后执行 CMake/CTest 验证 |
| 2026-07-31 | task | 将已确认的规范纳入当前工作流并迁移旧设计文档 | 建立长期开发事实、core 模块文档与索引；旧独立规格不再作为事实源 | 文档结构、引用、占位符和 Git 范围检查 |

## 6. 变更记录

| 2026-08-05 | GLib alignment follow-up 4 P0 首批 | 增加 `c_spawn_*` 同步/命令行入口、spawn exit 错误域、Unix pipe/nonblocking/fd path 薄兼容层，以及绑定全局 default Context 的 idle/timeout Source ID 便利入口；新增 unix 头文件、安装清单、静态/共享与头文件测试 | Process/Source/Unix 静态共享定向 7/7 通过；完整阶段验证继续 |

| 2026-08-05 | GLib alignment follow-up 2 | 增加递归 GVariant format/build/get 与子值复制；iconv 命名转换和 locale/filename UTF-8 入口；URI flags/build/join 与 user/password/auth-params；数组、PointerArray、ForwardList/GSList 引用、排序和遍历；Tree Node 与 Sequence iterator 状态入口；gstdio 包装；结构化日志 writer、CTest 单项查询和显式目录 gettext 兼容入口 | 相关静态/共享定向测试、格式检查和共享库导出测试通过；完整阶段验证继续 |

| 2026-08-05 | GLib semantic subset Task 8 | 增加 `CStdioFileInfo` 与 `c_stdio_fopen/remove/rename/stat` 跨平台 C stdio/stat 薄封装；NULL 参数统一返回 `EINVAL`，不改变既有文件 API | stdio 静态/共享、独立头、导出、安装消费者和格式检查通过 |
| 2026-08-05 | GLib semantic subset Task 5 | 增加整数解析、C 风格转义和 UTF-8/UTF-16 双向转换；无效代理项、溢出和容量不足保持失败原子性 | String/UTF-8 静态/共享、格式检查和导出通过 |
| 2026-08-05 | GLib semantic subset Task 3 | 增加 `c_channel_get_poll_handle()` 与非拥有 `c_channel_watch()`，复用 `CSource` poll 机制且不转移 descriptor 所有权 | Channel 静态/共享、格式、导出和安装消费者通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark application_info count0 删除 | `c_bookmark_file_set_app_info()`/`set_application_info()` 在 count 为 0 时删除指定应用记录，缺失 URI 或应用仍返回 `ENOENT`；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Scanner scope0 fallback | 新增 `c_scanner_set_scope_0_fallback()`，开启后当前非 0 scope 的普通符号查询和扫描匹配在未命中当前 scope 时回退 scope 0，指定 scope 查询/遍历仍保持精确 scope；不新增 `g_*` 兼容入口 | Scanner 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Random 对象 set_seed | 新增 `c_random_set_seed()`，用 32 位 seed 重置已有 `CRandom` 到可复现初始序列，与 `c_random_new(seed)` 的 32 位 MT19937 序列一致；不新增 `g_*` 兼容入口 | Random 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel buffered 状态 | 新增 `c_channel_set_buffered()`/`c_channel_get_buffered()`，作为现有 `C_CHANNEL_BUFFER_FULL`/`NONE` 缓冲模式的布尔便利入口，并与 `C_CHANNEL_FLAG_BUFFERED` 快照一致；不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel 错误域 | 新增 `CChannelError`、`c_channel_error_quark()` 和 `c_channel_error_from_errno()`，将常见 I/O errno 分类到 channel 错误码；现有 I/O API 仍保持 errno 返回契约，不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel buffer size | 新增 `c_channel_set_buffer_size()`/`c_channel_get_buffer_size()`，在不改变当前缓冲 mode 的前提下更新/查询 Channel 记录的 setvbuf size；不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Option Help Options | `c_option_context_get_help()` 在 help-enabled 时生成内置 `Help Options` 段，包含 `-h/--help` 或 `-?/--help`，有分组时包含 `--help-all`；关闭 help-enabled 时不生成内置帮助项；不新增 `g_*` 兼容入口 | Option 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Markup end_parse 可选错误偏移 | `c_markup_context_end_parse()` 允许 error offset 输出为 NULL，成功和失败均保持原 errno/状态语义；不新增 `g_*` 兼容入口 | Markup 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Source 按 ID 命名 | 新增 `c_source_set_name_by_id()`，通过全局 source registry 按 ID 设置 Source 名称，未知 ID 返回 `ENOENT`；不新增 `g_*` 兼容入口 | Source 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Source 状态与 timeout 便利入口 | 新增 `c_source_is_destroyed()` 查询保留引用下显式销毁或自然完成后的状态，`c_source_clear_ready_time()` 将 Extended Source ready time 恢复为未设置，`c_timeout_add_once()` 和 `c_timeout_add_seconds_once()` 保证回调返回 true 也只投递一次，`c_timeout_add_seconds_full()` 支持 seconds 入口的 priority/destroy notify；`glib-compat.h` 增加对应安全宏映射 | Source 静态/共享、header source、header glib-compat、export、dev 构建、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-06 | GLib 功能对齐 Source ns 时间与 child-watch 便利入口 | 新增 `c_source_new_timeout_ns()`/default 以纳秒间隔创建 timeout source、`c_source_get_time_ns()` 查询 Source Context 单调纳秒时间、`c_idle_remove_by_data()` 和 `c_child_watch_add()`/full；`glib-compat.h` 增加 `G_SOURCE_FUNC`、`GSourceOnceFunc`、`GChildWatchFunc`、`GPid`、once callback adapter、child-watch adapter 和 timeout-ns wrapper | Source 静态/共享、header source、header glib-compat、export、dev 构建、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-06 | GLib 功能对齐 Source context 复制与 indirect callback | 新增 `c_source_dup_context()` 返回 Source Context 的强引用，`CSourceCallbackFuncs` 和 `c_source_set_callback_indirect()` 通过 callback object 的 `get` 延迟解析真实回调并在 Source 释放/替换时调用 `unref`；`glib-compat.h` 补 `GSourceCallbackFuncs`、`g_source_dup_context`、`g_source_set_callback_indirect`、`g_source_remove_by_user_data`、`g_source_remove_by_funcs_user_data`、`g_clear_handle_id` 和 `g_steal_handle_id` | Source 静态/共享、header source、header glib-compat、export、dev 构建、触碰 Source 文件 clang-format dry-run、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-06 | GLib 功能对齐 Source 原生构造与 attach 迁移形态 | 新增未注册的 `c_idle_source_new()`、`c_timeout_source_new()`、`c_timeout_source_new_ns()`、`c_timeout_source_new_seconds()` 和 `c_source_attach_to_context()`；`glib-compat.h` 将 `g_idle_source_new()`、`g_timeout_source_new*()` 和 `g_source_attach(source, context)` 切到 GLib 风格“先构造 Source、`set_callback`、再 attach 到 Context”的调用形态；仍不提供 `g_source_new(funcs, struct_size)` 的内嵌扩展内存模型 | Source 静态/共享、header source、header glib-compat、export、dev 构建、触碰 Source 文件 clang-format dry-run、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-06 | GLib 功能对齐自定义 Source callback dispatch | 新增 `CSourceCallbackSourceFuncs` 和 `c_source_new_callback()`，为自定义 Source 提供 `prepare/check/dispatch/finalize` 函数表，其中 dispatch 同时接收 Source、后设 `CSourceFunc` callback、callback data 和 source state；source state 的 destroy notify 与 callback destroy notify 分离，补齐功能完整性而不复刻 `g_source_new(funcs, struct_size)` 内嵌内存 ABI | Source 静态/共享、header source、export、dev 构建、触碰 Source 文件 clang-format dry-run、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-06 | GLib 功能对齐 Source 嵌套 main loop 语义 | `can_recurse=false` 的 Source 在 dispatch 期间不会被嵌套 `c_context_iteration()` 再次选中，`can_recurse=true` 时允许同一 ready Source 重入；callback-aware 自定义 Source 未设置 callback 时仍进入 dispatch，并传入 NULL callback/callback data 交由 Source 函数表处理 | Source 静态/共享、header source、export、dev 构建、触碰 Source 文件 clang-format dry-run、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-10 | GLib 功能对齐 Source 阻塞 fd 等待与 priority 调度 | `c_context_iteration(true)`/`c_main_loop_run()` 的阻塞等待改为通过 `c_context_query()` 汇总 Context wakeup 与 Source fd 后 poll，使 `c_source_add_poll()`/`c_source_add_unix_fd()` ready 时可直接唤醒 main loop；新增 `CContextSourcePriorityFunc` 与 `c_context_source_register_full_many_priority()`，Source ready 选择、`prepare/query/check` 按 Source priority 过滤和选择 | Source/Context 静态/共享、header context/source、export、dev 构建、触碰文件 clang-format dry-run、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-10 | GLib 功能对齐 Source 多 fd query 暴露 | 新增 `CContextSourcePollManyFunc` 与 `c_context_source_register_full_many()`，Source attach 切到 multi poll adapter，使 `c_context_query()` 能返回同一 Source 上全部 `c_source_add_poll()`/`c_source_add_unix_fd()` 条目；旧单 fd adapter 保持兼容 | Source 静态/共享、header context/source、export、dev 构建、触碰文件 clang-format dry-run、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-10 | Source 裸 pid child watch | 新增 `CPid`、`CChildWatchFunc`、`c_child_watch_source_new()`、`c_child_watch_pid_source_new()`、`c_child_watch_pid_add()` 和 `c_child_watch_pid_add_full()`，POSIX 可直接 watch `fork()` 得到的裸 pid 并用 `waitpid()` 回收；`c_child_watch_pid_source_new()` 支持后设 callback + attach 模型；`glib-compat.h` 仅保留已有 `g_child_watch_add*()` 裸 pid 适配，不新增 `g_child_watch_source_new()` wrapper | Source/header glib-compat/export 定向、dev 构建、核心 Source 文件 clang-format dry-run、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-06 | GLib 功能对齐 Source 多 fd 自定义事件源 | `c_source_add_poll()` 与 `c_source_add_unix_fd()` 支持同一 Source 挂多个 poll 条目；query 阶段一次性轮询全部条目并回填各自 `revents`，unix fd tag 保持 opaque 节点指针并支持逐 tag modify/query/remove | Source 静态/共享、header source、export、dev 构建、触碰 Source 文件 clang-format dry-run、diff check 与全量 CTest 348/348 通过；全量 format-check 受既有格式基线阻断 |
| 2026-08-06 | GLib 功能对齐 Bookmark add_application 时间戳 | `c_bookmark_file_add_application()` 新增或重复注册应用时写入当前 UTC Unix 秒，重复注册继续递增 count；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Bookmark add_application 默认应用信息 | `c_bookmark_file_add_application()` 在 name 为空时使用当前应用名/程序名回退，在 exec 为空时生成 `程序名 %u`；不新增 `g_*` 兼容入口 | Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 KeyFile locale 基础回退来源 | `c_key_file_get_locale_for_key()` 在未命中 locale 专属 key 但命中未翻译基础 key 时返回 `C`，与 `get_locale_string/list()` 的基础值来源一致；不新增 `g_*` 兼容入口 | KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 KeyFile locale C 基础键 | `c_key_file_set_locale_string/list(..., "C", ...)` 写入未翻译基础 key，`get_locale_*("C")` 读取基础 key 且 `get_locale_for_key(..., "C")` 报告 `C`；不新增 `g_*` 兼容入口 | KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel 切片 | 增加 `c_channel_get_flags()`、`c_channel_get_line_terminator()` 和 `c_channel_read_line_full()`，覆盖模式 flag 快照、行终止符查询和行终止符位置输出，不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export、全量 CTest 324/324、触及文件格式和 diff check 通过 |
| 2026-08-06 | GLib 功能对齐 Channel fd 查询 | 增加 `c_channel_get_fd()` 返回 Channel 当前 C runtime fd，`c_channel_get_poll_handle()` 复用该入口；不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel 生命周期切片 | 增加 `c_channel_ref/unref` 与 `c_channel_set/get_close_on_unref()`，默认最后 unref 关闭流，`c_channel_close()` 关闭流并释放一个引用，不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证和全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | GLib 功能对齐 Channel read-to-end 可选 length | `c_channel_read_to_end()` 允许 size 输出为 NULL，仍返回拥有型 NUL 终止缓冲，不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel read-line 可选 length | `c_channel_read_line()`、`c_channel_read_line_full()`、`c_channel_read_line_utf8()` 和默认编码入口允许 length 输出为 NULL，仍返回拥有型 NUL 终止行缓冲，不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel read/write 可选 transferred | `c_channel_read()`、`c_channel_write()`、`c_channel_write_utf8()` 和默认编码写入入口允许 transferred 输出为 NULL，零长度读写仍成功且不移动位置，不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Channel read-char 可选 value | `c_channel_read_char()` 允许 value 输出为 NULL，成功时仍消费一个字节，不新增 `g_*` 兼容入口 | Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 GVariant format 借用 bytestring 切片 | 增加 `^&ay` 格式扫描/匹配/构造/读取，读取返回 Variant 生命周期内稳定的借用 bytes 缓存，`^ay` 保持拥有型复制；不新增 `g_*` 兼容入口 | Variant 静态/共享定向验证和全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | GLib 功能对齐 DateTime/TimeZone 本地歧义时间切片 | 增加 `c_datetime_init_timezone_full()` 与 `CDateTimeLocalChoice`，歧义本地时间支持 reject/earliest/latest，正常时间保持原语义，不存在时间仍失败；不新增 `g_*` 兼容入口 | DateTime 静态/共享、header/export 定向验证和全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐系统工具切片 | 扩展 `c_get_*` 便利层，补用户数据/配置/缓存/runtime/state 目录、系统数据/配置目录、OS info 和 special dir 转发入口，不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header_utils/export 定向验证通过 |
| 2026-08-06 | GLib 功能对齐系统工具 host name 便利入口 | 增加 `c_get_host_name()` 转发到 `c_system_get_host_name()`，补齐主机名查询的自有前缀便利层，不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header_utils/export 定向、格式、diff check 和全量 CTest 通过 |
| 2026-08-06 | GLib 功能对齐系统工具处理器数量 | 增加 `c_system_get_num_processors()` 和 `c_get_num_processors()`，POSIX 使用 `sysconf(_SC_NPROCESSORS_ONLN)`，Windows 使用 `GetSystemInfo()`，无法查询时保守返回 1；不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header/export 定向验证通过，完整阶段验证继续 |
| 2026-08-06 | GLib 功能对齐 charset/language 便利入口 | 增加 `c_get_console_charset()`、`c_get_language_names()` 和 `c_get_locale_variants()` 转发到现有 `c_system_*` 能力，不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header_utils/export 定向、格式、diff check 和全量 CTest 通过 |
| 2026-08-06 | GLib 功能对齐 language names category/fallback | 增加 `c_system_get_language_names_with_category()` 和 `c_get_language_names_with_category()`；语言名称按 `LANGUAGE`、`LC_ALL`、指定 category、`LANG` 优先级读取，展开 locale 降级变体，去重并始终追加 `C` fallback；不新增 `g_*` 兼容入口 | SystemInfo 静态目标定向验证通过，完整阶段验证继续 |
| 2026-08-06 | GLib 功能对齐 locale/language strv 查询可选 count | `c_system_get_language_names()`、带 category 入口和 `c_system_get_locale_variants()` 及 `c_get_*` 转发允许 count 输出为 NULL，并返回 NULL 终止数组；不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐系统目录 strv 查询可选 count | `c_system_get_system_data_dirs()`、`c_system_get_system_config_dirs()` 及 `c_get_*` 转发允许 count 输出为 NULL，并返回 NULL 终止数组；不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 find program 相对路径语义 | `c_system_find_program_in_path()` 对包含目录分隔符的相对可执行文件返回当前工作目录拼接出的绝对路径；绝对路径仍返回副本；不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐系统工具程序名 once | 增加 `c_system_set_program_name_once()` 与 `c_set_program_name_once()`；仅当程序名未设置时初始化并返回 true，已设置时不覆盖，NULL 只执行 once 检查，空字符串返回 `EINVAL`；不新增 `g_*` 兼容入口 | SystemInfo 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex 起始偏移 split | 增加 `c_regex_split_from()`，从指定 UTF-8 字节边界开始分割且起始偏移前文本不进入结果；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex 起始偏移替换 | 增加 `c_regex_replace_from()` 和 `c_regex_replace_literal_from()`，从指定 UTF-8 字节边界开始替换并保留起始偏移前文本；修正 Regex replace/split 零长度匹配推进时 `c_utf8_next()` 的 codepoint 参数；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex MatchInfo 起始偏移 | 增加 `c_regex_match_info_new_from()` 从指定 UTF-8 字节边界创建 MatchInfo，后续迭代从该首个匹配继续；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Scanner 指定作用域符号遍历 | 增加 `c_scanner_scope_foreach_symbol()`，遍历指定 scope 的符号名和值且不改变当前扫描 scope；不新增 `g_*` 兼容入口 | Scanner 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Scanner 指定作用域符号管理 | 增加 `c_scanner_scope_add_symbol()`、`c_scanner_scope_remove_symbol()` 和 `c_scanner_scope_lookup_symbol()`；可对指定 scope 增删查符号且不改变当前扫描 scope；不新增 `g_*` 兼容入口 | Scanner 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Scanner 符号作用域 | 增加 `c_scanner_set_scope()`/`c_scanner_get_scope()`；符号增删查和扫描匹配限定当前 scope，同名符号可在不同 scope 独立存在；不新增 `g_*` 兼容入口 | Scanner 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex 捕获起始偏移 | 增加 `c_regex_match_captures_from()` 从指定 UTF-8 字节边界开始匹配并返回捕获范围；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex 起始偏移匹配 | 增加 `c_regex_match_from()` 从指定 UTF-8 字节边界开始匹配，偏移在多字节字符中间返回 `EILSEQ`；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex 字面量替换 | 增加 `c_regex_replace_literal()` 对全部匹配执行 UTF-8 字面量替换，不展开 replacement 中的反向引用；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex 命名组编号查询 | 增加 `c_regex_get_string_number()` 在编译后 Regex 上查询命名捕获组编号，未知名称返回 `ENOENT` 且不改输出；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex MatchInfo 原文查询 | 增加 `c_regex_match_info_get_subject()` 返回 MatchInfo 持有的原始输入借用视图；无匹配结果时也保存输入文本；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | GLib 功能对齐 Regex MatchInfo 切片 | 增加 `c_regex_match_info_fetch()`、`c_regex_match_info_fetch_named()` 和 `c_regex_match_info_fetch_all()`，提供拥有型捕获文本复制，不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证通过 |
| 2026-08-06 | GLib 功能对齐 Regex literal escape 切片 | 增加 `c_regex_escape_string()`，将 UTF-8 文本转为正则字面量 pattern 并保持失败输出参数不变，不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证通过 |
| 2026-08-06 | GLib 功能对齐 Regex MatchInfo 位置 | 增加 `c_regex_match_info_fetch_pos()` 和 `c_regex_match_info_fetch_named_pos()`，直接返回捕获组字节起止位置；未参与匹配的捕获返回 `SIZE_MAX`，未知名称返回 `ENOENT`；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Regex MatchInfo reference expansion | 增加 `c_regex_match_info_expand_references()`，对当前匹配展开 `\\0`、`\\1`、`\\g{1}` 和 `\\g{name}`；未参与匹配的捕获展开为空，未知名称或无匹配状态返回错误；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Regex replacement 检查 | 增加 `c_regex_check_replacement()`，验证当前支持的 `\\0`、`\\1` 和 `\\g{name}` replacement 引用语法，并报告 replacement 是否包含引用；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Regex 查询 | 增加 `c_regex_get_pattern()` 和 `c_regex_get_capture_count()`，返回编译 pattern 借用视图和不含完整匹配的捕获组数量；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Regex strv 查询可选 count | `c_regex_match_info_fetch_all()` 和 `c_regex_split()` 允许 count 输出为 NULL，返回 NULL 终止数组；不新增 `g_*` 兼容入口 | Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Scanner symbol lookup | 增加 `c_scanner_lookup_symbol()`，按当前 symbol 大小写配置查询已注册符号值，未命中返回 `ENOENT` 且不改输出；不新增 `g_*` 兼容入口 | Scanner 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | GLib 功能对齐 Scanner position 查询 | 增加 `c_scanner_get_position()`，返回当前扫描游标 byte offset 与 1-based 行列，输出参数可选；不新增 `g_*` 兼容入口 | Scanner 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-05 | GLib semantic subset Task 4 | 增加默认 Context 下的 poll/readable/writable/child Source 构造；Source ID 继续采用对象+ID 校验，不暴露悬空裸 ID 删除 | Source 静态/共享、格式、导出和安装消费者通过 |
| 2026-08-05 | GLib semantic subset Task 8 | 增加显式 `CTestRunner` 注册/运行/统计工具；runner 不依赖全局状态，失败测试通过返回值和计数报告 | Test runner 静态/共享、独立头、格式、导出和安装消费者通过；MO/gettext 与 Log 原有 API 已覆盖设计边界 |
| 2026-08-05 | GLib semantic subset integration | 完成设计八组语义子集的实现与公共接线；保留对象+ID Source 取消边界及 GLib ABI/GObject/GIO/locale 全局状态等明确排除项 | 普通 CTest 314/314；ASan/UBSan、TSan 定向 6/6；Valgrind 受影响测试 0 errors；format/export/install 通过 |
| 2026-08-05 | GLib alignment follow-up 1 | 增加 `CContext` prepare/query/check/dispatch 四阶段接口；Source registry 持有引用并提供 `c_source_destroy_by_id()`，避免裸 ID 指向已释放对象 | Context/Source 静态/共享、格式检查和导出通过 |

| 日期 | 关联提交/文档 | 变更 | 影响 |
|------|---------------|------|------|
| 2026-07-31 | [实施计划](../1-plan-core-foundation.md) | 完成首个 core foundation 实现和 Linux 主机验证 | 可构建、安装并消费 0.1.0 静态库与动态库 |
| 2026-07-31 | [基础层实施计划](../3-plan-glib-foundation.md) | 完成 M1 基础契约和 Linux 发布门禁 | M2 可在稳定类型、错误、Quark 和内部原子边界上继续实现 |
| 2026-07-31 | [基础层实施计划](../3-plan-glib-foundation.md) | 完成 M2 内存与引用数据和 Linux 发布门禁 | M3 可复用稳定内存、共享字节和引用字符串能力 |
| 2026-07-31 | [基础层实施计划](../3-plan-glib-foundation.md) | 完成 M4 线性容器和 Linux 发布门禁 | M5 可复用稳定的数组、链表与队列能力 |
| 2026-07-31 | [CTree 实施计划](../../superpowers/plans/2026-07-31-tree-implementation.md) | 完成私有 AVL 节点与不透明有序迭代器 | M5 后续高级容器可复用稳定的有序映射能力 |
| 2026-07-31 | [编码规范](../../../.dj-agent/guide/30-code.md) | 统一新建文件名使用小写字母与中划线，并保留工具链固定文件名 | core 源码、测试和构建辅助文件后续按该规则命名 |
| 2026-07-31 | [开发概览](../../overview-product-dev.md) | 确认 CMake 3.20、双产物、安装头布局、版本 API 和首批平台 | 首个实现计划以该构建切片为边界 |
| 2026-07-31 | [开发概览](../../overview-product-dev.md) | 固化 C99 命名、内存、错误、所有权、ABI、平台和验证契约 | 后续 core 及上层模块实现必须遵守 |
| 2026-08-01 | 本次 Makefile/Doxyfile 变更 | 增加 `build/` 构建入口和受限 API 文档输入 | 可独立构建静态库、动态库并生成 HTML API 文档 |
# 2026-08-05 GLib semantic subset follow-up 3

- `CContext` 新增带显式 poll 适配器的通用 source 注册入口；内置 `CSource` 通过适配器提供 poll 描述符，通用 source 不再依赖具体类型强转。
- `CCharsetConverter` 提供 POSIX iconv handle 的打开、增量转换、reset、free；增加 Convert、File、Spawn、URI 错误域 quark 入口。Windows 无 iconv 时返回 `ENOTSUP`。
- `CSequenceIterator` 新增同序列位置比较、按迭代器交换当前项，以及将当前元素移动到目标迭代器前的入口；跨序列移动要求析构器一致，source 迭代器随节点归属切换到目标序列。
- `CTestRunner` 增加过滤器和 runner-local 的 message/summary/bug 元数据记录；增加 `c_test_timer_start/elapsed/last()` 进程级测试计时器入口，minimized/maximized performance result 记录/查询/清理入口，LIFO teardown queue 入口，以及进程级可复现 rand int/double 入口；新增 runner-local `CTestSuite/CTestCase` 与 fixture setup/test/teardown registry，suite 可嵌套并按 `/suite/case` 路径 flatten 到 runner；`CLogRouter` 增加单行 JSON structured writer。
- URI、Tree、FileMapping 增加显式 `ref/unref` 生命周期入口；Variant 增加无 floating state 下的 `ref_sink/take_ref` 兼容入口。
- 新增 `CPatternSpec` 薄兼容层，复用既有 Glob 实现。所有新入口均覆盖静态/共享链接、导出检查和安装消费者。
- 新增 `c_get_*` gutils 兼容入口、HMAC 和 mapped-file 别名；增加显式 `CSliceAllocator` 与 `CTrashStack`，不改变既有 `c_malloc`/`CBytes` 所有权规则。
- GVariant 的递归数组 format 构造/读取现在校验完整元素签名，并保留空数组的声明元素签名；CList 增加 ref/unref、排序和 foreach 入口，排序回调按元素指针调用。
- CSList 兼容层增加 `insert_after`、`find_with`、`nth_node` 和 `nth_data`，全部复用 ForwardList 节点所有权和遍历语义。
- GVariant 增加 `c_variant_get_normal_form()`；普通值返回新引用，非普通字典递归复制并去除重复键（保留首次条目），容器子值保持引用安全。
- GVariant raw data 入口补齐：`get_data/store/get_data_as_bytes/new_from_bytes/byteswap` 复用 canonical binary 编码；对象内缓存 raw data 以提供借用指针，`byteswap` 覆盖标量和递归容器。
- GVariant format API 增加 `c_variant_new_va()` 与 `c_variant_get_va()`，复用既有递归 format 构造/读取语义，便于封装 GLib 风格 varargs 转发。
- GVariant text API 增加 `c_variant_print_string()`、`c_variant_new_parsed()`/`new_parsed_va()` 与 `c_variant_parse_text_typed()`；print string 可追加到既有 `CString` 或创建新 builder，new_parsed 先按 printf 风格生成 canonical text 再复用 parser，typed parse 在 canonical text parse 后做期望类型约束。
- GVariant iterator 增加 format 解包入口 `c_variant_iterator_next_format()` 和 `c_variant_iterator_loop()`，字典 Variant 增加字符串键 `c_variant_lookup_value()` 和可选签名过滤。
- GVariant format 语法增加 `@type`、`?`、`&s/&o/&g`、`^as/^ao/^ay` 子集：`@type`/`?` 以 `CVariant*` 新引用嵌入和取出，`&` 返回借用字符串指针，`^as/^ao` 使用 NULL 结尾字符串数组便捷构造/复制，`^ay` 使用 data+size 构造/复制 bytestring；Iterator 增加 `c_variant_iterator_init()` 和 `c_variant_iterator_next_value()` 兼容入口。
- GVariant Builder 增加 `c_variant_builder_add_value()`、`c_variant_builder_add_format()` 和 `c_variant_builder_add_parsed()`；format 入口先构造临时 Variant 再按既有 add 引用语义加入，parsed 入口按 printf 风格生成 canonical text 后复用 text parser。
- `glib-compat.h` 的 GVariant 命名层增加 `g_variant_new_bytestring()` 与 `g_variant_dup_bytestring()`；底层 bytestring 仍是 byte fixed-array，compat dup wrapper 返回额外 NUL 结尾的拥有型 `gchar*`。
- `glib-compat.h` 增加对象式 `GList/GSList/GQueue/GSequence/GTree` 类型别名和常用 g_ wrapper；这些入口复用 clib 拥有型容器对象，降低函数改名成本，但不提供 GLib 裸 `GList`/`GSList` 节点结构体 ABI 或 `node->data` 字段兼容。
- `glib-compat.h` 增加 `g_file_get_contents()`/`g_file_set_contents()`；get wrapper 在 `c_file_get_contents()` 基础上返回 NUL 结尾拥有型缓冲，set wrapper 支持 GLib 常用 `length=-1` 字符串长度推导，`GError**` 参数当前为兼容占位。
- `glib-compat.h` 增加 `GOptionContext/GOptionGroup/GOptionEntry` 兼容层；`GOptionEntry` 使用 GLib 字段顺序，wrapper 在 add entries 时转换为 clib 内部 `COptionEntry` 后复用现有 parser，`GError**` 和 translation domain 参数当前为兼容占位。
- `glib-compat.h` 增加 `GUri` 兼容层；parse/ref/unref/to_string/get_host/get_path/split/join/escape/unescape wrapper 复用现有 `CUriObject` 与 URI string-layer API，getter 当前返回兼容头内部小缓存指针。
- `glib-compat.h` 的 GIOChannel 兼容层增加 `GIOStatus`；read/write/flush/read_line/read_to_end wrapper 将 clib `0/-1` 与 EOF 状态映射为 `G_IO_STATUS_NORMAL`、`G_IO_STATUS_EOF` 或 `G_IO_STATUS_ERROR`。
- GVariant Dict 增加 format/VA 入口：`c_variant_dict_insert_value()`、`c_variant_dict_insert_format()`、`c_variant_dict_insert_va()`、`c_variant_dict_lookup_format()`、`c_variant_dict_lookup_va()` 复用递归 Variant format 语义；`c_variant_lookup()`/`c_variant_lookup_va()` 从字符串键字典中按 format 解包。`CVariantDict` 在所有值同类型时保持同质字典输出，混合值时输出 `a{sv}`，并在 lookup/import 时解包 variant wrapper 以贴近 GLib `GVariantDict` 常用语义。
- URI 对象层之外增加字符串便利入口：`c_uri_escape_string()`/`c_uri_unescape_string()` 返回拥有型 percent 编解码字符串；`c_uri_split()` 将 URI reference 拆到拥有型 scheme/userinfo/host/path/query/fragment 和端口；`c_uri_join_to_string()` 直接返回构造后的 URI 字符串；`c_uri_resolve_relative_to_string()` 直接返回 base+relative 解析结果。该层复用现有 `CUriObject`、`c_uri_join()`、`c_uri_object_resolve()` 和 percent helper，不新增网络或 scheme-specific 语义。
- GTest 全局 registry 在 `c_test_add_func()`/`c_test_add_data_func()` 之外增加 `c_test_message()`、`c_test_summary()`、`c_test_bug_base()` 和 `c_test_bug()` 便利入口，未初始化时与 add_func 一样自动创建默认 runner；trap 结果增加 `c_test_trap_assert_passed()`、`c_test_trap_assert_failed()`、`c_test_trap_assert_stdout()`、`c_test_trap_assert_stderr()`，以返回码/errno 形式提供 GLib trap assert 风格检查。
- GVariant 增加 `CVariantClass` 与 `c_variant_classify()`，class 值按 GLib type char 暴露；`c_variant_check_format_string()` 复用现有 format 子集 matcher 并在 `copyOnly=true` 时拒绝借用 `&` 格式；字符串、object path 和 signature 增加拥有型 `dup_*` 入口。
- Spawn 增加 `c_spawn_async_with_pipes()` 作为 GLib `spawn_async_with_pipes` 对应的 `c_` 入口，返回带 stdin/stdout/stderr 管道的 `CProcess`；POSIX 增加 `c_spawn_async_with_fds()`，将子进程标准流 dup 到调用方提供的 fd，`-1` 表示继承，Windows 当前返回 `ENOTSUP`。POSIX `c_spawn_sync()` 现在关闭子进程 stdin 并同时 poll stdout/stderr，避免子进程同时写大量 stdout/stderr 时因顺序读取导致管道填满死锁。
- Unix 兼容层增加 `c_unix_fd_source_new()`、`c_unix_fd_add_full()`/`c_unix_fd_add()`、`c_unix_signal_source_new()` 和 `c_unix_signal_add_full()`/`c_unix_signal_add()`；fd add 使用全局 default Context 的轮询 source，回调返回 `false` 后排队按 Source ID 移除并执行 destroy notify，fd 所有权仍归调用方；signal add 复用现有 signal source，Windows fd source 当前返回 `ENOTSUP`。
- Option parser 增加轻量 `COptionGroup` 对象层：支持 group 独立 entries、pre/post parse hooks、context 接收 option group 与 main group，解析核心仍复用既有 `c_option_parse()`。
- `COptionEntry` 增加 GLib 风格 `flags/description/argDescription` 字段和 `C_OPTION_REMAINING`；当前实现 `HIDDEN`、`REVERSE`、help 描述/参数名展示，以及 remaining 字符串数组收集。`CALLBACK`、filename array 和完整 alias/optional callback 语义仍不在当前子集。
- OptionContext 增加 description、ignore-unknown、strict POSIX 状态入口、NULL 结尾 `parse_strv()`、translate hook 和 `c_option_error_quark()`；strict POSIX 在首个非选项参数后停止解析后续选项，translate hook 只作用于帮助文本的人类可读字符串，不改 option 名称。
- String util 增加 `c_strjoinv()`、`c_strconcat()`、`c_strv_length()` 与 countless `c_strfreev()`，覆盖常见 GLib 字符串向量/拼接兼容入口。
- String util 增加 `c_strnfill()`、`c_stpcpy()`、`c_str_is_ascii()`、`c_ascii_strcasecmp()`/`c_ascii_strncasecmp()`、`c_strdupv()`、`c_strv_contains()` 和 `c_strv_equal()`，覆盖高频 GLib 字符串/字符串向量迁移入口。
- ASCII/String util 增加 `c_ascii_is*()`、`c_ascii_tolower/toupper()`、`c_ascii_digit_value/xdigit_value()`、`c_strlcpy()`、`c_strlcat()`、`c_strstr_len()`、`c_strrstr()` 和原地 `c_strreverse()`；`c_strstr_len()` 在长度上限内仍按字符串语义遇 NUL 停止。
- ByteArray 增加 `ref/unref/steal/find/extend` 入口；`steal`、`to_data`、`to_bytes` 仅在唯一引用时转移底层缓冲，避免多引用对象悬空。
- `glib-compat.h` 增加数组、指针数组、字节数组、HashTable、GVariant、logging 和 GTestUtils 的安全类型别名及同签名 `g_` 映射；签名不同的 GLib 构造/宏不做硬映射，避免源码迁移时产生静默错参。
- `glib-compat.h` 继续扩展 MainContext/Source、GIOChannel、HashTable iterator、Array/PtrArray/ByteArray 高频兼容入口；HashTable iterator 使用轻量 wrapper 持有 `CHashIterator*`，GIOChannel 文件构造按 mode 首字符映射到同步 `CChannel`，Source/MainContext 只映射当前签名可安全适配的入口。
- gstdio 兼容短入口补齐：`c_fopen/c_rename/c_unlink/c_mkdir/c_open/c_close` 等函数转发到既有 `c_stdio_*` 包装，降低移植代码改名成本。
- Logging 增加全局默认 router 入口：`c_log_set_handler/remove_handler/log/log_structured`、全局 writer 和 fatal mask，复用显式 `CLogRouter` 的同步分发语义。
- Logging 增加 `c_log_level_to_string()`、text/default writer、debug enabled/domain gating 和 `c_log_debug()`；debug domain 列表支持逗号/分号/冒号/空白分隔，`*` 或 `all` 匹配全部 domain。
- GTestUtils 增加轻量全局 registry 与 trap subprocess 入口：`c_test_init/run/add_func/add_data_func()` 复用 `CTestRunner` 执行进程级测试注册；`c_test_trap_subprocess()` 记录 exit status/timeout，`c_test_trap_subprocess_full()` 额外捕获 stdout/stderr 并提供 `get_*`/`*_contains` 断言辅助。
- GTestUtils 增加 expected message registry、`c_test_fail/skip/incomplete()` 当前测试结果入口，以及 `c_test_trap_subprocess_envp()`/`c_test_trap_subprocess_full_envp()` 显式环境变体；envp 非 NULL 时 trap 使用直接 executable 路径而不是 PATH 搜索，以确保 POSIX 子进程收到显式环境。
- GSequence 增加有序 `search/lookup` 与半开区间 `range_midpoint`；`search` 复用 lower-bound 插入位置语义，`lookup` 在该位置做等值确认并报告 found。
- File/Path 增加 `c_file_open_temp_template()`、`c_file_create_temp_template()`、`c_build_pathv()`、`c_build_filenamev()` 和 `c_path_canonicalize()`；模板临时文件要求 `XXXXXX` 占位符，canonicalize 只做字符串级规范化，不解析符号链接。
- File/Path 增加 `c_mkstemp()`、`c_mkstemp_full()` 和 `c_path_skip_root()`；`c_mkstemp*` 按 GLib 风格原地改写 `XXXXXX` 模板并返回打开 fd，POSIX `c_mkstemp_full()` 支持 mode 和 `O_CLOEXEC`，`c_path_skip_root()` 返回根组件后的借用指针。
- Poll 在 POSIX 平台不再依赖非标准 `NFDS_MAX`，改用 `nfds_t` 可表示范围作为溢出边界。
- MainContext/Source 增加 `ref/unref`、process default、thread default ref、poll func getter/setter、dispatch depth、current source、source name、`CSourceFuncs` 函数表构造、source find/remove、Source `add/remove_poll`、Unix fd tag、child source，以及 MainLoop `ref/unref/get_context/is_running` 入口；同一 Source 可挂多个 poll/unix fd 条目，`c_context_query()` 可通过 multi poll adapter 暴露同一 Source 的全部 fd，`c_context_iteration(true)`/`c_main_loop_run()` 会把 Source fd 纳入阻塞 poll；Source ready 选择和 `prepare/query/check` 使用 Source priority 过滤，自定义 poll func 仍接收 Context 内部 wakeup fd，以保持唤醒语义。
- MainContext 增加 `c_context_invoke_full()` 和 `c_context_get_time()`；`invoke_full` 的 destroy notify 在任务执行后或 Context 释放丢弃待执行任务时调用，时间查询复用单调微秒时钟。
- Source 增加 ready time ns 兼容读写、ready time 清空、`can_recurse` 状态读写和嵌套 main loop 调度门控、`idle_once`、`timeout_seconds`、timeout ns，以及按 user data 或函数表+user data 从全局 registry 移除的入口；`idle_once` 和 timeout once 入口即使回调返回 true 也不自动重复投递。
- Source 增加 GLib 风格全局便利入口 `c_idle_source_new()`、`c_timeout_source_new()`、`c_timeout_source_new_ns()`、`c_timeout_source_new_seconds()`、`c_source_attach_to_context()`、`c_idle_add()`、`c_idle_add_once()`、`c_idle_add_full()`、`c_idle_remove_by_data()`、`c_timeout_add()`、`c_timeout_add_full()`、`c_timeout_add_once()`、`c_timeout_add_seconds()`、`c_timeout_add_seconds_full()`、`c_timeout_add_seconds_once()` 和 `c_child_watch_add()`/full；原生 source constructor 返回尚未注册到 Context 的 Source，需要 `c_source_set_callback()` 后用 `c_source_attach_to_context()` 绑定 Context，add 系列入口绑定全局 default Context，返回 Source ID，并释放调用方对象引用，后续由 registry 保活到 dispatch 或 `c_source_remove()`，也支持按 user data 或函数表+user data 移除。自定义 Source 可用 `CSourceCallbackSourceFuncs`/`c_source_new_callback()` 让 dispatch 同时访问 source state 和后设 callback/callback data。
- Source 增加 `c_source_set_static_name()`、`c_source_get_time()`、`c_source_get_time_ns()`、`c_source_dup_context()`、`c_source_set_dispose_function()` 和 `c_source_set_callback_indirect()`；一次性非 manual Source 在 dispatch 返回 false 后会从全局 registry 自动移除，最后引用释放时按 finalize、dispose、destroy notify 顺序清理。
- CUriObject 保存构造 flags 并提供查询；构造时支持全局/路径/查询的已编码标记，未标记组件会执行 percent 编码并保留 URI 结构分隔符；`C_URI_FLAGS_SCHEME_NORMALIZE` 规范化 scheme 大小写。
- CUriObject 增加 GLib 风格 component getter convenience：`get_scheme/host/port/path/query/fragment` 复用已解析视图，`dup_host` 返回 percent-decoded 拥有型 host 字符串。
- `c_uri_build()` 的 host 组件在未设置 `C_URI_FLAGS_ENCODED` 时执行 host-safe percent 编码，保留 unreserved、sub-delims、`:` 和 IPv6 字面量括号，非法空白等字节转为 `%HH`。
- `CForwardList` 与 `CPointerArray` 的 sort 回调统一按实际元素指针调用，和 `CList` 保持一致；foreach 入口继续复用 visit 语义。
- `CHashTable` 增加 `ref/unref`、`lookup_extended`、`steal_extended`、`foreach`/`foreach_remove`/`foreach_steal` 兼容别名，以及借用 keys/values 列表和 NULL 结尾 keys 数组导出入口。
- Array/PointerArray 增加 `c_array_binary_search()` 和 `c_pointer_array_sort_values()`；二分查找按已排序数组返回命中索引，未命中时输出 lower-bound 插入位置。
- `CAsyncQueue` 增加 `ref/unref`、`push_front`、`remove` 兼容入口；`CThread` 增加 `yield` 入口。
- `CAsyncQueue` 增加显式 `lock/unlock`、unlocked push/pop/length 入口和按比较函数有序插入入口；unlocked 入口要求调用方已持有队列锁。
- `CThread` 增加 `ref/unref`、命名构造、名称查询和当前线程对象查询；主线程没有 `CThread` 对象时 current 返回 NULL。
- `CThreadPrivate` 提供现有 TLS key 的 GLib 风格薄封装，支持 init/get/set/replace/clear；replace 会对当前线程旧值执行该 private 的析构回调。
- File、Spawn、Convert 错误域增加 `c_*_error_from_errno()` 映射入口，统一常见平台错误到公共枚举；原始 errno 返回契约不变。
- Spawn 增加 `c_spawn_exit_error_quark()`、`c_spawn_check_wait_status()`、`c_spawn_sync()`、`c_spawn_command_line_sync()` 和 `c_spawn_command_line_async()`；同步入口复用现有 `CProcess` 管道收集 stdout/stderr 并等待退出，command-line 入口只按 clib shell 引号规则拆分参数，不执行 shell 展开。
- Unix 兼容薄层新增 `c_unix_error_quark()`、`c_unix_open_pipe()`、`c_unix_set_fd_nonblocking()`、`c_unix_pipe_close()` 和 `c_unix_fd_query_path()`；POSIX 使用 `pipe/fcntl/readlink`，Windows 暂保留 CRT pipe 基础包装，无法可靠支持的 fd 查询返回空路径或 `ENOTSUP`。
- `c_file_open_temp()` 提供创建并保持打开的临时文件入口，返回拥有型路径和调用方负责关闭的文件描述符；`c_file_create_temp()` 复用该入口后关闭 fd，保持原有返回路径语义。
- `CTestRunner` 增加结果回调及 `run_full()`，显式统计 PASS/FAIL/SKIP/INCOMPLETE，同时保持旧 `CTestFunc` 和 `run()` 接口兼容。
- 可选 `clib/glib-compat.h` 源码兼容头提供基础 `g*` 类型、回调 typedef、`TRUE/FALSE/G_N_ELEMENTS`、内存、字符串、File/Path 和 gstdio 的签名兼容宏映射；现已覆盖 `gint16/guint16/gint32/guint32/glong/gulong/gssize/gdouble/gfloat`、`g_new/g_new0/g_renew/g_autofree`、高频 `g_ascii_*` 与 `g_strlcpy/g_strlcat/g_strstr_len/g_strrstr/g_strreverse`。该头不新增 GLib ABI 符号；签名或语义不一致的 GLib API 暂不映射，避免错误兼容。

本轮仍保持语义子集边界：不承诺 GLib ABI、GError ABI、GObject/GIO、iconv Windows 后端或进程全局日志/locale 状态兼容。

## 2.5 JSON

- `<clib/json.h>` 提供 yyjson-backed 的 JSON 文档 API：严格 JSON 默认解析，
  `C_JSON_PARSE_JSON5` 显式启用 JSON5；支持序列化、对象/数组查询、JSON
  Pointer、对象/数组遍历、递归先序遍历和文档内修改。
- 文档和值都支持序列化；值级序列化同样返回使用 `c_free()` 释放的拥有型
  UTF-8 缓冲。挂载操作拒绝已挂载值、自挂载和会形成祖先环的值。
- yyjson 0.13.0 仅作为 `src/3thrd/yyjson` 私有源码参与构建，公共头文件不
  暴露 yyjson 类型。JSON 文档拥有全部值；`CJsonValue` 是借用句柄，文档
  修改后原有值句柄失效，序列化结果用 `c_free()` 释放。
- 构造和修改 API 要求值属于同一文档；跨文档挂载失败返回 `-1` 并设置
  `EINVAL`。遍历回调返回 `true` 时提前停止，回调收到的值仍只在文档未释放
  且未发生修改期间有效。
- JSON 定向验证：`json_static`、`json_shared`、`header_json`；可用
  `build-asan` 中的 `json_static` 运行 ASan/UBSan 定向验证。
