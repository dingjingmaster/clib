# M12–M15 高级能力矩阵

> 当前约束：先不执行 Windows/macOS/Android 验证；不因矩阵项直接扩展公共 ABI。

| 里程碑 | 已完成 | 契约缺失，先研究 | 暂不实现 | 当前证据 |
|---|---|---|---|---|
| M12 线程与线程池 | `CThread` create/join/free、超时 join；`CThreadPool` close/join/free、pending、取消、超时 join、优先级 FIFO；push/close 和 cancel_pending/worker 并发 | detach、强制取消、worker 动态伸缩、任务失败传播 | 强制终止线程、隐式后台线程回收 | TSan/ASan/UBSan 定向各 4/4；线程池 Valgrind 0 errors；全量 CTest 265/265 |
| M13 系统与 I/O 基础 | 时间/时区、环境、路径、文件、原子写、目录、映射、同步 Channel | 异步 I/O、文件变化通知、时区数据更新策略、Channel 非阻塞语义、跨线程共享 Channel | locale/系统数据库依赖、未定义的异步 ABI | Linux 定向/全量测试、同步文件流契约审计、无系统 PCRE2 依赖 |
| M14 进程 | spawn、环境、stdin/stdout/stderr 管道、wait、超时、terminate、运行状态查询；terminate/wait、terminate/is_running 并发和管道读超时/关闭/退出竞态 | wait/wait_timeout 与 is_running 并发、异步管道、进程组/作业控制、取消与所有权组合 | 默认后台回收、未定义的异步读写 ABI | TSan/ASan/UBSan 定向各 4/4；管道私有锁；主进程 Valgrind 0 errors；全量 CTest 265/265 |
| M15 Context/Loop/Source | Context 投递/优先级/超时迭代；Loop quit/超时；Idle、Timer、周期 Timer、Signal、I/O、Child、Source 优先级和同优先级 FIFO；跨线程销毁期间回调完成同步；周期回调不重入；并发 destroy 唯一成功 | Source 与 Context 生命周期边界、回调内 destroy、事件公平性和优先级饥饿 | Source attach/detach、跨 Context 迁移、引用计数公共 ABI | TSan/ASan/UBSan 定向各 4/4，Valgrind 0 errors，Linux 全量 CTest 265/265 |

## 当前结论

- 本轮先补 M15 生命周期与并发边界测试，不新增公共函数或改变 ABI；并修复了
  跨线程销毁周期 Source 时 callback mutex/condition 提前销毁的竞态。
- `CContext` 是调用方拥有对象，现有契约要求所有 Source 先 destroy，再 free
  Context；跨越该边界的安全所有权模型尚未定义。
- 如果后续规范测试暴露稳定缺口，单独创建对应 Research/Plan，再设计最小 API。
