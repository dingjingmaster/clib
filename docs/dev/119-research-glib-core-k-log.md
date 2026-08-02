# GLib core K.1 日志扩展调研

## 状态

Research 完成，尚未新增公共 ABI。

## 对照范围

对照 `/data/source/glib/glib/gmessages.h` 的 handler、domain、level、fatal mask、default handler 和结构化日志入口，并检查 clib 当前 `src/core/log.h`/`log.c`。

## 当前 clib 行为

- `c_log_emit()` 只接受调用方传入的同步回调，不保存 callback 或 user data。
- 日志事件包含 domain、固定六级日志级别和借用的 `CLogField` 数组。
- 参数校验在回调前完成；回调返回后 API 立即结束，不产生默认输出，不访问系统日志。
- 没有全局 handler、domain 过滤、fatal mask、递归标志或 printf 兼容入口。

## GLib 能力与差距

- GLib 以全局 handler 表按 domain 和 level 分发，并提供 handler ID、移除、默认 handler、domain fatal mask 和 always-fatal mask。
- GLib 的 fatal 行为与错误级别、递归标志相互作用，默认可能终止进程；这不适合直接复制到 clib 的库级 API。
- GLib printf 族涉及格式化、`va_list`、线程递归和输出失败传播，不能作为首个最小切片的隐式扩展。

## 推荐契约

- 新增显式 `CLogRouter` 对象承载 handler 表，不引入隐式全局 singleton；现有 `c_log_emit()` 保持不变。
- router 的 handler 注册、移除和 emit 均为同步 API；handler 收到的 domain、message、fields 只在回调期间借用。
- handler 按精确 domain 或“默认 handler”匹配，并按 level mask 过滤；同一事件按注册顺序调用匹配 handler。
- router 不执行 abort、exit、raise，不写 stderr/syslog；fatal mask 首切片只作为事件标志/查询契约，不改变进程控制流。
- 不允许在同一个 router 的 handler 回调期间销毁 router；handler 内移除自身及后续 handler 的行为需要在 Plan 中明确为禁止或延迟生效。
- 不承诺多个线程并发修改同一个 router；允许多个线程并发 emit，分发期间 handler 注册表保持稳定。

## 暂不实现

- 全局日志状态、默认进程 handler、printf/`va_list` 族、结构化 Variant 日志。
- fatal 自动终止、递归恢复策略、系统日志后端和 backtrace。
- 随机数算法替换与系统熵源；现有 `CRandom` 继续明确为可预测 PRNG。

## 结论

K.1 应先冻结显式 router 的对象所有权、handler 生命周期和并发边界，再实现最小 handler 分发 API。该设计不会改变现有 `c_log_emit()` ABI，也不引入系统或第三方运行时依赖。
