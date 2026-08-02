# M15 周期 Timer Source 计划

- 增加 `c_source_new_periodic()` 公共 API，按毫秒间隔重复触发 `CSourceFunc`。
- 让周期回调返回 `false` 时停止后续调度，返回 `true` 时继续。
- 使用平台线程和内部条件变量同步每次 Context 回调完成，保持单 Source 回调不重入。
- 固化取消、线程 join、排队任务引用和 Context 释放边界。
- 接入导出检查、静态/共享构建、安装消费者和周期回归测试。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
