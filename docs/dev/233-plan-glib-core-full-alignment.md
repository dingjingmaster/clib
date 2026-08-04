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
| 1 | GVariant 完整类型系统 | 已完成七个切片：类型签名模型、字符串键 `CVariantDict`、递归类型签名导出、字典未命中/normal-form、typed builder、serializer 限制、iterator copy/n_children；后续接入更完整 canonical 类型校验 | 类型规范、字典、typed builder、serializer fuzz、iterator、Variant 静态/共享、安装头和导出已通过；完整工作包仍需后续验证 | 进行中 |
| 2 | DateTime/TimeZone | 已增加 ISO-8601 解析/格式化和命名时区瞬时转换；后续补齐 transition 查询、完整格式语义和时区查询 | 闰年、负 Unix 时间、负偏移、失败原子性定向通过；全量 CTest 329/330，安装消费者存在既有 variant-dict 头文件接线失败 | 进行中 |
| 3 | MainContext/Source | source vtable、prepare/query/check/dispatch、thread-default、attach/detach、ready time、destroy notify | poll/timeout、跨线程 invoke、销毁竞态、TSan/ASan/UBSan/Valgrind | 待开始 |
| 4 | FileUtils/Dir/PathBuf | 目录定位、迭代控制、临时文件/目录、完整读写、路径组件和权限工具 | 文件/目录/链接/权限失败、原子写入、路径边界、Sanitizer/Valgrind | 待开始 |
| 5 | Regex/Scanner/Markup/Option | flags、match info、replace/split、scanner 配置/symbol、增量 markup、option context/group/callback | 解析错误位置、UTF-8/资源限制、回调生命周期、fuzz/ASan/UBSan | 待开始 |
| 6 | KeyFile/BookmarkFile | 文件加载保存、错误域、include/注释策略、完整 XBEL 字段、原子写入 | 格式 round-trip、失败不改对象、路径/权限失败、ASan/UBSan/Valgrind | 待开始 |
| 7 | HMAC/日志/随机/locale/gettext | 增量 HMAC、writer 链、随机对象状态、显式 locale 查询和 gettext/mo 补齐 | RFC 向量、重入/并发、随机状态、mo/plural 向量、TSan/ASan/UBSan | 待开始 |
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
