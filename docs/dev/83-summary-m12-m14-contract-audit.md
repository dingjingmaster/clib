# 83 Summary：M12–M14 并发契约与 Linux 发布审计

## 完成内容

- 修正 M12–M15 总路线和发布审计旧状态，以 `82-matrix-m12-m15.md` 作为高级能力状态事实源。
- 明确 `CProcess` 并发边界：`terminate()` 可与 `wait()`/`is_running()` 并发；`wait()`、`wait_timeout()` 和 `is_running()` 之间仍要求调用方串行协调；`free()` 不得与其它操作并发。
- 为进程管道读写和端点关闭增加私有互斥，关闭等待已经开始的端点操作，不改变公共 ABI。
- 增加 `is_running()`/`terminate()` 并发观察，以及管道读超时、进程终止、端点关闭和回收竞态测试。
- 保持 M12 线程池契约：关闭后拒绝 push，取消只处理尚未被 worker 取出的任务，任务执行或取消最多一次。

## 验证

- Linux 静态/共享进程定向测试：重复 50 轮通过。
- TSan、ASan/UBSan 进程静态/共享定向测试：各 2/2 通过。
- Valgrind 进程主测试：0 errors、0 definite leaks；被 SIGTERM 的测试子进程仅有预期的 possibly lost TLS 报告。
- 全量 CTest：265/265。
- `analyze`、`format-check`、CPack TGZ、安装树、CMake 安装消费者、导出符号和 `ldd`：通过。

## 未执行与残余风险

Windows、macOS、Android 和远端 CI 未执行。`wait()`/`wait_timeout()` 与
`is_running()` 并发仍是契约缺失项；异步管道、进程组/作业控制和多调用者回收
不在本轮范围。
