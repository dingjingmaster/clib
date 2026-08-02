# GLib core K.1 日志 Router 计划

## 目标

在保留 `c_log_emit()` 行为不变的前提下，增加显式 `CLogRouter`，提供可测试的 handler 注册、移除、domain/level 过滤和同步分发。

## 公共契约

- `CLogRouter` 由 `new/free` 管理，不暴露内部锁或 handler 表。
- handler 的 domain、level mask、callback 和 user data 在注册时复制/保存；事件字段和文本仍为回调期间借用值。
- 注册返回调用方拥有的 handler ID；移除不存在的 ID 返回 `ENOENT`，重复移除不释放外部 user data。
- handler 按注册顺序同步调用；没有匹配 handler 时 emit 成功且不产生默认输出。
- router 支持多个线程并发 emit；注册和移除不允许与 emit 或其他修改并发，调用方负责外部串行化。
- callback 内不得 free router；callback 内移除 handler 的行为首切片定义为禁止。
- level mask 只控制分发，fatal mask 只提供配置/查询，不终止进程。

## 实现步骤

1. 增加 `CLogRouter` 头文件 API 和中文所有权/并发注释。
2. 复用现有 `CLogField` 与日志级别，完成 handler 表的复制、注册、移除和顺序分发。
3. 增加 domain 精确匹配、默认 handler、level mask 和 fatal mask 查询/设置。
4. 覆盖空 handler、过滤、注册顺序、重复移除、回调借用生命周期和多线程 emit 规范测试。
5. 接入静态/共享库、独立头、安装消费者、导出白名单和文档。

## 明确排除

- 不新增全局日志 singleton、printf/`va_list` 入口、默认 stderr 输出或自动终止。
- 不实现系统日志、Variant 日志、递归 handler 和 callback 内修改 router。
- 不修改现有 `c_log_emit()` 的参数、返回值或回调 ABI。

## 验证

- 普通 CTest、静态/共享库、头文件、安装消费者和导出检查。
- ASan/UBSan、TSan、Valgrind、format-check 和 analyze。
