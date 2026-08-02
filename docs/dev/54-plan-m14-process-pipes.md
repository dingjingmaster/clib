# M14 进程管道计划

- 增加 `c_process_spawn_with_pipes()`，支持可选环境数组和 stdin/stdout 管道。
- 增加 stdin 写入、stdout 读取及两个端点的显式关闭 API。
- 固化 POSIX/Windows 端点所有权、失败清理和 wait/free 生命周期。
- 接入导出检查与跨平台行为测试，覆盖输入、EOF、输出和关闭。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
