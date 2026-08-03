# GLib core K.20 完整大小格式化计划

## 目标

增加 `g_format_size_full()` 的 IEC/bit 最小 flags 子集。

## 公共契约

- `c_format_size_full(size, flags)` 返回使用 `c_free()` 释放的文本。
- `C_FORMAT_SIZE_IEC_UNITS` 选择 1024 进制，`C_FORMAT_SIZE_BITS` 选择位数量；两者可组合。
- 未知 flags 返回 `EINVAL`；字节转位溢出返回 `ERANGE`；失败返回 NULL。

## 明确排除

- 不新增本地化、long format、only value/unit 或精度配置 flags。
