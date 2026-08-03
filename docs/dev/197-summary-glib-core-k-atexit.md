# GLib core K.27 `c_atexit()` 总结

## 结果

已完成 `CVoidFunc` 与 `c_atexit()` 首切片。实现只包装 ISO C `atexit()`，不引入系统外部依赖；NULL 参数和标准库注册失败均通过 `errno` 报告，回调所有权与执行边界已写入公共注释。

已接入静态库、共享库、聚合头、安装包、导出白名单、C99 头测试和双产物测试。普通、ASan/UBSan、TSan 全量 CTest 均为 295/295，Valgrind MemCheck 为 10/10，format-check、analyze、导出和安装消费者通过；Windows/macOS/Android 和远端 CI 不在当前范围。
