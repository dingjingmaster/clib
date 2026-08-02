# M14 进程终止计划

- 增加 `c_process_terminate()` 公共 API。
- 支持 POSIX/Windows 终止请求，并保持 wait/free 生命周期契约。
- 接入导出和行为测试，覆盖终止后等待与释放。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
