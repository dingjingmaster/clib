# GLib core K.25 有界格式化调研

## 状态

Research 完成，选择标准 `vsnprintf` 语义的 C99 包装首切片。

## 决策

- 增加 `c_vsnprintf()` 和 `c_snprintf()`，返回不含结尾 NUL 的所需长度。
- 支持截断输出和 `capacity == 0` 的长度测量；输出可用时始终保证 NUL 终止。
- 不复制 va_list 的所有权，包装只在调用期间读取参数。

## 明确排除

- 不实现 locale 替换、printf 扩展转换符或动态字符串返回接口。
