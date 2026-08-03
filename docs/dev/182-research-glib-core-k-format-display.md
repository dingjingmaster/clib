# GLib core K.22 旧式大小显示调研

## 状态

Research 完成，选择兼容 `g_format_size_for_display()` 的独立首切片。

## 决策

- 使用 1024 进制，但保留旧式 `KB/MB/GB/TB/PB/EB` 后缀。
- bytes 使用精确整数和单复数，大单位使用一位小数。
- 与 `c_format_size_full()` 分开，避免混淆 `KiB` 和 `KB` 语义。

## 明确排除

- 不扩展旧 API 的 flags、locale、本地化或 IEC 新式后缀。
