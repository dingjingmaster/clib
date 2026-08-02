# M12 ThreadPool 任务失败传播总结

## 完成内容

- 保留现有 `CThreadPoolFunc`、`c_thread_pool_new()`、push、join 和 `join_timeout` 语义。
- 新增 `CThreadPoolResultFunc` 和 `c_thread_pool_new_with_result()`，由调用方 opt-in 任务结果传播。
- 新增 `c_thread_pool_get_failure()`：成功 join 后返回首个任务失败的独立 `CError` 副本，可重复查询。
- 任务回调返回 `0` 表示成功，非零表示失败；没有详细错误时生成通用失败对象。
- 取消任务、push 失败和 worker join 失败不计入任务失败。
- 失败按 worker 实际观察时序记录，不保证入队顺序；全部错误集合和运行中错误快照暂不实现。

## 验证

- ThreadPool 静态/共享定向测试：2/2。
- TSan、ASan/UBSan ThreadPool 静态/共享：各 2/2。
- Valgrind：0 errors、0 definite/indirect/possibly lost blocks。
- 全量 CTest：265/265。
- 导出符号、安装消费者、format-check 和 analyze：通过。
- C99 独立 ThreadPool 头、C++ 聚合头消费者：通过；版本仍为项目统一的 `0.1.0`，本次为追加兼容 API，不改变版本事实源。

新增规范覆盖：无 `CError` 的通用失败、超时后继续 join、取消不触发结果回调、多 worker 首个失败、失败副本独立性、旧构造兼容和非空输出参数保护。

## 范围

Windows/macOS/Android 和远端 CI 未执行；旧 API 调用方不启用结果回调时行为不变。ASan/UBSan 全量套件的 `node_static/node_shared` 仍报告既有 `copy_int` 4-byte 泄漏，失败栈不涉及本次 ThreadPool 改动；ThreadPool 定向 ASan/UBSan 仍为 2/2。
