# Research：文件类型/符号链接安全模型

## 路由结论

| 字段 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | system, security, public-contract, lifecycle, release |
| 验证范围 | 文件系统定向、全量 CTest、ASan/UBSan、TSan、Valgrind memory、格式、静态分析、导出和安装消费者 |
| 记录级别 | 独立文档 |

## 基线

对照 `/data/source/glib/glib` 的 `g_file_test()`、`g_file_read_link()` 和相关
`g_fileutils` 实现，GLib 的关键契约是：除 `IS_SYMLINK` 外的文件测试默认跟随
符号链接；断链只报告为符号链接；`g_file_test()` 不能用于判断后续写操作是否安全，
因为检查和使用之间存在 TOCTOU 窗口。安全写入应使用带 `O_NOFOLLOW` 等标志的原子
打开路径。

clib 当前的 `c_file_size()` 使用 `stat()`，只接受跟随后为普通文件的对象；目录 API
和 PathBuf 只处理路径字符串，不查询文件类型、不读取链接目标，也不提供递归删除。
现有 F.9、F.10、F.12 调研已明确这些能力不能在没有统一跨平台模型时直接加入公共 ABI。

## 现状差距

- 缺少稳定的 `CFileType` 最小枚举，无法区分 regular、directory、symlink、特殊文件和
  不可查询对象。
- 缺少显式 follow/no-follow 查询；不能表达“查询链接本身”与“查询链接目标”的区别。
- 缺少读取链接目标的拥有型 API，尚未冻结相对目标、断链、目标长度和编码契约。
- 缺少安全打开/删除入口；路径字符串拼接后再判断会保留 TOCTOU 和 symlink/reparse
  point 竞态。
- POSIX `lstat/openat/O_NOFOLLOW` 与 Windows reparse point、junction、普通目录属性
  不能直接映射为同一套隐含语义。

## 推荐公共契约

首轮只设计显式、可验证的最小模型：

1. `CFileType` 至少包含 unknown、regular、directory、symlink、特殊文件；unknown
   不把权限错误伪装成“不存在”。
2. 类型查询显式带 follow/no-follow 选择；no-follow 在 POSIX 使用 `lstat()`，follow
   使用 `stat()`。断链在 no-follow 下是 symlink，在 follow 下返回明确的失败错误。
3. 读取链接目标返回调用方拥有的窄字符路径副本；相对目标保持相对，不自动拼接父目录、
   不规范化、不递归解析。
4. 首轮不实现递归删除、不把普通 `exists` 查询宣称为安全检查，也不把 Windows
   reparse point 静默当作 POSIX symlink。Windows 后端必须单独记录能力差异和错误映射。
5. 所有查询失败保持 errno/平台错误可观测；输出参数在失败时保持不变，拥有型结果只在
   成功后交给调用方。

## 风险与未决项

- Windows reparse point 是否只报告为 special，还是提供独立 junction/reparse 类型，
  需要在可用后端和交叉构建测试具备后决定。
- `openat` 风格的目录句柄所有权、相对名称限制、`O_NOFOLLOW` 不可用平台的降级行为，
  不能由字符串 API 猜测。
- 递归删除需要根路径拒绝、数量/深度限制、部分失败报告和竞态策略；在这些条件未冻结
  前保持延期。

## Research 结论

L4 先实现类型查询和链接目标读取的公共边界，并补齐独立头、导出/安装及 POSIX 回归；
安全打开、目录句柄相对操作、Windows reparse point 完整映射和递归删除分别作为后续
可验证子步，不扩大现有 `c_file_size()` 语义。
