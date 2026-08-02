# M12–M14 并发契约与发布审计调研

## 路由结论

| 项目 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | `memory,lifecycle,concurrency,public-contract,system,release` |
| 验证范围 | M12/M14 受影响模块、TSan/ASan/UBSan、Valgrind、全量 CTest、Linux 安装/导出审计 |
| 记录级别 | 独立文档（Research/Plan/Summary） |

## 现状与证据

- `CProcess` 当前没有声明同一对象上的通用并发调用承诺。
- `c_process_wait()` 与 `c_process_is_running()` 在 POSIX 上都可能观察或回收子进程状态；两者并发调用不能在没有额外生命周期协调的情况下定义为安全。
- `c_process_terminate()` 不回收子进程，可与 `c_process_wait()` 并发使用；等待线程完成后仍需由调用方执行 `free()`。
- 管道读写和关闭此前直接访问句柄/文件描述符，读超时与关闭并发可能形成字段和句柄竞态。
- `CThreadPool` 的 `push()`/`close()` 和 `cancel_pending()`/worker 已通过内部队列锁保护；关闭后的 push 返回失败，取消只处理尚未被 worker 取出的任务。

## 契约结论

本轮固定以下边界，不新增公共函数或改变 ABI：

1. `terminate()` 与 `is_running()` 可以并发；查询结果是瞬时快照，调用方仍需在回收前显式 `wait()`。
2. `terminate()` 与 `wait()` 可以并发；`wait()` 完成后才允许 `free()`。
3. `wait()`、`wait_timeout()` 与 `is_running()` 之间不承诺并发调用；调用方必须串行协调这些可能观察/回收状态的操作。
4. 同一 `CProcess` 的管道读写和端点关闭由内部锁串行化；关闭会等待已经开始的读写完成。`free()` 仍要求进程已 wait，且调用方不得再并发使用对象。
5. `CThreadPool` 关闭后拒绝新任务；已被 worker 取出的任务不受 `cancel_pending()` 影响，队列中的任务最多被执行或取消一次。

## 未解决契约

以下能力继续记录为契约缺失，不在本轮实现：进程组/作业控制、异步管道 API、多个 wait 调用者的共享结果、线程池动态 worker、强制取消和任务失败传播。
