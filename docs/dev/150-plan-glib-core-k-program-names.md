# GLib core K.11 程序名与应用名计划

## 目标

提供线程安全、拥有型读取的程序名和应用名最小公共 API。

## 公共契约

- `c_system_set_program_name()` 与 `c_system_set_application_name()` 复制输入，`NULL` 表示清除。
- `c_system_get_program_name()` 返回使用 `c_free()` 释放的副本。
- `c_system_get_application_name()` 在应用名未设置时返回程序名副本。
- 所有 setter/getter 共享进程内互斥；失败时 getter 不修改输出参数。

## 明确排除

- 不新增自动初始化名称、argv/procfs 推断、locale 转换或持久化。
