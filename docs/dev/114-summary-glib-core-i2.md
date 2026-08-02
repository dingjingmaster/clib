# GLib core I.2 Process PATH 搜索首切片总结

> 文档元数据
> - 文件编号：114
> - 文档类型：summary
> - 文件路径：docs/dev/114-summary-glib-core-i2.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `c_process_spawn_search_path()`。
- 新增 `c_process_spawn_search_path_with_pipes()`。
- POSIX 显式搜索入口使用 `execvp()`，支持不带目录的可执行文件名；Windows 复用 `CreateProcessA()` 的平台搜索规则。
- 既有入口的环境和路径行为保持不变。

## 2. 公共契约

- 搜索入口不要求 `executable` 含目录分隔符；带目录时仍按调用方给出的路径执行。
- POSIX 自定义 `envp` 不改变 `execvp()` 使用的父进程 PATH；需要完整控制子进程 PATH 时仍应传入带绝对路径的 executable。
- 不实现命令行解析、child setup、进程组或异步 child watch。

## 3. 验证结果

- POSIX 使用 `"sh"` 而非绝对路径启动成功，并正确 wait/free。
- 静态/共享、导出、安装消费者、ASan/UBSan、TSan、Valgrind 和全量 CTest 纳入本阶段回归。
