# GLib core K.25 有界格式化计划

## 目标

补齐 `g_snprintf()`/`g_vsnprintf()` 的有界格式化公共能力。

## 公共契约

- `c_snprintf()` 和 `c_vsnprintf()` 返回所需字符数，不含结尾 NUL。
- 容量不足时写入可容纳的前缀并保证 NUL；容量为零时允许 buffer 为 NULL 并只测量长度。
- NULL format 或 NULL buffer 与非零容量返回 `EINVAL`；底层格式化失败返回 -1。

## 明确排除

- 不引入自定义 printf 语法、locale 状态或额外分配。
