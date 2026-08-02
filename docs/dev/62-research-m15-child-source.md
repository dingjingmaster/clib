# M15 Child Source 调研

Child Source 绑定调用方拥有的 `CProcess`，后台线程使用短周期 `c_process_wait_timeout()` 观察子进程结束；结束后将退出码随回调投递到 Context。Source 不释放或接管进程对象，调用方仍负责最终 `c_process_free()`。

取消通过 active 状态停止后续观察，等待线程最多在一个短等待周期内退出并 join，不要求子进程先结束。已排队的退出回调通过 Source 引用计数安全丢弃。本切片不实现进程组、信号树或异步取消子进程。
