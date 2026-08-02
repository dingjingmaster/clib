# M15 CSource 计划

- 增加绑定 Context 的 `c_source_new_idle()`。
- 固化回调返回值控制重复调度、显式 destroy 和任务引用生命周期。
- 覆盖重复 Idle、停止、取消后不执行和对象释放边界。
- 接入聚合头、安装、导出、头文件编译和双产物行为测试。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
