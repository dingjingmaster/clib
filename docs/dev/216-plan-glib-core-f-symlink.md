# GLib core F.9 符号链接计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| 1 | 审计 POSIX symlink/readlink 与 Windows reparse point | 平台 API、错误和权限审查 | 完成 |
| 2 | 冻结目标所有权、跟随/不跟随、链接类型和错误语义 | Research 文档 | 完成 |
| 3 | 判断是否能在当前路径 ABI 上增加统一 API | 跨平台和安全风险评估 | 完成：延期 |
| 4 | 实现并验证公共 API | 不执行；等待文件类型与 Windows 后端设计 | 不适用 |

本记录不改变代码和 ABI。
