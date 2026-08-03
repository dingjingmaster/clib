# Plan：文件类型/符号链接安全模型

## 路由结论

| 字段 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | system, security, public-contract, lifecycle, release |
| 验证范围 | 文件系统模块/关键链路；最终扩展到全量 CTest、Sanitizer、内存、格式、静态、导出和安装消费者 |
| 记录级别 | 独立文档 |

## 最小修改边界

允许修改：

- `src/core/file.h`、`src/core/file.c`：新增文件类型枚举、显式 follow/no-follow 查询和链接目标读取；不改变既有 `c_file_size()` 语义。
- `src/core/clib.h` 或对应聚合头、CMake 安装/导出配置：接入新增公共头和符号。
- `tests/test-file.c`、必要的独立文件系统测试、`tests/headers/file.c`、导出检查和安装消费者：覆盖普通文件、目录、链接、断链、特殊文件和失败原子性。
- `docs/dev/91-plan-glib-core-gap.md`、本计划、模块文档、`docs/dev/README.md`：同步进度和验证证据。

禁止触碰：

- 不修改 `AGENTS.project.md`，不改无关模块和现有文件读写/重命名行为。
- 不引入第三方依赖、不复制 GLib ABI、不把查询 API 作为安全写入授权。
- 在目录句柄相对操作、Windows reparse point 精确分类和竞态策略未验证前，不实现路径拼接式递归删除。

## 执行步骤

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| L4.1 | Research：冻结类型集合、follow/no-follow、链接目标所有权、错误和跨平台边界 | 现有源码、GLib 对照实现、POSIX/Windows API 审查 | 完成 |
| L4.2 | 文件类型查询 API：增加 `CFileType` 和显式 follow/no-follow 查询；POSIX 使用 `stat/lstat`，Windows 区分普通/目录/reparse/未知 | 类型定向测试、断链/权限错误、导出和安装消费者 | 待开始 |
| L4.3 | 链接目标读取 API：增加拥有型目标读取；POSIX 使用动态 `readlink` 缓冲；Windows 只在能力可验证时报告 reparse 目标，否则返回明确 `ENOTSUP` | 相对目标、绝对目标、断链、长度扩展、非链接和失败原子性 | 待开始 |
| L4.4 | 安全模型收口：补充 no-follow 使用说明和能力差异；递归删除继续延期，直到 openat/句柄相对操作、根路径保护和竞态报告具备可验证实现 | 全量 CTest、ASan/UBSan、TSan、Valgrind memory、format、静态分析、导出/安装 | 待开始 |

## 接口与错误契约

- 新查询 API 采用返回 `int` 的失败模型，失败返回 `-1` 并设置 errno；输出参数在失败时不改动。
- `CFileType` 至少表达 `UNKNOWN`、`REGULAR`、`DIRECTORY`、`SYMLINK`、`REPARSE`、`SPECIAL`；POSIX FIFO、设备和 socket 统一映射为 SPECIAL，避免伪造 Windows 等价物。
- follow 查询对 symlink 使用目标类型；no-follow 查询返回 SYMLINK。断链的 follow 查询失败，no-follow 查询成功返回 SYMLINK。
- 链接目标由调用方使用 `c_free()` 释放；相对目标原样返回，不解析、不规范化、不拼接父目录。
- Windows 无法安全读取目标时不返回猜测字符串；返回 `ENOTSUP` 或稳定映射后的平台错误。

## 完成门禁

每个 L4.2–L4.4 步骤独立提交。最终必须通过文件系统定向测试、普通/ASan/UBSan/TSan
全量 CTest、Valgrind memory、format-check、静态分析、导出检查和安装消费者；未覆盖的
Windows reparse point、权限模型和递归删除风险必须在 Summary 中明确记录。
