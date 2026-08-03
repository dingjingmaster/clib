# M14 多调用者进程等待调研

## 结论

现有 `CProcess` 只有单调用者 `wait`/`wait_timeout` 语义：POSIX 的子进程状态由一次 `waitpid()` 消费，Windows 则由进程句柄等待。直接放宽旧 API 会引入 `waited`、`observedExit` 和 `is_running()` 的竞态，不能保持既有契约。

采用独立的阻塞式 `c_process_wait_shared()` 首切片可满足多调用者共享退出码：该 API 使用进程私有 mutex/condition，只有一个调用者执行平台回收，其他调用者等待并取得缓存的同一退出码。调用者不拥有额外资源，退出码由调用方提供存储。

## 冻结边界

- 多个 `c_process_wait_shared()` 调用可以并发；成功后重复调用返回同一退出码。
- 新 API 不与旧 `c_process_wait()`、`c_process_wait_timeout()` 或 `c_process_is_running()` 并发；`c_process_free()` 仍须在等待成功后单独调用。
- `terminate()` 的既有并发边界不变；本切片不新增超时共享等待、取消、后台回收或进程组/作业控制。
- 失败不设置 `waited`，等待者唤醒后可重新尝试；退出码不跨对象共享，不暴露平台句柄。
- 公共 ABI 只新增一个 `C_API` 函数，保持 C99/C++ ABI 和静态/共享库导出规则。
