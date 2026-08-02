# M15 可写 I/O Source 计划

- 增加 `c_source_new_writable()`，接受调用方管理的原生句柄/文件描述符。
- 使用 POSIX `poll(POLLOUT)` 和 Windows 句柄等待线程，触发后在 Context 线程执行回调。
- 固化一次性触发、取消、join、引用释放和句柄不拥有语义。
- 接入导出、头文件、POSIX 管道行为和双产物测试。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
