# M15 Signal Source 调研

Signal Source 需要把进程信号转成绑定 `CContext` 的 Source 回调。首切片采用平台 `signal`/`sigaction` 注册轻量处理器，仅记录待处理信号；后台线程负责等待记录并向 Context 投递回调，避免在异步信号处理器中执行用户代码、加锁或分配内存。

Source 不拥有 Context 或用户数据；回调返回 `true` 时继续监听，返回 `false` 或显式 destroy 后停止。销毁会停止等待线程并恢复创建 Source 前的信号处理器。首切片每个信号号只允许一个活动 Source，避免多个 Source 之间的处理器恢复顺序和回调分发歧义。

不包含信号组、进程级统一分发器、实时信号队列、Windows 控制台事件扩展和异步处理器中的复杂逻辑。
