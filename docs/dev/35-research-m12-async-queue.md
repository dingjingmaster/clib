# M12 CAsyncQueue 调研

现有 `CQueue` 已具备拥有型元素管理和失败语义，但本身不提供并发访问保护。首切片在其外层复用 `CSpinLock`，将 push、try_pop 和 length 作为短临界区操作；不引入 pthread、条件变量或其他运行时线程库。

本切片提供非阻塞 `try_pop`、原子自旋等待的 `pop` 和显式 `close`；关闭后保留已入队元素，空队列的 `pop` 返回 false，新的 push 返回 `EPIPE`。队列析构仍要求调用方先停止其他访问者。
