# Summary：GLib core 完整能力对齐（DateTime 本地构造切片）

## 路由结论

- 需求级别：L4
- 风险标签：`memory,lifecycle,concurrency,public-contract,config-format,data-migration,system,performance-critical,release`
- 验证范围：全量
- 记录级别：独立文档

## 本轮完成

- 新增 `c_datetime_init_local()`，按调用时 `c_timezone_init_current()` 采样的系统固定 UTC 偏移初始化日历字段。
- 公共头、共享库导出白名单和 DateTime 回归测试同步接线。
- 回归测试使用独立 DateTime 对象，验证本地偏移范围及 Unix 微秒值；不改变既有 UTC epoch 断言。

## 验证

- `cmake --build build`：通过。
- DateTime/扩展 DateTime/独立头定向 CTest：5/5 通过。
- `ctest --test-dir build --output-on-failure`：306/306 通过，包含共享导出和安装消费者。
- `cmake --build build --target format-check`：通过。
- ASan/UBSan 全量 CTest：330/330 通过。
- TSan 全量 CTest：330/330 通过。
- Valgrind MemCheck：10/10 通过。
- `git diff --check`：通过。

## 阶段验证补充

- 修复 `c_regex_split()` 成功转移字符串向量后未释放 Builder 外壳的泄漏。
- 修复 KeyFile 解析成功替换对象时覆盖引用计数的泄漏。
- 修复无 transition 的 TZif 规则对空指针执行零长度 `memcpy` 的 UBSan 诊断。
- Source 的 I/O 快照测试在 I/O 场景后重建 Context，避免已取消的队列任务干扰后续 Idle 计数。
- Checksum/Charset 定向契约测试覆盖六种统一摘要的空消息、重复 `final`、`reset`/`copy` 分支，以及 Charset 容量不足和非法参数时的输出保持。
- Regex/Scanner/Option 定向契约测试覆盖 Regex 失败输出保持、Scanner `is_finished()` 生命周期和 Option 严格/忽略未知参数行为。
- File/Directory/Channel 定向契约测试覆盖读取失败、目录列表失败和无效 Channel 调用时的输出/计数保持。
- Directory 定向契约测试覆盖有效路径缺少 `count` 输出时返回 `EINVAL`。
- Directory 构造定向契约测试覆盖普通文件路径打开失败且不创建迭代器。
- Directory 删除定向契约测试覆盖普通文件路径删除失败且保留文件。
- Directory 递归删除定向契约测试覆盖普通文件路径失败且保留文件。
- Directory 定向契约测试覆盖 `create`/`create_parents`/`remove` NULL 路径返回 `EINVAL`。
- File 定向契约测试覆盖有效路径缺少 `read_all`/size/type/mode 输出参数时返回 `EINVAL`。
- File 链接定向契约测试覆盖有效符号链接缺少目标输出时返回 `EINVAL`。
- File 原子写入定向契约测试覆盖 NULL 非零长度数据失败且保留原文件内容。
- File 重命名定向契约测试覆盖 NULL 目标失败且保留源文件内容。
- File 权限定向契约测试覆盖 `c_file_set_mode` NULL 路径返回 `EINVAL`。
- File 链接定向契约测试覆盖 NULL 路径读取失败且保持目标指针。
- File 读取定向契约测试覆盖目录路径读取失败且保持 `data`/`size` 输出。
- 修复 `c_file_read_all()` 对目录路径的异常超大长度分配，非普通文件现在在 stdio 读取前返回 `EINVAL`。
- Directory 迭代器定向契约测试覆盖到达 EOF 后 `rewind` 可恢复首项迭代。
- Path/PathBuf 定向契约测试覆盖 NULL 失败、空路径、根路径和失败后路径值保持。
- Channel 定向契约测试覆盖 `read_line`/`read_line_utf8` 参数失败时的行指针和长度保持。
- File 元数据定向契约测试覆盖类型、大小和权限查询失败时输出值保持。
- Directory 迭代器定向契约测试覆盖空路径/不存在路径、NULL 输出、EOF 输出保持和 NULL rewind。
- Channel 定向契约测试补充 `write`/`write_utf8`/`tell`/`seek` 无效参数时的计数和位置保持。
- Channel 定向契约测试覆盖有效 Channel 的 `read`/`read_line`/`tell` NULL 输出参数失败且流状态保持。
- Channel 定向契约测试覆盖有效 Channel 的非法 `seek` 起点失败且当前位置保持。
- Channel 定向契约测试覆盖有效 Channel 的负偏移定位失败返回 `EIO` 且当前位置保持。
- Channel 定向契约测试覆盖只写 Channel 读入、只读 Channel 写入的模式错误及输出/位置保持。
- Channel 定向契约测试覆盖只读 Channel `flush` 模式错误及当前位置保持。
- Channel 定向契约测试覆盖有效可写 Channel 的 `write`/`write_utf8` NULL 计数参数失败且文件内容保持不变。
- Channel 定向契约测试覆盖有效可写 Channel 的 NULL 非零长度输入失败且计数与流位置保持。
- Channel 编码定向契约测试覆盖有效 Channel 的 `read_line_utf8` NULL 行输出失败且不消耗输入。
- Channel 定向契约测试覆盖 `read_line` 到达 EOF 时返回 `ENOENT` 且保持行输出与长度。
- Channel 定向契约测试覆盖 `read` 到达 EOF 时成功返回零字节且保持当前位置。
- Channel 定向契约测试覆盖读写接口零长度 NULL 数据成功返回 0 字节且不推进位置。
- Channel 编码定向契约测试覆盖 `write_utf8` 空文本视图成功返回 0 字节且不推进位置。
- 修复 `c_channel_read()`/`c_channel_write()` 零长度 NULL 数据仍传入 stdio 导致的 UBSan 未定义行为。
- Channel 编码定向契约测试覆盖 `read_line_utf8` 到达 EOF 时返回 `ENOENT` 且保持行输出与长度。
- Channel 编码定向契约测试覆盖非法 UTF-8 行转换失败时的 `EILSEQ` 和输出保持。
- Channel 编码定向契约测试覆盖有效可写 Channel 的非法 UTF-8 写入返回 `EILSEQ` 且不写入数据。
- Channel 编码定向契约测试覆盖有效可写 Channel 的非法字符集枚举返回 `EINVAL` 且不写入数据。
- Channel 构造定向契约测试覆盖非法模式和无效文件描述符返回 `EINVAL`。
- FileMapping 定向契约测试覆盖 NULL/不存在路径、空文件的零长度与 NULL 数据语义。
- Checksum 定向契约测试覆盖通用摘要、SHA-1 和 HMAC `final` 无效输出，以及 `final_hex` 参数失败时 `required` 保持。
- Charset 定向契约测试覆盖 `convert_with_error` 缺少错误偏移指针和 NULL 非零长度源视图时的参数失败与输出保持。
- Random 定向契约测试覆盖有效生成器的 NULL 输出指针失败，确保不接受无效输出位置。
- Plural 定向契约测试覆盖非法 locale 视图和 NULL 输出指针失败时的索引保持。
- 修复 MO 单复数翻译入口遗漏 NULL 非零长度 `msgid`/`msgidPlural` 校验导致的崩溃，并增加普通/上下文 plural 回归测试。
- MO 定向契约测试覆盖损坏目录加载失败时保留已有 catalog 内容，并将 `errorOffset` 置为 0。
- Log 定向契约测试覆盖空回调、非法级别、字段缺失、非法 mask、NULL 输出和无效事件字段参数。
- Bookmark 定向契约测试覆盖损坏 XBEL 加载失败后保留已有条目标题。
- DateTime 定向契约测试覆盖 `difference` NULL 输出参数失败时已有差值保持。
- DateTime 定向契约测试覆盖固定偏移转换和 Unix 秒构造失败时目标对象保持。
- 修正 `c_datetime_get_time()` 底层组件校验遗漏 `EINVAL` 的问题，并覆盖 `get_ymd`/`get_time` 多输出 NULL 参数失败时输出保持。
- Context 定向契约测试覆盖 NULL 任务回调、NULL handle 查询和非零数量 NULL poll 数组的 `EINVAL` 失败。
- Context 定向契约测试覆盖 thread-default 栈错误 Context pop 的 `EINVAL` 失败和栈顶保持。
- Context 定向契约测试覆盖 close 后 invoke 的 `EPIPE` 失败和重复 close 幂等成功。
- Context 定向契约测试覆盖无事件 poll 返回时清除调用方旧 `revents`。
- Context 定向契约测试覆盖未获取或重复 release 的 `EPERM` ownership 失败。
- Context 定向契约测试覆盖 pending/is_owner/is_closed NULL 查询的 `EINVAL` 失败。
- Context 定向契约测试覆盖 wakeup/close NULL 控制调用的 `EINVAL` 失败。
- Source 定向契约测试覆盖 NULL context/attached/poll/trigger/priority 查询与控制调用的 `EINVAL` 失败。
- Extended Source 定向契约测试覆盖 prepare/query/check NULL 输出参数失败时已有值保持。
- Source 定向契约测试覆盖有效 Source 的 ready time/poll fd/priority NULL 输出参数 `EINVAL` 失败。
- Source 定向契约测试覆盖非 Extended Source 的 attach/detach/set_ready_time `EINVAL` 控制边界。
- Source 定向契约测试覆盖 idle/custom/extended/poll/timeout/I/O/signal/periodic 构造的 NULL Context `EINVAL` 失败。
- Source 定向契约测试覆盖 idle/custom/extended/poll/timeout/I/O/signal/periodic 构造的 NULL 回调 `EINVAL` 失败。
- DateTime 定向契约测试覆盖时区转换、时区缩写和 DST 查询 NULL 输出参数的 `EINVAL` 失败。
- TimeZone 定向契约测试覆盖 interval/transition/next-transition 多输出 NULL 参数失败时其他输出保持。
- TimeZone 定向契约测试覆盖 previous-transition 多输出 NULL 参数失败时其他输出保持。
- TimeZone 定向契约测试覆盖 transition count、offsets count、abbreviation 和 DST NULL 输出参数的 `EINVAL` 失败。
- DateTime 定向契约测试覆盖 date/offset/utc_offset/iso_week 基础 getter NULL 输出参数的 `EINVAL` 失败。
- 修正 DateTime `get_year/get_month/get_day`（含 `get_day_of_month`）NULL 输出时遗漏设置 `EINVAL` 的问题，并覆盖年月日、星期、时分秒和微秒标量 getter 失败契约。
- Date 定向契约测试覆盖年月日、weekday/day-of-year、周数和 Julian getter NULL 输出参数的 `EINVAL` 失败。
- Date 定向契约测试覆盖 `struct tm` 与 format/format_iso8601 NULL 输出参数失败时已有输出保持。
- Date 定向契约测试覆盖 ISO-8601 解析可省略 `errorOffset`，且无效输入时目标日期保持。
- Date 定向契约测试覆盖 `days_in_month` 与 format/format_iso8601 的 NULL 输出参数 `EINVAL` 失败。
- 修正 Date `days_between` NULL 输出时遗漏设置 `EINVAL` 的问题。
- 修正 Date `add_days` NULL 参数遗漏 `EINVAL` 及溢出/越界遗漏 `ERANGE` 的问题，并覆盖失败保持日期。
- Date 定向契约测试覆盖 add_years/add_days 日期范围失败返回 `ERANGE` 且对象保持。
- Date 定向契约测试覆盖 add_months NULL/范围失败分别返回 `EINVAL`/`ERANGE` 且对象保持。
- DateTime 定向契约测试覆盖 add_full NULL/范围失败分别返回 `EINVAL`/`ERANGE` 且对象保持。
- DateTime 定向契约测试覆盖 today/now/Unix 构造与转换 NULL 目标参数的 `EINVAL` 失败。
- DateTime 定向契约测试覆盖 week_numbering_year/week_of_year NULL 输出参数的 `EINVAL` 失败。
- DateTime 定向契约测试覆盖 Unix seconds/usec 转换及兼容别名 NULL 输出参数的 `EINVAL` 失败。
- MainLoop 定向契约测试覆盖未 quit 时 free 的 `EBUSY` 失败。
- Source 定向契约测试覆盖非 I/O `get_poll_fd` 的 `ENOTSUP` 快照保持，以及非 Extended `get_ready_time` 的 `EINVAL` 输出保持。
- Source 定向契约测试覆盖 Poll 非法句柄/事件和 Timeout NULL 回调的 `EINVAL` 构造失败。
- MainLoop 定向契约测试覆盖 NULL 构造、run、run_timeout、quit 的 `EINVAL` 失败和 NULL free 幂等行为。
- Source 定向契约测试覆盖 Extended Source 重复 attach/detach 的 `EALREADY` 生命周期错误。
- Source 定向契约测试覆盖 Readable/Writable 负句柄和 Signal 零信号的 `EINVAL` 构造失败。
- TimeZone 定向契约测试覆盖固定时区和规则偏移的 NULL 输出参数，以及越界 transition 失败时所有输出保持。
- 全量 `analyze` 仍被既有 clang-tidy 基线诊断阻断，主要集中于 `variant.c`、`variant-type.c` 和 `variant-serialize.c`。

## 审视与残余风险

- 公共契约：仅追加 API，未修改既有结构体布局或函数语义；失败路径复用固定偏移构造的 errno 语义。
- 系统边界：本入口只保存调用时固定偏移，不承诺命名时区身份或 DST 历史规则；命名时区仍使用既有 `CTimeZoneRules` API。
- 当前验证仅覆盖 Linux 主机；Windows、macOS、Android、LSan 跨平台差异和远端 CI 仍未验证。
- 233 号完整对齐计划仍在进行，后续工作包未因本轮完成而关闭。
