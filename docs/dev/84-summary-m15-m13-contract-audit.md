# M15 与 M13 契约审计总结

## 结论

本轮完成 M15 Source/Context 生命周期、调度边界和 M13 I/O 首切片契约审计；仅增加规范测试、头文件契约注释和文档，没有新增公共 ABI、第三方源码或跨平台/远端 CI 修改。

M15 固化以下边界：

- Source 借用 Context，必须先 destroy 全部 Source，再 free Context。
- 周期 Timer/Signal 回调不重入；回调内 destroy 属于禁止用法，因为 destroy 等待回调完成会形成自等待。
- Timer、I/O、Child 在触发前 destroy 会取消后续投递；已入队任务仍检查 Source active 状态。
- Source 没有 attach/detach 或跨 Context 迁移 API。
- Context 按数值优先级排序，同优先级保持 FIFO；不承诺公平性、老化或饥饿上限。

新增 Source 同优先级 FIFO 正向规范测试，并保留已有的提前 destroy、false 停止、释放顺序、回调不重入、并发 destroy 和投递竞态测试。

M13 固化以下边界：

- Channel 是同步二进制 `FILE*` 流；没有非阻塞、pipe/socket、事件循环或跨线程共享语义。
- 文件操作每次独立打开和关闭；同路径并发遵循平台文件系统语义，不提供业务级互斥或多写者顺序。
- 原子写只保证单次调用的临时文件替换失败边界。
- 文件变化通知和异步 I/O 当前没有 API，继续暂不实现。
- 时区只查询当前本地 UTC 偏移，夏令时和数据更新交给平台时区数据库。

## 验证

- Source 静态/共享定向测试通过。
- TSan、ASan/UBSan 的 Source 静态/共享定向测试均通过。
- Valgrind `build/tests/source_static`：0 errors，0 bytes in use at exit。
- Linux 全量 CTest：265/265 通过；`format-check` 和 `analyze` 通过。

## 残余范围

Windows/macOS/Android、远端 CI、Source 自销毁、attach/detach、跨 Context 迁移、公平性保证、非阻塞/异步 I/O 和文件变化通知均未实现或未执行验证。
