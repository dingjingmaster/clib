# M14 进程超时等待计划

- 增加 `c_process_wait_timeout()` 公共 API。
- 统一毫秒超时、`ETIMEDOUT` 和可继续终止/等待语义。
- 接入导出和行为测试，覆盖超时后清理。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
