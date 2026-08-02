# M15 Source 调度优先级总结

## 结果

- 新增 `c_source_set_priority(CSource*, int)`，默认优先级为 0，数值越小越先执行。
- Source 的后续投递统一复用 Context 优先级队列；已进入 Context 的任务不重排，
  正在执行的回调不受影响。
- 使用内部原子字段保存优先级，不新增锁、平台事件后端、第三方运行时或对象布局。
- 新 API 已接入公共头、动态导出检查和安装消费者验证。

## 验证

- Linux 全量 CTest：265/265。
- Source 静态/共享、导出检查：通过。
- ASan/UBSan/TSan 静态/共享 Source：各 2/2 通过。
- Valgrind 静态/共享 Source：通过，无泄漏和内存错误。
- cppcheck、clang-tidy、clang-format：通过。
- Windows、macOS、Android：按当前任务范围暂未执行。
