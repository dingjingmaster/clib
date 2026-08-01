# M10 显式 Locale 复数规则计划

- 新增 `c_plural_index()`，不读取或修改进程 locale。
- 使用 ASCII locale 前缀识别语言，支持 `_` 和 `-` 分隔。
- 返回 GNU gettext 风格从 0 开始的形式索引；参数无效返回 `EINVAL`。
- 规则保持纯函数、无分配、可被 MO/domain 层复用。
