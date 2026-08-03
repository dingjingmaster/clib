# M14 共享等待超时总结

## 完成内容

- 新增 `c_process_wait_shared_timeout()`，按调用者自己的单调截止时间等待。
- 超时仅结束当前调用，释放共享回收权；后续调用可继续等待并取得退出码。
- 修正 POSIX `waitpid(WNOHANG)` 在接续等待中的轮询语义，补充 terminate 后继续等待回归。

## 验证

普通、ASan/UBSan、TSan 全量 CTest 均为 301/301；Valgrind MemCheck 为 10/10；
format-check 通过，导出检查和安装消费者包含在全量 CTest 中。cppcheck-check 在
当前工具链运行时间内未完成，不据此宣称通过。
