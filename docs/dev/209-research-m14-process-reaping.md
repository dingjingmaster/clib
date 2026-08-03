# M14 进程取消与后台回收调研

## 结论

当前不新增进程取消或后台回收 API。`c_process_terminate()` 已提供跨平台终止请求，
`c_process_wait*()` 负责唯一的子进程回收，`c_process_free()` 只释放已回收对象；
`CSource` 对进程仅持有调用方借用，不拥有也不后台回收。

## 延期原因

- 取消若区别于 terminate，需要冻结信号/句柄终止、强制终止、超时升级和退出码语义。
- 后台回收需要对象在用户释放后仍存活，必须引入引用计数或独立 reaper 线程，并定义
  回调线程、管道关闭、错误传递和进程句柄所有权。
- 与现有 shared wait、旧 wait、Child Source 同时存在时，容易形成双重 `waitpid()`、
  回调后释放和 free/terminate 竞态。
- 这些语义不是现有 API 的局部扩展，不能通过给 `free()` 增加隐式后台行为解决。

## 保留边界

- `terminate()` 仍是显式请求，不保证立即结束、不自动升级为强制终止。
- `wait*()` 仍是唯一公共回收入口；`free()` 仍要求成功回收后单独调用。
- `CSource` Child 不拥有 `CProcess`，调用方必须保持进程对象有效直到 Source 不再使用。
- 后续若重新进入该主题，先设计独立的 owning process/reaper 对象，再决定取消或后台回收 API。
