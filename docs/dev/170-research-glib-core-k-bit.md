# GLib core K.18 位工具调研

## 状态

Research 完成，选择无状态位扫描和位数计算首切片。

## 决策

- 对齐 `g_bit_nth_lsf()`、`g_bit_nth_msf()` 和 `g_bit_storage()` 的核心语义。
- 使用 `unsigned long` 和编译平台位宽，不访问平台状态、不分配内存。
- 未找到置位时返回 `-1`；零的存储位数按 GLib 语义返回 1。

## 明确排除

- 不实现原子位锁、位集合容器或编译器特定内联 ABI。
