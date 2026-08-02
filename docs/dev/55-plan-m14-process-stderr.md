# M14 进程 stderr 管道计划

- 扩展管道启动的 stderr 端点，不改变现有 stdin/stdout API 语义。
- 增加 stderr 单次阻塞读取和显式关闭 API。
- 覆盖 POSIX/Windows 句柄或文件描述符清理、独立输出和 wait/free 生命周期。
- 更新导出清单并运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
