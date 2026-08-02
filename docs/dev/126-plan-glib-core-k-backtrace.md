# GLib core K.3 Backtrace 计划

## 目标

增加可选 `c_backtrace_capture()`，为诊断工具提供当前线程的原始栈帧地址。

## 公共契约

- 调用方提供 `frames` 数组和 `capacity`；`capacity == 0` 时允许 `frames == NULL` 并成功返回 count=0。
- `count` 不可为 NULL；非零容量而 frames 为 NULL 返回 `EINVAL`。
- 地址只在当前进程诊断期间有意义；不承诺跨进程、跨运行或跨平台稳定。
- 不执行符号解析，不分配堆内存，不改变进程控制流。

## 实现步骤

1. 增加 POSIX/Windows portability 后端和公共薄封装。
2. 接入聚合头、静态/共享库、独立头、安装消费者和导出白名单。
3. 覆盖空容量、正常捕获和非法输出参数测试。
4. 执行 ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze。

## 明确排除

- 不实现 GLib 交互式错误查询、自动打印、symbolizer、signal handler 或 core dump。
