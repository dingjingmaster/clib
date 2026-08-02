# M15 CMainLoop 计划

- 增加绑定 `CContext` 的 `CMainLoop`。
- 提供阻塞 `run`、可跨线程调用的 `quit` 和停止后 `free`。
- 使用原子退出状态与 Context 唤醒任务实现无平台事件库依赖的退出路径。
- 接入聚合头、安装、导出、头文件编译和双产物跨线程行为测试。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
