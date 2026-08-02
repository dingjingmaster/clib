# M12 CAsyncQueue 调研

现有 `CQueue` 已具备拥有型元素管理和失败语义，但本身不提供并发访问保护。CAsyncQueue 在其外层使用平台 mutex/condition 保护队列，并让阻塞 pop 在条件变量上等待；线程能力统一通过 CMake `Threads::Threads` 传递。

本切片提供非阻塞 `try_pop`、条件等待的 `pop` 和显式 `close`；关闭后保留已入队元素并唤醒等待者，空队列的 `pop` 返回 false，新的 push 返回 `EPIPE`。队列析构仍要求调用方先停止其他访问者。
