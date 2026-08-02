# M12 ThreadPool 任务优先级总结

## 结果

- 新增 `c_thread_pool_push_priority(CThreadPool*, int, void*)`；旧 `push()` 保持
  优先级 0。
- 线程池改用私有拥有型排序队列，数值越小越先执行，同优先级保持 FIFO。
- 取消、pending、close/join/free 和任务回调所有权语义保持不变；执行中的任务
  不被打断。
- 未修改 `CAsyncQueue` 公共 ABI、公共对象布局、平台线程适配或第三方依赖。

## 验证

- Linux 全量 CTest：265/265。
- 线程池静态/共享、导出/安装消费者：通过。
- ASan/UBSan/TSan 静态/共享线程池：各 2/2 通过。
- Valgrind 静态/共享线程池：通过，无泄漏和内存错误。
- cppcheck、clang-tidy、clang-format：通过。
- Windows、macOS、Android：按当前任务范围暂未执行。
