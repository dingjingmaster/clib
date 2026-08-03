# GLib core K.11 程序名与应用名调研

## 状态

Research 完成，选择显式进程内名称状态首切片。

## 决策

- 对齐 `g_get_prgname()`/`g_set_prgname()` 和 `g_get_application_name()`/`g_set_application_name()` 的核心可用性，但采用 `c_` 命名和拥有型输出。
- setter 复制输入；传入 `NULL` 清除对应名称；空字符串拒绝并返回 `EINVAL`。
- application name 未单独设置时回退到 program name；名称未设置时 getter 返回 `ENOENT`。
- 名称状态使用进程内静态存储和平台互斥保护，不写环境、不推断 argv、不缓存外部文件。

## 明确排除

- 不实现启动参数解析、可执行文件路径推断、国际化显示名或跨进程同步。
