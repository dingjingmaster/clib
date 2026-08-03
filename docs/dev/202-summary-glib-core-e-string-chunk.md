# GLib core E.3 `CStringChunk` 总结

## 结果

完成 `CStringChunk` 字符串池首切片：新增按需固定块存储、复制插入和
稳定借用指针 API，补齐独立头、聚合头、安装消费者、导出检查和静态/共享库
测试。契约冻结为单一所有者、chunk 释放时批量释放、允许内嵌 NUL、不隐式校验
UTF-8、插入失败不改变已有内容，以及同一 chunk 不保证并发修改安全。

验证结果：普通、ASan/UBSan 和 TSan 全量 CTest 均为 301/301；Valgrind
MemCheck 10/10；`format-check`、cppcheck、clang-tidy 和 analyze 通过。LSan
仍受当前 ptrace 环境限制，按既有门禁使用 `detect_leaks=0`。
