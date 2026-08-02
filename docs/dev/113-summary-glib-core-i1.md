# GLib core I.1 Process 工作目录首切片总结

> 文档元数据
> - 文件编号：113
> - 文档类型：summary
> - 文件路径：docs/dev/113-summary-glib-core-i1.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `c_process_spawn_with_directory()`。
- 新增 `c_process_spawn_with_pipes_directory()`。
- POSIX 在子进程中 `chdir()` 后再执行目标；Windows 将目录传给 `CreateProcessA()`。
- 既有 spawn 入口保持原有环境继承、管道和工作目录语义。

## 2. 公共契约

- `workingDirectory` 为 NULL 时不改变既有行为；空字符串被拒绝。
- 工作目录不由 `CProcess` 持有或释放；启动失败时返回 NULL 并保留平台错误模型。
- 新入口不提供 child setup、进程组控制、异步 child watch 或命令行解析。

## 3. 验证结果

- POSIX `sh -c pwd` 管道规范测试确认子进程工作目录为 `/tmp`。
- 静态/共享、导出、安装消费者、ASan/UBSan、TSan、Valgrind 和全量 CTest 纳入本阶段回归。
- Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。
