# GLib core K.20 完整大小格式化调研

## 状态

Research 完成，选择 IEC 与 bit 两个无歧义 flags 首切片。

## 决策

- 在 `c_format_size()` 基础上增加 `C_FORMAT_SIZE_IEC_UNITS` 和 `C_FORMAT_SIZE_BITS`。
- IEC 使用 1024 进制 KiB/MiB 等单位；bit 先将字节数转换为位数并检查溢出。
- 未知 flags 返回 `EINVAL`，溢出返回 `ERANGE`；不引入 locale 或翻译状态。

## 明确排除

- 不实现 long format、only value/unit、翻译和可配置精度选项。
