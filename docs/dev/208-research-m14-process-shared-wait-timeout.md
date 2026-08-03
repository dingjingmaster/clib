# M14 共享等待超时调研

## 结论

现有条件变量具备 POSIX/Windows 毫秒超时等待能力，`CProcess` 也已有单调时钟和
平台超时等待实现。可以新增 `c_process_wait_shared_timeout()`，但超时必须是
每个调用者自己的预算，而不是共享等待者的全局预算。

## 冻结边界

- `timeoutMs` 从调用入口开始计时，使用单调时钟；成功返回共享退出码并设置调用方输出。
- 多个 shared timeout 可以并发；一个线程执行平台等待，其他线程在 condition 上等待。
- 当前回收者超时后清除回收活动状态并唤醒其他调用者；其他调用者可按自己的剩余预算接续。
- 超时返回 `-1/ETIMEDOUT`，不设置 `waited`，不消费退出码；后续 shared wait 或 shared timeout 仍可继续。
- 已完成的 shared wait 直接返回缓存退出码；旧 `wait`、`wait_timeout`、`is_running` 仍不得与 shared API 混用。
- 不新增取消、后台回收、进程组或异步管道语义；公共 ABI 只新增一个函数。
