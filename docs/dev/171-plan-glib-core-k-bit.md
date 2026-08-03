# GLib core K.18 位工具计划

## 目标

增加 GLib core 位扫描和位存储宽度的最小 C99 公共接口。

## 公共契约

- `c_bit_nth_lsf(mask, nthBit)` 查找 `nthBit` 之后的最低置位。
- `c_bit_nth_msf(mask, nthBit)` 查找 `nthBit` 之前的最高置位；负值从最高位开始。
- `c_bit_storage(number)` 返回表示无符号数的最小位数，零返回 1。
- 所有接口无副作用、无分配、无错误状态。

## 明确排除

- 不改变现有 bit-lock ABI，不提供位集合对象或平台专用加速承诺。
