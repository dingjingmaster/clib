# GLib core K.1 显式日志 Router 首切片

## 状态

已完成。现有 `c_log_emit()` ABI 和无全局状态行为保持不变。

## 实现内容

- 新增显式 `CLogRouter` 对象及创建/释放 API。
- 支持按注册顺序添加、移除同步 handler，并返回稳定 handler ID。
- 支持精确 domain、默认 handler 和 `CLogLevelMask` 过滤。
- 支持 fatal mask 的设置/查询；它只保存配置，不触发 abort、exit 或其他进程控制流。
- 允许在不修改路由器时多线程并发 emit；注册/移除与 emit 的并发修改不在契约内。
- handler 接收的日志字段、domain 和 message 仅在回调期间借用；router 不保存事件内容。

## 暂不实现

- 全局日志 singleton、默认 stderr/syslog 后端、printf/`va_list` 入口。
- callback 内修改或释放 router、递归 handler、fatal 自动终止和 backtrace。

## 验证

- 静态/共享 Log 测试、独立头文件和共享库导出检查通过。
- 覆盖 handler 顺序、过滤、默认 handler、重复移除、fatal mask 和四线程并发 emit。
- ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
