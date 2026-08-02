# GLib core K.3 Backtrace 调研

## 状态

Research 完成，确认只引入可选的原始栈帧查询能力。

## 结论

- GLib 的 `g_on_error_query()`/`g_on_error_stack_trace()` 偏向交互式错误处理和进程控制，不适合直接作为 clib 核心默认行为。
- 稳定且低耦合的最小能力是捕获当前线程的原始指令地址数组；符号化、文件名、行号和 demangle 依赖平台工具链，不进入核心 ABI。
- Linux/POSIX 可使用 `backtrace()`，Windows 可使用 `CaptureStackBackTrace()`；接口不暴露平台句柄或第三方库。
- 失败返回 errno，调用方提供数组和容量；不在库内分配、不写 stderr、不终止进程。

## 排除项

- 不实现自动错误 handler、signal handler、core dump、符号解析或 backtrace 文本格式化。
- 不把 backtrace 作为日志 Router 或 assert 的隐式副作用。
