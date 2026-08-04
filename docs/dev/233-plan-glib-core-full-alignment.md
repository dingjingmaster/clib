# Plan：GLib core 完整能力对齐

## 路由与成功标准

- 需求级别：L4
- 风险标签：`memory,lifecycle,concurrency,public-contract,config-format,data-migration,system,performance-critical,release`
- 验证范围：全量
- 记录级别：独立文档
- 每步交付：Research/Plan 状态更新、源码/头文件/构建接线、测试、模块文档和索引；验证通过后单独提交

成功标准：每个工作包在现有 ABI 不回退的前提下，完成本计划冻结的 clib 公共子集；静态/共享库、独立头、聚合头、安装消费者、导出白名单、普通 CTest、适用的 ASan/UBSan/TSan、Valgrind、格式和静态分析通过。

## 最小修改边界

允许修改：对应 `src/core/*.[ch]`、`src/internal/portability/`、必要的 `CMakeLists.txt/cmake` 接线、对应 `tests/`、`examples/`、`docs/dev/modules/core.md`、本需求 233 文档和 `docs/dev/README.md`。

禁止修改：`AGENTS.project.md`、无关模块、现有序列化格式的破坏性变更、未审计第三方依赖、系统级配置和用户数据。

删除/覆盖：默认不删除公共 API、不覆盖旧格式；若某个实现必须替换内部代码，只允许在对应工作包 Plan 已证明必要且保留回归覆盖后进行。

## 执行步骤

| 步骤 | 工作包 | 关键实现 | 必须验证 | 状态 |
|---|---|---|---|---|
| 1 | GVariant 完整类型系统 | 完成 G1–G4 类型/容器/Builder/Iterator/canonical 首轮；补充容器判断、完整签名匹配、Array/容器子元素类型查询和安装头接线 | Variant 定向 24/24（含导出与安装消费者）、format-check、diff check 通过；继续保留 clib 自有序列化格式，不承诺 GLib wire compatibility | 首轮完成 |
| 2 | DateTime/TimeZone | 已增加 ISO-8601、扩展 pattern/组合字段格式化、年份/星期/ISO 周历字段查询、命名时区瞬时转换、规则 identifier、前后 transition、abbreviation、DST 状态、日历字段及带微秒秒数查询；后续补齐更完整格式语义 | 普通 CTest 306/306；DateTime/TimeZone 定向、头文件、导出、安装消费者和 format-check 通过 | 进行中 |
| 3 | MainContext/Source | 已增加 Extended Source 的 destroy notify、Context thread-default 栈和 Source context/attached/priority 查询；attached 已使用原子状态保证跨线程 attach/detach/query，Context 增加 close/closed 生命周期阶段，完整 query/poll 集成仍待补齐 | Source/Context 定向 11/11、format-check、diff check 通过；跨线程 destroy 既有回归保持通过 | 进行中 |
| 4 | FileUtils/Dir/PathBuf | 目录定位、迭代控制、临时文件/目录、完整读写、路径组件和权限工具 | 文件/目录/链接/权限失败、原子写入、路径边界、Sanitizer/Valgrind | 待开始 |
| 5 | Regex/Scanner/Markup/Option | 已增加拥有型可迭代 Regex MatchInfo、literal replace/split/反向引用替换、可分块接收的 Markup Context、Option Context/help/callback/group、Scanner symbol、单行/块注释跳过配置和布尔/浮点/定宽整数/字符串数组参数；后续补齐更完整 scanner 配置、Markup 真正增量回调 | 解析错误位置、UTF-8/资源限制、回调生命周期、fuzz/ASan/UBSan | 进行中 |
| 6 | KeyFile/BookmarkFile | KeyFile/Bookmark 均已增加未修改原始文本 round-trip 保留、文件加载、原子保存和失败保持对象；后续补齐错误域和更多 GLib 兼容字段 | 文件 round-trip、失败不改对象、路径/权限失败、ASan/UBSan/Valgrind | 进行中 |
| 7 | HMAC/日志/随机/locale/gettext | 已增加可复用 HMAC-SHA-256 上下文、reset/copy、CRandom 状态复制、reset、双精度和布尔采样、GNU MO 文件加载、locale/domain 搜索、当前 locale 名称查询和基础 Unicode collation；后续补齐显式 locale、printf 扩展和完整 UCA collation | RFC 向量、流式分段/重复 final/reset/copy、重入/并发、随机状态、mo/plural 向量、TSan/ASan/UBSan | 进行中 |
| 8 | 阶段收口 | 更新 91 gap 状态、core 模块文档、开发事实和 Summary | 全量 CTest、全量 sanitizer、Valgrind、format、cppcheck/clang-tidy、导出/安装 | 待开始 |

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

Research/Plan 已落盘；步骤 2 已进入 Code 并完成 ISO-8601 首切片，步骤 1 的安装头文件问题将在 GVariant 公共语义阶段首先修复。本文件是本需求的执行计划唯一事实源。
