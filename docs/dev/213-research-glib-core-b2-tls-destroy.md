# GLib core B.2 线程私有值析构调研

## 结论

当前不新增带析构回调的 TLS key。现有 `CTls` 使用编译器 TLS 固定 32 槽，
`c_tls_key_free()` 只清理当前线程槽位；`CThread` 线程入口没有通用 TLS 清理
钩子，公共 API 也允许外部线程使用 TLS。

## 风险与边界

- 只在 `CThread` 入口调用析构会遗漏外部线程，并造成线程来源相关的不一致。
- POSIX pthread key、Windows FLS/TLS 和编译器 TLS 的析构时机、重复迭代和线程
  退出顺序不同；直接替换当前固定数组会改变现有 ABI 和性能边界。
- key 释放期间其他线程的访问、析构回调重入 `c_tls_set/free`、析构回调失败和
  线程退出时仍持有值都需要独立契约。

## 建议

后续先设计平台 TLS 后端抽象，并明确仅由 clib 创建的线程还是所有线程都获得
析构保证；在此之前保持现有显式 `key_free` 和 value 借用语义，不新增析构 API。
