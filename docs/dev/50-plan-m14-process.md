# M14 进程启动计划

- 增加 `CProcess`、`c_process_spawn/wait/free` 公共 API。
- 支持 POSIX/Windows 进程启动、阻塞等待和平台无关退出码。
- 明确 argv NULL 终止、未等待不可释放和失败回收语义。
- 接入聚合头、构建、安装、导出和独立头测试。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
