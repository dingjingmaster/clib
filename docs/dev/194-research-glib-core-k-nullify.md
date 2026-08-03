# GLib core K.26 指针清空调研

## 状态

Research 完成，选择无析构指针位置清空首切片。

## 决策

- 对齐 `g_nullify_pointer()`，仅将调用方提供的指针位置写为 NULL。
- 不读取、不释放、不转移原指针；NULL 参数安全忽略。
- 与已有 `c_clear_pointer()` 和 `c_steal_pointer()` 保持职责区分。

## 明确排除

- 不自动推断指针类型、不执行析构、不返回旧值或记录全局状态。
