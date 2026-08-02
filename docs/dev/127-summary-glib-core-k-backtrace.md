# GLib core K.3 Backtrace 首切片

## 状态

已完成。

## 实现内容

- 新增 `c_backtrace_capture()`，捕获当前线程原始栈帧地址。
- POSIX 使用 `backtrace()`；Windows 使用 `CaptureStackBackTrace()`。
- 调用方提供存储，不分配堆内存；不做符号解析、不输出、不终止进程。

## 验证

- Backtrace 静态/共享、独立头、导出和安装消费者测试通过。
- 覆盖零容量、正常捕获和非法参数。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
