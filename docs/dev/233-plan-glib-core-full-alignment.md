# Plan：GLib core 完整能力对齐

## 路由与成功标准

- 需求级别：L4
- 风险标签：`memory,lifecycle,concurrency,public-contract,config-format,data-migration,system,performance-critical,release`
- 验证范围：全量
- 记录级别：独立文档
- 每步交付：Research/Plan 状态更新、源码/头文件/构建接线、测试、模块文档和索引；验证通过后单独提交

成功标准：每个工作包在现有 ABI 不回退的前提下，完成本计划冻结的 clib 公共子集；纳入 Checksum/Charset、MainContext/Source、GVariant 高级 API、GIOChannel/Spawn、DateTime、KeyFile/Bookmark、解析器和日志/i18n 子集，但不承诺 GLib 函数名、对象布局、GVariant wire format、GObject/GIO 文件对象或网络栈兼容。静态/共享库、独立头、聚合头、安装消费者、导出白名单、普通 CTest、适用的 ASan/UBSan/TSan、Valgrind、格式和静态分析通过。

## 最小修改边界

允许修改：对应 `src/core/*.[ch]`、`src/internal/portability/`、必要的 `CMakeLists.txt/cmake` 接线、对应 `tests/`、`examples/`、`docs/dev/modules/core.md`、本需求 233 文档和 `docs/dev/README.md`。

禁止修改：`AGENTS.project.md`、无关模块、现有序列化格式的破坏性变更、未审计第三方依赖、系统级配置和用户数据。

删除/覆盖：默认不删除公共 API、不覆盖旧格式；若某个实现必须替换内部代码，只允许在对应工作包 Plan 已证明必要且保留回归覆盖后进行。

## 执行步骤

| 步骤 | 工作包 | 关键实现 | 必须验证 | 状态 |
|---|---|---|---|---|
| 1 | GVariant 完整类型系统 | 完成 G1–G4 类型/容器/Builder/Iterator/canonical 首轮；补充容器判断、完整签名匹配、Array/容器子元素类型查询、bytestring/字符串数组/object-path 数组和安装头接线 | Variant 定向、导出与安装消费者、format-check、diff check；继续保留 clib 自有序列化格式，不承诺 GLib wire compatibility | 进行中（1A 数组值切片完成） |
| 2 | DateTime/TimeZone | 已增加 Date 的 Julian day、字段 getter、当前 UTC/本地日期构造、Unix 秒 UTC 日期构造、细粒度 year/month/day/weekday 合法性查询、月首/月末判断、通用及快捷年度周号、days-in-month/ISO 周查询、周日/月起始年度周号及 ISO8601 兼容命名查询、指定年份周数查询、按月/年调整，以及 DateTime 当前 UTC/本地日期午夜构造、带固定偏移或调用时系统固定偏移的日历字段构造、Unix 秒/微秒构造、按命名时区历史规则的 Unix 秒/微秒构造、固定偏移 `%Z` 格式化、format/format_pattern、按保存偏移的 hours/minutes/seconds/days/weeks/months/years 调整、瞬时差值、Unix 秒/微秒双向互操作、UTC/本地 now 构造、ymd/day-of-month/day-of-week/utc-offset、week numbering year/week of year、year/month/day/hour/minute 单字段 getter和 second/microsecond 查询；同时已有 ISO-8601、扩展 pattern/组合字段格式化、年份/星期/ISO 周历字段查询、命名时区瞬时转换、规则 identifier、前后 transition、transition 区间和完整 transition 枚举、abbreviation、DST 状态、日历字段及带微秒秒数查询；本轮补充 `c_datetime_difference()` NULL 输出失败保持、DateTime 固定偏移/Unix 秒构造失败保持、多输出 getter NULL 参数失败保持，以及 TimeZone 固定/规则查询和越界 transition 的失败输出保持；后续补齐 Date/DateTime 其他构造和更完整格式语义 | Date/DateTime 静态/共享、导出、安装消费者、format-check 和普通全量 CTest 通过；Date/DateTime/TimeZone 其余子集继续进行 | 进行中（本轮完成 DateTime 多输出 getter 错误契约切片） |
| 3 | MainContext/Source | 已增加 Extended Source 的 destroy notify、统一 query prepare/check、可轮询句柄/事件快照、Context thread-default 栈、Context 与调用方 fd 的统一 poll 等待和 Source context/attached/priority 查询；attached 使用原子状态，ready time 使用 Source 锁保证跨线程 set/get，ready time 参与 query/prepare 就绪判断并唤醒 Context；Context 队列已有任务时 poll 不阻塞；iteration timeout 使用单调时钟维护总预算；Extended Source 已注册到 Context，空队列迭代会自动 prepare/query/check/dispatch；内建 readable/writable Source 的事件快照包含对应读写事件及 ERR/HUP；I/O 等待周期检查 active，destroy 不关闭调用方句柄且可及时结束后台等待；本轮补充 Context NULL 回调、handle 和 poll 数组参数失败契约，以及 Source 非 I/O/非 Extended 输出失败保持 | Source/Context 定向、format-check、diff check 通过；跨线程 destroy/状态访问既有回归保持通过 | 进行中（本轮完成 Source 输出/不支持路径契约切片） |
| 4 | FileUtils/Dir/PathBuf/GIOChannel | 目录定位、迭代控制、临时文件/目录、单层和递归目录创建权限、完整读写、权限读写、路径组件和权限工具；CChannel 已支持只读/只写/追加/读写复合模式、flush、seek/tell、EOF、按行读取、双向内置编码转换和 FD 复制包装；本轮补齐文件读取失败、文件元数据失败、FileMapping 空/失败路径、目录列表失败、目录迭代器空值/EOF失败时的输出保持、Channel 构造/读写/定位无效参数及非法 UTF-8 转换输出保持，以及 Path/PathBuf 的空值、空路径、根路径、失败不改值和按行读取失败输出保持契约；另修复目录路径读取导致的异常超大分配，非普通文件在分配前返回 EINVAL | 文件/目录/链接/权限失败、流缓冲/编码/EOF、原子写入、路径边界、Sanitizer/Valgrind | 进行中 |
| 5 | Regex/Scanner/Markup/Option | 已增加拥有型可迭代 Regex MatchInfo、按索引/命名组读取、literal replace/split/数字和命名反向引用替换、可分块接收并在完整片段到达时增量派发回调且拒绝重复属性的 Markup Context、Option Context/help/callback/group、Scanner symbol 增删、可替换空白字符集合、`$` 前缀十六进制整数开关、整数转浮点 token 开关、标识符转字符串 token 开关、空白/`#`/`//` 单行和块注释跳过配置、二进制/八进制/十六进制数值开关、浮点扫描开关、单/双引号字符串开关、标识符扫描开关、符号匹配开关、反斜杠字符扫描开关、标识符连字符开关和符号 ASCII 大小写开关，以及布尔/浮点/有符号/无符号 32/64 位整数和字符串数组参数；本轮补齐 Regex 失败输出保持、Scanner finished 状态和 Option unknown/ignoreUnknown 参数契约；后续补齐更完整 scanner 配置 | 解析错误位置、UTF-8/资源限制、回调生命周期、fuzz/ASan/UBSan | 进行中 |
| 6 | KeyFile/BookmarkFile | KeyFile 已增加组/键删除、首个组查询、comment、load_from_data、可配置列表分隔符、get_value/set_value、int32/integer/uint64 及 integer 列表严格读写、locale 命中查询以及 locale 字符串列表、布尔、double 和十进制 int32/int64/uint64 列表读写；Bookmark 已增加深复制、get_size、load_from_data/to_file、private/application_info/add_application/icon 以及 DateTime 时间兼容入口、分组批量替换和 URI 移动；KeyFile/Bookmark 均已增加未修改原始文本 round-trip 保留、文件加载、原子保存和失败保持对象；本轮补充 Bookmark 损坏输入失败后对象保持；后续补齐错误域和更多 GLib 兼容字段 | 文件 round-trip、失败不改对象、路径/权限失败、ASan/UBSan/Valgrind | 进行中 |
| 7 | Checksum/Charset/日志/随机/locale/gettext | 已增加 MD5/SHA-1/SHA-384/SHA-512/CRC32 单次摘要、SHA-1 专用上下文、覆盖六种算法的统一上下文并保留 SHA-256/HMAC；六种算法均已使用按块增量后端；通用摘要支持小写十六进制文本输出；Charset 新增 EILSEQ 源字节错误偏移查询；本轮补齐六种统一上下文空消息/重复 final/reset/copy、Checksum final 无效参数、Charset 参数失败和失败输出保持、随机输出 NULL 参数失败、Plural 非法 locale/输出参数失败、MO plural NULL 视图校验以及 Log 参数失败；保留日志 router、MO/plural 和随机对象能力 | 六种算法标准向量、统一上下文分段/重复 final/reset/copy、后续重入/并发、随机状态、mo/plural 向量、TSan/ASan/UBSan | 进行中 |
| 8 | 阶段收口 | 已执行当前切片的全量动态验证并记录残余静态分析基线；233 仍待工作包收口 | 普通/ASan/UBSan/TSan CTest、Valgrind、format、导出/安装已通过；analyze 受既有 clang-tidy 诊断阻断 | 进行中 |

## 公共契约冻结原则

1. 新 API 只能追加，不修改现有公共结构体布局和既有函数含义。
2. 失败函数统一返回 `-1` 并设置 `errno`；输出参数失败时保持原值，除非文档明确说明部分结果。
3. 所有对象的 `new/free`、`ref/unref`、borrow/take 关系写入头文件和测试；回调执行期间不隐式允许销毁。
4. 所有持久化格式保留既有读取路径；新字段缺失时使用明确默认值，未知字段按工作包契约处理。
5. GLib 名称和 ABI 不复制；所有 clib 类型使用 `C` 前缀、函数使用 `c_` 前缀。
6. 平台能力差异显式返回 `ENOTSUP` 或能力结果，不伪造跨平台等价语义。

## 提交门禁

每个步骤只提交该步骤的源码、测试、构建接线和文档；提交前必须检查暂存范围。失败时保留当前稳定提交，不进入下一工作包。最终不执行 `git push`。

## 当前状态

Research/Plan 已落盘；步骤 2 已进入 Code，本轮完成 `c_datetime_init_local()` 公共入口、导出接线和回归覆盖；步骤 1 的安装头文件问题将在 GVariant 公共语义阶段首先修复。本文件是本需求的执行计划唯一事实源。
