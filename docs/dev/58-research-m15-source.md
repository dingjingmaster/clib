# M15 CSource 调研

在 Context/Loop 之后先实现无平台 I/O 依赖的 Idle Source：Source 将回调投递到 Context，回调返回 true 时再次排队，返回 false 时停止。调用方可以在回调执行前 destroy，已排队任务只负责观察取消状态并释放 Source 的任务引用。

Source 使用原子 active 标志和任务引用计数，避免取消线程与 Context 执行线程同时释放对象。Timer、文件描述符 I/O、Signal 和 Child Source 留待后续切片，不在本次引入系统事件依赖。
