# Plan：线程私有值析构回调

## 契约冻结

- `c_tls_key_new_full(CTlsKey*, CDestroyNotify)` 创建带析构回调的 key；回调只接收值，不接收 key。
- `c_tls_key_new()` 保持原语义，等价于析构回调为 NULL 的 `new_full`。
- `c_tls_thread_cleanup()` 清理调用线程的 TLS 值；同一线程可显式调用多次，空槽安全。
- clib `CThread` 在线程入口回调返回后自动清理；用户不得在回调返回后继续依赖该线程 TLS 值。
- 每个线程最多执行 4 轮析构；回调前清空值；析构回调中的重新设置值会在后续轮次处理。
- 参数错误返回 false/-1 并设置 `EINVAL`；析构回调异常不由 C ABI 捕获。

## 步骤

| 步骤 | 内容 | 状态 |
|---|---|---|
| B3.1 | Research/Plan 与 91 状态落盘 | 完成 |
| B3.2 | TLS key destructor 与显式线程清理 API | 进行中 |
| B3.3 | CThread 自动清理、测试、导出/安装接线 | 待开始 |
| B3.4 | 全量验证与 Summary | 待开始 |

每个完成步骤独立提交。
