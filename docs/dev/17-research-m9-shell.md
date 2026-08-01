# M9 Shell 参数处理调研

> 文档元数据
> - 文件编号：17
> - 文档类型：research
> - 最后更新：2026-08-02
> - 关联需求：M9 Shell 文本参数处理

## 1. 问题与边界

- 提供安全的参数 quote/unquote 和命令行分词能力，供上层配置或进程 API 使用。
- 只解析文本，不执行 Shell，不展开环境变量、命令替换、通配符、重定向或路径。
- 输出由 clib 分配器创建；参数向量使用现有 `c_strv_free()` 释放。

## 2. 当前证据

- 本地 GLib 对照为 `gshell.h`/`gshell.c`，核心边界是单参数引号、坏引号和 argv 分词。
- 项目已有 CStringView、CStringArray、c_strv_free 和统一 errno/失败语义，可实现无系统 Shell 依赖版本。
- 推荐单引号作为 quote 的稳定输出形式，内部单引号编码为 ` '\'' ` 序列；unquote/parse 不做任何执行性展开。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵初判 | L3 |
| 风险标签 | public-contract, memory, security, release |
| 验证范围 | 静态/共享、引号 round-trip、错误输入、安装、导出、ASan/UBSan、全量 CTest |
| 用户确认事项 | 无；沿用不引入系统依赖约束 |

## 4. 推荐结论

- 提供 `c_shell_quote()`、`c_shell_unquote()` 和 `c_shell_parse_argv()` 三个明确 API。
- 空命令返回 `EINVAL`；未闭合引号和非法反斜杠返回 `EILSEQ`；不产生部分成功结果。
- 该切片不承诺与系统 Shell 或 GLib 的全部历史兼容性，后续执行层必须自行处理权限、环境和平台差异。
