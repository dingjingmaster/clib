# 需求、任务与模块变更索引

> 记录路由结论为“模块+索引”或“独立文档”的功能开发、bug 修复、调研、计划、总结、评审和模块文档变更。新需求/问题优先读取本索引，再按相关性展开模块文档和少量独立文档，避免加载完整历史上下文。

## 独立文档编号规则

- 记录级别为“模块+索引”时，功能开发和 bug 修复更新模块文档但不分配编号；记录级别为“无”时不创建本地文档。
- 只有新增独立任务、问题修复、调研、计划、总结、评审或需求变更文档时，才分配编号。
- 独立文档编号使用从 `1` 开始递增的正整数，不要求固定位数。
- 编号全局只在 `docs/dev/` 下递增，不按类型分别编号。
- 新增独立文档前，先检查本索引和 `docs/dev/` 现有编号文件名，取最大编号 + 1。
- 同一需求的多份独立文档使用同一编号，例如 `2-research-xxx.md`、`2-plan-xxx.md`、`2-summary-xxx.md`。
- 编号一旦分配不得复用；取消、废弃、拆分、合并也要在索引中保留记录并标注状态。
- 文件命名格式：`N-[type]-[slug].md`，其中 `type` 可取 `summary`、`task`、`fix`、`research`、`plan`、`review`。
- 模块文档命名格式：`modules/[module].md`。

## 索引

| 2026-08-06 | L3 | public-contract, option, system, release | core | task | - | 进行中 | GLib 功能对齐 Option argv0 程序名切片：不做 `g_*` 兼容层，`c_option_context_parse()` 在程序名未设置时使用 `argv[0]` basename 调用自有 once 程序名初始化，已有名称不覆盖；Option 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | L3 | public-contract, system, release | core | task | - | 进行中 | GLib 功能对齐系统工具程序名 once 切片：不做 `g_*` 兼容层，新增 `c_system_set_program_name_once()` 和 `c_set_program_name_once()`，仅在程序名未设置时初始化并返回 true，已设置时不覆盖，NULL 只执行 once 检查，空字符串返回 `EINVAL`；SystemInfo 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | L3 | public-contract, io, release | core | task | - | 进行中 | GLib 功能对齐 Channel read-char 可选 value 切片：不做 `g_*` 兼容层，`c_channel_read_char()` 允许 value 输出为 NULL，成功时仍消费一个字节；Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | L3 | public-contract, io, release | core | task | - | 进行中 | GLib 功能对齐 Channel read/write 可选 transferred 切片：不做 `g_*` 兼容层，`c_channel_read()`、`c_channel_write()`、`c_channel_write_utf8()` 和默认编码写入入口允许 transferred 输出为 NULL，零长度读写仍成功且不移动位置；Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | L3 | public-contract, io, release | core | task | - | 进行中 | GLib 功能对齐 Channel read-line 可选 length 切片：不做 `g_*` 兼容层，`c_channel_read_line()`、`c_channel_read_line_full()`、`c_channel_read_line_utf8()` 和默认编码入口允许 length 输出为 NULL，仍返回拥有型 NUL 终止行缓冲；Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | L3 | public-contract, io, release | core | task | - | 进行中 | GLib 功能对齐 Channel read-to-end 可选 length 切片：不做 `g_*` 兼容层，`c_channel_read_to_end()` 允许 size 输出为 NULL，仍返回拥有型 NUL 终止缓冲；Channel 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 348/348 通过 |
| 2026-08-06 | L3 | public-contract, markup, release | core | task | - | 进行中 | GLib 功能对齐 Markup collect attributes 切片：不做 `g_*` 兼容层，新增 `c_markup_collect_attributes()` 和 `CMarkupCollectType`，支持 borrowed string、strdup、boolean、tristate、optional，未知/缺失/非法布尔返回 `EINVAL` 且失败不写输出；markup/header 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, option, release | core | task | - | 进行中 | GLib 功能对齐 Option callback arg 切片：不做 `g_*` 兼容层，新增 `C_OPTION_ARG_CALLBACK`、`C_OPTION_FLAG_NO_ARG` 和 `c_option_parse_with_data()`；callback entry 的 target 指向 `COptionArgFunc` 变量，支持必选值、无值和可选 NULL 值回调；option/header 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, system, release | core | task | - | 进行中 | GLib 功能对齐系统工具 host name 便利入口切片：不做 `g_*` 兼容层，新增 `c_get_host_name()` 转发到 `c_system_get_host_name()`，补齐 g_get_* 家族对应的自有前缀便利入口；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, system, release | core | task | - | 进行中 | GLib 功能对齐系统工具处理器数量切片：不做 `g_*` 兼容层，新增 `c_system_get_num_processors()` 和 `c_get_num_processors()`，返回当前可用处理器数量，平台不可查时保守返回 1；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, encoding, system, release | core | task | - | 进行中 | GLib 功能对齐 charset/language 便利入口切片：不做 `g_*` 兼容层，新增 `c_get_console_charset()`、`c_get_language_names()` 和 `c_get_locale_variants()` 转发到现有 `c_system_*` 能力；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, encoding, system, release | core | task | - | 进行中 | GLib 功能对齐 language names category/fallback 切片：不做 `g_*` 兼容层，新增 `c_system_get_language_names_with_category()` 和 `c_get_language_names_with_category()`；语言名称按 LANGUAGE/LC_ALL/category/LANG 查找、展开 locale 降级变体，并始终追加 `C` fallback；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, encoding, system, release | core | task | - | 进行中 | GLib 功能对齐 locale/language strv 查询切片：不做 `g_*` 兼容层，`c_system_get_language_names()`、带 category 入口和 `c_system_get_locale_variants()` 及 `c_get_*` 转发允许 count 输出为 NULL，并返回 NULL 终止数组可用 `c_strfreev()` 释放；SystemInfo 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, system, release | core | task | - | 进行中 | GLib 功能对齐系统目录 strv 查询切片：不做 `g_*` 兼容层，`c_system_get_system_data_dirs()`、`c_system_get_system_config_dirs()` 及 `c_get_*` 转发允许 count 输出为 NULL，并返回 NULL 终止数组可用 `c_strfreev()` 释放；SystemInfo 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, config-format, datetime, release | core | task | - | 进行中 | GLib 功能对齐 Bookmark application info DateTime 切片：不做 `g_*` 兼容层，新增 `c_bookmark_file_set/get_application_info_date_time()`，应用信息 stamp 可通过 `CDateTime` 读写，文件格式仍保存 UTC Unix 秒；bookmark/header/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, config-format, release | core | task | - | 进行中 | GLib 功能对齐 KeyFile list escape 切片：不做 `g_*` 兼容层，`CKeyFile` 字符串列表补 `\n`、`\t`、`\r`、`\s` 转义读写，未知转义继续返回 `EILSEQ` 且不改输出参数；key_file 静态/共享定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, variant, release | core | task | - | 进行中 | GLib 功能对齐 GVariant parser 空白语义切片：不做 `g_*` 兼容层，`c_variant_parse_text()`/typed canonical parser 允许表达式前后 ASCII 空白，内部紧凑文本格式本身仍未扩展为完整 GLib text grammar；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, datetime, timezone, release | core | task | - | 进行中 | GLib 功能对齐 DateTime/TimeZone 本地歧义时间切片：不做 `g_*` 兼容层，补 `c_datetime_init_timezone_full()` 和 `CDateTimeLocalChoice`；不存在本地时间仍失败，歧义时间可选择 reject/earliest/latest，并通过 status 报告歧义；date_time/header/export 定向验证和全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, variant, release | core | task | - | 进行中 | GLib 功能对齐 GVariant format 借用 bytestring 切片：不做 `g_*` 兼容层，补 `^&ay` 格式扫描/匹配/构造/读取；读取返回 Variant 生命周期内稳定的借用 bytes 缓存，`^ay` 仍保持拥有型复制；variant 静态/共享定向验证和全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, random, release | core | task | - | 进行中 | GLib 功能对齐 Random 算法语义切片：不做 `g_*` 兼容层，将 `CRandom` 内部 PRNG 切到 MT19937 状态模型，单 seed `5489` 和全局 seed 后的 uint32 序列按标准向量验证；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, random, release | core | task | - | 进行中 | GLib 功能对齐 Random 全局无符号范围切片：不做 `g_*` 兼容层，新增 `c_random_global_int_range()`，在进程级全局生成器上复用无偏 uint32 range 采样并保持 mutex 保护；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, checksum, release | core | task | - | 进行中 | GLib 功能对齐 Checksum hex string 切片：不做 `g_*` 兼容层，新增 `c_checksum_get_string()` 返回当前摘要的小写十六进制拥有型字符串，复用可重复 final 语义且不结束上下文；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, io, lifecycle, release | core | task | - | 进行中 | GLib 功能对齐 Channel 生命周期切片：不做 `g_*` 兼容层，补 `c_channel_ref/unref` 和 close-on-unref 状态；默认最后 unref 关闭流，非最后 unref 后对象保持可用；channel/header/export 定向验证和全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, markup, release | core | task | - | 进行中 | GLib 功能对齐 Markup position 切片：不做 `g_*` 兼容层，补 `c_markup_context_get_position()` 返回分块解析上下文当前/错误字节 offset 与 1-based 行列；markup/header/export 定向验证和全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, markup, release | core | task | - | 进行中 | GLib 功能对齐 Markup current element 切片：不做 `g_*` 兼容层，补 `c_markup_context_get_element()` 返回当前打开元素；start/end/text 回调内可见正在处理的元素，空栈返回空视图；markup/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, markup, release | core | task | - | 进行中 | GLib 功能对齐 Markup element stack 切片：不做 `g_*` 兼容层，补 `c_markup_context_get_element_stack()` 按当前元素到祖先元素返回借用视图；`NULL,0` 可只查栈深，容量不足返回 `ERANGE` 和所需深度；markup/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, markup, release | core | task | - | 进行中 | GLib 功能对齐 Markup printf escaped 切片：不做 `g_*` 兼容层，补 `c_markup_printf_escaped()`/`c_markup_vprintf_escaped()`，只转义 printf 转换项输出并保留格式字面量 markup；markup/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, markup, release | core | task | - | 进行中 | GLib 功能对齐 Markup offset 查询切片：不做 `g_*` 兼容层，补 `c_markup_context_get_offset()` 返回当前解析字节偏移，错误后返回错误 offset；markup/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, markup, release | core | task | - | 进行中 | GLib 功能对齐 Markup user data 查询切片：不做 `g_*` 兼容层，补 `c_markup_context_get_user_data()` 返回创建上下文时传入的借用 userData；markup/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, option, release | core | task | - | 进行中 | GLib 功能对齐 Option optional-arg 切片：不做 `g_*` 兼容层，补 `C_OPTION_FLAG_OPTIONAL_ARG` 解析语义；长/短选项无内联值时不消费后续位置参数，有内联值时按原类型解析，help 使用 `[ARG]` 标注；option/header 定向验证和全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, option, release | core | task | - | 进行中 | GLib 功能对齐 Option main group 查询切片：不做 `g_*` 兼容层，补 `c_option_context_get_main_group()` 返回 context 当前 main group 的借用只读指针，未设置时返回 NULL；option/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, option, release | core | task | - | 进行中 | GLib 功能对齐 Option help-enabled 状态切片：不做 `g_*` 兼容层，补 `c_option_context_set_help_enabled()`/`get_help_enabled()`，默认开启并可在解析前切换；自动 `--help` 输出矩阵仍为后续差距；option/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, option, release | core | task | - | 进行中 | GLib 功能对齐 Option summary 设置切片：不做 `g_*` 兼容层，补 `c_option_context_set_summary()`，允许解析前复制新摘要或传 NULL 清空，并影响 help 输出；option/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, scanner, release | core | task | - | 进行中 | GLib 功能对齐 Scanner lookahead 切片：不做 `g_*` 兼容层，补 `c_scanner_peek()` 非消费式预读下一 token，成功/EOF/错误均不推进原 scanner 状态；scanner/header/export 定向验证和全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, scanner, release | core | task | - | 进行中 | GLib 功能对齐 Scanner symbol lookup 切片：不做 `g_*` 兼容层，补 `c_scanner_lookup_symbol()` 按当前 symbol 大小写配置查询已注册符号值，未命中返回 `ENOENT` 且不改输出；Scanner 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, scanner, release | core | task | - | 进行中 | GLib 功能对齐 Scanner position 查询切片：不做 `g_*` 兼容层，补 `c_scanner_get_position()` 查询当前 byte offset 与 1-based 行列，输出参数可选；scanner/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, regex, release | core | task | - | 进行中 | GLib 功能对齐 Regex literal escape 切片：不做 `g_*` 兼容层，补 `c_regex_escape_string()` 将 UTF-8 文本转为字面量正则 pattern；regex/header/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, regex, release | core | task | - | 进行中 | GLib 功能对齐 Regex MatchInfo 切片：不做 `g_*` 兼容层，补 `c_regex_match_info_fetch/fetch_named/fetch_all` 拥有型捕获复制；regex/header/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, regex, release | core | task | - | 进行中 | GLib 功能对齐 Regex MatchInfo 位置切片：不做 `g_*` 兼容层，新增 `c_regex_match_info_fetch_pos()` 和 `c_regex_match_info_fetch_named_pos()`，可直接读取捕获组字节起止位置，未参与匹配返回 `SIZE_MAX`；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, regex, release | core | task | - | 进行中 | GLib 功能对齐 Regex MatchInfo reference expansion 切片：不做 `g_*` 兼容层，新增 `c_regex_match_info_expand_references()`，按当前匹配展开 `\\0`、`\\1` 和 `\\g{name}`；regex/header/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, regex, release | core | task | - | 进行中 | GLib 功能对齐 Regex replacement 检查切片：不做 `g_*` 兼容层，新增 `c_regex_check_replacement()` 检查当前支持的 replacement 引用语法并报告是否含引用；regex/header/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, regex, release | core | task | - | 进行中 | GLib 功能对齐 Regex 查询切片：不做 `g_*` 兼容层，新增 `c_regex_get_pattern()` 和 `c_regex_get_capture_count()`，返回编译 pattern 借用视图和不含完整匹配的捕获组数量；Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, regex, release | core | task | - | 进行中 | GLib 功能对齐 Regex strv 查询切片：不做 `g_*` 兼容层，`c_regex_match_info_fetch_all()` 和 `c_regex_split()` 允许 count 输出为 NULL，返回 NULL 终止数组可用 `c_strfreev()` 释放；Regex 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, system, release | core | task | - | 进行中 | GLib 功能对齐系统工具切片：不做 `g_*` 兼容层，`c_get_*` 便利层补用户数据/配置/缓存/runtime/state 目录、系统数据/配置目录、OS info 和 special dir 转发入口；system_info/header_utils/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, system, release | core | task | - | 进行中 | GLib 功能对齐系统工具 find program 切片：不做 `g_*` 兼容层，`c_system_find_program_in_path()` 对带目录分隔符的相对程序路径返回当前目录拼接出的绝对路径；system_info/header/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, option, release | core | task | - | 进行中 | GLib 功能对齐 Option filename 参数切片：不做 `g_*` 兼容层，新增 `C_OPTION_ARG_FILENAME` 与 `C_OPTION_ARG_FILENAME_ARRAY`，按本库字符串语义解析单值和重复文件名数组，help 显示 FILENAME/FILENAMES；option/header/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, bookmark, release | core | task | - | 进行中 | GLib 功能对齐 Bookmark icon 切片：不做 `g_*` 兼容层，`c_bookmark_file_set_icon()` 在 href 非空且 MIME 为空时默认保存 `application/octet-stream`；Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, bookmark, release | core | task | - | 进行中 | GLib 功能对齐 Bookmark icon 加载切片：不做 `g_*` 兼容层，加载 `<bookmark:icon href=...>` 且缺少 type 时默认恢复 MIME 为 `application/octet-stream`；Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, bookmark, release | core | task | - | 进行中 | GLib 功能对齐 Bookmark icon 查询切片：不做 `g_*` 兼容层，`c_bookmark_file_get_icon()` 允许 href/MIME 输出分别为 NULL，两个都为 NULL 时仅检查 icon 是否存在；Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, bookmark, release | core | task | - | 进行中 | GLib 功能对齐 Bookmark application info 查询切片：不做 `g_*` 兼容层，`c_bookmark_file_get_app_info()`、`c_bookmark_file_get_application_info()` 和 DateTime 入口允许 exec/count/stamp 输出分别为 NULL；Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, bookmark, release | core | task | - | 进行中 | GLib 功能对齐 Bookmark groups/applications 查询切片：不做 `g_*` 兼容层，`c_bookmark_file_get_groups()` 和 `c_bookmark_file_get_applications()` 允许 count 输出为 NULL，返回的 NULL 终止数组可用 `c_strfreev()` 释放；Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, bookmark, release | core | task | - | 进行中 | GLib 功能对齐 Bookmark URI 查询切片：不做 `g_*` 兼容层，`c_bookmark_file_get_uris()` 允许 count 输出为 NULL，返回的 NULL 终止数组可用 `c_strfreev()` 释放；Bookmark 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, bookmark, release | core | task | - | 进行中 | GLib 功能对齐 Bookmark move-to-null 删除切片：不做 `g_*` 兼容层，`c_bookmark_file_move_item()` 在 new URI 为 `CStringView{NULL,0}` 时删除旧 URI，普通空字符串仍为无效参数；bookmark/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, key-file, release | core | task | - | 进行中 | GLib 功能对齐 KeyFile groups/keys 查询切片：不做 `g_*` 兼容层，`c_key_file_get_groups()` 和 `c_key_file_get_keys()` 允许 count 输出为 NULL，返回的 NULL 终止数组可用 `c_strfreev()` 释放；KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, key-file, release | core | task | - | 进行中 | GLib 功能对齐 KeyFile string list 查询切片：不做 `g_*` 兼容层，`c_key_file_get_string_list()` 和 locale string list 允许 count 输出为 NULL，并保证返回 NULL 终止数组可用 `c_strfreev()` 释放；KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, key-file, release | core | task | - | 进行中 | GLib 功能对齐 KeyFile typed list 查询切片：不做 `g_*` 兼容层，boolean/double/int64/int32/integer/uint64 list 查询允许 count 输出为 NULL，保持失败不改输出；KeyFile 静态/共享、header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, key-file, release | core | task | - | 进行中 | GLib 功能对齐 KeyFile set-comment NULL 删除切片：不做 `g_*` 兼容层，`c_key_file_set_comment()` 在 comment 为 `CStringView{NULL,0}` 时删除组或键注释，普通空字符串仍可设置；key_file/header/export 定向验证、格式检查、diff 检查与全量 CTest 324/324 通过 |
| 2026-08-06 | L3 | public-contract, io, release | core | task | - | 进行中 | GLib 功能对齐 Channel 切片：不做 `g_*` 兼容层，`CChannel` 补 flags 快照、当前行终止符借用查询和带 terminator position 的 `read_line_full`；Channel/header/export 定向验证与全量 CTest 324/324 通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, concurrency, release | core | task | - | 进行中 | GLib 功能对齐随机数切片：不做 `g_*` 兼容层，`CRandom` 补系统熵 seed 构造、32 位 seed array、signed int32 range、double range 和 mutex 保护的进程级全局生成器；random/header/export 定向验证通过，阶段验证继续 |
| 2026-08-06 | L3 | public-contract, variant, release | core | task | - | 进行中 | GLib alignment follow-up P1 GVariant format 切片：补 `^ay` bytestring 构造/读取，`new_format("^ay", data, size)` 生成 byte fixed-array，`get_format("^ay", &data, &size)` 复制 bytes；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, io, release | core | task | - | 进行中 | GLib alignment follow-up P2 GIOChannel status 切片：`glib-compat.h` 增加 `GIOStatus` 和 read/write/flush/read_line/read_to_end wrapper，按 clib 返回码映射 NORMAL/EOF/ERROR；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, uri, release | core | task | - | 进行中 | GLib alignment follow-up P2 URI compat 切片：`glib-compat.h` 增加 `GUri/GUriFlags/GUriError`、parse/ref/unref/to_string/get_host/get_path/split/join/escape/unescape wrapper，复用现有 URI 对象和 string-layer API；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, config-format, release | core | task | - | 进行中 | GLib alignment follow-up P2 Option compat 切片：`glib-compat.h` 增加 `GOptionContext/GOptionGroup/GOptionEntry`、flags/arg 常量和常用 g_ wrapper；wrapper 将 GLib 字段顺序转换为 clib `COptionEntry` 后复用现有 parser；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, io, release | core | task | - | 进行中 | GLib alignment follow-up P2 fileutils compat 切片：`glib-compat.h` 增加 `GError` 占位类型、`g_file_get_contents()` 和 `g_file_set_contents()` wrapper，get 返回 NUL 结尾拥有型缓冲，set 支持 length=-1；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, io, compatibility, release | core | task | - | 进行中 | GLib alignment follow-up P2 GIOChannel 状态切片：补 `c_channel_get_buffering()`，Channel 记录最近 set_buffering 的 mode/size，`glib-compat.h` 增加 `g_io_channel_set/get_buffered()` 与 `g_io_channel_get_buffer_size()`；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, containers, release | core | task | - | 进行中 | GLib alignment follow-up P1 container compat 切片：`glib-compat.h` 增加对象式 `GList/GSList/GQueue/GSequence/GTree` 类型别名与常用 g_ wrapper；由于 clib 容器不是 GLib 裸节点 ABI，该层只承诺源码少改名的对象式入口；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, variant, release | core | task | - | 进行中 | GLib alignment follow-up P1 GVariant bytestring compat 切片：`glib-compat.h` 增加 `guchar`、`g_variant_new_bytestring()` 和 NUL 结尾的 `g_variant_dup_bytestring()` wrapper；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, variant, release | core | task | - | 进行中 | GLib alignment follow-up P1 GVariant builder 切片：补 `c_variant_builder_add_value()`、`c_variant_builder_add_format()`、`c_variant_builder_add_parsed()`，`glib-compat.h` 增加 builder add/add_value/add_parsed/end/free/open 命名层；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, concurrency, lifecycle, release | core | task | - | 进行中 | GLib alignment follow-up P1 MainContext/Source 细节：补 `c_context_invoke_full()`/`c_context_get_time()`、`c_idle_add_full()`/`c_timeout_add_full()`、Source static name/get_time/dispose function，并让一次性非 manual Source dispatch 返回 false 后按 ID registry 自动移除；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, containers, release | core | task | - | 进行中 | GLib alignment follow-up P1 ByteArray/compat 切片：补 `c_byte_array_ref/unref/steal/find/extend`，`to_data/to_bytes/steal` 要求唯一引用；`glib-compat.h` 增加数组、指针数组、字节数组、HashTable 的安全类型别名和同签名 g_ 映射；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, testing, process, release | core | task | - | 进行中 | GLib alignment follow-up P2 GTest 切片：补 expected message registry、`c_test_fail/skip/incomplete` 当前测试结果入口，以及 `c_test_trap_subprocess*_envp` 显式环境变体；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, logging, release | core | task | - | 进行中 | GLib alignment follow-up P2 logging 切片：补 level 字符串、text/default writer、debug enabled/domain gating 和 `c_log_debug()` 便利入口；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, io, encoding, release | core | task | - | 进行中 | GLib alignment follow-up P2 Channel 切片：补 Channel 级默认 encoding、`c_channel_set/get_encoding()`、`c_channel_read_line_to_utf8()` 和 `c_channel_write_string()`；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, variant, release | core | task | - | 进行中 | GLib alignment follow-up P1 GVariant format 切片：补 signature array 命名层 `c_variant_new_signature_array()`/`c_variant_dup_signature_array()`，并扩展 `^ag`/`^a&g` format 构造、匹配和获取；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, variant, release | core | task | - | 进行中 | GLib alignment follow-up P1 GVariant maybe format 切片：`m<child-format>` 构造/获取会消费并校验 child format，NULL child 对基本类型创建 typed empty maybe，类型不匹配返回 `EINVAL`；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, release | core | task | - | 进行中 | GLib alignment follow-up P2 compat header 切片：`glib-compat.h` 增加 GVariant、logging 和 GTestUtils 的安全类型别名/同签名 g_ 映射；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, containers, io, concurrency, release | core | task | - | 进行中 | GLib alignment follow-up P0 compat 映射切片：`glib-compat.h` 增加 MainContext/Source、GIOChannel、HashTable iterator、Array/PtrArray/ByteArray 高频类型/常量/宏/wrapper，优先映射同签名或轻薄适配入口；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, variant, release | core | task | - | 进行中 | GLib alignment follow-up P1 GVariant compat 命名层切片：`glib-compat.h` 增加 `g_variant_new_strv/dup_strv/new_objv/dup_objv/get_type_string` wrapper，复用现有 string/object-path array 和 type signature 能力；阶段验证继续 |
| 2026-08-06 | L3 | public-contract, compatibility, variant, release | core | task | - | 进行中 | GLib alignment follow-up P1 GVariant iterator compat 切片：`glib-compat.h` 增加 `GVariantIter` 及 `g_variant_iter_init/free/copy/n_children/next/loop/next_value` 映射，复用现有 iterator format 语义；阶段验证继续 |
| 2026-08-05 | L3 | public-contract, system, concurrency, release | core | task | - | 进行中 | GLib alignment follow-up 4 P0 首批：补 `c_spawn_sync`、command-line async/sync、spawn exit error/check status，新增 `c_unix_*` pipe/nonblocking/fd path 薄层和 `c_idle_add/c_timeout_add*` 全局 default Context 便利入口；Process/Source/Unix 静态共享及 header 定向 7/7 通过，阶段验证继续 |
| 2026-08-05 | L3 | public-contract, variant, release | core | task | - | 进行中 | GLib alignment follow-up 4 GVariant Dict 切片：补 `c_variant_dict_insert_value/insert_format/insert_va/lookup_format/lookup_va`、`c_variant_lookup/lookup_va`，`CVariantDict` 混合值 end 生成 `a{sv}` 并在 lookup/import 时解包；VariantDict 静态/共享和导出定向 3/3 通过，阶段验证继续 |
| 2026-08-05 | L3 | public-contract, uri, release | core | task | - | 进行中 | GLib alignment follow-up 4 URI string-layer 切片：补 `c_uri_escape_string/unescape_string`、`c_uri_split`、`c_uri_join_to_string`、`c_uri_resolve_relative_to_string`，复用现有 URI 对象、join/resolver 和 percent 编解码；URI 静态/共享和导出定向 3/3 通过，阶段验证继续 |
| 2026-08-05 | L3 | public-contract, testing, release | core | task | - | 进行中 | GLib alignment follow-up 4 GTest 便利入口切片：补 `c_test_message/summary/bug_base/bug` 全局 registry 包装和 `c_test_trap_assert_passed/failed/stdout/stderr` trap assert 入口；Test 静态/共享和导出定向 3/3 通过，阶段验证继续 |
| 2026-08-05 | L3 | public-contract, process, release | core | task | - | 进行中 | GLib alignment follow-up 5 P0 spawn 切片：补 `c_spawn_async_with_pipes()` 和 POSIX `c_spawn_async_with_fds()`，并将 POSIX `c_spawn_sync()` 改为同时 poll stdout/stderr，覆盖双管道大输出避免死锁；Process 静态/共享和导出定向 3/3 通过，阶段验证继续 |

| 2026-08-05 | L2 | bug-e2, release | core, workflow | fix | - | 已完成 | 继续收口 CI：Linux Ubuntu 18.04 container 补齐 `USER`/locale 环境和 `tzdata`，覆盖 system/timezone/date/context 相关测试；Windows 示例将 `%zu` 改为 `%llu` 显式转换以兼容 MinGW 格式检查；macOS Date 测试改用本地哨兵数组做指针保持断言；本地语法/格式/YAML/diff 检查、受影响目标构建和相关 CTest 12/12 通过 |

| 2026-08-05 | L2 | bug-e2, release | core, workflow | fix | - | 已完成 | 继续收口 CI：Windows shared link 增加 `ws2_32` 解决 `WSAPoll` 未定义；macOS locale 改用 `uselocale()+strtod()` 避开 `strtod_l` 声明差异；Linux job 改为完整 `cmake --build --preset dev` 后再跑 ctest，避免测试可执行文件未生成导致 Not Run；本地 dev build 和 ctest 344/344 通过 |

| 2026-08-05 | L2 | bug-e2, release | core | fix | - | 已完成 | 继续收口平台编译：Android portability 避开未声明的 `getrandom/backtrace`；macOS locale 启用 Darwin 声明宏暴露 `strtod_l`；Windows entropy 调整 `windows.h/bcrypt.h` include 顺序；Linux variant decimal 解析显式无符号转换；Android/Darwin/Linux syntax-only、格式检查和 diff check 通过 |

| 2026-08-05 | L2 | bug-e2, release | core, workflow | fix | - | 已完成 | 继续收口 GitHub Actions：Linux container checkout 改用 token URL fetch；macOS `directory.c` 启用 Darwin/POSIX 声明宏以暴露 `mkdtemp`；Android `system-info.c` codeset 固定 UTF-8；Windows `process.c` 标记 `searchPath` 未使用；Darwin/Android syntax-only、Directory/Process/SystemInfo 定向 6/6、dev 静态/共享库构建和 diff check 通过 |

| 2026-08-05 | L2 | bug-e2, release | core, workflow | fix | - | 已完成 | 修复 Linux container checkout dubious ownership、format job clang-format 版本、macOS `poll.c` nfds_t 窄化、Windows `system-info.c` 未使用 POSIX helper、Android `charset.c` iconv 声明缺失；YAML/workflow 断言、Android charset syntax-only、POSIX poll syntax-only、Poll/SystemInfo/UTF-8 定向 6/6 和 diff check 通过 |

| 2026-08-05 | L2 | release | workflow | fix | - | 已完成 | Linux format job 默认 `clang-format` 不支持 `.clang-format` 的 `AlignFunctionDeclarations`；workflow 改为安装新版 `clang-format` 并用 `-DCLIB_CLANG_FORMAT:FILEPATH` 显式传入 CMake；历史格式基线仍待独立收敛，因此 format-check 暂时非阻塞；YAML 解析、format 工具断言和 diff check 通过 |

| 2026-08-05 | L2 | bug-e2, release | core, workflow | fix | - | 已完成 | 修复 Windows MinGW `charset.c` 未使用变量和 macOS Darwin `date-time.c` 局部 `timezone` 阴影导致的 `-Werror` 编译失败；`converter` 声明移入非 Windows 分支，DateTime 临时变量改为 `localZone`；Windows 条件 syntax-only、dev 静态/共享库构建和 DateTime/UTF-8 定向 6/6 通过，全量 CTest 受当前无关 key_file/header 构建状态影响未通过 |

| 2026-08-05 | L2 | release | workflow | fix | - | 已完成 | macOS/Windows build 初始只提供 `cmake --build build/ci` exit code 1；workflow 为 macOS 和 Windows build step 增加 `--verbose` 后定位到 Windows `charset.c` unused variable 与 macOS `date-time.c` timezone shadow；后续根因修复见相邻 core/workflow 记录 |

| 2026-08-05 | L2 | release | workflow | fix | - | 已完成 | GitHub Actions 非 18.04 容器 job 的 `actions/checkout@v4` 升级为 `actions/checkout@v6`，消除 Node.js 20 runtime 弃用告警；Linux 18.04 容器 job 继续使用纯 `git fetch` 检出；YAML 解析、checkout 版本断言和 diff check 通过 |

| 2026-08-05 | L2 | release | workflow | fix | - | 已完成 | Android job 移除不存在的 `android-actions/setup-ndk@v3`，改用 `android-actions/setup-android@v3` 后通过 `sdkmanager --install "ndk;27.2.12479018"` 安装 NDK r27c 对应版本并设置 `ANDROID_NDK_HOME`；YAML 解析、Android NDK 环境断言和 diff check 通过 |

| 2026-08-05 | L2 | release | workflow | fix | - | 已完成 | GitHub Actions Linux 编译改为 `ubuntu-latest` 宿主 + `ubuntu:18.04` container，容器内显式安装构建工具和 CMake 3.27.9，并用 `git fetch` 检出源码以避开 Node/glibc 限制；`format-check` 拆为独立 `format` job；YAML 解析和 diff check 通过 |

| 2026-08-05 | L3 | public-contract, portability, encoding, uri, containers, logging, testing, release | core | task | - | 进行中 | GLib alignment follow-up 3：通用 Context source poll/lifecycle、Context ref/default/poll func/current/depth、`CSourceFuncs`、source find/remove、Source add/remove poll、Unix fd tag、child source、Source ready-time ns/can_recurse/idle_once/timeout_seconds/remove_by_*、MainLoop ref/is_running、HashTable ref/extended/foreach/keys、AsyncQueue ref/push_front/remove/lock/unlocked/sorted、Thread yield/ref/name/current/private、GVariant VA format/print string/new_parsed/typed parse/iterator format/lookup_value、URI flags 编码/host-safe 构造/component getter、CSList insert/find/nth、OptionGroup 对象层与 OptionContext parse_strv/description/strict-posix/translate hook、String countless/vector 拼接入口、gstdio 短入口、Logging 全局 handler/writer、GTest global registry/trap capture、Convert/iconv、CTest/JSON logging、错误域及外围兼容入口；继续补齐 GVariant parser 语法细节、fileutils template temp、path buildv/canonicalize、容器排序/生命周期、errno 映射；阶段验证继续 |

| 2026-08-05 | L3 | public-contract, portability, release | core | task | - | 进行中 | GLib semantic subset Task 8 首切片：增加 `c_stdio_*` 与 `CStdioFileInfo`，静态/共享、独立头、导出和安装消费者通过；gettext/CTest 仍在继续 |
| 2026-08-05 | L3 | public-contract, encoding, uri, containers, release | core | task | - | 进行中 | alignment follow-up 2：递归 GVariant format/get、命名字符集与 locale/filename 转换、URI 构造/认证字段、数组/指针数组/链表 ref/sort/foreach、Tree Node/Sequence iterator、stdio、Log writer、gettext 兼容入口已实现，阶段验证继续 |
| 2026-08-05 | L3 | public-contract, encoding, unicode, release | core | task | - | 进行中 | GLib semantic subset Task 5 首切片：增加整数解析、转义和 UTF-8/UTF-16 转换；静态/共享、格式和导出通过 |
| 2026-08-05 | L3 | public-contract, io, concurrency, release | core | task | - | 进行中 | GLib semantic subset Task 3 首切片：增加 Channel 非拥有 poll handle/watch；Channel 静态/共享、导出和安装消费者通过 |
| 2026-08-05 | L3 | public-contract, concurrency, lifecycle, release | core | task | - | 进行中 | GLib semantic subset Task 4 首切片：增加默认 Context 的 poll/readable/writable/child Source 构造；Source 静态/共享、导出和安装消费者通过 |
| 2026-08-05 | L3 | public-contract, testing, logging, localization, release | core | task | - | 进行中 | GLib semantic subset Task 8 收口首轮：增加 CTestRunner；MO/gettext 基础查找与结构化 Log Router 已存在；全部外围定向检查通过 |
| 2026-08-05 | L3 | public-contract, portability, encoding, containers, config-format, concurrency, release | core | summary | - | 已完成 | GLib semantic subset 八组能力完成；普通 CTest 314/314，ASan/UBSan、TSan 定向 6/6，Valgrind、format、导出和安装消费者通过；保留设计明确的 GLib ABI/GObject/GIO/全局 locale 排除项 |
| 2026-08-05 | L3 | public-contract, concurrency, lifecycle, release | core | task | - | 进行中 | GLib alignment follow-up 1：完成 Context prepare/query/check/dispatch 与 Source registry；Context/Source 静态/共享、导出通过 |

| 2026-08-05 | L4 | memory, public-contract, release | core | fix | - | 进行中 | 233 修复 file_read_all 目录路径异常超大分配并收口非普通文件错误；普通/ASan+UBSan/TSan 定向 2/2、全量 306/306，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 File 目录路径读取失败保持契约收口：read_all 保持 data/size 输出；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 File 链接读取 NULL 路径契约收口：返回 EINVAL 且保持目标指针；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 File 权限设置 NULL 路径契约收口：set_mode 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 File 重命名 NULL 目标契约收口：返回 EINVAL 且保持源文件；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 File 原子写入 NULL 数据契约收口：非零长度返回 EINVAL 且保持原文件内容；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 File 符号链接 NULL 输出契约收口：read_link 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 File 有效路径 NULL 输出契约收口：read_all/size/type/mode 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Directory 创建/删除 NULL 路径契约收口：返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Directory 普通文件递归删除错误契约收口：失败且保留文件；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Directory 普通文件删除错误契约收口：remove 失败且保留文件；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Directory 普通文件路径构造错误契约收口：open 失败且不创建迭代器；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Directory 迭代器 EOF 后 rewind 契约收口：恢复可迭代状态；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Directory 有效路径 NULL count 契约收口：返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel write_utf8 非法字符集参数契约收口：返回 EINVAL 且保持计数与位置；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 有效可写对象非法 UTF-8 写入契约收口：write_utf8 返回 EILSEQ 且保持计数与位置；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel write_utf8 空文本视图契约收口：成功返回 0 字节且位置保持；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | fix | - | 进行中 | 233 修复 Channel 零长度 NULL I/O 触发 UBSan 的未定义行为并补充契约；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 零长度 I/O 契约收口：read/write NULL 数据成功返回 0 字节且位置保持；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel read EOF 零字节契约收口：成功返回 0 字节并保持当前位置；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 有效对象负偏移定位错误契约收口：seek 返回 EIO 且当前位置保持；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel read_line_utf8 EOF 输出保持契约收口：返回 ENOENT 且保持行指针与长度；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel read_line EOF 输出保持契约收口：返回 ENOENT 且保持行指针与长度；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 只读对象 flush 模式契约收口：返回 EINVAL 且当前位置保持；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 读写模式错误契约收口：只写读入/只读写入返回 EINVAL 且保持输出与位置；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 有效对象非法 seek 起点契约收口：返回 EINVAL 且当前位置保持；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 有效可写对象 NULL 非零长度输入契约收口：write/write_utf8 返回 EINVAL 且保持计数与流位置；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 有效对象编码读取 NULL 输出契约收口：read_line_utf8 返回 EINVAL 且不消耗输入；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 有效可写对象 NULL 计数参数契约收口：write/write_utf8 返回 EINVAL 且不写入数据；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Channel 有效对象 NULL 输出契约收口：read/read_line/tell 返回 EINVAL 且不推进流状态；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 DateTime Unix seconds/usec 转换 NULL 输出契约收口：含兼容别名返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 DateTime 周历 getter NULL 输出契约收口：week_numbering_year/week_of_year 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 DateTime today/now/Unix 构造与转换 NULL 目标契约收口：返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 DateTime add_full NULL/范围错误码契约收口：返回 EINVAL/ERANGE 且失败保持对象；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Date add_months NULL/范围错误码契约收口：返回 EINVAL/ERANGE 且失败保持对象；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Date add_years/add_days 边界错误码契约收口：日期范围失败返回 ERANGE 且保持对象；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | fix | - | 进行中 | 233 修正 Date add_days NULL/溢出错误码并补充失败保持契约；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | fix | - | 进行中 | 233 修正 Date days_between NULL 输出错误码并补充失败契约；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Date 辅助输出 NULL 契约收口：days_in_month 与 format/format_iso8601 size 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Date ISO-8601 解析 errorOffset 可选契约收口：NULL 偏移输出允许调用且失败保持目标日期；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Date 输出参数契约收口：struct tm 与 format/format_iso8601 NULL 输出返回 EINVAL 且保留已有输出；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Date 标量 getter NULL 输出契约收口：年月日、weekday/day-of-year、周数和 Julian 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | fix | - | 进行中 | 233 修正 DateTime 标量 getter NULL 输出错误码并收口年月日/星期/时分秒/微秒契约；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 DateTime 基础 getter NULL 输出契约收口：date/offset/utc_offset/iso_week 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 TimeZone 标量/字符串输出 NULL 契约收口：transition count、offsets count、abbreviation、DST 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 TimeZone previous transition NULL 契约收口：失败返回 EINVAL 且保留其他输出；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 TimeZone 多输出 transition/interval NULL 契约收口：失败返回 EINVAL 且保留其他输出；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 DateTime 时区转换/查询 NULL 输出契约收口：convert/to_timezone、abbreviation、DST 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 Source 构造 NULL 回调契约收口：idle/custom/extended/poll/timeout/I/O/signal/periodic 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 Source 构造 NULL Context 契约收口：idle/custom/extended/poll/timeout/I/O/signal/periodic 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 非 Extended Source 控制边界收口：attach/detach/set_ready_time 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core/context-source | task | - | 进行中 | 233 Source NULL 输出参数契约收口：有效 Source 的 ready time/poll fd/priority 查询返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core/context-source | task | - | 进行中 | 233 Extended Source 查询输出契约收口：prepare/query/check NULL 输出返回 EINVAL 且保留已有值；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 Source NULL 查询/控制契约收口：context/attached/poll/trigger/priority 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 Context NULL 控制契约收口：wakeup/close 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 MainLoop busy free 错误码契约收口：未 quit 时 free 返回 EBUSY；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, public-contract, release | core/context-source | task | - | 进行中 | 233 Context NULL 查询契约收口：pending/is_owner/is_closed 返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, public-contract, release | core/context-source | task | - | 进行中 | 233 Context ownership release 契约收口：未获取或重复 release 返回 EPERM；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, public-contract, release | core/context-source | task | - | 进行中 | 233 Context poll 输出契约收口：无事件返回时清除旧 revents；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 Context close 生命周期契约收口：关闭后 invoke 返回 EPIPE，重复 close 幂等成功；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, public-contract, release | core/context-source | task | - | 进行中 | 233 Source Readable/Writable/Signal 非法构造契约收口：负句柄和零信号返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 Extended Source attach/detach 重复操作契约收口：重复 attach/detach 返回 EALREADY；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 Context thread-default 栈顺序契约收口：错误 Context pop 返回 EINVAL 且保留当前栈顶；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, lifecycle, public-contract, release | core/context-source | task | - | 进行中 | 233 MainLoop 参数契约收口：覆盖 NULL 构造、run、run_timeout、quit 和幂等 free；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, public-contract, release | core/context-source | task | - | 进行中 | 233 Source 构造参数契约收口：Poll 非法句柄/事件和 Timeout NULL 回调返回 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, memory, public-contract, release | core/context-source | task | - | 进行中 | 233 Source 输出/不支持路径契约收口：非 I/O `get_poll_fd` 返回 ENOTSUP 且保留快照，非 Extended `get_ready_time` 返回 EINVAL 且保持输出；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | concurrency, public-contract, release | core/context-source | task | - | 进行中 | 233 Context 参数契约收口：覆盖 NULL 任务回调、NULL handle 查询和非零数量 NULL poll 数组；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | fix | - | 进行中 | 233 修正 DateTime 多输出 getter NULL 参数错误契约：`get_ymd`/`get_time` 失败时保持输出并设置 EINVAL；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 DateTime 结果型构造/转换失败原子性收口：固定偏移转换和 Unix 秒构造失败时目标保持不变；普通/ASan+UBSan/TSan 定向 2/2，Valgrind 待执行 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 TimeZone 输出参数契约收口：覆盖固定时区 NULL 输出、规则偏移 NULL 输出和越界 transition 失败时输出保持；普通/ASan+UBSan/TSan 定向 2/2，待后续统一门禁复验 |
| 2026-08-05 | L4 | filesystem, memory, public-contract, release | core | task | - | 进行中 | 233 File/Directory/Channel/PathBuf 契约收口：文件读取/元数据、FileMapping、目录列表/迭代器失败、Channel 构造/读写/定位及编码失败输出保持，以及 Path/PathBuf 边界；普通 FileMapping 2/2、ASan/UBSan/TSan 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Checksum final 无效参数契约收口：通用摘要、SHA-1、HMAC final 失败输出与 final_hex required 保持；普通/ASan/UBSan/TSan 定向 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Charset 参数失败契约收口：convert_with_error 错误偏移指针及 NULL 非零长度源视图失败时输出保持；普通/ASan/UBSan/TSan 定向 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Random 输出参数契约收口：有效生成器的 NULL 输出指针均返回 EINVAL；普通/ASan/UBSan/TSan 定向 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Plural 参数契约收口：非法 locale 视图和 NULL 输出指针返回 EINVAL；普通/ASan/UBSan/TSan 定向 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | fix | - | 进行中 | 233 修复 MO plural 翻译 NULL 非零长度视图校验并补充损坏目录失败原子性测试；普通/ASan/UBSan/TSan 定向 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Log 参数契约收口：emit/add/set/get/route 非法参数返回 EINVAL；普通/ASan/UBSan/TSan 定向 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Bookmark 失败原子性契约收口：损坏 XBEL 加载失败后已有条目保持；普通/ASan/UBSan/TSan 定向 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 DateTime difference 输出契约收口：NULL 输出参数失败时差值保持；普通/ASan/UBSan/TSan 定向 2/2，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Regex/Scanner/Option 契约收口：失败输出、finished 生命周期、严格/忽略未知参数测试通过；普通/ASan/UBSan/TSan 定向 6/6，Valgrind 通过 |
| 2026-08-05 | L4 | memory, public-contract, release | core | task | - | 进行中 | 233 Checksum/Charset 契约收口：六种摘要空消息、重复 final/reset/copy 与 Charset 失败输出保持测试通过；普通/ASan/UBSan/TSan 定向 4/4，Valgrind Checksum/UTF-8 通过 |
| 2026-08-05 | L4 | memory, lifecycle, concurrency, system, public-contract, release | core | task | - | 进行中 | 233 阶段验证：普通 CTest 306/306、ASan/UBSan/TSan CTest 330/330、Valgrind 10/10、format-check 和导出/安装消费者通过；修复 Regex Builder/KeyFile 引用计数泄漏与无 transition TZif 的 UBSan 诊断，analyze 仍受既有 variant clang-tidy 基线阻断 |
| 2026-08-04 | L4 | memory, public-contract, abi, release | core | task | - | 已完成 | 增加 DateTime 固定偏移/UTC 转换入口，保持瞬时值不变并明确命名时区身份边界；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | memory, lifecycle, public-contract, abi, release | core | task | - | 已完成 | 扩展 TimeZone 标识符、UTC 和固定偏移构造入口；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 Date clamp/order 辅助入口，覆盖日期边界与无效边界；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 Date 到 `struct tm` 转换入口，覆盖公历字段映射与失败不改输出；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | memory, public-contract, abi, release | core | task | - | 已完成 | 增加 Date pattern/format 格式化入口，复用标准 `strftime` 并验证拥有型输出；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 Date 严格 ISO-8601 解析入口，覆盖错误偏移与失败输出保持；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | memory, lifecycle, concurrency, public-contract, abi, release | core | task | - | 已完成 | 扩展 KeyFile 原子 `ref/unref` 生命周期，保留 `free` 兼容释放行为；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | memory, public-contract, abi, release | core | task | - | 已完成 | 增加 KeyFile 从不可变 `CBytes` 加载入口，复用 UTF-8 解析与失败保持语义；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | filesystem, public-contract, abi, release | core | task | - | 已完成 | 增加 KeyFile 按目录搜索加载入口，返回首个命中文件路径并保持失败原子性；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | filesystem, system, public-contract, abi, release | core | task | - | 已完成 | 增加 KeyFile 按 XDG 用户/系统数据目录搜索加载入口，复用目录加载与失败原子性；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | filesystem, system, public-contract, abi, release | core | task | - | 已完成 | 增加 Bookmark 按 XDG 用户/系统数据目录搜索加载入口；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 TimeZone 独立 DST 查询入口，复用历史规则偏移查询；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 Date 旧版 `valid_*` 兼容入口，覆盖日期、年月日、Julian day 和字段有效性；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 Date 固定 ISO-8601 格式化入口，输出不受 locale 影响；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 DateTime `from_iso8601` 兼容命名入口，复用严格解析语义；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 Date `from_iso8601` 兼容命名入口，复用严格日期解析语义；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | memory, public-contract, performance-critical, abi, release | core | task | - | 已完成 | 增加 DateTime `add_full` 组合调整，明确小数秒微秒四舍五入和失败原子性；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 DateTime Unix 秒/微秒输出兼容命名入口，复用既有 floor 与微秒语义；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, system, abi, release | core | task | - | 已完成 | 增加 DateTime 本地转换入口，按调用时系统固定偏移保持瞬时值不变；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | public-contract, abi, release | core | task | - | 已完成 | 增加 DateTime `to_timezone` 兼容命名入口，复用既有命名规则转换；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | system, public-contract, abi, release | core | task | - | 已完成 | 增加 TimeZone 本地规则构造入口，按 `TZ` 或 POSIX zoneinfo 链接发现，失败时返回 `ENOTSUP`；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | system, public-contract, abi, release | core | task | - | 已完成 | 增加 DateTime Unix 秒/微秒本地构造入口，按调用时系统固定偏移保持瞬时语义；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | system, public-contract, abi, release | core | task | - | 已完成 | 增加 DateTime 命名时区 now 构造入口，按当前瞬时查询历史规则偏移；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | system, public-contract, abi, release | core/context-source | task | - | 已完成 | 补齐内建 readable/writable Source 事件快照，增加 ERR/HUP 事件并保持 custom Poll Source 事件原样；定向构建、全量 CTest、格式和导出检查通过 |
| 2026-08-05 | L4 | system, lifecycle, public-contract, abi, release | core/context-source | task | - | 已完成 | 补齐 I/O Source 取消等待，后台等待周期检查 active，空闲 destroy 可及时结束且不关闭调用方句柄；定向构建、全量 CTest、格式检查通过 |
| 2026-08-04 | L4 | memory, lifecycle, concurrency, public-contract, release | core | task | - | 已完成 | 扩展 M2 CTimeZone 规则引用计数，增加原子 `ref/unref` 生命周期入口，保留 `free` 单引用兼容行为并覆盖共享引用释放；定向构建、全量 CTest、格式和导出检查通过 |

| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | research | [222-research-glib-core-gvariant-full.md](222-research-glib-core-gvariant-full.md) | 已完成 | 对照 GLib GVariant 类型集合，拆分 G1 标量、G2 Maybe/Variant、G3 Dictionary、G4 canonical 扩展 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | plan | [222-plan-glib-core-gvariant-full.md](222-plan-glib-core-gvariant-full.md) | 进行中 | 当前先实现 G1 标量与 object-path/signature 类型签名，按子步独立提交 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | summary | [222-summary-glib-core-gvariant-g1.md](222-summary-glib-core-gvariant-g1.md) | 已完成 | G1 标量与 object-path/signature 完成；Variant 定向 21/21，后续进入 G2 Maybe/Variant 包装 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | research | [223-research-glib-core-gvariant-g2.md](223-research-glib-core-gvariant-g2.md) | 已完成 | 冻结 Maybe/Variant 所有权、空值、子值访问、嵌套深度与私有 round-trip 标签 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | plan | [223-plan-glib-core-gvariant-g2.md](223-plan-glib-core-gvariant-g2.md) | 已完成 | 按 G2.1–G2.3 完成 Maybe/Variant 包装、编解码和发布门禁 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | summary | [223-summary-glib-core-gvariant-g2.md](223-summary-glib-core-gvariant-g2.md) | 已完成 | G2 Maybe/Variant 包装完成；普通/ASan/UBSan/TSan 全量 CTest 301/301 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | research | [224-research-glib-core-gvariant-g3.md](224-research-glib-core-gvariant-g3.md) | 已完成 | 冻结 Dictionary/Entry/Fixed Array 类型、空容器元数据、lookup 和失败原子性 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | plan | [224-plan-glib-core-gvariant-g3.md](224-plan-glib-core-gvariant-g3.md) | 已完成 | 按 G3.1–G3.3 完成容器类型、lookup、编解码和发布门禁 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | summary | [224-summary-glib-core-gvariant-g3.md](224-summary-glib-core-gvariant-g3.md) | 已完成 | G3 Dictionary/Fixed Array/lookup 完成；普通/ASan/UBSan/TSan 全量 CTest 301/301 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | research | [225-research-glib-core-gvariant-g4.md](225-research-glib-core-gvariant-g4.md) | 已完成 | 冻结 Builder、Iterator、equal/compare/hash/print 与 canonical 边界 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | plan | [225-plan-glib-core-gvariant-g4.md](225-plan-glib-core-gvariant-g4.md) | 已完成 | 按 G4.1–G4.3 完成 Builder/Iterator、值操作、canonical 边界和发布门禁 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, release | core/variant | summary | [225-summary-glib-core-gvariant-g4.md](225-summary-glib-core-gvariant-g4.md) | 已完成 | G4 Builder/Iterator/比较/hash/打印与 canonical 边界完成；普通/ASan/UBSan/TSan 全量 CTest 301/301 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, system, release | core/date-timezone | research | [226-research-glib-core-datetime-history.md](226-research-glib-core-datetime-history.md) | 已完成 | 冻结系统时区数据库来源、命名时区所有权、DST/歧义状态和首轮格式边界 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, system, release | core/date-timezone | plan | [226-plan-glib-core-datetime-history.md](226-plan-glib-core-datetime-history.md) | 已完成 | 按 L2.1–L2.3 完成 TZif、DateTime 状态、发布门禁和独立提交 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, system, release | core/date-timezone | summary | [226-summary-glib-core-datetime-history.md](226-summary-glib-core-datetime-history.md) | 已完成 | DateTime/TimeZone 历史规则首轮完成；普通/ASan/UBSan/TSan 全量 CTest 301/301 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, system, release | core/context-source | research | [227-research-glib-core-context-source-extensible.md](227-research-glib-core-context-source-extensible.md) | 已完成 | 冻结扩展 Source 回调、生命周期状态机、poll 句柄所有权和跨线程触发边界 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, system, release | core/context-source | plan | [227-plan-glib-core-context-source-extensible.md](227-plan-glib-core-context-source-extensible.md) | 已完成 | 按 L3.1–L3.3 完成扩展 Source 回调、生命周期、ready time、跨线程 trigger 和发布门禁 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, system, release | core/context-source | summary | [227-summary-glib-core-context-source-extensible.md](227-summary-glib-core-context-source-extensible.md) | 已完成 | MainContext/Source 可扩展模型首轮完成；普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind memory 10/10 |
| 2026-08-03 | L3 | system, security, public-contract, lifecycle, release | core/file-security | research | [228-research-glib-core-file-security.md](228-research-glib-core-file-security.md) | 已完成 | 对照 GLib 文件测试/读链接契约，冻结 follow/no-follow、最小类型集合、TOCTOU 和 Windows reparse point 边界 |
| 2026-08-03 | L3 | system, security, public-contract, lifecycle, release | core/file-security | plan | [228-plan-glib-core-file-security.md](228-plan-glib-core-file-security.md) | 已完成 | 按 L4.2–L4.4 完成文件类型查询、链接目标读取、安全模型契约和发布门禁，每步独立提交 |
| 2026-08-03 | L3 | system, security, public-contract, lifecycle, release | core/file-security | summary | [228-summary-glib-core-file-security.md](228-summary-glib-core-file-security.md) | 已完成 | 文件类型/符号链接安全模型首轮完成；普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, release | core/process-owning | research | [229-research-glib-core-process-owning.md](229-research-glib-core-process-owning.md) | 已完成 | 冻结独立 CProcessOwner、唯一回收权、free/terminate 边界及 POSIX process group/Windows Job Object capability 差异 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, release | core/process-owning | plan | [229-plan-glib-core-process-owning.md](229-plan-glib-core-process-owning.md) | 已完成 | 按 L5.2–L5.4 完成 owning wait/reaper、POSIX group capability 和组合边界，每步独立提交 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, release | core/process-owning | summary | [229-summary-glib-core-process-owning.md](229-summary-glib-core-process-owning.md) | 已完成 | Process owning/reaper 首轮完成；普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10 |
| 2026-08-03 | L3 | public-contract, memory, config-format, release | core/containers-keyfile-bookmark | research | [230-research-glib-core-containers-keyfile-bookmark.md](230-research-glib-core-containers-keyfile-bookmark.md) | 已完成 | 核对容器现有排序/边界能力，冻结 KeyFile groups/keys/locale 与 Bookmark 元数据、时间和删除边界 |
| 2026-08-03 | L3 | public-contract, memory, config-format, release | core/containers-keyfile-bookmark | plan | [230-plan-glib-core-containers-keyfile-bookmark.md](230-plan-glib-core-containers-keyfile-bookmark.md) | 进行中 | 按 L6.2–L6.5 分步收口容器、KeyFile、Bookmark 和最终发布门禁，每步独立提交 |

| 2026-08-03 | L3 | public-contract, memory, concurrency, system, security, lifecycle, release | core | research | [221-research-glib-core-complete-alignment.md](221-research-glib-core-complete-alignment.md) | 已完成 | 更新 91 调研状态，确认六个完整模型仍是主要未对齐范围 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, system, security, lifecycle, release | core | plan | [221-plan-glib-core-complete-alignment.md](221-plan-glib-core-complete-alignment.md) | 已完成 | 制定 GVariant、历史时区、可扩展 MainContext、文件系统安全、Process owning reaper、容器/KeyFile/Bookmark 六阶段计划 |
| 2026-08-03 | L3 | public-contract, memory, concurrency, system, security, lifecycle, release | core | summary | [221-summary-glib-core-complete-alignment.md](221-summary-glib-core-complete-alignment.md) | 已完成 | 完成状态更新和六阶段计划；本轮不修改代码，下一步从 L1 GVariant 独立 Research/Plan 开始 |

| 2026-08-03 | L3 | public-contract, encoding, unicode, system, release | core | research | [220-research-glib-core-d-encoding-unicode.md](220-research-glib-core-d-encoding-unicode.md) | 已确认 | 审计现有 UTF-8、Unicode 17.0.0 和固定字符集转换契约，确认 D.1 已具备实现基础 |
| 2026-08-03 | L3 | public-contract, encoding, unicode, system, release | core | plan | [220-plan-glib-core-d-encoding-unicode.md](220-plan-glib-core-d-encoding-unicode.md) | 已完成 | 将既有编码/Unicode 能力纳入 GLib core gap 表，不扩展公共 ABI |
| 2026-08-03 | L3 | public-contract, encoding, unicode, system, release | core | summary | [220-summary-glib-core-d-encoding-unicode.md](220-summary-glib-core-d-encoding-unicode.md) | 已完成 | D.1 事实收口完成；locale 后端和 Unicode 数据更新策略另行设计 |

| 2026-08-03 | L3 | security, system, public-contract, lifecycle, release | core | research | [219-research-glib-core-f-temp-cleanup.md](219-research-glib-core-f-temp-cleanup.md) | 已确认 | 完成递归临时目录清理的安全、竞态和跨平台后端审计，当前延期 |
| 2026-08-03 | L3 | security, system, public-contract, lifecycle, release | core | plan | [219-plan-glib-core-f-temp-cleanup.md](219-plan-glib-core-f-temp-cleanup.md) | 已完成 | 冻结延期结论，保持空目录删除 ABI，不引入路径拼接递归删除 |
| 2026-08-03 | L3 | security, system, public-contract, lifecycle, release | core | summary | [219-summary-glib-core-f-temp-cleanup.md](219-summary-glib-core-f-temp-cleanup.md) | 已完成 | F.12 不增加代码或 ABI，保留 `c_directory_remove()` 空目录语义 |

| 2026-08-03 | L3 | system, security, public-contract, memory, release | core | research | [218-research-glib-core-f-temp-directory.md](218-research-glib-core-f-temp-directory.md) | 已确认 | 固化临时目录的原子唯一创建、权限、所有权和失败清理契约 |
| 2026-08-03 | L3 | system, security, public-contract, memory, release | core | plan | [218-plan-glib-core-f-temp-directory.md](218-plan-glib-core-f-temp-directory.md) | 已完成 | 完成临时目录接口、平台实现、测试和验证计划 |
| 2026-08-03 | L3 | system, security, public-contract, memory, release | core | summary | [218-summary-glib-core-f-temp-directory.md](218-summary-glib-core-f-temp-directory.md) | 已完成 | 增加 `c_directory_create_temp()`；普通/ASan/UBSan/TSan 全量 CTest 301/301，格式、导出、安装和内存标签检查通过 |

| 2026-08-03 | L3 | system, security, public-contract, release | core | research | [217-research-glib-core-f-file-type.md](217-research-glib-core-f-file-type.md) | 已确认 | 固化文件类型集合、follow/no-follow、特殊文件和 POSIX/Windows 映射边界，当前延期 |
| 2026-08-03 | L3 | system, security, public-contract, release | core | plan | [217-plan-glib-core-f-file-type.md](217-plan-glib-core-f-file-type.md) | 已完成 | 完成文件类型查询 ABI 与平台错误模型风险评估，决定不实现 |
| 2026-08-03 | L3 | system, security, public-contract, release | core | summary | [217-summary-glib-core-f-file-type.md](217-summary-glib-core-f-file-type.md) | 已完成 | 固化普通文件大小契约，文件类型查询延期 |

| 2026-08-03 | L3 | system, security, public-contract, release | core | research | [216-research-glib-core-f-symlink.md](216-research-glib-core-f-symlink.md) | 已确认 | 固化 POSIX/Windows 符号链接、权限、跟随策略和错误映射边界，当前延期 |
| 2026-08-03 | L3 | system, security, public-contract, release | core | plan | [216-plan-glib-core-f-symlink.md](216-plan-glib-core-f-symlink.md) | 已完成 | 完成符号链接 API 的跨平台与安全风险评估，决定不实现 |
| 2026-08-03 | L3 | system, security, public-contract, release | core | summary | [216-summary-glib-core-f-symlink.md](216-summary-glib-core-f-symlink.md) | 已完成 | 固化符号链接延期结论，保持现有文件系统 ABI |

| 2026-08-03 | L3 | public-contract, memory, system, release | core | research | [215-research-glib-core-f-path-components.md](215-research-glib-core-f-path-components.md) | 已确认 | 固化 basename/dirname 的空路径、尾分隔符、根路径、所有权和平台分隔符语义 |
| 2026-08-03 | L3 | public-contract, memory, system, release | core | plan | [215-plan-glib-core-f-path-components.md](215-plan-glib-core-f-path-components.md) | 已完成 | 增加路径分量查询、导出接线和跨平台回归计划 |
| 2026-08-03 | L3 | public-contract, memory, system, release | core | summary | [215-summary-glib-core-f-path-components.md](215-summary-glib-core-f-path-components.md) | 已完成 | 完成 basename/dirname；普通/ASan/UBSan/TSan 全量 CTest 301/301，格式与导出安装链路通过 |

| 2026-08-03 | L3 | public-contract, memory, system, release | core | research | [214-research-glib-core-f-path-normalize.md](214-research-glib-core-f-path-normalize.md) | 已确认 | 固化 PathBuf 纯字符串规范化、根路径、相对 ..、平台分隔符和强失败原子性 |
| 2026-08-03 | L3 | public-contract, memory, system, release | core | plan | [214-plan-glib-core-f-path-normalize.md](214-plan-glib-core-f-path-normalize.md) | 已完成 | 增加 PathBuf normalize、导出接线和路径折叠回归计划 |
| 2026-08-03 | L3 | public-contract, memory, system, release | core | summary | [214-summary-glib-core-f-path-normalize.md](214-summary-glib-core-f-path-normalize.md) | 已完成 | 完成 PathBuf normalize；普通/ASan/UBSan/TSan 全量 CTest 301/301，格式与导出安装链路通过 |

| 2026-08-03 | L3 | concurrency, lifecycle, public-contract, abi, performance-critical | core | research | [213-research-glib-core-b2-tls-destroy.md](213-research-glib-core-b2-tls-destroy.md) | 已确认 | 固化 TLS 析构回调、外部线程、key 释放和平台后端边界，当前延期 |
| 2026-08-03 | L3 | concurrency, lifecycle, public-contract, abi, performance-critical | core | plan | [213-plan-glib-core-b2-tls-destroy.md](213-plan-glib-core-b2-tls-destroy.md) | 已完成 | 完成 B.2 TLS 析构能力风险评估，保持现有固定 TLS ABI |
| 2026-08-03 | L3 | concurrency, lifecycle, public-contract, abi, performance-critical | core | summary | [213-summary-glib-core-b2-tls-destroy.md](213-summary-glib-core-b2-tls-destroy.md) | 已完成 | 固化显式 key/value 语义，线程私有值析构延期 |

| 2026-08-03 | L3 | system, public-contract, memory, release | core | research | [212-research-glib-core-c-timezone-history.md](212-research-glib-core-c-timezone-history.md) | 已确认 | 固化历史时区/DST 数据来源、版本、许可证、歧义时间和跨平台边界，当前延期 |
| 2026-08-03 | L3 | system, public-contract, memory, release | core | plan | [212-plan-glib-core-c-timezone-history.md](212-plan-glib-core-c-timezone-history.md) | 已完成 | 完成 C.5 历史时区能力的后端和 ABI 风险评估，决定不实现 |
| 2026-08-03 | L3 | system, public-contract, memory, release | core | summary | [212-summary-glib-core-c-timezone-history.md](212-summary-glib-core-c-timezone-history.md) | 已完成 | 固化固定偏移契约，历史规则与 DST 延期 |

| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core/loop | research | [211-research-m13-iohandle-watcher.md](211-research-m13-iohandle-watcher.md) | 已确认 | 固化 IOHandle/watcher 所有权、事件模型、取消、回调线程和平台句柄待冻结边界 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core/loop | plan | [211-plan-m13-iohandle-watcher.md](211-plan-m13-iohandle-watcher.md) | 已完成 | 确认不修改 CChannel/CPollFd/既有 I/O Source，等待独立 watcher 设计 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core/loop | summary | [211-summary-m13-iohandle-watcher.md](211-summary-m13-iohandle-watcher.md) | 已完成 | 完成 M13 watcher 可行性评估并延期实现 |

| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | research | [210-research-m14-process-groups.md](210-research-m14-process-groups.md) | 已确认 | 确认 POSIX process group 与 Windows Job Object 需要独立 owning 设计，当前延期 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | plan | [210-plan-m14-process-groups.md](210-plan-m14-process-groups.md) | 已完成 | 完成组所有权、后代范围、终止、退出码和默认 ABI 风险评估 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | summary | [210-summary-m14-process-groups.md](210-summary-m14-process-groups.md) | 已完成 | 固化进程组/作业控制延期结论，保持现有进程 ABI |

| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | research | [209-research-m14-process-reaping.md](209-research-m14-process-reaping.md) | 已确认 | 确认 terminate 已覆盖显式终止请求；取消/后台回收需独立 owning reaper 设计，当前延期 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | plan | [209-plan-m14-process-reaping.md](209-plan-m14-process-reaping.md) | 已完成 | 完成进程取消、后台回收、Child Source 所有权和 ABI 风险评估，决定不实现 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | summary | [209-summary-m14-process-reaping.md](209-summary-m14-process-reaping.md) | 已完成 | 固化 terminate/wait/free 和 Child Source 借用边界，取消后台回收延期 |

| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | research | [208-research-m14-process-shared-wait-timeout.md](208-research-m14-process-shared-wait-timeout.md) | 已确认 | 冻结每调用者单调超时预算、回收权接续和超时不消费退出码语义 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | plan | [208-plan-m14-process-shared-wait-timeout.md](208-plan-m14-process-shared-wait-timeout.md) | 已完成 | 增加共享超时 API、平台等待、condition 超时和接续回归计划 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | summary | [208-summary-m14-process-shared-wait-timeout.md](208-summary-m14-process-shared-wait-timeout.md) | 已完成 | 完成共享超时实现；普通/ASan/UBSan/TSan 全量 CTest 301/301，Valgrind 10/10，格式和导出安装链路通过 |

| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | research | [207-research-m14-process-shared-wait.md](207-research-m14-process-shared-wait.md) | 已确认 | 冻结阻塞式多调用者共享等待、单一回收者、退出码缓存和旧 API 混用禁区 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | plan | [207-plan-m14-process-shared-wait.md](207-plan-m14-process-shared-wait.md) | 已完成 | 增加共享等待同步状态、公共 ABI、导出接线和并发回归测试 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | summary | [207-summary-m14-process-shared-wait.md](207-summary-m14-process-shared-wait.md) | 已完成 | 完成共享阻塞等待实现；普通/ASan/UBSan/TSan 全量 CTest 301/301，Valgrind 10/10，格式与静态检查通过 |

| 日期 | 级别 | 风险标签 | 模块 | 类型 | 关联文档 | 状态 | 摘要 |
|------|------|----------|------|------|----------|------|------|
| 2026-08-03 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | research | [201-research-glib-core-e-string.md](201-research-glib-core-e-string.md) | 已确认 | 固化 CString 任意字节、内嵌 NUL、强失败保证、所有权转移、UTF-8 不隐式校验和线程边界 |
| 2026-08-03 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | plan | [201-plan-glib-core-e-string.md](201-plan-glib-core-e-string.md) | 已完成 | 审查既有 CString 首切片，补齐字节/失败/所有权回归并确认静态、共享、安装和导出接线 |
| 2026-08-03 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | summary | [201-summary-glib-core-e-string.md](201-summary-glib-core-e-string.md) | 已完成 | 完成 CString 任意字节串契约和回归；普通/ASan/UBSan/TSan 全量 CTest 298/298、Valgrind、格式和静态分析通过 |
| 2026-08-03 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | research | [202-research-glib-core-e-string-chunk.md](202-research-glib-core-e-string-chunk.md) | 已确认 | 固化 CStringChunk 固定块增长、稳定借用指针、批量释放、失败保持和不隐式 UTF-8 校验边界 |
| 2026-08-03 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | plan | [202-plan-glib-core-e-string-chunk.md](202-plan-glib-core-e-string-chunk.md) | 已完成 | 完成 CStringChunk 公共 API、按需块实现、安装导出接线和全量验证 |
| 2026-08-03 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | summary | [202-summary-glib-core-e-string-chunk.md](202-summary-glib-core-e-string-chunk.md) | 已完成 | 完成 CStringChunk 固定块字符串池首切片；普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10、格式和静态分析通过 |
| 2026-08-03 | L3 | memory, lifecycle, concurrency, public-contract, performance-critical, release | core | review | [203-review-glib-core-e-strings.md](203-review-glib-core-e-strings.md) | 已完成 | 复核 E.1–E.3 字符串能力；确认无须新增 E.4，补齐 CStringArray/CStringPool 文档并记录 CStringPool 与 CStringChunk 的差异边界 |
| 2026-08-03 | L2 | public-contract, config-format, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 将 `src/core` 下 24 个 Unicode/IDNA `.inc` 片段重命名为 `.h` 并集中到 `src/core/generated/`，同步源码、CMake、生成器和文档引用；CMake 构建及全量 CTest 298/298 通过 |
| 2026-08-01 | L2 | config-format, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Makefile 的静态库、动态库、HTML 文档独立 target，统一使用 `build/`，并限制 Doxygen 输入为 src API、Makefile 和 LICENSE |
| 2026-07-31 | L4 | memory, lifecycle, concurrency, public-contract, system, release, performance-critical | core/platform/loop | plan | [3-plan-glib-foundation.md](3-plan-glib-foundation.md) | 首切片完成 | M1–M15 首切片已完成；M12–M15 高级能力以 [能力矩阵](82-matrix-m12-m15.md) 区分已完成、契约缺失和暂不实现 |
| 2026-07-31 | L4 | memory, lifecycle, concurrency, public-contract, system, release, performance-critical | core/platform/loop | research | [3-research-glib-foundation.md](3-research-glib-foundation.md) | 已确认 | 调研 GLib `glib/` 现代功能，确认独立 API、单套双产物、内部平台适配层、双层错误模型、混合内置第三方和 15 个实施里程碑 |
| 2026-07-31 | L3 | memory, public-contract, release | core | summary | [1-summary-core-foundation.md](1-summary-core-foundation.md) | 已完成 | 记录双产物、API、安装、Linux 验证结果和未执行平台风险 |
| 2026-08-02 | L3 | concurrency, public-contract, performance-critical, release | core | summary | [94-summary-glib-core-b1.md](94-summary-glib-core-b1.md) | 已完成 | 完成顺序一致原子整数/指针、位运算和位锁；普通 CTest 271/271，TSan、ASan/UBSan、Valgrind、导出安装和分析通过 |
| 2026-08-02 | L3 | concurrency, lifecycle, public-contract, performance-critical, release | core | summary | [95-summary-glib-core-b2.md](95-summary-glib-core-b2.md) | 已完成 | 完成 Mutex、Cond、递归 Mutex 和 RWLock 首个公共同步子集；全量 CTest 277/277，TSan、ASan/UBSan、Valgrind、导出安装和分析通过 |
| 2026-08-02 | L2 | lifecycle, public-contract, release | core | summary | [96-summary-glib-core-c1.md](96-summary-glib-core-c1.md) | 已完成 | 完成基于单调时钟的 CTimer；静态/共享、独立头、导出和安装接线完成，Linux 定向验证通过 |
| 2026-08-02 | L2 | lifecycle, public-contract, performance-critical, release | core | summary | [97-summary-glib-core-c2.md](97-summary-glib-core-c2.md) | 已完成 | 完成 CDate 公历值类型首切片；全量 CTest 283/283，ASan/UBSan、TSan、Valgrind、分析和格式检查通过 |
| 2026-08-02 | L2 | lifecycle, public-contract, performance-critical, release | core | summary | [98-summary-glib-core-c3.md](98-summary-glib-core-c3.md) | 已完成 | 完成 CDateTime UTC/固定偏移首切片；全量 CTest 286/286，ASan/UBSan、TSan、Valgrind、分析和格式检查通过 |
| 2026-08-02 | L2 | public-contract, system, release | core | summary | [99-summary-glib-core-c4.md](99-summary-glib-core-c4.md) | 已完成 | 完成 CTimeZone 固定偏移首切片；UTC/当前偏移/显式偏移测试和发布接线完成，历史规则暂不实现 |
| 2026-08-02 | L2 | lifecycle, public-contract, system, release | core | summary | [100-summary-glib-core-f1.md](100-summary-glib-core-f1.md) | 已完成 | 完成 CPathBuf 路径缓冲区首切片；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, system, release | core | summary | [101-summary-glib-core-f2.md](101-summary-glib-core-f2.md) | 已完成 | 完成 CDirectory 持有型目录迭代器；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, system, release | core | summary | [102-summary-glib-core-f3.md](102-summary-glib-core-f3.md) | 已完成 | 完成安全临时文件创建首切片；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, system, release | core | summary | [103-summary-glib-core-f4.md](103-summary-glib-core-f4.md) | 已完成 | 完成跨平台文件重命名首切片；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, system, release | core | summary | [104-summary-glib-core-f5.md](104-summary-glib-core-f5.md) | 已完成 | 完成 CDirectory rewind 首切片；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, system, release | core | summary | [105-summary-glib-core-f6.md](105-summary-glib-core-f6.md) | 已完成 | 完成跨平台文件权限模式首切片；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, memory, release | core | summary | [106-summary-glib-core-g1.md](106-summary-glib-core-g1.md) | 已完成 | 完成 CVariantTypeSpec 签名解析首切片；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, memory, release | core | summary | [107-summary-glib-core-g2.md](107-summary-glib-core-g2.md) | 已完成 | 完成 Variant double 类型和 clib 自有序列化 round-trip；静态/共享与 Linux 回归完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, concurrency, release | core | summary | [108-summary-glib-core-h1.md](108-summary-glib-core-h1.md) | 已完成 | 完成 CWakeup 原语首切片；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, concurrency, release | core | summary | [109-summary-glib-core-h2.md](109-summary-glib-core-h2.md) | 已完成 | 完成 CPollFd 轮询首切片；静态/共享、独立头、导出和安装接线完成 |
| 2026-08-02 | L2 | lifecycle, public-contract, concurrency, release | core | summary | [110-summary-glib-core-h3.md](110-summary-glib-core-h3.md) | 已完成 | 完成 Context Wakeup 集成首切片；跨线程 MainLoop 回归通过 |
| 2026-08-02 | L2 | public-contract, concurrency, release | core | summary | [111-summary-glib-core-h4.md](111-summary-glib-core-h4.md) | 已完成 | 完成 Custom Source 手动触发首切片；Source 静态/共享和生命周期回归通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [112-summary-glib-core-h5.md](112-summary-glib-core-h5.md) | 已完成 | 完成 Source Poll 事件首切片；接入 c_poll_wait、句柄非拥有和单次投递规范测试 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [113-summary-glib-core-i1.md](113-summary-glib-core-i1.md) | 已完成 | 完成 Process 工作目录首切片；新增普通/管道启动入口并保留既有 ABI |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [114-summary-glib-core-i2.md](114-summary-glib-core-i2.md) | 已完成 | 完成 Process PATH 搜索首切片；新增普通/管道显式搜索入口 |
| 2026-08-02 | L2 | public-contract, memory, release | core | summary | [115-summary-glib-core-j1.md](115-summary-glib-core-j1.md) | 已完成 | 完成编译型 Glob Pattern 首切片；新增复制、比较和复用匹配 |
| 2026-08-02 | L2 | public-contract, memory, release | core | summary | [116-summary-glib-core-j2.md](116-summary-glib-core-j2.md) | 已完成 | 完成 URI 组件序列化首切片；新增拥有型字符串输出和 round-trip 测试 |
| 2026-08-02 | L2 | public-contract, memory, release | core | summary | [117-summary-glib-core-j3.md](117-summary-glib-core-j3.md) | 已完成 | 完成 KeyFile 标量类型首切片；新增布尔/int64 读取写入和失败输出保护 |
| 2026-08-02 | L2 | public-contract, memory, release | core | summary | [118-summary-glib-core-j4.md](118-summary-glib-core-j4.md) | 已完成 | 完成 KeyFile double/字符串列表首切片；新增 C locale double、转义列表和失败输出保护 |
| 2026-08-02 | L3 | public-contract, concurrency, release | core | research | [119-research-glib-core-k-log.md](119-research-glib-core-k-log.md) | 已完成 | 完成 K.1 日志 handler/domain/fatal 契约调研，推荐显式 CLogRouter |
| 2026-08-02 | L3 | public-contract, concurrency, release | core | plan | [120-plan-glib-core-k-log.md](120-plan-glib-core-k-log.md) | 已完成 | 完成显式 CLogRouter 首切片，暂不引入全局日志和 fatal 控制流 |
| 2026-08-02 | L3 | public-contract, concurrency, release | core | summary | [121-summary-glib-core-k-log.md](121-summary-glib-core-k-log.md) | 已完成 | 完成 handler 注册/移除、domain/level 过滤、fatal mask 和并发 emit |
| 2026-08-02 | L3 | public-contract, security, release | core | research | [122-research-glib-core-k-random.md](122-research-glib-core-k-random.md) | 已完成 | 完成可预测 PRNG 与系统熵源边界调研，冻结平台后端和失败契约 |
| 2026-08-02 | L3 | public-contract, security, release | core | plan | [123-plan-glib-core-k-random.md](123-plan-glib-core-k-random.md) | 已完成 | 规划并完成独立系统熵源接口，保持 CRandom 可复现语义 |
| 2026-08-02 | L3 | public-contract, security, release | core | summary | [124-summary-glib-core-k-random.md](124-summary-glib-core-k-random.md) | 已完成 | 完成 c_random_system_bytes 及 POSIX/Apple/Windows portability 接线 |
| 2026-08-02 | L3 | public-contract, security, release | core | research | [125-research-glib-core-k-backtrace.md](125-research-glib-core-k-backtrace.md) | 已完成 | 完成原始栈帧诊断边界调研，排除符号化和进程控制流副作用 |
| 2026-08-02 | L3 | public-contract, security, release | core | plan | [126-plan-glib-core-k-backtrace.md](126-plan-glib-core-k-backtrace.md) | 已完成 | 规划并完成可选 Backtrace 原始地址采集首切片 |
| 2026-08-02 | L3 | public-contract, security, release | core | summary | [127-summary-glib-core-k-backtrace.md](127-summary-glib-core-k-backtrace.md) | 已完成 | 完成 c_backtrace_capture 及 POSIX/Windows portability 接线 |
| 2026-08-02 | L2 | public-contract, memory, release | core | research | [128-research-glib-core-k-bookmark.md](128-research-glib-core-k-bookmark.md) | 已完成 | 完成 Bookmark 查询差距调研，选择数量和 URI 快照最小子集 |
| 2026-08-02 | L2 | public-contract, memory, release | core | plan | [129-plan-glib-core-k-bookmark.md](129-plan-glib-core-k-bookmark.md) | 已完成 | 规划并完成 Bookmark 条目数量与 URI 快照查询 |
| 2026-08-02 | L2 | public-contract, memory, release | core | summary | [130-summary-glib-core-k-bookmark.md](130-summary-glib-core-k-bookmark.md) | 已完成 | 完成 Bookmark size/URI 快照及拥有型释放契约 |
| 2026-08-02 | L2 | public-contract, memory, release | core | research | [131-research-glib-core-k-system-info.md](131-research-glib-core-k-system-info.md) | 已完成 | 完成 gutils 系统信息查询差距调研，排除全局 setter 和缓存 |
| 2026-08-02 | L2 | public-contract, memory, release | core | plan | [132-plan-glib-core-k-system-info.md](132-plan-glib-core-k-system-info.md) | 已完成 | 规划并完成用户、HOME、临时目录和主机名查询 |
| 2026-08-02 | L2 | public-contract, memory, release | core | summary | [133-summary-glib-core-k-system-info.md](133-summary-glib-core-k-system-info.md) | 已完成 | 完成 SystemInfo 拥有型查询首切片 |
| 2026-08-02 | L2 | public-contract, memory, release | core | research | [134-research-glib-core-k-user-dirs.md](134-research-glib-core-k-user-dirs.md) | 已完成 | 完成用户数据/配置/缓存目录差距调研，冻结 XDG/Windows 映射 |
| 2026-08-02 | L2 | public-contract, memory, release | core | plan | [135-plan-glib-core-k-user-dirs.md](135-plan-glib-core-k-user-dirs.md) | 已完成 | 规划并完成 XDG 与 Windows 用户目录查询 |
| 2026-08-02 | L2 | public-contract, memory, release | core | summary | [136-summary-glib-core-k-user-dirs.md](136-summary-glib-core-k-user-dirs.md) | 已完成 | 完成用户数据、配置、缓存目录拥有型查询 |
| 2026-08-03 | L2 | public-contract, memory, release | core | research | [137-research-glib-core-k-runtime-state.md](137-research-glib-core-k-runtime-state.md) | 已完成 | 完成 runtime/state 目录边界调研，冻结 POSIX 无 runtime 默认回退语义 |
| 2026-08-03 | L2 | public-contract, memory, release | core | plan | [138-plan-glib-core-k-runtime-state.md](138-plan-glib-core-k-runtime-state.md) | 已完成 | 规划并完成 runtime/state 目录查询 |
| 2026-08-03 | L2 | public-contract, memory, release | core | summary | [139-summary-glib-core-k-runtime-state.md](139-summary-glib-core-k-runtime-state.md) | 已完成 | 完成用户 runtime/state 目录拥有型查询 |
| 2026-08-03 | L2 | public-contract, memory, release | core | research | [140-research-glib-core-k-system-dirs.md](140-research-glib-core-k-system-dirs.md) | 已完成 | 完成 system data/config dirs 差距调研，冻结分隔符与默认列表 |
| 2026-08-03 | L2 | public-contract, memory, release | core | plan | [141-plan-glib-core-k-system-dirs.md](141-plan-glib-core-k-system-dirs.md) | 已完成 | 规划并完成系统数据/配置目录列表查询 |
| 2026-08-03 | L2 | public-contract, memory, release | core | summary | [142-summary-glib-core-k-system-dirs.md](142-summary-glib-core-k-system-dirs.md) | 已完成 | 完成 system data/config dirs 拥有型列表查询 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | research | [143-research-glib-core-k-os-info.md](143-research-glib-core-k-os-info.md) | 已完成 | 完成 os-release metadata 差距调研，冻结 POSIX 文件回退和无缓存契约 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | plan | [144-plan-glib-core-k-os-info.md](144-plan-glib-core-k-os-info.md) | 已完成 | 规划并完成 OS metadata 键值查询 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | summary | [145-summary-glib-core-k-os-info.md](145-summary-glib-core-k-os-info.md) | 已完成 | 完成 c_system_get_os_info 首切片 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | research | [146-research-glib-core-k-special-dirs.md](146-research-glib-core-k-special-dirs.md) | 已完成 | 完成 XDG 特殊用户目录差距调研，冻结固定名称和 `$HOME` 展开契约 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | plan | [147-plan-glib-core-k-special-dirs.md](147-plan-glib-core-k-special-dirs.md) | 已完成 | 规划并完成 user-dirs.dirs 特殊目录查询首切片 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | summary | [148-summary-glib-core-k-special-dirs.md](148-summary-glib-core-k-special-dirs.md) | 已完成 | 完成 c_system_get_user_special_dir 首切片 |
| 2026-08-03 | L2 | public-contract, concurrency, release | core | research | [149-research-glib-core-k-program-names.md](149-research-glib-core-k-program-names.md) | 已完成 | 完成程序名/应用名状态差距调研，冻结复制、清除和回退契约 |
| 2026-08-03 | L2 | public-contract, concurrency, release | core | plan | [150-plan-glib-core-k-program-names.md](150-plan-glib-core-k-program-names.md) | 已完成 | 规划并完成线程安全程序名/应用名首切片 |
| 2026-08-03 | L2 | public-contract, concurrency, release | core | summary | [151-summary-glib-core-k-program-names.md](151-summary-glib-core-k-program-names.md) | 已完成 | 完成程序名与应用名 getter/setter 首切片 |
| 2026-08-03 | L2 | public-contract, system, release | core | research | [152-research-glib-core-k-real-name.md](152-research-glib-core-k-real-name.md) | 已完成 | 完成真实用户名来源和回退语义调研 |
| 2026-08-03 | L2 | public-contract, system, release | core | plan | [153-plan-glib-core-k-real-name.md](153-plan-glib-core-k-real-name.md) | 已完成 | 规划并完成真实用户名拥有型查询 |
| 2026-08-03 | L2 | public-contract, system, release | core | summary | [154-summary-glib-core-k-real-name.md](154-summary-glib-core-k-real-name.md) | 已完成 | 完成 c_system_get_real_name 首切片 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | research | [155-research-glib-core-k-find-program.md](155-research-glib-core-k-find-program.md) | 已完成 | 完成 PATH 程序查找边界调研，冻结顺序、权限和错误契约 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | plan | [156-plan-glib-core-k-find-program.md](156-plan-glib-core-k-find-program.md) | 已完成 | 规划并完成同步 PATH 程序查找首切片 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | summary | [157-summary-glib-core-k-find-program.md](157-summary-glib-core-k-find-program.md) | 已完成 | 完成 c_system_find_program_in_path 首切片 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | research | [158-research-glib-core-k-current-dir.md](158-research-glib-core-k-current-dir.md) | 已完成 | 完成当前工作目录查询边界调研 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | plan | [159-plan-glib-core-k-current-dir.md](159-plan-glib-core-k-current-dir.md) | 已完成 | 规划并完成当前工作目录拥有型查询 |
| 2026-08-03 | L2 | public-contract, file-system, release | core | summary | [160-summary-glib-core-k-current-dir.md](160-summary-glib-core-k-current-dir.md) | 已完成 | 完成 c_system_get_current_dir 首切片 |
| 2026-08-03 | L2 | public-contract, system, release | core | research | [161-research-glib-core-k-charset.md](161-research-glib-core-k-charset.md) | 已完成 | 完成 locale/控制台字符集来源和平台映射调研 |
| 2026-08-03 | L2 | public-contract, system, release | core | plan | [162-plan-glib-core-k-charset.md](162-plan-glib-core-k-charset.md) | 已完成 | 规划并完成 codeset/控制台字符集查询首切片 |
| 2026-08-03 | L2 | public-contract, system, release | core | summary | [163-summary-glib-core-k-charset.md](163-summary-glib-core-k-charset.md) | 已完成 | 完成字符集查询 API 首切片 |
| 2026-08-03 | L2 | public-contract, system, release | core | research | [164-research-glib-core-k-language-names.md](164-research-glib-core-k-language-names.md) | 已完成 | 完成语言环境名称来源和优先级调研 |
| 2026-08-03 | L2 | public-contract, system, release | core | plan | [165-plan-glib-core-k-language-names.md](165-plan-glib-core-k-language-names.md) | 已完成 | 规划并完成语言环境名称列表查询首切片 |
| 2026-08-03 | L2 | public-contract, system, release | core | summary | [166-summary-glib-core-k-language-names.md](166-summary-glib-core-k-language-names.md) | 已完成 | 完成 c_system_get_language_names 首切片 |
| 2026-08-03 | L2 | public-contract, string, release | core | research | [167-research-glib-core-k-locale-variants.md](167-research-glib-core-k-locale-variants.md) | 已完成 | 完成 X/Open locale 组件和变体顺序调研 |
| 2026-08-03 | L2 | public-contract, string, release | core | plan | [168-plan-glib-core-k-locale-variants.md](168-plan-glib-core-k-locale-variants.md) | 已完成 | 规划并完成 locale 变体列表首切片 |
| 2026-08-03 | L2 | public-contract, string, release | core | summary | [169-summary-glib-core-k-locale-variants.md](169-summary-glib-core-k-locale-variants.md) | 已完成 | 完成 c_system_get_locale_variants 首切片 |
| 2026-08-03 | L1 | public-contract, algorithm, release | core | research | [170-research-glib-core-k-bit.md](170-research-glib-core-k-bit.md) | 已完成 | 完成 GLib 位工具语义调研 |
| 2026-08-03 | L1 | public-contract, algorithm, release | core | plan | [171-plan-glib-core-k-bit.md](171-plan-glib-core-k-bit.md) | 已完成 | 规划并完成位扫描和存储宽度首切片 |
| 2026-08-03 | L1 | public-contract, algorithm, release | core | summary | [172-summary-glib-core-k-bit.md](172-summary-glib-core-k-bit.md) | 已完成 | 完成 c_bit_nth_lsf/c_bit_nth_msf/c_bit_storage 首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | research | [173-research-glib-core-k-format-size.md](173-research-glib-core-k-format-size.md) | 已完成 | 完成字节大小格式化单位和舍入契约调研 |
| 2026-08-03 | L1 | public-contract, string, release | core | plan | [174-plan-glib-core-k-format-size.md](174-plan-glib-core-k-format-size.md) | 已完成 | 规划并完成十进制 SI 大小格式化首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | summary | [175-summary-glib-core-k-format-size.md](175-summary-glib-core-k-format-size.md) | 已完成 | 完成 c_format_size 首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | research | [176-research-glib-core-k-format-size-full.md](176-research-glib-core-k-format-size-full.md) | 已完成 | 完成完整大小格式化 flags 边界调研 |
| 2026-08-03 | L1 | public-contract, string, release | core | plan | [177-plan-glib-core-k-format-size-full.md](177-plan-glib-core-k-format-size-full.md) | 已完成 | 规划并完成 IEC/bit 大小格式化子集 |
| 2026-08-03 | L1 | public-contract, string, release | core | summary | [178-summary-glib-core-k-format-size-full.md](178-summary-glib-core-k-format-size-full.md) | 已完成 | 完成 c_format_size_full 首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | research | [179-research-glib-core-k-format-size-flags.md](179-research-glib-core-k-format-size-flags.md) | 已完成 | 完成大小格式化输出 flags 互斥和组合调研 |
| 2026-08-03 | L1 | public-contract, string, release | core | plan | [180-plan-glib-core-k-format-size-flags.md](180-plan-glib-core-k-format-size-flags.md) | 已完成 | 规划并完成 long/only value/only unit 输出首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | summary | [181-summary-glib-core-k-format-size-flags.md](181-summary-glib-core-k-format-size-flags.md) | 已完成 | 完成大小格式化输出 flags 首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | research | [182-research-glib-core-k-format-display.md](182-research-glib-core-k-format-display.md) | 已完成 | 完成旧式大小显示单位和兼容边界调研 |
| 2026-08-03 | L1 | public-contract, string, release | core | plan | [183-plan-glib-core-k-format-display.md](183-plan-glib-core-k-format-display.md) | 已完成 | 规划并完成旧式 1024 进制 KB 显示首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | summary | [184-summary-glib-core-k-format-display.md](184-summary-glib-core-k-format-display.md) | 已完成 | 完成 c_format_size_for_display 首切片 |
| 2026-08-03 | L1 | public-contract, system, release | core | research | [185-research-glib-core-k-charset-query.md](185-research-glib-core-k-charset-query.md) | 已完成 | 完成字符集副本和 UTF-8 判定契约调研 |
| 2026-08-03 | L1 | public-contract, system, release | core | plan | [186-plan-glib-core-k-charset-query.md](186-plan-glib-core-k-charset-query.md) | 已完成 | 规划并完成 c_system_get_charset 首切片 |
| 2026-08-03 | L1 | public-contract, system, release | core | summary | [187-summary-glib-core-k-charset-query.md](187-summary-glib-core-k-charset-query.md) | 已完成 | 完成字符集判定首切片 |
| 2026-08-03 | L1 | public-contract, algorithm, release | core | research | [188-research-glib-core-k-debug-parse.md](188-research-glib-core-k-debug-parse.md) | 已完成 | 完成调试选项解析分隔符、all/help 和 key 匹配调研 |
| 2026-08-03 | L1 | public-contract, algorithm, release | core | plan | [189-plan-glib-core-k-debug-parse.md](189-plan-glib-core-k-debug-parse.md) | 已完成 | 规划并完成 c_parse_debug_string 首切片 |
| 2026-08-03 | L1 | public-contract, algorithm, release | core | summary | [190-summary-glib-core-k-debug-parse.md](190-summary-glib-core-k-debug-parse.md) | 已完成 | 完成 CDebugKey 调试选项解析首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | research | [191-research-glib-core-k-bounded-format.md](191-research-glib-core-k-bounded-format.md) | 已完成 | 完成有界格式化截断、长度测量和参数边界调研 |
| 2026-08-03 | L1 | public-contract, string, release | core | plan | [192-plan-glib-core-k-bounded-format.md](192-plan-glib-core-k-bounded-format.md) | 已完成 | 规划并完成 c_snprintf/c_vsnprintf 首切片 |
| 2026-08-03 | L1 | public-contract, string, release | core | summary | [193-summary-glib-core-k-bounded-format.md](193-summary-glib-core-k-bounded-format.md) | 已完成 | 完成有界格式化首切片 |
| 2026-08-03 | L1 | public-contract, memory, release | core | research | [194-research-glib-core-k-nullify.md](194-research-glib-core-k-nullify.md) | 已完成 | 完成无析构指针清空和所有权边界调研 |
| 2026-08-03 | L1 | public-contract, memory, release | core | plan | [195-plan-glib-core-k-nullify.md](195-plan-glib-core-k-nullify.md) | 已完成 | 规划并完成 c_nullify_pointer 首切片 |
| 2026-08-03 | L1 | public-contract, memory, release | core | summary | [196-summary-glib-core-k-nullify.md](196-summary-glib-core-k-nullify.md) | 已完成 | 完成指针清空首切片 |
| 2026-07-31 | L2 | external-effect | workflow | plan | [2-plan-project-workflow.md](2-plan-project-workflow.md) | 已完成 | 创建并验证 `AGENTS.project.md`，使原地开发和阶段提交规则生效 |
| 2026-07-31 | L2 | external-effect | workflow | task | [2-task-project-workflow.md](2-task-project-workflow.md) | 已完成 | 固定当前检出目录开发、阶段开始前提交和异常工作区保护规则 |
| 2026-07-31 | L3 | memory, public-contract, release | core | plan | [1-plan-core-foundation.md](1-plan-core-foundation.md) | 已完成 | 拆解并完成双产物、版本/内存 API、安装消费、示例、内存检查和代码扫描 |
| 2026-07-31 | L2 | public-contract, release | core | module | [modules/core.md](modules/core.md) | 已实现 | 确认并实现 CMake 3.20、静态/动态双产物、安装头布局、单一版本源、符号可见性与首批平台命令 |
| 2026-07-31 | L2 | memory, lifecycle, public-contract | core | module | [modules/core.md](modules/core.md) | 已完成 | 固化 C99 命名、公共 ABI、内存、错误、所有权与验证契约 |
| 2026-07-31 | L1 | public-contract | core | module | [modules/core.md](modules/core.md) | 已完成 | 统一左侧指针星号、函数名后空格、连续声明对齐和公共 API Doxygen 注释 |
| 2026-07-31 | L1 | none | core | module | [modules/core.md](modules/core.md) | 已完成 | 固化变量 lowerCamelCase、全局 g、文件静态 gs、类型 UpperCamelCase 和函数 snake_case 规则 |
| 2026-07-31 | L2 | public-contract | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 C_STMT_START/C_STMT_END 多语句宏封装及 MSVC C4127 局部告警兼容 |
| 2026-07-31 | L2 | public-contract | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 C_HEX_DIGIT 十六进制字符转换和 C_N_ELEMENTS 数组长度辅助宏 |
| 2026-07-31 | L2 | public-contract | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 C_ASCII_* 字符判断与大小写转换辅助宏 |
| 2026-07-31 | L2 | public-contract | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加仅限循环或 switch 使用的 C_BREAK_* 控制流辅助宏族 |
| 2026-07-31 | L2 | public-contract | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 C_RETURN_IF_* 和 C_RETURN_VAL_IF_* 函数返回辅助宏 |
| 2026-07-31 | L3 | memory, lifecycle, public-contract, performance-critical | core | design | [CTree 与 CTreeIterator 设计](../superpowers/specs/2026-07-31-tree-design.md) | 已确认 | 采用私有 AVL 节点和不透明堆迭代器，统一有序定位、失效检测及迭代中修改语义 |
| 2026-07-31 | L3 | memory, lifecycle, public-contract, performance-critical | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 CTree、CTreeIterator、静态/动态示例和 Linux 发布门禁；dev 与 ASan/UBSan/LSan 各 104/104 通过 |
| 2026-08-01 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 CSequence 集成、示例、安装/聚合头、精确导出和 Linux 发布门禁 |
| 2026-08-01 | L3 | memory, lifecycle, public-contract, performance-critical | core | research | [4-research-node-tree.md](4-research-node-tree.md) | 已确认 | 完成 CNode 节点树边界、所有权、遍历和后续关联数据/Hook 拆分调研 |
| 2026-08-01 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | plan | [4-plan-node-tree.md](4-plan-node-tree.md) | 已完成 | 完成 CNode 的 TDD、实现、发布接线和 Linux 发布门禁 |
| 2026-08-01 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 CNode 节点树、示例、安装/聚合头和 Linux 发布门禁 |
| 2026-08-01 | L3 | memory, lifecycle, concurrency, public-contract, performance-critical | core | research | [5-research-associated-data.md](5-research-associated-data.md) | 已确认 | 确认位置 + CQuark 关联数据的锁、回调重入和显式生命周期边界 |
| 2026-08-01 | L3 | memory, lifecycle, concurrency, public-contract, performance-critical | core | plan | [5-plan-associated-data.md](5-plan-associated-data.md) | 已完成 | 细化并完成 CDataSet 的 TDD、实现、发布接线和 Linux 关键链路验证 |
| 2026-08-01 | L3 | memory, lifecycle, concurrency, public-contract, performance-critical, release | core | summary | [5-summary-associated-data.md](5-summary-associated-data.md) | 已完成 | 完成位置关联数据、回调生命周期、并发测试和发布接线；LSan/非 Linux 平台未验证 |
| 2026-08-01 | L3 | memory, lifecycle, concurrency, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 CDataSet 关联数据、示例、安装/聚合头、精确导出和 Linux 关键链路验证 |
| 2026-08-01 | L3 | memory, lifecycle, public-contract, performance-critical | core | research | [6-research-hook.md](6-research-hook.md) | 已确认 | 确认 CHook 的引用保护、may-recurse、检查停止和延迟销毁语义 |
| 2026-08-01 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | plan | [6-plan-hook.md](6-plan-hook.md) | 已完成 | 完成 CHook 回调链的 TDD、实现、发布接线和 Linux 关键链路验证 |
| 2026-08-01 | L3 | memory, lifecycle, public-contract, performance-critical, release | core | summary | [6-summary-hook.md](6-summary-hook.md) | 已完成 | 完成 CHook 回调链、引用保护、重入/延迟销毁和 Linux 发布门禁 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical | core | research | [7-research-algorithm.md](7-research-algorithm.md) | 已确认 | 确认连续数组排序与二分搜索的公共边界和溢出验证策略 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | plan | [7-plan-algorithm.md](7-plan-algorithm.md) | 已完成 | 完成 CAlgorithm 的 TDD、实现、发布接线和关键链路验证 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成连续数组排序、二分搜索、安装/聚合头和精确导出 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 CBase64 标准编解码、边界校验、安装/聚合头和精确导出 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 CSHA256 单次摘要、标准向量、安装/聚合头和精确导出 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 HMAC-SHA256、RFC 4231 向量、安装/聚合头和精确导出 |
| 2026-08-01 | L2 | memory, lifecycle, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 CRandom 可复现伪随机、无偏区间采样和发布接线 |
| 2026-08-01 | L2 | memory, lifecycle, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 CUuid UUID 解析、格式化、v4 生成和发布接线 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 UTF-8 校验、单码点解码和发布接线 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 扩展 M7 UTF-8 单码点编码和码点计数 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 扩展 M7 UTF-8 安全偏移迭代 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode 标量值和非字符边界判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode White_Space 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Cc 控制字符判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Cf 格式字符判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Private Use 属性判断 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Nd 十进制数字值查询（Unicode 17.0.0） |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 扩展 M7 UTF-8 反向安全迭代 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 扩展 M7 UTF-8 首个错误偏移报告 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 硬换行码点判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode 变体选择符判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Join_Control 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 修正 M7 Unicode 非字符码点上界判断 |
| 2026-08-01 | L2 | memory, public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Default_Ignorable_Code_Point 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Pattern_White_Space 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Bidi_Control 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Deprecated 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Logical_Order_Exception 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Prepended_Concatenation_Mark 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Hex_Digit 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Regional_Indicator 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Unified_Ideograph 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Radical 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Ideographic 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Dash 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode ASCII_Hex_Digit 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Hyphen 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Quotation_Mark 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Modifier_Combining_Mark 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Other_ID_Start 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Other_ID_Continue 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Other_Default_Ignorable_Code_Point 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode IDS_Binary_Operator 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode IDS_Trinary_Operator 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode IDS_Unary_Operator 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Other_Uppercase 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Other_Lowercase 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 完成 M7 Unicode Soft_Dotted 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode ID_Compat_Math_Start 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode ID_Compat_Math_Continue 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Extender 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Other_Grapheme_Extend 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Sentence_Terminal 属性判断 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode 17.0.0 General_Category 范围数据查询 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode 17.0.0 简单大小写映射 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Pattern_Syntax 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Terminal_Punctuation 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Other_Math 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Other_Alphabetic 属性判断 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Diacritic 属性判断 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Canonical_Combining_Class 查询 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode 规范/兼容分解 API |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode 规范组合 API |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode UTF-8 NFD/NFC/NFKD/NFKC 正规化 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Line_Break 属性查询 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode East_Asian_Width 属性查询 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Bidi_Class 属性查询 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode Scripts 属性查询 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | research | [8-research-unicode-grapheme.md](8-research-unicode-grapheme.md) | 已确认 | 以 Unicode 17.0.0 UCD 数据为基础，先实现 Grapheme_Cluster_Break 属性查询，不引入第三方运行时依赖 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | plan | [8-plan-unicode-grapheme.md](8-plan-unicode-grapheme.md) | 已完成 | 增加 Grapheme_Cluster_Break 公共查询、静态范围表、Hangul 算法分类和发布验证 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode 17.0.0 Grapheme_Cluster_Break 属性查询 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | summary | [8-summary-unicode-grapheme.md](8-summary-unicode-grapheme.md) | 已完成 | 完成 Grapheme_Cluster_Break 查询、Unicode 17.0.0 数据接线和全量 Linux 验证 |
| 2026-08-01 | L2 | public-contract, performance-critical, release | core | module | [modules/core.md](modules/core.md) | 已完成 | 增加 Unicode 17.0.0 Extended_Pictographic 属性查询，为 UAX #29 字素簇算法提供数据 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | research | [9-research-unicode-grapheme-iterator.md](9-research-unicode-grapheme-iterator.md) | 已确认 | 基于既有 GCB 与 Extended_Pictographic 数据实现无分配 Extended Grapheme Cluster 下一边界，GB9c 留待后续数据切片 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | plan | [9-plan-unicode-grapheme-iterator.md](9-plan-unicode-grapheme-iterator.md) | 已完成 | 完成 UAX #29 边界规则、公共 API、导出接线和发布验证 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 增加 UTF-8 Extended Grapheme Cluster 下一边界迭代 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | summary | [9-summary-unicode-grapheme-iterator.md](9-summary-unicode-grapheme-iterator.md) | 已完成 | 完成无分配字素簇边界迭代与全量 Linux 验证，GB9c 后续补齐 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | research | [10-research-unicode-incb.md](10-research-unicode-incb.md) | 已确认 | 接入 Unicode 17.0.0 Indic_Conjunct_Break 数据，补齐 UAX #29 GB9c |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | plan | [10-plan-unicode-incb.md](10-plan-unicode-incb.md) | 已完成 | 完成 InCB 查询、GB9c 状态机、导出接线和全量验证 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 完成 Unicode Indic_Conjunct_Break 查询与 GB9c 字素簇边界 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | summary | [10-summary-unicode-incb.md](10-summary-unicode-incb.md) | 已完成 | 完成 InCB 静态范围表、GB9c 回归测试、GraphemeBreakTest 规范扫描和全量 Linux 验证 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | research | [11-research-unicode-word-boundary.md](11-research-unicode-word-boundary.md) | 已确认 | 接入 Unicode 17.0.0 Word_Break 数据并实现 UAX #29 单词边界下一偏移 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | plan | [11-plan-unicode-word-boundary.md](11-plan-unicode-word-boundary.md) | 已完成 | 完成 Word_Break 查询、单词边界状态机、导出接线和全量验证 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 完成 Unicode Word_Break 查询与 UTF-8 单词边界迭代 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | summary | [11-summary-unicode-word-boundary.md](11-summary-unicode-word-boundary.md) | 已完成 | 完成 WordBreakTest 规范扫描、单词边界回归测试和全量 Linux 验证 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | research | [12-research-unicode-sentence-boundary.md](12-research-unicode-sentence-boundary.md) | 已确认 | 接入 Unicode 17.0.0 Sentence_Break 数据并实现 UAX #29 句子边界下一偏移 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | plan | [12-plan-unicode-sentence-boundary.md](12-plan-unicode-sentence-boundary.md) | 已完成 | 完成 Sentence_Break 查询、句子边界状态机、导出接线和全量验证 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 完成 Unicode Sentence_Break 查询与 UTF-8 句子边界迭代 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | summary | [12-summary-unicode-sentence-boundary.md](12-summary-unicode-sentence-boundary.md) | 已完成 | 完成 SentenceBreakTest 规范扫描、句子边界回归测试和全量 Linux 验证 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | research | [13-research-charset-conversion.md](13-research-charset-conversion.md) | 已确认 | 确定 ASCII、ISO-8859-1、UTF-8 的内置无 locale 转换边界和错误语义 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | plan | [13-plan-charset-conversion.md](13-plan-charset-conversion.md) | 已完成 | 完成基础字符集转换 API、构建接线、测试和文档计划 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 完成 ASCII、ISO-8859-1、ISO-8859-2、ISO-8859-5、ISO-8859-7、ISO-8859-9、ISO-8859-15、UTF-8、UTF-16LE/BE、UTF-32LE/BE、Windows-1252 和 Windows-1251 内置编码转换 |
| 2026-08-01 | L3 | public-contract, performance-critical, release | core | summary | [13-summary-charset-conversion.md](13-summary-charset-conversion.md) | 已完成 | 完成基础字符集转换边界测试、导出检查和全量 Linux 验证 |
| 2026-08-01 | L4 | third-party, public-contract, security, performance-critical, release | core | research | [14-research-m8-regex-uri.md](14-research-m8-regex-uri.md) | 已确认 | 明确 M8 分层边界；用户授权 PCRE2 10.47 源码私有内置，不使用系统依赖 |
| 2026-08-01 | L4 | public-contract, security, performance-critical, release | core | plan | [14-plan-m8-regex-uri.md](14-plan-m8-regex-uri.md) | 已完成 | 完成 glob、私有 PCRE2 UTF-8 正则、URI 通用解析/转义、ASCII 主机名和 IDNA/UTS #46 接口 |
| 2026-08-01 | L4 | public-contract, security, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 完成 M8 无分配 glob、RFC 3986 通用 URI/percent 编解码、ASCII hostname、PCRE2 和 IDNA/UTS #46 接口 |
| 2026-08-01 | L4 | public-contract, security, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 完成 M8 无分配 glob、RFC 3986 通用 URI/percent 编解码、ASCII hostname、PCRE2 和 IDNA/UTS #46 接口 |
| 2026-08-01 | L4 | public-contract, security, performance-critical, release | core | task | [modules/core.md](modules/core.md) | 已完成 | 完成 M8 无分配 glob、RFC 3986 通用 URI/percent 编解码、ASCII hostname、PCRE2 和 IDNA/UTS #46 接口 |
| 2026-08-01 | L4 | public-contract, security, performance-critical, release | core | summary | [14-summary-m8-regex-uri.md](14-summary-m8-regex-uri.md) | 已完成 | M8 glob、URI、ASCII hostname、PCRE2 与 IDNA/UTS #46 接口已实现并完成 Linux 发布验证 |
| 2026-08-01 | L4 | public-contract, security, performance-critical, release | core | research | [15-research-idna.md](15-research-idna.md) | 已确认 | IDN 不采用仅 Punycode 或系统 ICU/libidn；推荐固定 Unicode 17.0.0 数据，先实现严格 IDNA2008 ToASCII/ToUnicode，UTS #46 非过渡映射后置 |
| 2026-08-01 | L4 | public-contract, security, performance-critical, release | core | plan | [15-plan-idna.md](15-plan-idna.md) | 已完成 | 固定严格 IDNA2008 与 Unicode 17.0.0 UTS #46 数据快照；严格双向转换和非过渡 UTS #46 双向接口已接入，6391 条 ToASCII 向量全部通过 |
| 2026-08-01 | L4 | public-contract, security, performance-critical, release | core | summary | [15-summary-idna.md](15-summary-idna.md) | 已完成 | 严格 IDNA2008 双向转换和非过渡 UTS #46 双向接口已接入；ToASCII 6391 条向量全部通过 |
| 2026-08-01 | L4 | security, public-contract, performance-critical | core | fix | [modules/core.md](modules/core.md) | 已完成 | 修正 glob 字符类预校验的未初始化匹配状态，并通过静态/共享及 ASan/UBSan 定向验证 |
| 2026-08-02 | L3 | public-contract, memory, performance-critical, release | core | research | [16-research-m9-scanner.md](16-research-m9-scanner.md) | 已确认 | 将 M9 拆分为独立文本/配置切片，推荐先实现无系统依赖的 UTF-8 CScanner |
| 2026-08-02 | L3 | public-contract, memory, performance-critical, release | core | plan | [16-plan-m9-scanner.md](16-plan-m9-scanner.md) | 已完成 | 固化并完成 CScanner 首切片的 token、位置、错误和发布验证契约 |
| 2026-08-02 | L3 | public-contract, memory, performance-critical, release | core | summary | [16-summary-m9-scanner.md](16-summary-m9-scanner.md) | 已完成 | 完成无系统依赖的 UTF-8 CScanner 首切片；Linux 全量 CTest 168/168、Sanitizer 定向 1/1 通过 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [17-research-m9-shell.md](17-research-m9-shell.md) | 已确认 | 明确 Shell 仅做纯文本 quote/unquote/argv 分词，不执行系统 Shell 或展开表达式 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [17-plan-m9-shell.md](17-plan-m9-shell.md) | 已完成 | 完成 Shell 参数处理 API、错误语义、构建接线和发布验证计划 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [17-summary-m9-shell.md](17-summary-m9-shell.md) | 已完成 | 完成纯文本 Shell quote/unquote/argv 分词；全量 CTest 171/171、Sanitizer 定向 1/1 通过 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [18-research-m9-markup.md](18-research-m9-markup.md) | 已确认 | 明确 XML-like 回调解析与安全转义边界，不引入系统 XML/网络依赖 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [18-plan-m9-markup.md](18-plan-m9-markup.md) | 已完成 | 完成 Markup 元素、属性、嵌套、注释、CDATA、处理指令和转义计划 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [18-summary-m9-markup.md](18-summary-m9-markup.md) | 已完成 | 完成无系统依赖的 Markup 回调解析与文本转义；全量 CTest 173/173、Sanitizer 定向 1/1 通过 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [19-research-m9-key-file.md](19-research-m9-key-file.md) | 已确认 | 明确 Key File 仅做 UTF-8 内存文本解析，不引入系统文件/配置依赖 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [19-plan-m9-key-file.md](19-plan-m9-key-file.md) | 已完成 | 固化组、键值、错误原子性、序列化和发布验证契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [19-summary-m9-key-file.md](19-summary-m9-key-file.md) | 已完成 | 完成无系统依赖的 Key File 内存解析、查询、修改和序列化 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [20-research-m9-bookmark.md](20-research-m9-bookmark.md) | 已确认 | 明确 Bookmark 仅做无系统依赖的内存 XBEL 子集 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [20-plan-m9-bookmark.md](20-plan-m9-bookmark.md) | 已完成 | 固化 URI、标题、描述、实体、失败原子性和发布验证契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [20-summary-m9-bookmark.md](20-summary-m9-bookmark.md) | 已完成 | 完成无系统依赖的 Bookmark 内存 XBEL 子集 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [21-research-m9-option.md](21-research-m9-option.md) | 已确认 | 明确 Option 仅做无系统依赖的静态命令行选项解析 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [21-plan-m9-option.md](21-plan-m9-option.md) | 已完成 | 固化长短选项、类型、剩余参数、错误和所有权契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [21-summary-m9-option.md](21-summary-m9-option.md) | 已完成 | 完成无系统依赖的 Option 命令行解析 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [22-research-m10-mo.md](22-research-m10-mo.md) | 已确认 | 明确 GNU MO 仅做内存目录加载与查询，不引入 gettext/locale 依赖 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [22-plan-m10-mo.md](22-plan-m10-mo.md) | 已完成 | 固化 MO 字节序、表校验、单复数查询和所有权契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [22-summary-m10-mo.md](22-summary-m10-mo.md) | 已完成 | 完成无系统依赖的 GNU MO 内存目录解析 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [23-research-m10-plural.md](23-research-m10-plural.md) | 已确认 | 明确显式 locale 复数规则，不读取系统 locale |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [23-plan-m10-plural.md](23-plan-m10-plural.md) | 已完成 | 固化语言规则、形式索引、回退和无分配契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [23-summary-m10-plural.md](23-summary-m10-plural.md) | 已完成 | 完成无系统依赖的显式 locale 复数规则 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [24-research-m10-log.md](24-research-m10-log.md) | 已确认 | 明确结构化日志采用无全局状态的同步回调，不引入系统日志后端 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [24-plan-m10-log.md](24-plan-m10-log.md) | 已完成 | 固化日志级别、字段校验、回调生命周期和发布验证契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [24-summary-m10-log.md](24-summary-m10-log.md) | 已完成 | 完成无系统依赖的结构化日志同步回调入口 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [25-research-m10-assert.md](25-research-m10-assert.md) | 已确认 | 明确断言采用可注入、非终止报告，不修改全局状态 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [25-plan-m10-assert.md](25-plan-m10-assert.md) | 已完成 | 固化断言条件、报告回调、返回值和无 abort 契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [25-summary-m10-assert.md](25-summary-m10-assert.md) | 已完成 | 完成无系统依赖的非终止断言检查 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [26-research-m11-variant.md](26-research-m11-variant.md) | 已确认 | 明确 Variant 首先实现基础标量、所有权和引用计数 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [26-plan-m11-variant.md](26-plan-m11-variant.md) | 已完成 | 固化标量类型、UTF-8、严格取值和生命周期契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [26-summary-m11-variant.md](26-summary-m11-variant.md) | 已完成 | 完成无系统依赖的 Variant 基础值首切片 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [27-research-m11-tuple.md](27-research-m11-tuple.md) | 已确认 | 明确 Tuple 子值所有权、引用生命周期和失败回滚边界 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [27-plan-m11-tuple.md](27-plan-m11-tuple.md) | 已完成 | 固化 Tuple 构造、子值访问、越界和释放契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [27-summary-m11-tuple.md](27-summary-m11-tuple.md) | 已完成 | 完成无系统依赖的 Variant Tuple 复合值 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [28-research-m11-array.md](28-research-m11-array.md) | 已确认 | 明确 Array 同质类型、子值所有权和空数组边界 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [28-plan-m11-array.md](28-plan-m11-array.md) | 已完成 | 固化 Array 构造校验、引用回滚和索引访问契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [28-summary-m11-array.md](28-summary-m11-array.md) | 已完成 | 完成无系统依赖的 Variant 同质 Array |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [29-research-m11-builder.md](29-research-m11-builder.md) | 已确认 | 明确 Builder 收集引用、同质校验、end 生命周期和复用边界 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [29-plan-m11-builder.md](29-plan-m11-builder.md) | 已完成 | 固化 Tuple/Array Builder、失败保留和释放契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [29-summary-m11-builder.md](29-summary-m11-builder.md) | 已完成 | 完成无系统依赖的 Variant Builder 首切片 |
| 2026-08-02 | L3 | public-contract, memory, lifecycle | core | research | [30-research-m11-variant-iterator.md](30-research-m11-variant-iterator.md) | 已确认 | 明确 Iterator 持有父值引用、子值返回新引用和顺序访问契约 |
| 2026-08-02 | L3 | public-contract, memory, lifecycle | core | plan | [30-plan-m11-variant-iterator.md](30-plan-m11-variant-iterator.md) | 已完成 | 固化 Tuple/Array Iterator 的生命周期、结束状态和无修改边界 |
| 2026-08-02 | L3 | public-contract, memory, lifecycle | core | summary | [30-summary-m11-variant-iterator.md](30-summary-m11-variant-iterator.md) | 已完成 | 完成无系统依赖的 Variant Tuple/Array Iterator 首切片；Variant 定向 ASan/UBSan 11/11 通过 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [31-research-m11-variant-serialization.md](31-research-m11-variant-serialization.md) | 已确认 | 固化无依赖 canonical 文本/二进制格式、深度限制和错误偏移契约 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [31-plan-m11-variant-serialization.md](31-plan-m11-variant-serialization.md) | 已完成 | 固化六种 Variant 类型的文本/二进制编码、失败回滚和发布接线 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [31-summary-m11-variant-serialization.md](31-summary-m11-variant-serialization.md) | 已完成 | 完成无系统依赖的 Variant canonical 文本/二进制编解码；全量 CTest 207/207、定向 ASan/UBSan 14/14 通过 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | research | [32-research-m11-variant-validation.md](32-research-m11-variant-validation.md) | 已确认 | 明确规范向量、确定性随机 round-trip、非法输入语料和深度边界验证 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | plan | [32-plan-m11-variant-validation.md](32-plan-m11-variant-validation.md) | 已完成 | 固化无 ABI 变化的 Variant 序列化增强验证范围 |
| 2026-08-02 | L3 | public-contract, memory, security, release | core | summary | [32-summary-m11-variant-validation.md](32-summary-m11-variant-validation.md) | 已完成 | 完成 Variant 规范向量、确定性随机 round-trip、非法输入和深度边界回归；全量 CTest 209/209、定向 ASan/UBSan 16/16 通过 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | research | [33-research-m12-spin-lock.md](33-research-m12-spin-lock.md) | 已确认 | 固化无运行时 pthread 依赖的 CSpinLock 原子状态和竞争语义 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | plan | [33-plan-m12-spin-lock.md](33-plan-m12-spin-lock.md) | 已完成 | 固化 CSpinLock API、平台原子复用、竞争测试和发布门禁 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | summary | [33-summary-m12-spin-lock.md](33-summary-m12-spin-lock.md) | 已完成 | 完成无 pthread 运行时依赖的 CSpinLock；全量 CTest 212/212、TSan 4/4、定向 ASan/UBSan 19/19 通过 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | research | [34-research-m12-once.md](34-research-m12-once.md) | 已确认 | 固化 COnce 0/1/2 原子状态机、单次回调和并发等待契约 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | plan | [34-plan-m12-once.md](34-plan-m12-once.md) | 已完成 | 固化 COnce API、平台原子复用、竞争测试和发布门禁 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | summary | [34-summary-m12-once.md](34-summary-m12-once.md) | 已完成 | 完成无 pthread 运行时依赖的 COnce；全量 CTest 215/215、TSan 7/7、定向 ASan/UBSan 22/22 通过 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, system, release | core | research | [35-research-m12-async-queue.md](35-research-m12-async-queue.md) | 已确认 | 固化 CQueue + 平台 mutex/condition 的线程安全异步队列边界 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | plan | [35-plan-m12-async-queue.md](35-plan-m12-async-queue.md) | 已完成 | 固化 CAsyncQueue API、短临界区和并发生产者验证范围 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, system, release | core | summary | [35-summary-m12-async-queue.md](35-summary-m12-async-queue.md) | 已完成 | 完成条件等待版 CAsyncQueue；全量 CTest 227/227、线程相关 TSan 23/23、定向 ASan/UBSan 38/38 通过 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | research | [36-research-m12-tls.md](36-research-m12-tls.md) | 已确认 | 固化 CTls 固定键槽、编译器 TLS 和无析构回调边界 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | plan | [36-plan-m12-tls.md](36-plan-m12-tls.md) | 已完成 | 固化 CTls API、原子键分配、线程隔离测试和发布门禁 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | summary | [36-summary-m12-tls.md](36-summary-m12-tls.md) | 已完成 | 完成无 pthread 运行时依赖的 CTls 固定键槽首切片；全量 CTest 221/221、TSan 13/13、定向 ASan/UBSan 28/28 通过 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | research | [37-research-m12-thread-id.md](37-research-m12-thread-id.md) | 已确认 | 固化 CThreadId 编译器 TLS 身份、比较语义和线程生命周期边界 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | plan | [37-plan-m12-thread-id.md](37-plan-m12-thread-id.md) | 已完成 | 固化 CThreadId API、无系统线程库实现和线程隔离测试范围 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, release | core | summary | [37-summary-m12-thread-id.md](37-summary-m12-thread-id.md) | 已完成 | 完成无系统线程库依赖的 CThreadId 身份首切片；全量 CTest 224/224、线程相关 TSan 20/20、定向 ASan/UBSan 35/35 通过 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, system, release | core | research | [38-research-m12-thread-lifecycle.md](38-research-m12-thread-lifecycle.md) | 已确认 | 固化 POSIX/Windows CThread create/join/free 生命周期和 Threads 依赖传递 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, system, release | core | plan | [38-plan-m12-thread-lifecycle.md](38-plan-m12-thread-lifecycle.md) | 已完成 | 固化 CThread API、join/free 状态、平台实现和安装消费者验证范围 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, system, release | core | summary | [38-summary-m12-thread-lifecycle.md](38-summary-m12-thread-lifecycle.md) | 已完成 | 完成 POSIX/Windows CThread create/join/free；全量 CTest 224/224、线程相关 TSan 20/20、定向 ASan/UBSan 35/35 通过 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, system, release | core | research | [39-research-m12-thread-pool.md](39-research-m12-thread-pool.md) | 已确认 | 固化 CThreadPool 固定 worker、close drain、join/free 和任务回调边界 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, system, release | core | plan | [39-plan-m12-thread-pool.md](39-plan-m12-thread-pool.md) | 已完成 | 固化 CThreadPool API、队列复用、生命周期测试和发布门禁 |
| 2026-08-02 | L3 | public-contract, memory, concurrency, system, release | core | summary | [39-summary-m12-thread-pool.md](39-summary-m12-thread-pool.md) | 已完成 | 完成固定 worker、条件队列 drain、close/join/free；全量 CTest 227/227、线程相关 TSan 23/23、定向 ASan/UBSan 38/38 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [40-research-m13-time.md](40-research-m13-time.md) | 已确认 | 固化单调微秒时钟和 Unix 实时微秒时钟的跨平台边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [40-plan-m13-time.md](40-plan-m13-time.md) | 已完成 | 固化时间 API、POSIX/Windows 实现、错误语义和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [40-summary-m13-time.md](40-summary-m13-time.md) | 已完成 | 完成跨平台单调/实时微秒时钟；全量 CTest 230/230，时间、导出和安装消费者 TSan 5/5、ASan/UBSan 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [41-research-m13-environment.md](41-research-m13-environment.md) | 已确认 | 固化环境变量独立副本、覆盖和删除语义 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [41-plan-m13-environment.md](41-plan-m13-environment.md) | 已完成 | 固化环境变量 API、POSIX/Windows 实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [41-summary-m13-environment.md](41-summary-m13-environment.md) | 已完成 | 完成跨平台环境变量读写；全量 CTest 233/233，环境、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [42-research-m13-path.md](42-research-m13-path.md) | 已确认 | 固化跨平台绝对路径判断、片段拼接和长度溢出边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [42-plan-m13-path.md](42-plan-m13-path.md) | 已完成 | 固化路径 API、平台分隔符、checked arithmetic 和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [42-summary-m13-path.md](42-summary-m13-path.md) | 已完成 | 完成跨平台路径基础操作；全量 CTest 236/236，路径、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [43-research-m13-file.md](43-research-m13-file.md) | 已确认 | 固化二进制完整读取、空文件和失败清理边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [43-plan-m13-file.md](43-plan-m13-file.md) | 已完成 | 固化文件读取 API、资源清理和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [43-summary-m13-file.md](43-summary-m13-file.md) | 已完成 | 完成跨平台二进制文件完整读取；全量 CTest 239/239，文件、导出和安装消费者 TSan/ASan/UBSan 各 11/11 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [44-research-m13-directory.md](44-research-m13-directory.md) | 已确认 | 固化目录直接子项枚举、过滤、排序和失败清理边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [44-plan-m13-directory.md](44-plan-m13-directory.md) | 已完成 | 固化目录 API、POSIX/Windows 实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [44-summary-m13-directory.md](44-summary-m13-directory.md) | 已完成 | 完成跨平台目录读取；全量 CTest 242/242，目录、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [45-research-m13-file-mapping.md](45-research-m13-file-mapping.md) | 已确认 | 固化只读文件映射、空文件、长度和显式释放边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [45-plan-m13-file-mapping.md](45-plan-m13-file-mapping.md) | 已完成 | 固化文件映射 API、POSIX/Windows 实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [45-summary-m13-file-mapping.md](45-summary-m13-file-mapping.md) | 已完成 | 完成跨平台只读文件映射；全量 CTest 245/245，映射、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [46-research-m13-channel.md](46-research-m13-channel.md) | 已确认 | 固化同步文件 Channel 模式、传输量和关闭边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [46-plan-m13-channel.md](46-plan-m13-channel.md) | 已完成 | 固化 Channel API、二进制流实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [46-summary-m13-channel.md](46-summary-m13-channel.md) | 已完成 | 完成同步文件 Channel；全量 CTest 248/248，Channel、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [47-research-m13-timezone.md](47-research-m13-timezone.md) | 已确认 | 固化当前本地 UTC 偏移、夏令时和平台时区数据库边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [47-plan-m13-timezone.md](47-plan-m13-timezone.md) | 已完成 | 固化时区偏移 API、平台实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [47-summary-m13-timezone.md](47-summary-m13-timezone.md) | 已完成 | 完成当前本地时区偏移查询；全量 CTest 251/251，时区、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [48-research-m13-directory-mutation.md](48-research-m13-directory-mutation.md) | 已确认 | 固化单层目录创建、空目录删除和非递归边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [48-plan-m13-directory-mutation.md](48-plan-m13-directory-mutation.md) | 已完成 | 固化目录修改 API、平台实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [48-summary-m13-directory-mutation.md](48-summary-m13-directory-mutation.md) | 已完成 | 完成单层目录创建与空目录删除；全量 CTest 251/251，目录、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, release | core | research | [49-research-m13-file-size.md](49-research-m13-file-size.md) | 已确认 | 固化普通文件大小、非普通文件和溢出边界 |
| 2026-08-02 | L3 | public-contract, system, release | core | plan | [49-plan-m13-file-size.md](49-plan-m13-file-size.md) | 已完成 | 固化文件大小 API、平台实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, system, release | core | summary | [49-summary-m13-file-size.md](49-summary-m13-file-size.md) | 已完成 | 完成普通文件大小查询；全量 CTest 251/251，文件、映射、导出和安装消费者 TSan/ASan/UBSan 各 14/14 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | research | [50-research-m14-process.md](50-research-m14-process.md) | 已确认 | 固化进程启动、argv、等待、退出码和释放边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | plan | [50-plan-m14-process.md](50-plan-m14-process.md) | 已完成 | 固化 CProcess API、POSIX/Windows 实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | summary | [50-summary-m14-process.md](50-summary-m14-process.md) | 已完成 | 完成跨平台进程启动与等待；全量 CTest 254/254，进程、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | research | [51-research-m14-process-terminate.md](51-research-m14-process-terminate.md) | 已确认 | 固化进程终止请求、wait/free 生命周期和平台信号边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | plan | [51-plan-m14-process-terminate.md](51-plan-m14-process-terminate.md) | 已完成 | 固化进程终止 API、POSIX/Windows 实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | summary | [51-summary-m14-process-terminate.md](51-summary-m14-process-terminate.md) | 已完成 | 完成跨平台进程终止请求；全量 CTest 254/254，进程、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | research | [52-research-m14-process-timeout.md](52-research-m14-process-timeout.md) | 已确认 | 固化进程有限等待、ETIMEDOUT 和后续生命周期边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | plan | [52-plan-m14-process-timeout.md](52-plan-m14-process-timeout.md) | 已完成 | 固化超时等待 API、平台实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | summary | [52-summary-m14-process-timeout.md](52-summary-m14-process-timeout.md) | 已完成 | 完成进程超时等待；全量 CTest 254/254，进程、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | research | [53-research-m14-process-environment.md](53-research-m14-process-environment.md) | 已确认 | 固化进程环境数组、环境继承和平台环境块边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | plan | [53-plan-m14-process-environment.md](53-plan-m14-process-environment.md) | 已完成 | 固化按环境数组启动 API、POSIX/Windows 实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, release | core | summary | [53-summary-m14-process-environment.md](53-summary-m14-process-environment.md) | 已完成 | 完成进程环境传递首切片；全量 CTest 254/254，进程、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [54-research-m14-process-pipes.md](54-research-m14-process-pipes.md) | 已确认 | 固化 stdin/stdout 同步管道、端点关闭和进程生命周期边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [54-plan-m14-process-pipes.md](54-plan-m14-process-pipes.md) | 已完成 | 固化管道启动 API、POSIX/Windows 实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [54-summary-m14-process-pipes.md](54-summary-m14-process-pipes.md) | 已完成 | 完成进程 stdin/stdout 同步管道首切片；全量 CTest 254/254，进程、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [55-research-m14-process-stderr.md](55-research-m14-process-stderr.md) | 已确认 | 固化进程 stderr 管道、输出隔离和端点生命周期边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [55-plan-m14-process-stderr.md](55-plan-m14-process-stderr.md) | 已完成 | 固化 stderr 读取/关闭 API、平台实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [55-summary-m14-process-stderr.md](55-summary-m14-process-stderr.md) | 已完成 | 完成进程 stderr 同步管道首切片；全量 CTest 254/254，进程、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | research | [56-research-m15-context.md](56-research-m15-context.md) | 已确认 | 固化线程安全任务 Context、投递、单次迭代和未执行任务释放边界 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | plan | [56-plan-m15-context.md](56-plan-m15-context.md) | 已完成 | 固化 Context API、异步队列接线和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | summary | [56-summary-m15-context.md](56-summary-m15-context.md) | 已完成 | 完成线程安全任务 Context 首切片；全量 CTest 257/257，Context、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | research | [57-research-m15-main-loop.md](57-research-m15-main-loop.md) | 已确认 | 固化绑定 Context 的阻塞主循环、跨线程退出和唤醒边界 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | plan | [57-plan-m15-main-loop.md](57-plan-m15-main-loop.md) | 已完成 | 固化 MainLoop API、Context 唤醒实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | summary | [57-summary-m15-main-loop.md](57-summary-m15-main-loop.md) | 已完成 | 完成跨线程可退出 MainLoop 首切片；全量 CTest 260/260，Context/Loop、导出和安装消费者 TSan/ASan/UBSan 各 8/8 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | research | [58-research-m15-source.md](58-research-m15-source.md) | 已确认 | 固化可重复 Idle Source、Context 调度、取消和引用生命周期边界 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | plan | [58-plan-m15-source.md](58-plan-m15-source.md) | 已完成 | 固化 Source API、重复调度/取消实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | summary | [58-summary-m15-source.md](58-summary-m15-source.md) | 已完成 | 完成可重复 Idle Source 首切片；全量 CTest 263/263，Context/Loop/Source、导出和安装消费者 TSan/ASan/UBSan 各 11/11 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | research | [59-research-m15-timer.md](59-research-m15-timer.md) | 已确认 | 固化一次性 Timer Source、平台线程等待、超时投递和取消边界 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | plan | [59-plan-m15-timer.md](59-plan-m15-timer.md) | 已完成 | 固化 Timer Source API、线程生命周期和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | summary | [59-summary-m15-timer.md](59-summary-m15-timer.md) | 已完成 | 完成一次性 Timer Source 首切片；全量 CTest 263/263，Context/Loop/Source、导出和安装消费者 TSan/ASan/UBSan 各 11/11 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [60-research-m15-io-source.md](60-research-m15-io-source.md) | 已确认 | 固化一次性可读 I/O Source、平台等待、句柄所有权和取消边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [60-plan-m15-io-source.md](60-plan-m15-io-source.md) | 已完成 | 固化可读 I/O Source API、POSIX/Windows 等待和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [60-summary-m15-io-source.md](60-summary-m15-io-source.md) | 已完成 | 完成一次性可读 I/O Source 首切片；全量 CTest 263/263，Context/Loop/Source、导出和安装消费者 TSan/ASan/UBSan 各 11/11 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [61-research-m15-writable-source.md](61-research-m15-writable-source.md) | 已确认 | 固化一次性可写 I/O Source、平台等待、句柄所有权和取消边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [61-plan-m15-writable-source.md](61-plan-m15-writable-source.md) | 已完成 | 固化可写 I/O Source API、POSIX/Windows 等待和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [61-summary-m15-writable-source.md](61-summary-m15-writable-source.md) | 已完成 | 完成一次性可写 I/O Source 首切片；全量 CTest 263/263，Context/Loop/Source、导出和安装消费者 TSan/ASan/UBSan 各 11/11 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [62-research-m15-child-source.md](62-research-m15-child-source.md) | 已确认 | 固化子进程结束 Source、有限等待、退出码传递和进程非拥有边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [62-plan-m15-child-source.md](62-plan-m15-child-source.md) | 已完成 | 固化 Child Source API、进程等待实现和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [62-summary-m15-child-source.md](62-summary-m15-child-source.md) | 已完成 | 完成子进程结束 Source 首切片；全量 CTest 263/263，Context/Loop/Source、导出和安装消费者 TSan/ASan/UBSan 各 11/11 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | research | [63-research-m15-periodic-timer.md](63-research-m15-periodic-timer.md) | 已确认 | 固化周期 Timer Source 的 Context 投递、单 Source 回调不重入、取消和引用生命周期边界 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | plan | [63-plan-m15-periodic-timer.md](63-plan-m15-periodic-timer.md) | 已完成 | 固化周期 Timer API、平台线程等待、回调返回值停止和发布门禁 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | summary | [63-summary-m15-periodic-timer.md](63-summary-m15-periodic-timer.md) | 已完成 | 完成周期 Timer Source 首切片；全量 CTest 263/263，Context/Loop/Source、导出和安装消费者 TSan/ASan/UBSan 各 11/11 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [64-research-m15-signal-source.md](64-research-m15-signal-source.md) | 已确认 | 固化 Signal Source 的异步处理器、Context 投递、单 Source 占用和旧处理器恢复边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [64-plan-m15-signal-source.md](64-plan-m15-signal-source.md) | 已完成 | 拆解跨平台信号接线、后台等待、取消恢复和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [64-summary-m15-signal-source.md](64-summary-m15-signal-source.md) | 已完成 | 完成 Signal Source 首切片；全量 CTest 263/263，Context/Loop/Source、导出和安装消费者 TSan/ASan/UBSan 各 11/11 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | research | [65-research-m15-context-priority.md](65-research-m15-context-priority.md) | 已确认 | 固化 Context 优先级、同优先级 FIFO、回调锁外执行和关闭边界 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | plan | [65-plan-m15-context-priority.md](65-plan-m15-context-priority.md) | 已完成 | 拆解优先级队列、默认兼容 API、关闭语义和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, lifecycle, release | core | summary | [65-summary-m15-context-priority.md](65-summary-m15-context-priority.md) | 已完成 | 完成 Context 优先级任务投递首切片；全量 CTest 263/263，Context、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | research | [66-research-m13-file-write.md](66-research-m13-file-write.md) | 已确认 | 固化二进制完整写入、空数据、调用方所有权和失败关闭边界 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | plan | [66-plan-m13-file-write.md](66-plan-m13-file-write.md) | 已完成 | 拆解文件写入 API、失败语义、发布接线和全量验证 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | summary | [66-summary-m13-file-write.md](66-summary-m13-file-write.md) | 已完成 | 完成二进制文件写入首切片；全量 CTest 263/263，文件、导出和安装消费者 TSan/ASan/UBSan 各 8/8 通过 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | research | [67-research-m13-directory-parents.md](67-research-m13-directory-parents.md) | 已确认 | 固化递归创建父目录、已有目录复用和普通文件冲突边界 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | plan | [67-plan-m13-directory-parents.md](67-plan-m13-directory-parents.md) | 已完成 | 拆解跨平台路径扫描、单层复用和目录失败验证 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | summary | [67-summary-m13-directory-parents.md](67-summary-m13-directory-parents.md) | 已完成 | 完成递归目录创建首切片；全量 CTest 263/263，目录、导出和安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | research | [68-research-m13-atomic-file-write.md](68-research-m13-atomic-file-write.md) | 已确认 | 固化同目录临时文件、完整写入后原子替换和失败清理边界 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | plan | [68-plan-m13-atomic-file-write.md](68-plan-m13-atomic-file-write.md) | 已完成 | 拆解 POSIX/Windows 原子文件替换、失败清理和发布验证 |
| 2026-08-02 | L3 | public-contract, system, lifecycle, release | core | summary | [68-summary-m13-atomic-file-write.md](68-summary-m13-atomic-file-write.md) | 已完成 | 完成原子文件替换写入首切片；全量 CTest 263/263，文件、导出和安装消费者 TSan/ASan/UBSan 各 8/8 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [69-research-m12-thread-join-timeout.md](69-research-m12-thread-join-timeout.md) | 已确认 | 固化线程超时 join、完成通知、超时不取消和后续回收边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [69-plan-m12-thread-join-timeout.md](69-plan-m12-thread-join-timeout.md) | 已完成 | 拆解 POSIX/Windows condition 超时等待、线程完成状态和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [69-summary-m12-thread-join-timeout.md](69-summary-m12-thread-join-timeout.md) | 已完成 | 完成 CThread 超时 join 首切片；全量 CTest 263/263，线程关键链路 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [70-research-m12-async-queue-timeout.md](70-research-m12-async-queue-timeout.md) | 已确认 | 固化异步队列超时弹出、关闭优先级、零超时和输出保持边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [70-plan-m12-async-queue-timeout.md](70-plan-m12-async-queue-timeout.md) | 已完成 | 拆解 condition 超时弹出、关闭语义、导出接线和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [71-research-m15-context-timeout.md](71-research-m15-context-timeout.md) | 已确认 | 固化 Context 超时迭代、零超时、关闭状态和回调锁外执行边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [71-plan-m15-context-timeout.md](71-plan-m15-context-timeout.md) | 已完成 | 拆解 Context condition 超时等待、任务执行和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [72-research-m15-main-loop-timeout.md](72-research-m15-main-loop-timeout.md) | 已确认 | 固化 MainLoop 总超时、单调截止时间、quit 返回和 Loop 保留边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [72-plan-m15-main-loop-timeout.md](72-plan-m15-main-loop-timeout.md) | 已完成 | 拆解 MainLoop 有界运行、总预算和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [73-research-m12-thread-pool-cancel.md](73-research-m12-thread-pool-cancel.md) | 已确认 | 固化线程池待处理任务取消回调、数量输出和执行中任务不打断边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [73-plan-m12-thread-pool-cancel.md](73-plan-m12-thread-pool-cancel.md) | 已完成 | 拆解线程池队列 drain、取消回调、生命周期和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [74-research-m12-thread-pool-pending.md](74-research-m12-thread-pool-pending.md) | 已确认 | 固化线程池待处理数量快照、执行中任务排除和并发变化边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [74-plan-m12-thread-pool-pending.md](74-plan-m12-thread-pool-pending.md) | 已完成 | 拆解线程池待处理数量、取消联动和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [75-research-m12-thread-pool-join-timeout.md](75-research-m12-thread-pool-join-timeout.md) | 已确认 | 固化线程池总超时 join、逐 worker 状态、部分成功续接和不强制终止边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [75-plan-m12-thread-pool-join-timeout.md](75-plan-m12-thread-pool-join-timeout.md) | 已完成 | 拆解线程池超时 join、部分回收、任务 drain 和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | research | [76-research-m14-process-pipe-read-timeout.md](76-research-m14-process-pipe-read-timeout.md) | 已确认 | 固化进程 stdout/stderr 超时读取、EOF、超时不消费和管道所有权边界 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | plan | [76-plan-m14-process-pipe-read-timeout.md](76-plan-m14-process-pipe-read-timeout.md) | 已完成 | 拆解 POSIX/Windows 管道可读等待、超时读取和发布验证 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [76-summary-m14-process-pipe-read-timeout.md](76-summary-m14-process-pipe-read-timeout.md) | 已完成 | 完成 stdout/stderr 管道超时读取首切片；全量 CTest 263/263，进程/导出/安装消费者 TSan/ASan/UBSan 各 5/5 通过 |
| 2026-08-02 | L3 | memory, security, public-contract, release | core | research | [77-research-m11-variant-fuzz-harness.md](77-research-m11-variant-fuzz-harness.md) | 已确认 | 固化 Variant 独立 fuzz harness、规范向量、非法输入不崩溃和无运行时依赖边界 |
| 2026-08-02 | L3 | memory, security, public-contract, release | core | plan | [77-plan-m11-variant-fuzz-harness.md](77-plan-m11-variant-fuzz-harness.md) | 已完成 | 增加 Variant 文本/二进制 canonical 向量、确定性变异 harness 和发布门禁验证 |
| 2026-08-02 | L3 | memory, security, public-contract, release | core | summary | [77-summary-m11-variant-fuzz-harness.md](77-summary-m11-variant-fuzz-harness.md) | 已完成 | 完成独立静态/共享 fuzz harness；全量 CTest 265/265，ASan/UBSan/TSan、Valgrind、静态分析和格式检查通过 |
| 2026-08-02 | L3 | concurrency, lifecycle, public-contract, release | core | research | [78-research-m15-source-priority.md](78-research-m15-source-priority.md) | 已确认 | 固化 Source 后续投递优先级、已入队任务不重排和复用 Context 优先级契约 |
| 2026-08-02 | L3 | concurrency, lifecycle, public-contract, release | core | plan | [78-plan-m15-source-priority.md](78-plan-m15-source-priority.md) | 已完成 | 增加 Source priority setter、原子优先级存储、导出接线和关键链路验证 |
| 2026-08-02 | L3 | concurrency, lifecycle, public-contract, release | core | summary | [78-summary-m15-source-priority.md](78-summary-m15-source-priority.md) | 已完成 | 完成 Source 调度优先级首个高级切片；全量 CTest 265/265，关键 sanitizer、Valgrind 和静态分析通过 |
| 2026-08-02 | L3 | concurrency, lifecycle, memory, public-contract, release | core | research | [79-research-m12-thread-pool-priority.md](79-research-m12-thread-pool-priority.md) | 已确认 | 固化线程池优先级、同优先级 FIFO、执行中任务不打断和公共 CAsyncQueue ABI 不变边界 |
| 2026-08-02 | L3 | concurrency, lifecycle, memory, public-contract, release | core | plan | [79-plan-m12-thread-pool-priority.md](79-plan-m12-thread-pool-priority.md) | 已完成 | 增加线程池私有优先队列、priority push、取消顺序和发布门禁验证 |
| 2026-08-02 | L3 | concurrency, lifecycle, memory, public-contract, release | core | summary | [79-summary-m12-thread-pool-priority.md](79-summary-m12-thread-pool-priority.md) | 已完成 | 完成线程池任务优先级高级切片；全量 CTest 265/265，关键 sanitizer、Valgrind 和静态分析通过 |
| 2026-08-02 | L3 | system, lifecycle, public-contract, release | core | research | [80-research-m14-process-running.md](80-research-m14-process-running.md) | 已确认 | 固化进程运行状态查询、退出码缓存、wait 兼容和管道所有权不变边界 |
| 2026-08-02 | L3 | system, lifecycle, public-contract, release | core | plan | [80-plan-m14-process-running.md](80-plan-m14-process-running.md) | 已完成 | 增加 c_process_is_running、平台非阻塞查询和关键链路验证 |
| 2026-08-02 | L3 | system, lifecycle, public-contract, release | core | summary | [80-summary-m14-process-running.md](80-summary-m14-process-running.md) | 已完成 | 完成 M14 进程运行状态查询高级切片；全量 CTest 265/265，关键 sanitizer、Valgrind 和静态分析通过 |
| 2026-08-02 | L1 | release, tooling | core | validation | — | 已完成 | cppcheck、clang-tidy、clang-format 和全量 CTest 通过；Valgrind MemCheck 34/34 通过，跨平台环境仍待验证 |
| 2026-08-02 | L4 | release, public-contract, system, external-effect | core | research | [81-research-release-audit.md](81-research-release-audit.md) | 已确认 | 审计安装许可证、第三方声明、导出/安装产物和跨平台 CI 接入缺口 |
| 2026-08-02 | L4 | release, public-contract, system, external-effect | core | plan | [81-plan-release-audit.md](81-plan-release-audit.md) | Linux 本地完成 | 完成许可证安装、第三方声明和 CI 入口；跨平台及远端工作流不在当前验证范围 |
| 2026-08-02 | L4 | release, public-contract, system, external-effect | core | summary | [81-summary-release-audit.md](81-summary-release-audit.md) | Linux 本地完成 | 完成本地发布审计、CPack 分发包与 CI 入口；Windows/macOS/Android 和远端 CI 未执行 |
| 2026-08-02 | L3 | memory, lifecycle, concurrency, public-contract | core/platform/loop | matrix | [82-matrix-m12-m15.md](82-matrix-m12-m15.md) | 已完成 | 建立 M12–M15 高级能力状态矩阵，并完成 M15 生命周期与并发规范测试 |
| 2026-08-02 | L3 | memory, lifecycle, concurrency, system | core | validation | — | 已完成 | 完成 M12 ThreadPool 与 M14 Process 并发边界测试；TSan/ASan/UBSan、Valgrind 和全量 CTest 通过 |
| 2026-08-02 | L3 | memory, lifecycle, concurrency, public-contract, system, release | core | research | [83-research-m12-m14-contract-audit.md](83-research-m12-m14-contract-audit.md) | 已确认 | 明确 M14 `wait`/`is_running` 并发限制、terminate 观察边界和管道同步方向，确认不新增公共 ABI |
| 2026-08-02 | L3 | memory, lifecycle, concurrency, public-contract, system, release | core | plan | [83-plan-m12-m14-contract-audit.md](83-plan-m12-m14-contract-audit.md) | 已完成 | 修正文档状态、补 M14 真实竞态测试、审计 M12/M14 契约并完成 Linux 发布审计 |
| 2026-08-02 | L3 | memory, lifecycle, concurrency, public-contract, system, release | core | summary | [83-summary-m12-m14-contract-audit.md](83-summary-m12-m14-contract-audit.md) | 已完成 | 固化 M12/M14 并发边界、增加进程管道私有同步，并完成 Linux 发布审计；跨平台和远端 CI 未执行 |
| 2026-08-02 | L3 | memory, lifecycle, concurrency, public-contract, system, performance-critical | core/loop | research | [84-research-m15-m13-contract-audit.md](84-research-m15-m13-contract-audit.md) | 已确认 | 固化 M15 Source/Context 生命周期与公平性边界、M13 同步 I/O 和时区首切片边界 |
| 2026-08-02 | L3 | memory, lifecycle, concurrency, public-contract, system, performance-critical | core/loop | plan | [84-plan-m15-m13-contract-audit.md](84-plan-m15-m13-contract-audit.md) | 已完成 | 增加同优先级 Source FIFO 规范测试，完成 M13 I/O 契约审计并完成 Linux 验证 |
| 2026-08-02 | L3 | memory, lifecycle, concurrency, public-contract, system, performance-critical | core/loop | summary | [84-summary-m15-m13-contract-audit.md](84-summary-m15-m13-contract-audit.md) | 已完成 | 固化 M15 生命周期与 M13 I/O 契约边界；TSan/ASan/UBSan 定向、Valgrind、全量 CTest、格式和静态分析通过 |
| 2026-08-02 | L3 | public-contract, memory, lifecycle, concurrency, system, performance-critical | core/loop | research | [85-research-contract-closure-m12-m15.md](85-research-contract-closure-m12-m15.md) | 已确认 | 细分 M12–M15 契约缺失类别，优先闭合 M14 和 M12 任务所有权/取消边界 |
| 2026-08-02 | L3 | public-contract, memory, lifecycle, concurrency, system, performance-critical | core/loop | plan | [85-plan-contract-closure-m12-m15.md](85-plan-contract-closure-m12-m15.md) | 已完成 | 增加 M14 管道关闭正向测试，更新矩阵和公共契约并完成 Linux 验证 |
| 2026-08-02 | L3 | public-contract, memory, lifecycle, concurrency, system, performance-critical | core/loop | summary | [85-summary-contract-closure-m12-m15.md](85-summary-contract-closure-m12-m15.md) | 已完成 | 固化 M14/M12 契约分类；定向、Sanitizer、Valgrind、全量 CTest 和静态分析通过 |
| 2026-08-02 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | research | [86-research-m12-thread-pool-failure.md](86-research-m12-thread-pool-failure.md) | 已确认 | 研究 M12 任务失败传播的错误模型、join 语义、取消边界和 ABI 兼容候选 |
| 2026-08-02 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | plan | [86-plan-m12-thread-pool-failure.md](86-plan-m12-thread-pool-failure.md) | 已完成 | 推荐保留旧 ABI，采用 opt-in 失败回调和 join 后独立错误查询；具体 API 待后续设计 |
| 2026-08-02 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | design | [87-design-m12-thread-pool-failure-api.md](87-design-m12-thread-pool-failure-api.md) | 已采纳 | 形成并采纳 opt-in 结果回调、首个失败和 join 后错误查询的最小 API 草案，后续 87 号计划已实现 |
| 2026-08-02 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | plan | [87-plan-m12-thread-pool-failure-api.md](87-plan-m12-thread-pool-failure-api.md) | 已完成 | 按推荐方案实现 opt-in 结果回调、首个失败和 join 后错误查询 |
| 2026-08-02 | L3 | public-contract, concurrency, memory, release | core | summary | [88-summary-m12-thread-pool-failure.md](88-summary-m12-thread-pool-failure.md) | 已完成 | 完成 M12 任务失败传播回归与发布审计；ThreadPool 定向和 TSan/ASan/UBSan 通过，普通全量 CTest 265/265；Node 泄漏由 89 号任务闭合 |
| 2026-08-03 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | research | [204-research-m12-thread-pool-failure-snapshot.md](204-research-m12-thread-pool-failure-snapshot.md) | 已确认 | 选定 M12 运行中首个任务失败快照最小 API；排除全部错误集合、清除和动态 worker |
| 2026-08-03 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | plan | [204-plan-m12-thread-pool-failure-snapshot.md](204-plan-m12-thread-pool-failure-snapshot.md) | 已完成 | 完成运行中失败快照、错误副本、独立头/安装/导出接线和全量验证 |
| 2026-08-03 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | summary | [204-summary-m12-thread-pool-failure-snapshot.md](204-summary-m12-thread-pool-failure-snapshot.md) | 已完成 | 完成 ThreadPool 运行中首个失败快照；普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10、格式和静态分析通过 |
| 2026-08-03 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | research | [205-research-m12-thread-pool-failure-collection.md](205-research-m12-thread-pool-failure-collection.md) | 已确认 | 冻结 ThreadPool opt-in 全部错误集合、错误数组所有权、join 时机和 OOM 不完整语义 |
| 2026-08-03 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | plan | [205-plan-m12-thread-pool-failure-collection.md](205-plan-m12-thread-pool-failure-collection.md) | 已完成 | 完成收集构造函数、join 后错误集合查询、导出接线和全量验证 |
| 2026-08-03 | L3 | public-contract, abi, concurrency, memory, ownership, performance-critical | core | summary | [205-summary-m12-thread-pool-failure-collection.md](205-summary-m12-thread-pool-failure-collection.md) | 已完成 | 完成 ThreadPool 全部错误集合；普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10、格式和静态分析通过 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | research | [206-research-m13-async-io-feasibility.md](206-research-m13-async-io-feasibility.md) | 已确认 | 审计 CChannel/CPollFd 后暂缓非阻塞/异步 I/O，先要求独立 IOHandle/watcher 生命周期设计 |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | plan | [206-plan-m13-async-io-feasibility.md](206-plan-m13-async-io-feasibility.md) | 已完成 | 关闭当前 M13 候选，不修改同步 I/O ABI；下一工作包转向 M14 多调用者等待 Research |
| 2026-08-03 | L3 | system, lifecycle, concurrency, public-contract, performance-critical | core | summary | [206-summary-m13-async-io-feasibility.md](206-summary-m13-async-io-feasibility.md) | 已完成 | 确认非阻塞/异步 I/O 需要新的句柄、事件和取消模型，当前暂不实现 |
| 2026-08-02 | L3 | memory, lifecycle, public-contract, release | core | research | [89-research-node-deep-copy-ownership.md](89-research-node-deep-copy-ownership.md) | 已确认 | ASan 栈确认 CNode 深复制泄漏来自测试回调对 NULL 叶节点的错误分配，不是 node.c 实现；确定最小修复和释放契约 |
| 2026-08-02 | L3 | memory, lifecycle, public-contract, release | core | plan | [89-plan-node-deep-copy-ownership.md](89-plan-node-deep-copy-ownership.md) | 已完成 | 修正 CCopyFunc NULL 处理，增加深复制析构次数规范测试，并完成 Linux 全量内存、并发、静态和发布验证 |
| 2026-08-02 | L3 | memory, lifecycle, public-contract, release | core | summary | [89-summary-node-deep-copy-ownership.md](89-summary-node-deep-copy-ownership.md) | 已完成 | CNode 深复制泄漏确认为测试回调所有权错误并修正；普通/TSan/ASan-UBSan/Valgrind 全量通过，ThreadPool ABI 发布链路复核通过 |
| 2026-08-02 | L4 | release, public-contract, system, external-effect | core | research | [90-research-linux-release-audit.md](90-research-linux-release-audit.md) | 已确认 | 完成 Linux 许可证、第三方源码、安装/CPack、导出、版本和动态依赖调研，确认 Unicode NOTICE 安装缺口 |
| 2026-08-02 | L4 | release, public-contract, system, external-effect | core | plan | [90-plan-linux-release-audit.md](90-plan-linux-release-audit.md) | 已完成 | 接入 Unicode NOTICE、复核 Linux 发布关键链路并清理过期验证描述 |
| 2026-08-02 | L4 | release, public-contract, system, external-effect | core | summary | [90-summary-linux-release-audit.md](90-summary-linux-release-audit.md) | 已完成 | 完成 Linux 最终发布审计；CPack、安装消费者、导出、版本、许可证和动态依赖通过；非 Linux 与远端 CI 未执行 |
| 2026-08-02 | L4 | public-contract, abi, memory, concurrency, system, release | core/platform/loop | research | [91-research-glib-core-gap.md](91-research-glib-core-gap.md) | 已确认 | 对照 GLib 2.89.3 公开 core 头文件，列出需要对齐的基础原语、DateTime、编码、文件、Variant、事件循环和工具能力，并明确 GObject/GIO 等排除项 |
| 2026-08-02 | L4 | public-contract, abi, memory, concurrency, system, release | core/platform/loop | plan | [91-plan-glib-core-gap.md](91-plan-glib-core-gap.md) | 已完成 | 建立 A–K 分阶段对齐计划；每个工作包先冻结契约，再实现最小 ABI，保持 C99、仓库内第三方源码和 Linux 优先验证 |
| 2026-08-03 | L3 | public-contract, abi, memory, concurrency, system, release | core | plan | [230-plan-glib-core-containers-keyfile-bookmark.md](230-plan-glib-core-containers-keyfile-bookmark.md) | 已完成 | 完成 L6 容器审计、KeyFile groups/keys/locale 和 Bookmark 元数据能力的分步实现与验证 |
| 2026-08-03 | L3 | public-contract, abi, memory, concurrency, system, release | core | summary | [230-summary-glib-core-containers-keyfile-bookmark.md](230-summary-glib-core-containers-keyfile-bookmark.md) | 已完成 | 普通/ASan/UBSan/TSan 全量 CTest 301/301、Valgrind 10/10、格式、cppcheck、导出和安装消费者通过；clang-tidy 仅有既有基线问题 |
| 2026-08-03 | L3 | public-contract, concurrency, lifecycle, abi | core | research | [231-research-glib-core-tls-destructors.md](231-research-glib-core-tls-destructors.md) | 已确认 | 冻结 TLS key destructor、clib Thread 自动清理、外部线程显式清理和 4 轮收口边界 |
| 2026-08-03 | L3 | public-contract, concurrency, lifecycle, abi | core | plan | [231-plan-glib-core-tls-destructors.md](231-plan-glib-core-tls-destructors.md) | 已完成 | 完成 TLS destructor、CThread 自动清理、外部线程显式清理和阶段级验证 |
| 2026-08-03 | L3 | public-contract, concurrency, lifecycle, abi | core | summary | [231-summary-glib-core-tls-destructors.md](231-summary-glib-core-tls-destructors.md) | 已完成 | 普通 CTest 301/301；ASan/UBSan、TSan、Valgrind TLS 定向通过；格式/导出/安装通过，静态分析仅保留既有基线问题 |
| 2026-08-03 | L3 | filesystem, security, lifecycle, public-contract | core | research | [232-research-glib-core-directory-recursive-remove.md](232-research-glib-core-directory-recursive-remove.md) | 已确认 | 冻结非跟随 symlink/reparse、根路径保护、fail-fast 部分完成和路径竞态边界 |
| 2026-08-03 | L3 | filesystem, security, lifecycle, public-contract | core | plan | [232-plan-glib-core-directory-recursive-remove.md](232-plan-glib-core-directory-recursive-remove.md) | 已完成 | 完成非跟随递归删除、安全边界、Sanitizer/Valgrind/cppcheck、导出和安装消费者门禁 |
| 2026-08-03 | L3 | filesystem, security, lifecycle, public-contract | core | summary | [232-summary-glib-core-directory-recursive-remove.md](232-summary-glib-core-directory-recursive-remove.md) | 已完成 | 普通 CTest 301/301；ASan/UBSan、TSan、Valgrind 目录定向通过；格式/cppcheck/导出/安装通过 |
| 2026-08-03 | L4 | memory, lifecycle, concurrency, public-contract, config-format, data-migration, system, performance-critical, release | core/platform/loop | research | [233-research-glib-core-full-alignment.md](233-research-glib-core-full-alignment.md) | 已确认 | 调研七个剩余完整对齐方向，冻结非目标、兼容边界、平台差异和分步交付原则 |
| 2026-08-03 | L4 | memory, lifecycle, concurrency, public-contract, config-format, data-migration, system, performance-critical, release | core/platform/loop | plan | [233-plan-glib-core-full-alignment.md](233-plan-glib-core-full-alignment.md) | 进行中 | 按 GVariant、DateTime、MainContext、文件工具、解析器、配置文件、系统能力顺序拆分独立提交和全量验证；本轮增加 DateTime 命名时区缩写与 DST 状态查询 |
| 2026-08-05 | L4 | public-contract, memory, lifecycle, release | core/variant | task | [2026-08-05-glib-semantic-subset-plan.md](../superpowers/plans/2026-08-05-glib-semantic-subset-plan.md) | 进行中 | Task 1A 完成 bytestring、字符串数组和 object-path 数组构造/复制 API；继续实现 GVariant 高级 API |
| 2026-08-05 | L4 | public-contract, memory, lifecycle, release | core/uri | task | [2026-08-05-glib-semantic-subset-plan.md](../superpowers/plans/2026-08-05-glib-semantic-subset-plan.md) | 进行中 | Task 2 增加 CUriObject 拥有型 URI、组件访问、序列化和基础 reference resolve |
| 2026-08-05 | L4 | public-contract, memory, lifecycle, concurrency, release | core/channel | task | [2026-08-05-glib-semantic-subset-plan.md](../superpowers/plans/2026-08-05-glib-semantic-subset-plan.md) | 进行中 | Task 3 首切片增加 Channel 缓冲模式、自定义行终止符、单字符读取和读到 EOF；Charset fallback 与 watch 继续实现 |
| 2026-08-05 | L4 | public-contract, memory, lifecycle, concurrency, release | core/source | task | [2026-08-05-glib-semantic-subset-plan.md](../superpowers/plans/2026-08-05-glib-semantic-subset-plan.md) | 进行中 | Task 4 首切片增加 Source 非零单调 ID、带 ID 校验取消和 thread-default 构造入口 |
| 2026-08-05 | L4 | public-contract, memory, release | core/string | task | [2026-08-05-glib-semantic-subset-plan.md](../superpowers/plans/2026-08-05-glib-semantic-subset-plan.md) | 进行中 | Task 5 首切片增加 prefix/suffix、split-set、strip/chug/chomp 和 ASCII 大小写工具 |
| 2026-08-05 | L4 | public-contract, memory, lifecycle, release | core/containers | task | [2026-08-05-glib-semantic-subset-plan.md](../superpowers/plans/2026-08-05-glib-semantic-subset-plan.md) | 进行中 | Task 6 首切片增加独立 CSList 头、封装、所有权测试和安装/导出接线 |
| 2026-08-05 | L4 | public-contract, config-format, release | core/key-file, core/bookmark-file | task | [2026-08-05-glib-semantic-subset-plan.md](../superpowers/plans/2026-08-05-glib-semantic-subset-plan.md) | 进行中 | Task 7 首切片增加 errno 到领域错误枚举的稳定映射，保留既有 errno 契约 |
| 2026-08-05 | L3 | public-contract, lifecycle, concurrency, system | core/unix, core/source | task | — | 已完成 | GLib alignment follow-up P0 增加 Unix fd/signal source_new 与 add_full/add 兼容入口，fd/signal add 回调返回 false 后按 Source ID 自动移除 |
| 2026-08-05 | L3 | public-contract, memory, lifecycle | core/variant | task | — | 已完成 | GLib alignment follow-up P1 扩展 GVariant format `@/?/&/^` 子集，并增加 iterator init/next_value 兼容入口 |
| 2026-08-05 | L3 | public-contract, config-format | core/option | task | — | 已完成 | GLib alignment follow-up P1 扩展 COptionEntry flags/description/argDescription 与 C_OPTION_REMAINING 字符串数组收集 |
| 2026-08-05 | L3 | public-contract, filesystem, release | core/file, core/path | task | — | 已完成 | GLib alignment follow-up P2 增加 `c_mkstemp()`/`c_mkstemp_full()` 与 `c_path_skip_root()` 兼容入口 |
| 2026-08-05 | L3 | public-contract, memory, release | core/string | task | — | 已完成 | GLib alignment follow-up P2 增加 string/strv 高频兼容入口：`strnfill`、`stpcpy`、ASCII compare、`strdupv`、contains/equal |
| 2026-08-05 | L3 | public-contract, source-compat, release | core/compat | task | — | 已完成 | GLib alignment follow-up P2/P3 新增可选 `clib/glib-compat.h` 宏/typedef 兼容头首切片 |
| 2026-08-06 | L3 | public-contract, memory, lifecycle | core/string, core/compat | task | — | 进行中 | GLib alignment follow-up P0 扩展 `g*` 基础类型/内存宏映射，新增 `c_ascii_is*/tolower/toupper/*digit_value` 与 `c_strlcpy/c_strlcat/c_strstr_len/c_strrstr/c_strreverse` |
| 2026-08-06 | L3 | public-contract, memory, lifecycle | core/variant | task | — | 进行中 | GLib alignment follow-up P1 增加 `CVariantClass`、`c_variant_classify()`、`c_variant_check_format_string()` 和字符串类 `dup_*` 命名入口 |
| 2026-08-06 | L3 | public-contract, memory, lifecycle | core/containers | task | — | 进行中 | GLib alignment follow-up P1 补 `c_array_binary_search()` 与 `c_pointer_array_sort_values()`，收口数组类源码迁移高频入口 |
| 2026-08-05 | L4 | memory, lifecycle, concurrency, public-contract, config-format, data-migration, system, performance-critical, release | core/platform/loop | summary | [233-summary-glib-core-full-alignment.md](233-summary-glib-core-full-alignment.md) | 已完成本轮 | 完成 `c_datetime_init_local()` 日历字段构造、导出和回归测试；DateTime 定向 5/5、普通全量 CTest 306/306、格式差异检查通过；其余完整对齐工作包继续进行 |
| 2026-08-03 | L3 | public-contract, abi, system, release | core | research | [197-research-glib-core-k-atexit.md](197-research-glib-core-k-atexit.md) | 已确认 | 固化标准 C 退出回调注册、回调所有权和正常退出边界 |
| 2026-08-03 | L3 | public-contract, abi, system, release | core | plan | [197-plan-glib-core-k-atexit.md](197-plan-glib-core-k-atexit.md) | 已完成 | 实现 `CVoidFunc`/`c_atexit()` 并完成构建、安装和验证接线 |
| 2026-08-03 | L3 | public-contract, abi, system, release | core | summary | [197-summary-glib-core-k-atexit.md](197-summary-glib-core-k-atexit.md) | 已完成 | 完成 GLib core K.27 进程退出回调首切片；普通/ASan/UBSan/TSan 全量 CTest 295/295、Valgrind、导出、安装、格式和静态分析通过 |
| 2026-08-03 | L3 | public-contract, abi, memory, release | core | research | [200-research-glib-core-e-strv-builder.md](200-research-glib-core-e-strv-builder.md) | 已确认 | 固化字符串向量 builder 的引用、复制/接管追加、失败原子性和导出所有权 |
| 2026-08-03 | L3 | public-contract, abi, memory, release | core | plan | [200-plan-glib-core-e-strv-builder.md](200-plan-glib-core-e-strv-builder.md) | 已完成 | 实现 CStrvBuilder 并完成构建、安装、导出和失败路径接线 |
| 2026-08-03 | L3 | public-contract, abi, memory, release | core | summary | [200-summary-glib-core-e-strv-builder.md](200-summary-glib-core-e-strv-builder.md) | 已完成 | 完成 GLib core E.1 字符串向量 Builder 首切片；普通/ASan/UBSan/TSan 全量 CTest 298/298、Valgrind、导出、安装、格式和静态分析通过 |
| 2026-08-02 | L3 | public-contract, abi, memory, release | core | summary | [92-summary-glib-core-a1.md](92-summary-glib-core-a1.md) | 已完成 | 完成 GLib core A.1：`c_malloc0()` 与带 user-data 的比较/相等回调类型；全量 CTest、Sanitizer、Valgrind、导出/安装消费者通过 |
| 2026-08-02 | L3 | public-contract, abi, memory, release | core | summary | [93-summary-glib-core-a2.md](93-summary-glib-core-a2.md) | 已完成 | 完成 GLib core A.2：指针清理/窃取和通用 user-data 回调类型；全量 CTest、Sanitizer、Valgrind、导出/安装消费者通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [75-summary-m12-thread-pool-join-timeout.md](75-summary-m12-thread-pool-join-timeout.md) | 已完成 | 完成线程池总超时 join 首切片；全量 CTest 263/263，线程池/导出/头文件消费者 TSan/ASan/UBSan 各 3/3 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [74-summary-m12-thread-pool-pending.md](74-summary-m12-thread-pool-pending.md) | 已完成 | 完成线程池待处理数量快照首切片；全量 CTest 263/263，线程池/导出/头文件消费者 TSan/ASan/UBSan 各 3/3 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [73-summary-m12-thread-pool-cancel.md](73-summary-m12-thread-pool-cancel.md) | 已完成 | 完成线程池待处理任务取消首切片；全量 CTest 263/263，线程池/导出/头文件消费者 TSan/ASan/UBSan 各 3/3 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [72-summary-m15-main-loop-timeout.md](72-summary-m15-main-loop-timeout.md) | 已完成 | 完成 MainLoop 总超时运行首切片；全量 CTest 263/263，MainLoop/导出/头文件消费者 TSan/ASan/UBSan 各 3/3 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [71-summary-m15-context-timeout.md](71-summary-m15-context-timeout.md) | 已完成 | 完成 CContext 超时迭代首切片；全量 CTest 263/263，Context/导出/头文件消费者 TSan/ASan/UBSan 各 3/3 通过 |
| 2026-08-02 | L3 | public-contract, concurrency, system, lifecycle, release | core | summary | [70-summary-m12-async-queue-timeout.md](70-summary-m12-async-queue-timeout.md) | 已完成 | 完成 CAsyncQueue 超时弹出首切片；全量 CTest 263/263，异步队列/导出/头文件消费者 TSan/ASan/UBSan 各 3/3 通过 |
