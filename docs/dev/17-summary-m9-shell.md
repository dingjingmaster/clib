# M9 Shell 参数处理阶段总结

> 文档元数据
> - 文件编号：17
> - 文档类型：summary
> - 完成日期：2026-08-02
> - 关联调研：[17-research-m9-shell.md](17-research-m9-shell.md)
> - 关联计划：[17-plan-m9-shell.md](17-plan-m9-shell.md)

## 完成结果

- 新增 `c_shell_quote()`、`c_shell_unquote()` 和 `c_shell_parse_argv()`。
- 支持单/双引号、反斜杠、空白分词、空参数和引号 round-trip。
- 明确禁止命令执行、变量/通配符展开和系统 Shell 依赖。
- 接入聚合头、安装、静态/共享库、独立头和精确导出。

## 验证

- Shell 定向静态/共享、独立头、导出和安装消费 5/5 通过。
- 全量 Linux CTest 171/171 通过。
- ASan/UBSan Shell 静态定向 1/1 通过。
- 动态库无 PCRE2、ICU、libidn 系统运行时依赖。

## 已知边界

- 该 API 是纯文本参数处理器，不是 Shell 执行器，也不承诺系统 Shell 兼容性。
