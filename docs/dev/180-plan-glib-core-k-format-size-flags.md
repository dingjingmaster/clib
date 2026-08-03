# GLib core K.21 大小格式化输出 flags 计划

## 目标

完成 `c_format_size_full()` 的剩余输出形态首切片。

## 公共契约

- 支持 `C_FORMAT_SIZE_LONG_FORMAT`、`C_FORMAT_SIZE_ONLY_VALUE` 和 `C_FORMAT_SIZE_ONLY_UNIT`。
- 三者不可组合；未知 flags 返回 `EINVAL`。
- long 格式追加精确数量；only flags 不追加其他文本。
- IEC/bit 选择继续与输出 flags 正交组合。

## 明确排除

- 不添加翻译、locale 分组、可配置精度或其他兼容层 flags。
