# GLib core K.13 PATH 程序查找计划

## 目标

增加 `g_find_program_in_path()` 对应的最小同步查询接口。

## 公共契约

- `c_system_find_program_in_path(program, path)` 返回使用 `c_free()` 释放的路径。
- 无路径分隔符时按当前 PATH 顺序搜索；PATH 未设置时使用平台默认目录列表。
- POSIX 要求目标为普通可执行文件；Windows 要求目标为普通文件。
- 参数无效返回 `EINVAL`，未找到返回 `ENOENT`，失败不覆盖输出参数。

## 明确排除

- 不提供异步查找、执行、shell 解析、PATHEXT 扩展名推断或路径缓存。
