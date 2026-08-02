# M15 Signal Source 计划

- 增加 `c_source_new_signal()` 公共 API，使用现有 `CSourceFunc` 回调。
- 增加跨平台信号处理器适配：POSIX 使用 `sigaction`，Windows 使用 `signal` 兼容接口。
- 使用全局待处理标记和平台线程等待，把信号回调安全投递到 Context 线程。
- 固化信号号校验、单 Source 占用、回调返回值停止、destroy 恢复旧处理器和引用生命周期。
- 接入导出检查、静态/共享构建、安装消费者和信号回归测试。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
