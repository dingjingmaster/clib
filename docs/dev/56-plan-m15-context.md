# M15 CContext 计划

- 增加 `CContext` 和任务回调类型。
- 提供任务投递、阻塞/非阻塞单次迭代、pending 查询和显式释放。
- 复用 `CAsyncQueue`，保证关闭后拒绝新任务并释放未执行任务记录。
- 接入聚合头、安装、头文件编译、导出和双产物行为测试。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
