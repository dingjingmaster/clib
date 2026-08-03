# Summary：线程私有值析构回调

## 结果

完成 GLib core B.3。新增 `c_tls_key_new_full()` 和 `c_tls_thread_cleanup()`，保留既有
`c_tls_key_new()` ABI；TLS 值在析构回调前清空，支持回调重新设置值并最多执行 4 轮，避免
线程退出时无限重入。clib 创建的 `CThread` 自动清理，外部 pthread/CreateThread 线程由调用方
显式清理。

## 提交

- `b9abbfb docs: plan tls destructor alignment`
- `6a5939b feat: add tls destructor cleanup`
- `f86d4a2 feat: integrate tls cleanup with threads`

## 验证

- 普通 CTest：301/301
- ASan/UBSan：TLS 静态、共享和独立头定向通过
- TSan：TLS 静态、共享和独立头定向通过
- Valgrind：TLS 静态/共享测试通过
- format-check、导出检查、安装消费者：通过
- 全量 analyze：新 TLS/Thread 代码无新增问题；仍受既有 `time-zone.c`、`variant.c`、
  `variant-serialize.c` 静态分析基线问题阻断
